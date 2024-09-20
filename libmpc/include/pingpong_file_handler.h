/**
 * @file pingpong_file_handler.h
 * @author zhoukanghua (zhoukanghua@ldrobot.com)
 * @brief 文件乒乓存储功能
 * @version 0.1
 * @date 2024-09-20
 * 
 * @copyright Copyright (c) 2024
 * 
 */
#pragma once

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "ld_log.h"
#include "file_utils.h"
#include "date_time.h"

class PingPongFileHandler {
public:
    /**
     * @brief Construct a new Ping Pong File Handler object
     * @param file_dir 文件路径（末尾不要加'/'）
     * @param file_name 文件名字
     * @param file_nums 文件数量
     * @param max_file_size 文件大小
     */
    explicit PingPongFileHandler(const char *file_dir, const char* file_name, int file_nums, int max_file_size);
    ~PingPongFileHandler();
    
    PingPongFileHandler(const PingPongFileHandler &) = delete;
    PingPongFileHandler &operator=(const PingPongFileHandler &) = delete;

    /**
     * @brief 写数据
     * @param buf 指针
     * @param len 长度
     * @return int32_t 
     */
    int32_t WriteData(const char *buf, int len);

private:
    void CheckFileSpace(int len);

private:
    char file_dir_[64]              {0};
    char file_name_[64]             {0};
    char cur_file_name_[128]        {0};
    char cur_file_path_[256]        {0};
    int max_file_nums_              {0};
    int32_t max_file_size_          {0};
    int32_t cur_file_size_          {0};
    bool is_valid_                  {false};
};
