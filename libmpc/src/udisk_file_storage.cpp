#include "udisk_file_storage.h"
#include <cstring>

UdiskFileStorage *UdiskFileStorage::instance_ = nullptr;
std::mutex UdiskFileStorage::instance_mutex_;

UdiskFileStorage::UdiskFileStorage() {}

UdiskFileStorage::~UdiskFileStorage() {
    if (thread_status_ == true) {
        thread_status_ = false;
        if (write_thread_.joinable()) {
            write_thread_.join();
        }
    }
}

UdiskFileStorage *UdiskFileStorage::GetInstance() {
    if (instance_ == nullptr) {
        instance_mutex_.lock();
        if (instance_ == nullptr) {
            instance_ = new UdiskFileStorage();
        }
        instance_mutex_.unlock();
    }
    return instance_;
}

void UdiskFileStorage::GetAvailableSpace(const char* mountPoint) {
    struct statvfs buf;
    if (statvfs(mountPoint, &buf) != 0) {
        LOGE("Failed to get filesystem statistics");
        return;
    }

    // f_bsize gives the fundamental file system block size
    // f_blocks gives the number of blocks allocated
    // f_bavail gives the number of free blocks
    unsigned long long availableSpace = buf.f_bavail * buf.f_bsize;

    LOGD("Available space on mountPoint:%s, availableSpace:%llu", mountPoint, availableSpace);
}

int UdiskFileStorage::UdiskDataWrite(uint8_t *data_ptr, int data_size, uint8_t type, uint64_t time_stamp) {
    if (FileUtils::FileDirExists(MJPGE_VIDEO_PATH) == false) {
        is_instered_ = false;
        return -2;
    }
    if (is_instered_ == false) {
        GetAvailableSpace(MJPGE_VIDEO_PATH);
        is_instered_ = true;
        if (thread_status_ == false) {
            thread_status_ = true;
            write_thread_ = std::thread(&UdiskFileStorage::WriteToFileThread, this);
        }
        std::string dir = FileUtils::SplitNameFromFullPath(MJPGE_VIDEO_FILE);
        FileUtils::CreateDir(dir);
        fd_ = open(MJPGE_VIDEO_FILE, O_CREAT | O_RDWR | O_EXCL | O_APPEND, 0660);
        if (fd_ == -1) {
            if (errno == EEXIST) {
                fd_ = open(MJPGE_VIDEO_FILE, O_RDWR | O_APPEND, 0660);
                int file_size = FileUtils::GetFileSize(MJPGE_VIDEO_FILE);
                LOGW("%s already exists, file_size:%llu, fd:%d", MJPGE_VIDEO_FILE, file_size, fd_);
            } else {
                LOGD("%s fail, errno:%d", errno);
                close(fd_);
                return -1;
            }
        }
    }

    if (data_size > MAX_VIO_DATA_SIZE) {
        return -1;
    }

    uint8_t *buffer_ptr = buffer_pool_.GetBuffer();

    if (buffer_ptr == nullptr) {
        LOGW("buffer_pool_ full");
        return 0;
    }

    VioDataHead vio_head;
    vio_head.type = type;
    vio_head.time_stamp = time_stamp;
    vio_head.count = count_++;
    vio_head.len = data_size;

    uint64_t total_size = 0;
    memcpy(buffer_ptr, VIO_DATA_PROTPCOL, sizeof(VIO_DATA_PROTPCOL));
    total_size += sizeof(VIO_DATA_PROTPCOL);
    memcpy(buffer_ptr + total_size, &vio_head, sizeof(VioDataHead));
    total_size += sizeof(VioDataHead);
    memcpy(buffer_ptr + total_size, data_ptr, data_size);
    total_size += data_size;

    write_queue_.push({buffer_ptr, total_size});
    return data_size;
}


void UdiskFileStorage::WriteToFileThread() {
    while (thread_status_) {
        std::pair<uint8_t *, int> data;
        if (write_queue_.pop(data) && is_instered_ == true) {
            int ret = write(fd_, data.first, data.second);
            if (ret != data.second) {
                LOGE("write to %s failed, ret:%d, data_size:%d", MJPGE_VIDEO_FILE, ret, data.second);
            } else {
                VioDataHead *vio_head = (VioDataHead *)(data.first + sizeof(VIO_DATA_PROTPCOL));
                LOGD("%p write %d success, time_stamp:%lu, count:%llu, len:%d", data.first, data.second, vio_head->time_stamp, vio_head->count, vio_head->len);
            }
            buffer_pool_.ReleaseBuffer(data.first);
        }
    }
}

// TODO:mmap映射空间方案，但ftruncate耗时很久
/*
bool UdiskFileStorage::CreateNewFile(int fd, uint64_t size) {
    uint64_t now = GetSystemTick();
    tm *t = GetSystemLocalTime(now);
    snprintf(cur_file_name_, sizeof(cur_file_name_), "%s/mjpge_video_file_%02d%02d%02d_%02d%02d%02d", MJPGE_VIDEO_PATH,
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
    std::string dir = FileUtils::SplitNameFromFullPath(cur_file_name_);
    FileUtils::CreateDir(dir);
    fd_ = open(cur_file_name_, O_CREAT | O_RDWR | O_EXCL, 0660);
    if (fd_ == -1) {
        if (errno == EEXIST) {
            fd_ = open(cur_file_name_, O_RDWR, 0660);
            int file_size = FileUtils::GetFileSize(cur_file_name_);
            LOGW("%s already exists, file_size:%llu", cur_file_name_, file_size);
        } else {
            LOGD("%s fail, errno:%d", errno);
            return false;
        }
    } else {
        uint64_t start_time = NowMs();
        ftruncate(fd_, TOTAL_VIO_DATA_SIZE);
        LOGD("ftruncate time:%llu", NowMs() - start_time);
    }

    LOGD("fd:%d, %s open success", fd_, cur_file_name_);
    return true;
}

int UdiskFileStorage::UdiskDataWrite(uint8_t *data_ptr, int data_size) {
    // file_mutex_.lock();
    LOGD("UdiskDataWrite test");
    if (is_instered_ == false) {
        if (FileUtils::FileDirExists(MJPGE_VIDEO_PATH) == false) {
            return -2;  // U盘不存在
        }
        is_instered_ = true;
        if (CreateNewFile(fd_, TOTAL_VIO_DATA_SIZE) == false) {
            return -2;
        }

        mmap_ptr_ = (uint8_t*)mmap(nullptr, MINUTE_VIO_DATA_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
        if (mmap_ptr_ == MAP_FAILED) {
            perror("Error mapping file");
            close(fd_);
            return -1;
        }
        cur_mmap_ptr_ = mmap_ptr_;
        LOGD("mmap new buffer success");

        remain_size_ = MINUTE_VIO_DATA_SIZE;
    } else if (remain_size_ < data_size) {
        if (msync(mmap_ptr_, MINUTE_VIO_DATA_SIZE - remain_size_, MS_SYNC) == 0) {
            LOGD("msync %d success", MINUTE_VIO_DATA_SIZE - remain_size_);
        } else {
            LOGE("msync %d fail", MINUTE_VIO_DATA_SIZE - remain_size_);
            return -2;
        }

        try {
            if (munmap(mmap_ptr_, MINUTE_VIO_DATA_SIZE) == 0) {
                LOGD("munmap success");
            } else {
                LOGE("munmap %d fail", errno);
            }

            write_size_ += MINUTE_VIO_DATA_SIZE - remain_size_;
            if (write_size_ == TOTAL_VIO_DATA_SIZE) {
                LOGW("file full");
                close(fd_);
                if (CreateNewFile(fd_, TOTAL_VIO_DATA_SIZE) == false) {
                    return -2;
                }
                LOGD("fd:%d, %s open success", fd_, cur_file_name_);
            }
            LOGD("file_size:%d, write_size_:%d", TOTAL_VIO_DATA_SIZE, write_size_);
            mmap_ptr_ = (uint8_t *)mmap(nullptr, MINUTE_VIO_DATA_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, write_size_);
            if (mmap_ptr_ == MAP_FAILED) {
                perror("Error mapping file");
                close(fd_);
                return -1;
            }

            cur_mmap_ptr_ = mmap_ptr_;
            remain_size_ = MINUTE_VIO_DATA_SIZE;
            LOGD("mmap %d success\n", MINUTE_VIO_DATA_SIZE);
        }
        catch(const std::exception& e) {
            perror("munmap");
            return -2;
        }
    }

    if (mmap_ptr_ != MAP_FAILED) {
        LOGD("cur_mmap_ptr_:%p, data_ptr:%p, data_size:%d", cur_mmap_ptr_, data_ptr, data_size);
        memcpy(cur_mmap_ptr_, data_ptr, data_size);
        remain_size_ -= data_size;
        cur_mmap_ptr_ += data_size;
        LOGD("write_size:%d, remain_size_:%d", MINUTE_VIO_DATA_SIZE - remain_size_, remain_size_);
        // file_mutex_.unlock();
        return data_size;
    }

    return 0;
}
*/

