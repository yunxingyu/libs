/**
 * @file shm_area.h
 * @author {lcg} (lcg@ldrobot.com)
 * @brief 存储区域信息的共享内存
 * @version 0.1
 * @date 2023-12-04
 * @copyright Copyright (c) {2022} 深圳乐动机器人版权所有
 */
#include "inttypes.h"
#include "jsoncpp/json/json.h"
#include "shared_memory.h"

/*
存储禁区，激活的割草区域等信息，用于iot与task节点进行交互，采用json格式进行存储，
存储格式：
    4字节：32位json字符串length
    length:json字符串
*/

class ShmArea {
 public:
    ShmArea();
    ~ShmArea();
    bool Get(Json::Value &area_json);
    bool Set(const Json::Value &area_json);

 private:
    SharedMemory *shm_;
};