
#include "inttypes.h"
#include "statistics_def.h"
#include "event_bus.h"

#include "shared_memory.h"

class  ShmSta
{
public:
    ShmSta();
    ShmSta(uint8_t *data_ptr);
    ~ShmSta();

    const StaHistogram * GetHistogram(StaHistogramID id);
    void AddHistogram(StaHistogramID id, int32_t value);

    int32_t AddCommonAccumulate(StaAccumulateID id, int32_t value);
    int32_t AddEventAccumulate(EV_ID event_id, int32_t size);
    int32_t AddEventSenderAccumulate(const char *sender, int32_t size);
    int32_t AddLogSenderAccumulate(const char * sender, int32_t size);

    int32_t AddErrorAccumulate(int32_t error_id);
    
    int32_t * GetSenderCountPtr() { return sender_count_ptr_;}
    char * GetNamePtr() { return name_ptr_; }
    int32_t *GetCommonAccuPtr() { return common_accu_ptr_;}
    int32_t *GetErrorAccuPtr() { return error_accu_ptr_; }
    int32_t *GetLogAccuSenderCountPtr() { return log_accu_sender_count_ptr_; }
    int32_t *GetLogAccuSenderSizePtr() { return log_accu_sender_size_ptr_; }
    int32_t *GetEventAccuSenderCountPtr() { return event_accu_sender_count_ptr_; }
    int32_t *GetEventAccuSenderSizePtr() { return event_accu_sender_size_ptr_; }
    int32_t *GetEventAccuSizePtr() { return event_accu_size_ptr_; }
    int32_t *GetEventAccuCountPtr() { return event_accu_count_ptr_; }
    StaHistogram *GetHistogramPtr() { return hist_ptr_; }

    bool IsOpenExist();
    
    static int32_t GetDefTotalSize();

    int32_t Copy(uint8_t *data_ptr, int32_t size);

private:
    int32_t *sender_count_ptr_;
    char *name_ptr_;
    int32_t *common_accu_ptr_;
    int32_t *error_accu_ptr_;
    int32_t *log_accu_sender_count_ptr_;
    int32_t *log_accu_sender_size_ptr_;
    int32_t *event_accu_sender_count_ptr_;
    int32_t *event_accu_sender_size_ptr_;
    int32_t *event_accu_size_ptr_;
    int32_t *event_accu_count_ptr_;

    StaHistogram *hist_ptr_;

    SharedMemory *shm_;
    int32_t total_size_;

    int32_t GetSenderId(const char *name);
    void InitHeaders(uint8_t *data_ptr);
};