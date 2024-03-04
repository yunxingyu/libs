
#pragma once

#include <mutex>
#include <stdint.h>
#include "event_def.h"
#include <map>  
#include <string> 

typedef int16_t EV_ID;
struct EvMsg{
    EvMsg(void *ev_buffer, int32_t ev_buffer_len);
    bool valid;
    EV_ID id;
    const char *from;
    uint8_t *data;
    int32_t data_len;
};

const char * GetEventStr(EV_ID id);
EV_ID GetEventID(const std::string &event_str);
const std::map<EV_ID,char*>& GetEventMapInfo(void);
// 由于没有加锁，因此EventBus只能在一个线程中使用，不能跨线程使用
class EventBus {
public:
    /**
     * @brief 构造函数
     * @param sub_event_list 事件列表，事件id数组, 如果为NULL，则表示不监听，或者监听所有，取决于cnt的值
     * @param cnt 事件列表长度，如果为0，表示不监听，如果为-1，表示监听所有
     * @param event_bus_push_url 事件总线的push url， 如果为NULL，表示使用默认的url
     * @param event_bus_sub_url 事件总线的sub url， 如果为NULL，表示使用默认的url
     */
    EventBus(const EV_ID *sub_event_list, int32_t cnt, const char *event_bus_push_url = NULL, const char *event_bus_sub_url = NULL);

    /**
     * @brief 构造函数， 不需要等待事件，只用于发送事件的EVB
     */
    EventBus();

    ~EventBus();

    /**
     * @brief 发送事件数据到总线，直接提供事件id，和事件数据
     * @param event_id 事件id
     * @param data 事件数据， 不包含事件id，只包含事件数据
     * @param data_len 事件数据长度
     * @return 实际发送数据的长度
     */
    int32_t SendEvent(EV_ID event_id, const void *data, int32_t data_len);

    /**
     * @brief 发送只带有事件ID的事件到总线
     * @param event_id 事件id
     * @return 实际发送数据的长度
     */
    int32_t SendEvent(EV_ID event_id);

    /**
     * @brief 等待总线上的事件
     * @attention 该函数只能在唯一的线程中调用，不能在多个不同的线程中调用
     * @param event_buffer 事件数据缓冲区
     * @param event_buffer_len 事件数据缓冲区长度
     * @param timeout 超时时间，单位ms，设置为0，表示不等待，立即返回, -1 表示永久等待
     * @return 事件数据长度，0表示超时或发生错误
     */
    int32_t WaitEvent(void *event_buffer, uint32_t event_buffer_len, int32_t timeout = -1);

    /**
     * @brief 获取丢失的数据量
     * @return 丢失的数据量
     */
    int32_t GetLostTxDataCnt() { return lost_tx_data_; }

     #pragma pack(push, 1) 
    struct EvHeader{
        EV_ID id;
        int32_t data_len;
        char from[8];
    };
    #pragma pack(pop) 

private:
    // std::mutex mtx_; // 创建一个互斥锁
    
    int32_t lost_tx_data_;

    void *zmq_push_socket_;
    void *zmq_sub_socket_;

    int32_t event_head_len_;
    EvHeader event_head_;
};

#define EVENT_HEADER_LEN    (int32_t)sizeof(EventBus::EvHeader)