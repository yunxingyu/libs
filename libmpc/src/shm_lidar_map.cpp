#include "shm_lidar_map.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

#include "ld_log.h"

ShmLidarMap::ShmLidarMap()
    : lidar_map_shm_(nullptr),
      max_points_(LIDAR_MAP_MAX_POINTS),
      max_clouds_(LIDAR_MAP_MAX_CLOUDS),
      max_map_pack_size_(0) {
    max_map_pack_size_ = static_cast<uint32_t>(sizeof(double) + sizeof(LidarPose) + sizeof(uint8_t) +
                                               max_clouds_ * (sizeof(double) + sizeof(uint16_t)) +
                                               max_points_ * sizeof(LidarPoint));

    const uint64_t frame_bytes = static_cast<uint64_t>(sizeof(ShmMpmcFrame::FrameHeader)) + max_map_pack_size_;
    const uint64_t queue_bytes = static_cast<uint64_t>(LIDAR_MAP_QUEUE_SIZE) * frame_bytes;
    if (queue_bytes > static_cast<uint64_t>(std::numeric_limits<int32_t>::max())) {
        LOGE("lidar map queue size overflow: %llu", static_cast<unsigned long long>(queue_bytes));
        return;
    }

    lidar_map_shm_ = new ShmMpmcFrame(SHM_LIDAR_MAP_QUEUE_FILE, static_cast<int32_t>(queue_bytes));
    if (lidar_map_shm_ == nullptr) {
        LOGE("create lidar map shm queue failed");
    }

    size_t share_mem_size_ = sizeof(std::atomic_bool) + sizeof(uint8_t); // 后期可以拓展变量
    shm_ = new SharedMemory(SHM_LIDAR_STATUS_QUEUE_FILE, share_mem_size_);
    if (shm_ == nullptr) {
        LOGE("create lidar status sharememory failed \n");
    }

    spin_lock_ = new SpinLock(shm_->Ptr<std::atomic_bool>());
    size_t offset = sizeof(std::atomic_bool);

    reloc_type_ = shm_->Ptr<uint8_t>(offset);
    offset += sizeof(uint8_t);
}

ShmLidarMap::~ShmLidarMap() {
    if (lidar_map_shm_ != nullptr) {
        delete lidar_map_shm_;
        lidar_map_shm_ = nullptr;
    }
    if (shm_ != nullptr) {
        delete shm_;
        shm_ = nullptr;
    }
}

ShmLidarMap *ShmLidarMap::GetInstance() {
    static ShmLidarMap shm_lidar_map;
    return &shm_lidar_map;
}

bool ShmLidarMap::SerializeLidarMap(const LidarMap &lidar_map, std::vector<uint8_t> &buffer, int32_t &out_len) {
    buffer.clear();
    out_len = 0;

    uint32_t remaining_points = max_points_;
    uint8_t stored_clouds = 0;
    size_t required_size = sizeof(double) + sizeof(LidarPose) + sizeof(uint8_t);
    std::vector<uint16_t> point_counts;
    point_counts.reserve(std::min<uint8_t>(lidar_map.num, max_clouds_));

    for (uint8_t i = 0; i < lidar_map.num; ++i) {
        if (stored_clouds >= max_clouds_ || remaining_points == 0) {
            break;
        }

        const auto &cloud = lidar_map.point_cloud[i];
        uint32_t point_count = static_cast<uint32_t>(cloud.num);
        if (point_count > remaining_points) {
            LOGE("cloud %u points exceed remaining limit, truncate from %u to %u", stored_clouds, point_count,
                 remaining_points);
            point_count = remaining_points;
        }

        required_size += sizeof(double) + sizeof(uint16_t) + static_cast<size_t>(point_count) * sizeof(LidarPoint);
        remaining_points -= point_count;
        point_counts.push_back(static_cast<uint16_t>(point_count));
        ++stored_clouds;
    }

    if (required_size > max_map_pack_size_) {
        LOGE("lidar map data size is too large: %zu, max: %u", required_size, max_map_pack_size_);
        return false;
    }

    buffer.resize(required_size);
    size_t offset = 0;

    memcpy(buffer.data() + offset, &lidar_map.timestamp, sizeof(double));
    offset += sizeof(double);
    memcpy(buffer.data() + offset, &lidar_map.pose, sizeof(LidarPose));
    offset += sizeof(LidarPose);
    memcpy(buffer.data() + offset, &stored_clouds, sizeof(uint8_t));
    offset += sizeof(uint8_t);

    for (uint8_t i = 0; i < stored_clouds; ++i) {
        const auto &cloud = lidar_map.point_cloud[i];
        const uint16_t point_count = point_counts[i];

        memcpy(buffer.data() + offset, &cloud.timestamp, sizeof(double));
        offset += sizeof(double);
        memcpy(buffer.data() + offset, &point_count, sizeof(uint16_t));
        offset += sizeof(uint16_t);

        if (point_count > 0) {
            const size_t points_bytes = static_cast<size_t>(point_count) * sizeof(LidarPoint);
            memcpy(buffer.data() + offset, cloud.points, points_bytes);
            offset += points_bytes;
        }
    }

    out_len = static_cast<int32_t>(offset);
    return true;
}

bool ShmLidarMap::DeserializeLidarMap(const uint8_t *buffer, int32_t len, LidarMap &lidar_map) {
    if (buffer == nullptr || len <= 0) {
        LOGE("Invalid lidar map buffer");
        return false;
    }

    const size_t total_len = static_cast<size_t>(len);
    const size_t min_size = sizeof(double) + sizeof(LidarPose) + sizeof(uint8_t);
    if (total_len < min_size) {
        LOGE("lidar map buffer too small: %zu", total_len);
        return false;
    }

    size_t offset = 0;
    memcpy(&lidar_map.timestamp, buffer + offset, sizeof(double));
    offset += sizeof(double);
    memcpy(&lidar_map.pose, buffer + offset, sizeof(LidarPose));
    offset += sizeof(LidarPose);

    uint8_t cloud_count = 0;
    memcpy(&cloud_count, buffer + offset, sizeof(uint8_t));
    offset += sizeof(uint8_t);

    if (cloud_count > max_clouds_) {
        LOGE("lidar map cloud count overflow: %u > %u", cloud_count, max_clouds_);
        cloud_count = static_cast<uint8_t>(max_clouds_);
    }

    uint32_t used_points = 0;
    for (uint8_t i = 0; i < cloud_count; ++i) {
        if (offset + sizeof(double) + sizeof(uint16_t) > total_len) {
            LOGE("lidar map buffer truncated at cloud meta: offset=%zu, required=%zu, total=%zu",
                 offset, sizeof(double) + sizeof(uint16_t), total_len);
            return false;
        }

        LidarPoints &cloud = lidar_map.point_cloud[i];
        memcpy(&cloud.timestamp, buffer + offset, sizeof(double));
        offset += sizeof(double);

        uint16_t point_count = 0;
        memcpy(&point_count, buffer + offset, sizeof(uint16_t));
        offset += sizeof(uint16_t);

        uint32_t point_count_32 = static_cast<uint32_t>(point_count);

        if (point_count_32 > LIDAR_MAX_POINTS_PER_CLOUD) {
            LOGE("cloud %u points exceed array size: %u > %u", i, point_count_32, LIDAR_MAX_POINTS_PER_CLOUD);
            point_count_32 = LIDAR_MAX_POINTS_PER_CLOUD;
            point_count = static_cast<uint16_t>(point_count_32);
        }

        if (used_points + point_count_32 > max_points_) {
            LOGE("lidar map point overflow: used %u, count %u, max %u", used_points, point_count_32, max_points_);
            point_count_32 = (max_points_ > used_points) ? (max_points_ - used_points) : 0;
            point_count = static_cast<uint16_t>(point_count_32);
        }

        const size_t points_bytes = static_cast<size_t>(point_count) * sizeof(LidarPoint);
        if (offset + points_bytes > total_len) {
            LOGE("lidar map buffer truncated at cloud points");
            return false;
        }

        cloud.num = point_count;

        if (point_count > 0) {
            memcpy(cloud.points, buffer + offset, points_bytes);
        }
        offset += points_bytes;

        used_points += point_count;
    }

    lidar_map.num = cloud_count;
    return true;
}

bool ShmLidarMap::PushLidarMap(const LidarMap &lidar_map) {
    if (lidar_map_shm_ == nullptr) {
        LOGE("lidar map shm queue not initialized");
        return false;
    }

    std::vector<uint8_t> buffer;
    int32_t payload_len = 0;

    if (!SerializeLidarMap(lidar_map, buffer, payload_len)) {
        return false;
    }

    ShmMpmcFrame::Frame frame;
    frame.buffer = buffer.data();
    frame.buffer_len = payload_len;

    const int32_t ret = lidar_map_shm_->PushFrame(frame, 1);
    return ret > 0;
}

bool ShmLidarMap::PopLidarMap(LidarMap &lidar_map) {
    if (lidar_map_shm_ == nullptr) {
        LOGE("lidar map shm queue not initialized");
        return false;
    }

    std::vector<uint8_t> buffer(max_map_pack_size_, 0);
    ShmMpmcFrame::Frame frame;
    frame.buffer = buffer.data();
    frame.buffer_len = static_cast<int32_t>(buffer.size());

    const int32_t ret = lidar_map_shm_->PopFrame(frame);
    if (ret <= 0) {
        return false;
    }

    if (!DeserializeLidarMap(buffer.data(), ret, lidar_map)) {
        return false;
    }

    return true;
}

bool ShmLidarMap::UpdateRelocType(RelocType type) {
    if (nullptr == shm_) {
        LOGE("ShmLidarMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    const uint8_t new_val = static_cast<uint8_t>(type);
    if (reloc_type_ && (*reloc_type_ != new_val)) {
        LOGD("UpdateRelocType | reloc_type = %u", new_val);
    }
    *reloc_type_ = new_val;

    spin_lock_->unlock();
    return true;
}

bool ShmLidarMap::GetRelocType(RelocType &type) {
    if (nullptr == shm_) {
        LOGE("ShmLidarMap memory does not exist \n");
        return false;
    }
    spin_lock_->lock();

    uint8_t v = *reloc_type_;
    spin_lock_->unlock();

    // 防御：若读到非法值，降级为 None
    if (v > static_cast<uint8_t>(RelocType::kRotate)) {
        LOGE("GetRelocType | invalid reloc_type=%u, fallback to None", v);
        v = static_cast<uint8_t>(RelocType::kNone);
    }
    type = static_cast<RelocType>(v);
    return true;
}
