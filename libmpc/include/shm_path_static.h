
#ifndef _SHE_PATH_STATIC_H_
#define _SHE_PATH_STATIC_H_
#include "data_protocol.h"
#include "default_config.h"
#include "shared_memory.h"
#include <vector>
#include "navi_stat.h"

/*
 共享内存映射文件名 SHM_PATH_STATIC_FILE "/tmp/shm/mp_path_static"
 共享内存中包含用户定义的静态路径，暂时只有电子桥；
 路径的生产：用户控速时，用户手动打开电子桥开和关，记录一条电子桥。
 路径的使用：
 1.IOT推送到云端，APP显示机器割草时的路径？暂定
 2.mpmt 将路径推送到上位机？暂定
 3.割草任务中，清扫完当前区域，打开电子桥，前往下一个区域。
*/

class ShmPathStatic {
public:
    ~ShmPathStatic();
    static ShmPathStatic *GetInstance();
    ShmPathStatic(const ShmPathStatic &shm_path) = delete;
    ShmPathStatic &operator=(const ShmPathStatic &shm_path) = delete;

    
    /**
     * @brief 根据电子桥id, 添加路径到对应id的电子桥路径中
     * @param elec_bridge_id 电子桥id，从0开始
     * @param path_points 输入路径数据
     * @param reset true时为全覆盖并非从尾部添加
     * @return true:操作成功；false:操作失败 空间不够或没有共享内存
     */
    bool AddPathStaticPoint(uint32_t elec_bridge_id, const std::vector<Point2D> &path_points, bool reset = false);

    /**
     * @brief 获取所有电子桥
     * @param elec_bridge_list 所有电子桥
     * @return true:操作成功；false:操作失败 表示电子桥路径没有更新或没有共享内存
     */
    bool GetAllPathStaticPoint(std::vector<ElectronicBridge>* elec_bridge_list);

    /**
     * @brief 获取电子桥总条数
     * @return 共享内存中的电子桥总条数
     */
    uint32_t GetElectronicLen();


private:
    ShmPathStatic();

    /**
     * @brief 根据输入路径数据来更新某个电子桥的总长度
     * @param cur_id_elec_bridge_ptr 电子桥指针
     * @param path_points 输入路径数据
     * @param vaild_len 输入路径存入共享内存的有效长度
     */
    void __updateElectronicBridgeLength(ElectronicBridge* cur_id_elec_bridge_ptr,
                                        Point2D* cur_id_path_ptr, 
                                        const std::vector<Point2D> &path_points, 
                                        uint32_t vaild_len);

private:
    SharedMemory *shm_;                         ///< 共享内存
    SpinLock *spin_lock_;                       ///< 共享锁
    ElectronicBridge* path_static_list_ptr_;    ///< 电子桥指针
    Point2D *path_static_point_ptr_;            ///< 路径指针
    uint32_t path_capacity_;                    ///< 能够存放静态路径点的最大数量
    uint32_t* len_count_ptr_;                   ///< 当前存放静态路径的条数，指针
};

#define SHM_PATH_STATIC ShmPathStatic::GetInstance()
#endif // _SHE_PATH_H_
