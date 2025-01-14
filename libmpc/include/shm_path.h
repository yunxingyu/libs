
#ifndef _SHE_PATH_H_
#define _SHE_PATH_H_
#include "data_protocol.h"
#include "default_config.h"
#include "shared_memory.h"
#include <vector>
#include <math.h>
#include "navi_stat.h"
#include "map_def.h"

/*
 共享内存映射文件名 SHM_PATH_FILE "/tmp/shm/mp_path"
 共享内存中包含割草信息MowInfo及割草路径；
 路径的生产：navigator 割草时生产。
 路径的使用：
 1.IOT推送到云端，APP显示机器割草时的路径
 2.mow_task 生成割草记录打包路径
 3.mpmt 将路径推送到上位机
 消费时以path_id和path_size判断路径是否更新，更新路径时先更新路径点再更新path_size与path_id(新割草任务时)
*/

class ShmPath {
public:
    ~ShmPath();
    static ShmPath *GetInstance();
    ShmPath(const ShmPath &shm_path) = delete;
    ShmPath &operator=(const ShmPath &shm_path) = delete;

    /**
     * @brief 新建割草任务时重置割草相关的信息
     * @return true:操作成功；false:操作失败
     */
    bool RestPath(void);

    /**
     * @brief 获取割草记录相关的信息
     * @param mow_record_info 输出割草记录
     * @return true:操作成功；false:操作失败
     */
    bool GetMowRecordInfo(MowRecordInfo &mow_record_info);

    /**
     * @brief 更新单次割草累计时间
     * @param mow_time 输入割草时间
     * @return true:操作成功；false:操作失败
     */
    bool UpdateMowTime(uint32_t mow_time);

    /**
     * @brief 获取单次割草累计时间
     * @param mow_time 输出割草时间
     * @return true:操作成功；false:操作失败
     */
    bool GetMowTime(uint32_t &mow_time);

    /**
     * @brief 更新单次定点割草累计时间
     * @param mow_time 输入割草时间
     * @return true:操作成功；false:操作失败
     */
    bool UpdatePointMowTime(uint32_t mow_time);

    /**
     * @brief 获取单次定点割草累计时间
     * @param mow_time 输出割草时间
     * @return true:操作成功；false:操作失败
     */
    bool GetPointMowTime(uint32_t &mow_time);

    /**
     * @brief 更新单次割草累计回充次数
     * @param recharge_times 输入割草回充次数
     * @return true:操作成功；false:操作失败
     */
    bool UpdateRechargeTime(uint16_t recharge_times);

    /**
     * @brief 获取单次割草累计回充次数
     * @param recharge_times 输出回充次数
     * @return true:操作成功；false:操作失败
     */
    bool GetRechargeTime(uint16_t &recharge_times);

    /**
     * @brief 设置单次割草结束原因
     * @param end_reason 输入割草结束原因
     * @return true:操作成功；false:操作失败
     */
    bool SetEndReason(uint16_t end_reason);

    /**
     * @brief 获取单次割草结束原因
     * @param end_reason 输出割草结束原因
     * @return true:操作成功；false:操作失败
     */
    bool GetEndReason(uint16_t &end_reason);

    /**
     * @brief Set the Start Mow Time object
     * @param start_time 
     * @return true 
     * @return false 
     */
    bool SetStartMowTime(uint64_t start_time);

    /**
     * @brief Get the Start Mow Time object
     * @param start_time 
     * @return true 
     * @return false 
     */
    bool GetStartMowTime(uint64_t &start_time);
    /**
     * @brief 设置单次割草结束时刻的时间
     * @param end_time 输入割草结束时刻的时间
     * @return true:操作成功；false:操作失败
     */
    bool SetEndMowTime(uint64_t end_time);

    /**
     * @brief 获取单次割草结束时刻的时间
     * @param end_time 输出割草结束时刻的时间
     * @return true:操作成功；false:操作失败
     */
    bool GetEndMowTime(uint64_t &end_time);

    /**
     * @brief 更新单次割草累计面积
     * @param mow_area 输入割草面积
     * @return true:操作成功；false:操作失败
     */
    bool UpdateMowArea(uint16_t mow_area);

    /**
     * @brief 获取单次割草累计面积
     * @param mow_area 输出割草面积
     * @return true:操作成功；false:操作失败
     */
    bool GetMowArea(uint16_t &mow_area);

    /**
     * @brief 添加路径到历史路径中
     * @param path_points 输入路径数据
     * @param all_reset true时为全覆盖并非从尾部添加
     * @return true:操作成功；false:操作失败 空间不够或没有共享内存
     */
    bool AddPathPoint(const std::vector<Point2D> &path_points, bool all_reset = false);

    /**
     * @brief 获取从指定位置获取所有增量路径
     * @param path_offset 输入从历史路径偏移path_offset位置获取
     * @param mow_path.path_id 输入：指定想要获取路径id的路径，输出：实际输出的是哪一路径id；当输入id与输出id不一致时表示产生了新的路径
     * @param mow_path.path_points 输出存放历史路径数据队列
     * @return true:操作成功；false:操作失败 表示路径没有更新或没有共享内存
     */
    bool GetPathPoint(uint32_t path_num, MowPath &mow_path);

    /**
     * @brief 获取所有历史路径
     * @param mow_path.path_id 输入：指定想要获取路径id的路径，输出：实际输出的是哪一路径id；当输入id与输出id不一致时表示产生了新的路径
     * @param mow_path.path_points 输出存放历史路径数据队列
     * @return true:操作成功；false:操作失败 表示路径没有更新或没有共享内存
     */
    bool GetAllPathPoint(MowPath &mow_path);

    bool GetCurPathType(ShowPoseType &path_type);

    bool GetForbidPathPoint(MowPath &forbid_path);

    bool AddForbidPathPoint(MowPath &forbid_path);


    bool SetPathIdAndLen(uint32_t path_len, uint64_t path_id);

private:
    ShmPath();

private:
    SharedMemory *shm_;                     ///< 共享内存
    SpinLock *spin_lock_;                   ///< 共享锁
    MowRecordInfo *mow_record_info_ptr_;    ///< 割草记录指针方便操作
    MowPath *mow_path_ptr_;                 ///< 路径指针方便操作
    MowPath *forbid_path_ptr_;              ///< 禁区路径指针方便操作
    Point2D *path_point_ptr_;               ///< 路径指针方便操作
    Point2D *forbid_path_point_ptr_;        ///< 禁区路径指针方便操作
    uint32_t path_capacity_;                ///< 能够存放路径的数量
};

#define SHM_PATH ShmPath::GetInstance()
#endif // _SHE_PATH_H_
