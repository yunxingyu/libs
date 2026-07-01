#ifndef _SHM_LIDAR_MAP_H_
#define _SHM_LIDAR_MAP_H_

#include <cstdint>
#include <vector>

#include "default_config.h"
#include "shm_mpmc_frame.h"
#include "spin_lock.h"

#ifndef LIDAR_MAP_MAX_CLOUDS
#define LIDAR_MAP_MAX_CLOUDS 20
#endif

#ifndef LIDAR_MAX_POINTS_PER_CLOUD
#define LIDAR_MAX_POINTS_PER_CLOUD 15000
#endif

#ifndef LIDAR_MAP_MAX_POINTS
#define LIDAR_MAP_MAX_POINTS (LIDAR_MAX_POINTS_PER_CLOUD * LIDAR_MAP_MAX_CLOUDS)
#endif

#ifndef LIDAR_MAP_QUEUE_SIZE
#define LIDAR_MAP_QUEUE_SIZE 5
#endif

struct LidarPoint {
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
    uint16_t intensity{0};
    uint16_t ring{0};
};

struct LidarPoints {
    double timestamp{0.0};
    LidarPoint points[LIDAR_MAX_POINTS_PER_CLOUD];
    uint16_t num{0};
};

struct LidarPose {
    double timestamp{0.0};
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
    float qx{0.0f};
    float qy{0.0f};
    float qz{0.0f};
    float qw{1.0f};
};

struct LidarMap {
    double timestamp{0.0};
    LidarPoints point_cloud[LIDAR_MAP_MAX_CLOUDS];
    uint8_t num{0};
    LidarPose pose{};
};

enum class RelocType : uint8_t {
    kNone = 0,   // 不重定位
    kFake = 1,   // 伪装重定位
    kRotate = 2, // 旋转重定位
    kRtk=3,     // RTK重定位
};

class ShmLidarMap {
public:
    ~ShmLidarMap();
    static ShmLidarMap *GetInstance();
    ShmLidarMap(const ShmLidarMap &in) = delete;
    ShmLidarMap &operator=(const ShmLidarMap &in) = delete;

    /**
     * @brief Push lidar map into shared memory queue
     * @param lidar_map input point cloud map
     * @return true success, false failed
     */
    bool PushLidarMap(const LidarMap &lidar_map);

    /**
     * @brief Pop lidar map from shared memory queue
     * @param last_timestamp timestamp of last consumed map (skip duplicates)
     * @param lidar_map output point cloud map
     * @return true success, false failed or no new data
     */
    bool PopLidarMap(LidarMap &lidar_map);

    bool UpdateRelocType(RelocType type);
    bool GetRelocType(RelocType &type);

private:
    ShmLidarMap();

private:
    bool SerializeLidarMap(const LidarMap &lidar_map, std::vector<uint8_t> &buffer, int32_t &out_len);
    bool DeserializeLidarMap(const uint8_t *buffer, int32_t len, LidarMap &lidar_map);

private:
    ShmMpmcFrame *lidar_map_shm_;
    SharedMemory *shm_;
    SpinLock *spin_lock_;
    uint32_t max_points_;
    uint8_t max_clouds_;
    uint32_t max_map_pack_size_;
    uint8_t *reloc_type_;
};

#define SHM_LIDARMAP ShmLidarMap::GetInstance()
#endif // _SHM_LIDAR_MAP_H_
