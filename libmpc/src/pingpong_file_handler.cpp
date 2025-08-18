#include "pingpong_file_handler.h"

PingPongFileHandler::PingPongFileHandler(const char *file_dir, const char* file_name, int file_nums, int max_file_size) {
    if (file_dir == nullptr || file_name == nullptr || file_nums <= 0 || max_file_size <= 0) {
        return;
    }

    if (FileUtils::FileDirExists(file_dir) == false) {
        if (FileUtils::CreateDir(file_dir) == false) {
            LOGE("%s mkdir fail, don`t allow write log", file_dir);
            return;
        }
    }

    snprintf(file_dir_, sizeof(file_dir_), "%s", file_dir);
    snprintf(file_name_, sizeof(file_name_), "%s", file_name);
    max_file_size_ = max_file_size;
    max_file_nums_ = file_nums;
    is_valid_ = true;

    std::vector<std::string> file;
    FileUtils::GetRegFileListWaitoutDots(file_dir_, file);
    int nums = file.size();
    if (nums == 0) {
        uint64_t now = GetSystemTick();
        struct tm *t = GetSystemLocalTime(now);
        snprintf(cur_file_name_, sizeof(cur_file_name_), "%02d%02d%02d_%02d%02d%02d_%s.txt", t->tm_year + 1900, t->tm_mon + 1,
                t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, file_name_);
        snprintf(cur_file_path_, sizeof(cur_file_path_), "%s/%s", file_dir_, cur_file_name_);
        cur_file_size_ = max_file_size_;
        nums++;
    } else {
        for (int index = 0; index < nums; index++) {
            snprintf(cur_file_name_, sizeof(cur_file_name_), "%s", file[index].c_str());
            snprintf(cur_file_path_, sizeof(cur_file_path_), "%s/%s", file_dir_, cur_file_name_);
            if (strcmp(file[index].c_str() + strlen(file[index].c_str()) - 4, ".zip") != 0) {
                break;
            }
        }
        cur_file_size_ = max_file_size_ - FileUtils::GetFileSize(cur_file_path_);
    }

    LOGD("max_file_nums_:%d, max_file_size_:%d, cur_file_name_:%s, cur_file_path_:%s", max_file_nums_, max_file_size_, cur_file_name_, cur_file_path_);

}

int32_t PingPongFileHandler::WriteData(const char *buf, int len) {
    if (buf == nullptr || len < 0 || len > max_file_size_) {
        FLOGE("Invalid data input");
        return -1;
    }

    CheckFileSpace(len);

    int32_t ret = FileUtils::AppendTextToFile(cur_file_path_, buf, len);
    if (ret != len) {
        LOGE("Error writting to file\n, ret:%d, len:%d", ret, len);
    }
    cur_file_size_ -= ret;

    // LOGD("writedata:%d", ret);

    return ret;
}

PingPongFileHandler::~PingPongFileHandler() {}

void PingPongFileHandler::CheckFileSpace(int len) {
    if (len <= cur_file_size_) {
        return;
    }

    char command[612] = {0};
    snprintf(command, sizeof(command), "cd %s && tar -zcvf %s.zip %s", file_dir_, cur_file_name_, cur_file_name_);
    system(command);
    memset(command, 0, sizeof(command));
    snprintf(command, sizeof(command), "cd %s && rm %s", file_dir_, cur_file_path_);
    system(command);

    std::vector<std::string> file;
    FileUtils::GetRegFileListWaitoutDots(file_dir_, file);
    int nums = file.size();
    while (nums >= max_file_nums_) {
        char oldest_file_name[128] = {0};
        FileUtils::GetOldestFile(file_dir_, oldest_file_name, sizeof(oldest_file_name));
        FileUtils::RemoveFile(oldest_file_name);
        nums -= 1;
        LOGD("remove oldest log file %s", oldest_file_name);
    }

    cur_file_size_ = max_file_size_;
    uint64_t now = GetSystemTick();
    struct tm *t = GetSystemLocalTime(now);
    snprintf(cur_file_name_, sizeof(cur_file_name_), "%02d%02d%02d_%02d%02d%02d_%s.txt", t->tm_year + 1900, t->tm_mon + 1,
             t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, file_name_);
    snprintf(cur_file_path_, sizeof(cur_file_path_), "%s/%s", file_dir_, cur_file_name_);
    nums += 1;
    LOGD("new cur_file_path_:%s, nums:%d", cur_file_path_, nums);
}

