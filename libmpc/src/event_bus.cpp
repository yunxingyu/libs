
#include "event_bus.h"
#include "default_config.h"
#include "file_utils.h"
#include "ld_log.h"
#include "string.h"
#include <zmq.h>

static int32_t g_event_info_init = false;
static std::map<EV_ID,char*> g_event_id_to_str_map;
static std::map<std::string, EV_ID> g_event_str_to_id_map;
static std::mutex g_event_info_mutex_;

static void InitEventInfo(void) {
    std::lock_guard<std::mutex> lock(g_event_info_mutex_);
    extern unsigned char _binary_event_def_h_start[];
    extern unsigned char _binary_event_def_h_end[];
    if (!g_event_info_init) {
        // 遍历event_def.h中的EV_XXX定义，获取所有的event_id的名称，并存储在event_str中
        char *ptr = (char *)_binary_event_def_h_start;
        char *end = (char *)_binary_event_def_h_end;
        char *p = ptr;
        EV_ID event_cnt = 0;
        
        while (p < end && *p != '{') p++; // 移动到定义开始的位置
        while (p < end && *p != '}') { // 解析定义
            if (strncmp(p, "EV_", 3) == 0) {
                char *q = p;
                char *e = NULL;
                while (*q != ',' && *q != '/' && *q != '\n' && *q != '\r' && *q != '\t' && *q != 0 && q < end) {
                    if (*q == '=') e = q;
                    q++;
                }
                *q-- = 0;
                // trime right space
                while(q > p && (*q == ' ' || *q == '\t')) *q-- = 0;
                if (e){ // has equal sign
                    while(*q >= '0' && *q <= '9') q--;
                    char *num_ptr = q + 1; // save num start
                    event_cnt = std::atoi(num_ptr);
                    // trime right space
                    while(q > p && (*q == ' ' || *q == '\t' || *q == '=')) q--;
                    *(q + 1) = 0; // add string end                    
                }
                g_event_id_to_str_map[event_cnt] = p;
                g_event_str_to_id_map[p] = event_cnt;
                event_cnt++;
                p = q + 1;
            } else {
                p++;
            }
        }
        g_event_info_init = true;
    }
}

const char *GetEventStr(EV_ID id) {
    if (!g_event_info_init) {
        InitEventInfo();
    }

    return g_event_id_to_str_map.find(id) != g_event_id_to_str_map.end() ? g_event_id_to_str_map[id] : "EV_UNKNOWN";
}

EV_ID GetEventID(const std::string &event_str) {
    if (!g_event_info_init) {
        InitEventInfo();
    }

    return g_event_str_to_id_map.find(event_str) != g_event_str_to_id_map.end() ? g_event_str_to_id_map[event_str] : EV_NULL;
}

const std::map<EV_ID,char*>& GetEventMapInfo(void) {
    if (!g_event_info_init) {
        InitEventInfo();
    }
    return g_event_id_to_str_map;
}

EvMsg::EvMsg(void *ev_buffer, int32_t ev_buffer_len) {
    if (ev_buffer_len < EVENT_HEADER_LEN) {
        valid = false;
        id = -1;
        from = NULL;
        data = NULL;
        data_len = 0;
        return;
    }
    uint8_t *ptr = (uint8_t *)ev_buffer;
    id = *(EV_ID *)ptr;
    ptr = ptr + sizeof(EV_ID);
    data_len = *(int32_t *)ptr;
    ptr = ptr + sizeof(int32_t);
    from = (char *)ptr;
    data = (uint8_t *)ev_buffer + EVENT_HEADER_LEN;
    valid = (data_len == (ev_buffer_len - EVENT_HEADER_LEN));
}

EventBus::EventBus() : EventBus(NULL, 0) {
}

EventBus::EventBus(const EV_ID *sub_event_list, int32_t cnt, const char *event_bus_push_url, const char *event_bus_sub_url) {
    // 为节省内存，所有的event bus 共用一个context， 且延迟加载
    static void *zmq_context = zmq_ctx_new();

    // if cnt == 0 don't need to wait event
    // if cnt == -1 wait all event
    if (cnt != 0) {
        zmq_sub_socket_ = zmq_socket(zmq_context, ZMQ_SUB);
        // config sub filter
        if (cnt == -1) {
            zmq_setsockopt(zmq_sub_socket_, ZMQ_SUBSCRIBE, "", 0);
        } else if (sub_event_list != NULL) {
            for (int i = 0; i < cnt; i++)
                zmq_setsockopt(zmq_sub_socket_, ZMQ_SUBSCRIBE, &sub_event_list[i], sizeof(EV_ID));
        }

        // 用于接收总线上的数据
        if (event_bus_sub_url == NULL) event_bus_sub_url = ZMQ_EVENT_BUS_SUB_URL;
        zmq_connect(zmq_sub_socket_, event_bus_sub_url);
    } else {
        LOGW("don`t have sub event");
        zmq_sub_socket_ = NULL;
    }

    zmq_push_socket_ = zmq_socket(zmq_context, ZMQ_PUSH);
    // 用于推送数据到总线
    if (event_bus_push_url == NULL) event_bus_push_url = ZMQ_EVENT_BUS_PUSH_URL;
    zmq_connect(zmq_push_socket_, event_bus_push_url);
    int linger = 10;
    zmq_setsockopt(zmq_push_socket_, ZMQ_LINGER, &linger, sizeof(linger));
    event_head_.id = 0;
    strncpy(event_head_.from, FileUtils::GetCurAppName(), sizeof(event_head_.from));
    event_head_.from[sizeof(event_head_.from) - 1] = 0;
    event_head_len_ = sizeof(event_head_); // fixed size: sizeof(event_head_) = 4+8, 应用程序名称，不应该超过7个字节

    lost_tx_data_ = 0;
}

EventBus::~EventBus() {
    if (zmq_push_socket_) zmq_close(zmq_push_socket_);
    if (zmq_sub_socket_) zmq_close(zmq_sub_socket_);
}

int32_t EventBus::SendEvent(EV_ID event_id, const void *data, int32_t data_len) {
    std::lock_guard<std::mutex> lock(mtx_);
    event_head_.id = event_id;
    event_head_.data_len = data_len;
    int ret = zmq_send(zmq_push_socket_, &event_head_, event_head_len_, ZMQ_SNDMORE | ZMQ_DONTWAIT);
    ret = ret > 0 ? ret : 0;
    ret += zmq_send(zmq_push_socket_, data, data_len, ZMQ_DONTWAIT);
    ret = ret > 0 ? ret : 0;
    if (ret < (data_len + event_head_len_)) {
        lost_tx_data_ += (data_len + sizeof(event_id) - ret);
        LOGE("event bus send event fail event_id:%d lost_tx_data_:%d event_head_len_:%d ret:%d ",event_id,lost_tx_data_,event_head_len_,ret);
    }
    return ret;
}

int32_t EventBus::SendEvent(EV_ID event_id) {
    std::lock_guard<std::mutex> lock(mtx_);
    event_head_.id = event_id;
    event_head_.data_len = 0;
    int ret = zmq_send(zmq_push_socket_, &event_head_, event_head_len_, ZMQ_DONTWAIT);
    ret = ret > 0 ? ret : 0;
    if (ret < event_head_len_) {
        lost_tx_data_ += (event_head_len_ - ret);
        LOGE("event bus send event fail event_id:%d lost_tx_data_:%d event_head_len_:%d ret:%d ",event_id,lost_tx_data_,event_head_len_,ret);
    }
    return ret;
}

int32_t EventBus::WaitEvent(void *event_buffer, uint32_t event_buffer_len, int32_t timeout) {
    if (zmq_sub_socket_ == NULL) {
        return 0;
    }

    zmq_pollitem_t items[] = {{zmq_sub_socket_, 0, ZMQ_POLLIN, 0}};
    int rc = zmq_poll(items, 1, timeout);
    if (rc == -1) { // error
        return 0;
    } else if (rc == 0) { // timeout
        return 0;
    } else { // data rx
        if (items[0].revents & ZMQ_POLLIN) {
            int size = zmq_recv(zmq_sub_socket_, event_buffer, event_buffer_len, 0);
            if (size > (int)event_buffer_len) {
                return event_buffer_len;
            }
            return size > 0 ? size : 0;
        }
    }
    return 0;
}
