/**
 * @File Name: data_protocol.h
 * @Brief :
 * @Author : chenquan (cq@ldrobot.com)
 * @Version : 1.0
 * @Creat Date : 2023-02-07
 *
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */
#ifndef __DATA_PROTOCOL_H__
    #define __DATA_PROTOCOL_H__

    #include <stdbool.h>
    #include <stdint.h>

    /*
      ====================
      重要！！！
      为实现上位机和其他自动化工具的读取和解析，对于所有的上下行数据，都需要严格按照以下规则进行定义：

      1. 所有的上行数据(信息反馈和读取)，都是以Mod开头，并以Fb结尾，表示反馈数据，如：ModImuFb
      2. 所有的下行数据(控制和反馈)，都是以Mod开头，并以Ctl结尾，表示控制数据，如：ModChassisCtl
      3. 所有的上下行结构体的成员定义，都需要写注释。
        3.1 注释规则：///< 注释内容 [单位] (详细说明)
        3.2 解释：以///< 开头，紧跟着是简短的描述(一般不超过8个字)，
            后面是用中括号括起来的单位(如果有)，再后面是用括号括起来的详细描述(如果有)。
        3.3 举例：int32_t left_encoder_pos;    ///< 左轮积分 [mm] (用于计算里程，在MCU中已经完成了积分)
      4. 所有的MOD_ID定义格式为：MOD_ID_模块名_功能名， 其中，功能名只能是：FB或CTL  如：MOD_ID_IMU_FB 或
      MOD_ID_PARAM_CTL 4.1 MOD_ID定义的注释：所有的MOD_ID定义，都需要写注释，用于说明该ID的功能，对应的结构体是什么。
        4.2 注释的规则是：// Mod描述 [结构体名]，如：// IMU模块 [ModImuFb]
      5.
      禁止使用类似于bool这种在不同的平台，不同语言，可能存在不同大小的定义，全部使用标准的，能够明确表明类型长度的类型。
    */
    #define SDK_VERSION "SDKVER:00100"

    #pragma pack(push, 1)   // 让编译器对这个结构作1字节对齐
/*
    | 主板名称   | 设备号 | 备注         |
    | ---------- | ------ | ------------------------------------ |
    | 广播       | 0x00   |目标设备设为0，所有设备都需要接收，中间设备需要做转发所有设备 |
    | 算法板     | 0x01   |              |
    | 底盘驱动板 | 0x02   | 连接算法板(230400)，定位板(230400)，充电基站(230400)等    |
    | 定位板     | 0x03   |              |
    | 充电基站   | 0x04   |
    | 上位机     | 0X05   |
    | RTK雷达设备| 0x06   | RTK 提供的定位评价数据
    | 多线雷达设备 | 0x07 | 多线雷达提供的定位评价数据
    | 后定位板   |   0x08 |
    // 二代增加
    | 扩展板     |  0x09  |
    | RTK基站板  |  0x0A  |
    | RTK移动站模块 | 0x0B |  
    | RTK基站模块   | 0x0C |                        
    // 三代增加
    | UI板      | 0X0D   |  460800
    | 刀盘板    | 0X0E   |   460800
    | 后挂模块  | 0x0F   |   460800
 */
    #define OFFSET_OF(TYPE, MEMBER) ((unsigned long)(&((struct TYPE *)0)->MEMBER))
    #define LENGTH_OF(TYPE, MEMBER_START, MEMBER_END) \
        (OFFSET_OF(TYPE, MEMBER_END) - OFFSET_OF(TYPE, MEMBER_START) + ((unsigned long)sizeof(((TYPE *)0)->MEMBER_END)))

typedef struct {
    uint8_t start_chip_id;    ///> 源数据系统
    uint8_t target_chip_id;   ///> 目标数据系统
    uint16_t len;             ///> 保持兼容一代协议
    uint32_t systick_ms;      ///> 数据的时间戳
} RobotProtocolHeader;
typedef struct {
    bool not_ignore_inmap_plane_ai_obstacle; // < 是否忽略平面障碍物 [0-1] (0:忽略 1:不忽略)
    int obstacle_avoid_lelvel; ///< 障碍物避让等级 [0-2] (0:灵敏度低 1:灵敏度中 2:灵敏度高) 
}ModObstacleAvoidCtl;

    #define ADDR_ID_ALL                0x00   ///< 广播ID*
    #define ADDR_ID_SOC                0x01   ///< 算法板ID*
    #define ADDR_ID_MAINBOARD          0x02   ///< 底盘驱动板ID*
    #define ADDR_ID_WIRE_POS           0x03   ///< 定位板ID
    #define ADDR_ID_CHARGER            0x04   ///< 充电站ID*
    #define ADDR_ID_HOST               0x05   ///< 上位机ID*
    #define ADDR_ID_RTK_XYZ            0x06   ///< RTK 提供的参考坐标
    #define ADDR_ID_MULTILINELIDAR_XYZ 0x07   ///< 多线雷达提供的参考坐标
    #define ADDR_ID_WIRE_POSBACK       0x08   ///< 后定位板ID
    #define ADDR_ID_SENSOR             0x09   ///< 扩展板ID*
    #define ADDR_ID_RTK_BOARD          0x0A   ///< RTK基站板ID*
    #define ADDR_ID_RTK_MOBILE_MODULE  0x0B   ///< RTK移动站模块ID
    #define ADDR_ID_RTK_BASE_MODULE    0x0C   ///< RTK基站模块ID

    // 三代继续添加
    #define ADDR_ID_UI_BOARD         0X0D   /// UI板ID*
    #define ADDR_ID_CUTTER_BOARD     0X0E   /// 刀盘板 ID*
    #define ADDR_ID_POUR_GRASS_BOARD 0x0F   /// 倒草模块 ID*

/*通讯协议中的mod id*/
typedef struct {
    uint8_t mod_type_id;
    uint8_t mod_offset;
    uint8_t mod_len;
} SmallPackHead;

typedef struct {
    SmallPackHead head;
    const uint8_t *mod_buf;
} ModPack;

    // 0x00 ~ 0x7F 上行 信息反馈和读取
    // 格式： #define MOD_ID_XXXX_FB 0x00 // XXXX模块 [ModXXXXFb] (备注与说明)
    // 对于没有定义[ModXXXXFb]的MOD_ID，上位机将不识别该模块，也不会解析该模块的数据
    #define MOD_ID_CARRIER_POS_FB        0x02   // 底盘位姿模块 [ModChassisPosFb]*
    #define MOD_ID_IMU_FB                0x03   // IMU原始数据模块 [ModImuFb]*
    #define MOD_ID_IMU_EULER_FB          0x04   // IMU积分数据模块*
    #define MOD_ID_WHEEL_LEFT_FB         0x05   // 左轮数据模块 [ModWheelLeftFb]*
    #define MOD_ID_WHEEL_RIGHT_FB        0x06   // 右轮数据模块 [ModWheelRightFb]*
    #define MOD_ID_MOTOR_CUTTER_FB       0x07   // 刀盘电机数据模块 [ModMotorCutterFb]* 二代内容
    #define MOD_ID_MOTOR_LIFT_FB         0x08   // 抬升电机数据模块 [ModMotorLiftFb]*
    #define MOD_ID_BATTERY_FB            0x09   // 电池数据模块 [ModBatteryFb]*
    #define MOD_ID_STOP_KEY_FB           0x0A   // 按键(原传感器)数据模块 [ModStopKeyFb]*
    #define MOD_ID_SYS_STATUS_FB         0x0B   // 系统信息数据模块 [ModSysStatusFb]
    #define MOD_ID_DEBUG_INT32_FB        0x0C   // 定点调试数据模块 [ModDebugInt32Fb] (提供4个int32数据通道)
    #define MOD_ID_WIRE_POS_FB           0x0D   // 前定位传感器模块 [ModWirePosFb]--------------------------------废
    #define MOD_ID_WIRE_PATROL_FB        0x0E   // 沿线传感器模块 [ModWirePatrolFb]-------------------------------废
    #define MOD_ID_GPS_FB                0x0F   // GPS传感器模块 [ModGpsFb]--------------------------------------废
    
    #define MOD_ID_INFO_FB               0x11   // 主板信息模块 [ModInfoFb]
    #define MOD_ID_CUTTER_LIFT_FB        0x12   // 刀盘升降模块 [ModCutterLiftFb]
    #define MOD_ID_MAP_FB                0x13   // 地图数据
    #define MOD_ID_PATH_FB               0x14   // 路径数据
    #define MOD_ID_MOWER_POSE3D_FB       0x15   // 机器的3d pose [ModMowerPose3dFb]
    #define MOD_ID_LOG_FB                0x16   // 日志模块 (数据全用字符串填充，\r\n为结束符)
    #define MOD_ID_CHASSIS_OTA_BACK_FB   0x17   // 底盘固件更新回复模块   OTA命令回复模块 [ModOTAbackdataFb]
    #define MOD_ID_COLLISION_FB          0x18   // 碰撞信息模块 [ModCollisionFb]
    #define MOD_ID_PICK_UP_FB            0x19   // 抱起信息模块 [ModPickUpFb]
    #define MOD_ID_RAINDET_FB            0x1A   // 雨量传感器模块 [ModRaindetFb] (上传IO状态和ADC值)
    #define MOD_ID_ERROR_STATE_FB        0x1B   // 错误状态模块 [ModErrorStateFb]
    #define MOD_ID_RTK_XYZ_FB            0x1C   // rtk 提供的位置数据 [ModRTKFB]
    #define MOD_ID_MULTI_LIDAR_XYZ_FB    0x1D   // 多线雷达 提供的坐标数据
    #define MOD_ID_RTK_POSE3D_FB         0x1E   // RTK 3d pose [ModRTKXPoseFB]
    #define MOD_ID_MULTI_LIDAR_POSE3D_FB 0x1F   // 多线雷达3d pose
    #define MOD_ID_WIRE_POSBACK_FB       0x20   // 后定位传感器模块 [ModWirePosBackFb]
    #define MOD_ID_COVERAGE_FB           0x21   // 覆盖率模块
    #define MOD_ID_KEY_PIN_FB            0x22   // PIN码和按键模块 [ModKeyPinFb]
    #define MOD_ID_DEBUG_FLOAT_FB        0x23   // 浮点调试数据模块 [ModDebugFloatFb] (提供4个float数据通道)
    #define MOD_ID_FACTORYTEST_FB        0x24   // 工厂测试数据 [ModFactoryTestFb]
    #define MOD_ID_COVER_POSE3D_FB       0x25   // 覆盖率统计的3d pose [ModMowerPose3dFb]
    #define MOD_ID_MS_STATUS_FB          0x26   // 状态机数据 [ModMsStatusFb]
    #define MOD_ID_IMUCALIBRATION_FB     0x27   // IMU标定数据 [ModIMUCalibrationTestFb]
    #define MOD_ID_MLOG_FB               0x28   // 主板上传日志模块 (数据全用字符串填充，\r\n为结束符，32字节最大)
    #define MOD_ID_BREAK_POINT_FB        0x29   // 断点数据 [ModBreakPointDataFb]
    #define MOD_ID_RTC_FB                0x2A   // RTC数据上行 [ModRtcFb]
    #define MOD_ID_UI_BOARD_STATUS_FB    0x2B   // UI板状态模块 [ModUIBoardStatusFb]
    #define MOD_ID_SOC_TO_HOST_FB        0x2C   // UI板发送到上位机的专用MOD_ID， [ModSocToHostFb]
    #define MOD_ID_FUSION_POSE_FB        0x2D   // 融合定位的结果发送到上位机 [ModFusionPoseFb]
    #define MOD_ID_LOCAL_POSE_FB         0x2E   // 双目VIO定位的结果发送到融合定位节点 [ModLocalPoseFb]
    #define MOD_ID_SYNC_IMU_FB           0x2F   // 带同步功能的IMU数据[ModSyncImuFb]
    #define MOD_ID_SYNC_CARRIER_POS_FB   0x30   // 带同步功能底盘位姿模块 [ModSyncChassisPosFb]
    #define MOD_ID_SENSOR_BOARD_INFO_FB  0x31   // 传感器板的固件信息
    #define MOD_ID_OTA_PROGRESS_FB       0x32   // 固件OTA的进度信息
    #define MOD_ID_FIRMWARE_INFO_FB      0x33   // 固件信息
    #define MOD_ID_MCU_UPGRADE_PROGRESS  0x34   // mcu升级进度 [ModMcuUpgradeProgress]
    #define MOD_ID_MAG_FB                0x35   // 磁力计数据
    #define MOD_RAIN_SENSOR_FB           0x36   // 雨水传感器数据
    #define MOD_ID_UI_ERROR_STATE_FB     0x37   // UI板错误状态模块 [ModUiErrorStateFb]
    #define MOD_ID_RTK_INIT_POSE_FB      0x38   // RTK初始化位置 [ModRTKInitPoseFb]
    #define MOD_ID_CAMERA_STATUS_FB      0x39   // 摄像头状态 [ModCameraStatusFb]
    #define MOD_ID_GLOBAL_COORD_TRANS_FB 0x3A   // 全局坐标系变换（地图与融合位姿坐标系同步用）[ModGlobalCoordinationTransFromFb]
    #define MOD_ID_ALL_ERROR_STATE_FB       0x3B   // 总错误状态模块 [ModAllErrorStateFb]
    #define MOD_ID_RTK_DEBUG_FB             0x3C   // RTK调试信息模块 [ModRtkDebugFb]
    #define MOD_ID_IR_FB                    0X3D   // 红外接收调试数据[ModIrFb]
    #define MOD_ID_RTK_HEARTBEAT_FB         0x3E   // RTK心跳数据模块 [ModRTKbase_heartbeat_data_st]
    #define MOD_ID_RTK_ERROR_STATE_FB       0x3F   // RTK错误状态模块 [ModRtkErrorStateFb]
    #define MOD_ID_EXTENSION_FB             0x40   // 扩展板状态模块 [ModExtensionFb]
    #define MOD_ID_SYSTEM_INFO              0x41   // 系统cpu、内存、网络使用情况 [SystemInfo_S]
    #define MOD_ID_RTKBASE_LORA_SEND_FB     0x42   // RTK基站LORA发送的数据ID
    #define MOD_ID_POWER_ON_FB              0x43   // 电源启动状态模块 [ModPowerOnFb]
    #define MOD_ID_MOW_RECORD               0x44   // 实时割草记录 [ModMowRecordFb]
    #define MOD_ID_RTK_KMDBACK_FB           0x45   // 430获取的RTK模块KMD回复信息 [ModRTKKMDbackFb]
    #define MOD_ID_NAVI_STATUS_FB           0x46   // 规控割草状态记录 [ModNaviStatusFb]
    #define MOD_ID_RTK_UTC_FB               0x47   // RTK UTC数据上行 [ModRtkUtcFb]
    #define MOD_ID_EXTENSION_ERROR_STATE_FB 0x48   // 拓展板异常数据上行 [ModExtensionErrorStateFb]
    #define MOD_ID_RTK_BASE_IMU_ANGLES_FB   0x49   // RTK基站IMU角度 [ModRtkBaseImuAnglesFb]
    #define MOD_ID_ZONE_MOW_STATUS_FB       0x4A   // 划区割草的任务状态
    #define MOD_ID_GLOBAL_MOW_STATUS_FB     0x4B   // 全局割草任务状态
    #define MOD_ID_MAINBOARD_HARDCFG_FB     0x4C   // 主板硬件性能参数表    ModMainboardhardCfg_Fb
    #define MOD_ID_MAINBOARD_COM_FB         0x4D   // UI板通讯状态  [MainBoarCommunicationStatusFb]
    #define MOD_ID_CUTTER_STATUS_FB         0x4E   // 刀盘运行状态模块 [ModCutterStatusFb]
    #define MOD_ID_VSLAM_FACTORY_TEST_FB    0x4F   // 算法产测数据结果 [ModVslamFactoryTestFb]
    #define MOD_ID_RTK_FACTORY_FB           0x50   // RTK工厂数据[ModRtkFactoryFb]
    #define MOD_ID_PRODUCT_INFO_FB          0x51   // 产品信息[ModProductInfoFb]
    #define MOD_ID_RTK_MOBILE_FB            0x52   // RTK移动站数据模块 [ModRtkMobileFb]
    #define MOD_ID_SECURITY_PROTECTOR_FB    0x53   // 安防模块 [ModSecurityProtectorFb]
    #define MOD_ID_FIRE_PROTECT_FB          0x54   // 打火数据上行
    #define MOD_ID_BATTERY_DEBUG_FB         0x55   // 电池调试信息上行[ModBatteryDebugFb]
	#define MOD_ID_FILL_LIGHT_FB          0x56   // 补光灯状态[ModFillLightFb]
	#define MOD_ID_MOBILE_LORA_FB         0x57   // LORA移动站控制状态[ModMobileLoraFb]

    #define MOD_ID_LORA_TESTDATE_FB               0x60   // lora 测试数据  产测内容  
    #define MOD_ID_MODPARAM_FB                    0x61   // 模块参数上行 用来查看 底盘对应模块的 参数配置 [ModparamCtlFb]
    #define MOD_ID_UIBOARD_INFO_FB                0x62   // UI板信息模块 [ModUiBoardInfoFb]
    #define MOD_ID_VSLAM_INFO_FB                  0x63   // VSLAM状态信息[ModVslamInfoFb]
    #define MOD_ID_MAINBOARD_FACTORY_COMPLETED_FB 0x64   // 主板半成品测试标志上行[ModMainboardFactoryCompletedCtlFb]  产测内容  
    #define MOD_ID_COLLISION_CALI_FB              0x65   // 底板无碰撞标定模块上行   产测内容  





    // 0x80 ~ 0xFF 下行 控制和反馈
    #define MOD_ID_CHASSIS_CTL                     0x80   // 底盘控制指令模块 [ModChassisCtl]
    #define MOD_ID_WHEEL_LEFT_CTL                  0x81   // 左轮控制指令模块 [ModWheelLeftCtl]
    #define MOD_ID_WHEEL_RIGHT_CTL                 0x82   // 右轮控制指令模块 [ModWheelRightCtl]
    #define MOD_ID_MOTOR_CUTTER_CTL                0x83   // 刀盘电机控制指令模块 [ModMotorCutterCtl]
    #define MOD_ID_MOTOR_LIFT_CTL                  0x84   // 抬升电机控制指令模块 [ModMotorLiftCtl]
    #define MOD_ID_NAVIGATOR_CTL                   0x85   // 算法模块控制指令 [ModNavigatorCtl]
    
    #define MOD_ID_CUTTER_LIFT_CTL                 0x87   // 刀盘升降控制模块 [ModCutterLiftCtl]
    #define MOD_ID_PARAM_CTL                       0x88   // 底盘各个模块参数控制模块 [ModParamCtl]
    #define MOD_ID_HEART_CTL                       0x89   // 心跳包模块
    #define MOD_ID_CHASSIS_OTA_UPDATA_CTL          0x8A   // 底盘固件更新模块// OTA命令模块 [OTA_cmd_data_head]
    #define MOD_ID_PC_CONFIG_UIBORAD_CTL           0x8B   // PC配置UI板模块
    #define MOD_ID_FACTORY_CTL                     0x8C   // 上位机下发生产模式控制
    #define MOD_ID_FACTORYSN_CTL                   0x8D   // 上位机下SN
    #define MOD_ID_PIN_RST_CTL                     0x8E   // PIN码重置下行
    #define MOD_ID_POWEROFF_CTL                    0x8F   // 关机指令
    #define MOD_ID_FACTORYTEST_CTL                 0x90   // 工厂测试控制 [ModFactoryTestCtl]
    #define MOD_ID_IMUCALIBRATION_CTL              0x91   // IMU标定控制
    #define MOD_ID_FACTORYINFO_CTL                 0x92   // 上位机读写数据
    #define MOD_ID_RTC_CTL                         0x93   // RTC数据下行 [ModRtcCtl]
    #define MOD_ID_ALARM_CTL                       0x94   // 闹钟数据下行 [ModRtcAlarmCtl]
    #define MOD_ID_MOWER_CTL                       0x95   // 上位机控制机器 [ModMowerCtl]
    #define MOD_ID_RESET_SYNC_COUNT_CTL            0x96   // 复位脉冲同步计数(未用，废弃)
    #define MOD_ID_SCREEN_CTL                      0x97   // SPI屏控制指令模块 [ModScreebCtl]
    #define MOD_ID_LORA_CTL                        0x9A   // 下行RTK基站板控制数据
    #define MOD_ID_RTKBASE_LORA_BACK_CTL           0x9B   // RTK基站LORA接收的数据ID
    #define MOD_ID_EXTENSION_CTL                   0x9C   // 扩展板控制 [ModExtensionCtl]
    #define MOD_ID_CEC_CTL                         0x9D   // CEC控制 [ModCecCtl]
    #define MOD_ID_DEBUGER_OTA_CTL                 0x9E   // 上位机OTA升级[ModDebugerOtaCtl]
    #define MOD_ID_ROBOT_WORK_STATUS               0x9F   // 算法板发给MCU的机器工作状态[RobotWorkStatus]
    #define MOD_ID_RTK_POWER_CTL                   0xA0   // RTK模块电源控制 [ModRtkPowerCtl]
    #define MOD_ID_IMU_CTL                         0xA1   // IMU数据转发 [ModImuCtl]
    #define MOD_ID_IMU_CALIBRATION_CTL             0xA2   // IMU数据补偿 [ModImuCalibrationCtl]
    #define MOD_ID_BAT_CAPACITY_CTL                0xA3   // 下发电池容量 [ModBatCapacityCtl]
    #define MOD_ID_RTK_FACTORY_CTL                 0xA4   // RTK工厂数据控制[ModRtkFactoryCtl]
    #define MOD_ID_MAINBOARD_FACTORY_COMPLETED_CTL 0xA5   // 主板半成品测试标志下行  ModMainboardFactoryCompletedCtlFb
    #define MOD_ID_FACTORY_DATA_CTL                0xA6   // 工厂数据上传下发 [ModFactoryDataHead]
    #define MOD_ID_FACTORY_MODE_CTL                0xA7   // 上位机控制机器工厂/用户模式 [0:用户，1:工厂]
    #define MOD_ID_COLLISION_CALI_CTL              0xA8   // 底板无碰撞标定模块下行
	#define MOD_ID_MOBILE_LORA_CTL        0xA9   // LORA移动站控制[ModMobileLoraCtl]

typedef uint8_t ModMainboardFactoryCompletedCtlFb; // 0:未完成 1:完成; 
typedef uint8_t ModNavigatorCtl;
typedef uint8_t ModFactoryCtl;   // ==1 进入生产模式; ==0 退出生产模式
typedef uint8_t ModHeartCtl;

typedef struct {
    uint64_t timestamp;
    // 0. 默认标志位状态FUSION_NODE_USED
    // 1. 感知地图只能修改FUSION_NODE_USED->PERCEPTION_MAP_POST
    // 2. 导航只能修改PERCEPTION_MAP_POST->NAVGATE_NODE_WAIT
    // 3. 融合定位只能修改NAVGATE_NODE_WAIT->FUSION_NODE_USED
    // 感知地图调整全局位姿后修改标志位FUSION_NODE_USED为PERCEPTION_MAP_POST，
    // 导航接受到全局坐标发生了变化(检测到标志位为PERCEPTION_MAP_POST)，暂时不使用感知的全局地图，修改标志位为NAVGATE_NODE_WAIT 同时更新timestamp
    // 待融合定位节点检测到NAVGATE_NODE_WAIT，修改全局坐标系，修改了坐标系为FUSION_NODE_USED，同时更新timestamp
    // 感知检测到FUSION_NODE_USED才会去更新全局地图。
    enum {
        FUSION_NODE_USED,    // 融合节点已经接受了变换，之后的位姿都会基于新的坐标系
        PERCEPTION_MAP_POST, // 感知地图发布了新的变换矩阵
        NAVGATE_NODE_WAIT,
    } nodeStatus = FUSION_NODE_USED;
    int16_t yaw;     // m_rad
    int32_t trans_x; // mm
    int32_t trans_y; // mm
} ModGlobalCoordinationTransFromFb;

typedef struct {
    uint8_t Charge_Err;              // 打火状态
    uint8_t Charge_Off;              // 桩断电状态
    uint8_t Charge_Protect_Failed;   // 打火保护失败
    int16_t Charge_Current_A;        // 电池A充电电流
    int16_t Charge_Current_B;        // 电池B充电电流
    uint16_t Charge_Data[10];        // 充电数据
    uint16_t Charge_Voltage;         // 充电电压
    uint16_t Charge_Data_Avg;        // 标准值
    uint16_t Charge_Err_Times;       // 正常打火时间
    uint16_t Charge_Low_Times;       // 低电压打火时间
    uint16_t Charge_Data_Change;     // 充电桩断电时标准值
} ModFireProtectFB;

typedef struct {
    uint64_t time_stamp;
    uint32_t sync_count;   ///<  脉冲计数
    double trans_x;        /// x轴位置[mm]
    double trans_y;        /// y轴位置[mm]
    double trans_z;        /// z轴位置[mm]
    double yaw;            /// yaw角度  [mrad]
    double pitch;          /// pitch角度[mrad]
    double roll;           /// roll角度 [mrad]
    double global_yaw;     // 角度里程计 yaw[mrad]
    double global_pitch;   // 角度里程计 pitch[mrad]
    double global_roll;    // 角度里程计 roll[mrad]
    uint8_t rtk_status;    /// rtk的定位状态，4为固定解cm级精度，5为浮点解dm级精度
    uint8_t chassis_status;   /// 轮速计的状态， 0:正常, 1：旋转打滑，2：平移打滑，3：旋转+平移打滑

    double odom_x;            /// odom的x轴位置[mm]
    double odom_y;            /// odom的y轴位置[mm]
    double odom_yaw;          /// odom的偏航角[-180-180度]
    double odom_global_yaw;   /// 角度里程计
    bool rtk_flag;   /// 定位节点检测RTK的定位质量1：此时RTK信号良好，0:此时RTK信号不可用

} ModFusionPoseFb;

typedef struct {
    uint64_t timestamp;
    uint32_t sync_count;
    /* GGA协议 */
    double utc_timestamp;   ///< utc时间
    double lat;             ///< 纬度
    char lat_dir;           ///< 纬度方向
    double lon;             ///< 经度
    char lon_dir;           ///< 经度方向
    double alt;             ///< 海拔高度
    char alt_unit;          ///< 高度单位
    int qual;               ///< 定位模式
    int sats;               ///< 使用的卫星个数
    int age;                ///< 差分龄期
    /* GST协议 */
    float lat_std;   ///< 纬度精度
    float lon_std;   ///< 经度精度
    float alt_std;   ///< 高度精度
    /* RMC协议 */
    float speed;       ///< 速率
    float track;       ///< 航迹角（单位度）
    int mode_status;   ///< 置信度（原定位状态）
} ModRTKFB;

typedef struct {
    uint64_t time_stamp;   // 时间戳
    uint32_t sync_count;   ///<  脉冲计数
    int qual;              ///< 定位模式
    int sats;              ///< 使用的卫星个数
    int age;               ///< 差分龄期
    int32_t trans_x;       /// x轴位置[mm]
    int32_t trans_y;       /// y轴位置[mm]
    int32_t trans_z;       /// z轴位置[mm]
    int16_t yaw;           /// yaw角度  [mrad]
    float lat_std;         ///< 纬度精度
    float lon_std;         ///< 经度精度
    float speed;           ///< 速率
} ModRTKXPoseFB;

typedef struct {
    float rtk_init_x;            /// 首次初始化，机器在充电桩上的初始位置x坐标
    float rtk_init_y;            /// 首次初始化，机器在充电桩上的初始位置y坐标
    int16_t rtk_init_yaw;        /// 首次初始化，机器在充电桩上的初始位置yaw角
    bool rtk_base_angle_state;   // rtk 基站角度 是否有效
    bool rtk_init_state;         ///==1初始化成功，==0初始化失败，删除地图后需要将rtk_init_state置为0
    float roll;                  // rtk初始化时，rtk基站roll角。
    float pitch;                 // rtk初始化时，rtk基站pitch角。
  double base_init_x;     /// 基站初始位置x坐标
  double base_init_y;       /// 基站初始位置y坐标
  double base_init_x_map;     /// 基站初始位置x坐标(在地图坐标系下)
  double base_init_y_map;       /// 基站初始位置y坐标(在地图坐标系下)
} ModRTKInitPoseFb;

typedef uint8_t RTKInitalState;   //==1 RTK初始化成功  ==0  RTK初始化失败
typedef uint8_t RTKRelocState;    //==1 RTK重定位成功  ==0  RTK初始化失败

// RTK 配置命令回复值
typedef struct {
    uint8_t packnum;         // 包序号
    uint8_t cmdbackstrlen;   // 回复命令字符串长度
    char cmdback[64];        // 回复字符串内容
} ModRTKKMDbackFb;

typedef struct {
    uint16_t bootversion;       // boot 版本号
    uint16_t wheelspeed_max;    // 行走轮最大速度
    uint16_t cutterspeed_max;   // 刀盘最大速度
    uint16_t bak1;              // 备用1
    uint16_t bak2;              // 备用2
    uint16_t bak3;              // 备用3
} ModMainboardhardCfg_Fb;       // 上传主板硬件配置信息
typedef enum {
    LOC_STATE_LOST     = 0,   // 丢失状态
    LOC_STATE_INIT     = 1,   // 初始化状态
    LOC_STATE_TRACKING = 2,   // 跟踪状态
} LocPoseState;
typedef struct {
    uint64_t timestamp;   // 时间戳
    uint64_t imu_timestamp;
    double x;   // 位置(imu坐标)
    double y;
    double z;
    double qx;   // 姿态四元数
    double qy;
    double qz;
    double qw;
    uint8_t confidence;   // 置信度
    uint8_t state;        // 定位状态,LocPoseState
} ModLocPoseFb;

typedef struct {
    uint8_t data_type;   ///< 数据类型: 0 - log, 1 - mods, 2 - path, 3 - map
    int32_t real_len;    ///< 实际数据长度
} ModSocToHostFb;        // 该Mod是用于soc与上位机和文件之间的大数据传输，
                         // ModSocToHostFb后，紧跟着的是real_len长度的实际数据。

/**
 * @Brief : carrier & mcu data protocol (mcu 上行)
 */

typedef struct {
    uint8_t work_state;           ///< 	IMU工作状态
    uint8_t calibration_status;   ///<  IMU校准状态
    float gyro_x;                 ///< 	x轴角速度 [mrad/s]
    float gyro_y;                 ///< 	y轴角速度 [mrad/s]
    float gyro_z;                 ///< 	z轴角速度 [mrad/s]
    float accel_x;                ///< 	x轴加速度 [1/2048 g]
    float accel_y;                ///< 	y轴加速度 [1/2048 g]
    float accel_z;                ///< 	z轴加速度 [1/2048 g]
    float yaw;                    ///<  yaw角度 [mrad]
    float pitch;                  ///<  pitch角度 [mrad]
    float roll;                   ///<  roll角度 [mrad]
} ModImuFb;

typedef struct {
    uint64_t time_stamp;        ///<  MCU端时间戳 [us]
    uint32_t sync_count;        ///<  脉冲计数
    uint64_t sync_start_time;   ///< 脉冲计数开始时间
    uint64_t imu_data_count;
    uint64_t count;
    ModImuFb imu_data;
} ModSyncImuFb;

typedef struct {
    uint32_t systick_ms;             ///< 心跳<时间戳> [ms]
    int32_t left_encoder_pos;        ///< 左轮积分 [mm]
    int32_t right_encoder_pos;       ///< 右轮积分 [mm]
    int16_t line_velocity;           ///< 机器线速度 (两轮解算) [mm/s]
    int16_t angular_velocity;        ///< 机器角速度 (IMU角速度) [mrad/s]
    int16_t skid_error;              ///< 打滑系数 (陀螺仪的角速度和编码器计算的角速度的差值)
    int16_t ui_line_speed;           ///< 主板收到的线速度
    int16_t ui_angular_speed;        ///< 主板收到的角速度
    int16_t chassis_line_Speed;      ///< 底盘最终执行的线速度
    int16_t chassis_angular_Speed;   ///< 底盘最终执行的角速度
    uint8_t ui_mode;                 ///< 底盘状态 (UI板下发的状态)
    uint8_t chassis_mode;            ///< 底盘状态 (底盘经过决策后执行的状态)
    uint8_t Causes_of_stress;        ///< 应激原因 (产生应激的原因)
    uint8_t Causes_of_static;        ///< 静止原因 (机器停下来的原因)
} ModChassisPosFb;

typedef struct {
    uint64_t time_stamp;        ///<  MCU端时间戳 [us]
    uint32_t sync_count;        ///<  脉冲计数
    uint64_t sync_start_time;   ///< 脉冲计数开始时间
    uint64_t sync_time;         ///< 脉冲计数开始时间
    ModChassisPosFb chassis_pos;
} ModSyncChassisPosFb;

typedef struct {
    uint8_t board_num;      ///< 板子ID
    uint8_t ota_progress;   ///< 升级进度
} ModMcuUpgradeProgress;

typedef struct {
    int32_t wirepos;      ///< 定位位置 [mm]
    uint8_t confidence;   ///< 置信度
    float ab_avg;         ///< 时间差
    float ab_std;         ///< 标准差
    float a_A_avg;        ///< A波幅值
    float b_A_avg;        ///< B波幅值
    uint32_t mcutick;     ///< MCU的tick
    float adet_avg;       ///< A波偏差
    float bdet_avg;       ///< B波偏差
    uint32_t ver;         ///< 版本号
} ModWirePosFb;           ///< 定位传感器模块

typedef struct {
    int32_t wirepos;      ///< 定位位置 [mm]
    uint8_t confidence;   ///< 置信度
    float ab_avg;         ///< 时间差
    float ab_std;         ///< 标准差
    float a_A_avg;        ///< A波幅值
    float b_A_avg;        ///< B波幅值
    uint32_t mcutick;     ///< MCU的tick
    float adet_avg;       ///< A波偏差
    float bdet_avg;       ///< B波偏差
    uint32_t ver;         ///< 版本号
} ModWirePosBackFb;       ///< 定位传感器模块(后电感)

typedef struct {
    int16_t wire_adc_fl;           ///< 左前ADC值 [mV]
    int16_t wire_adc_fr;           ///< 右前ADC值 [mV]
    int16_t wire_adc_bl;           ///< 左后ADC值 [mV]
    int16_t out_bounds_debug;      ///< 出圈分析调试数据
    int16_t wire_adc_fl_base;      ///< 左前绕桩ADC值 [mV]
    int16_t wire_adc_fr_base;      ///< 右前绕桩ADC值 [mV]
    int16_t wire_adc_bl_base;      ///< 左后绕桩ADC值 [mV]
    int16_t wire_breakage_debug;   ///< 断线分析调试数据
    int8_t winding_status;   ///< 工作状态 (0:还没上桩，没有获取正确的状态;1:圈内的电感为正值;-1：圈内的电感为负值；)
    int16_t disturb_count;   ///< 每秒受到干扰的个数 80次以上为需要修改配置
    int16_t bl_successed_count;   ///< 后电感每秒解算成功次数 调试数据
    int16_t fl_successed_count;   ///< 左前电感每秒解算成功次数 调试数据
    int16_t fr_successed_count;   ///< 右前电感每秒解算成功次数 调试数据
    int8_t charge_current_dir;   /// (上桩电流方向,0:还没上桩，没有获取正确的状态; 1:顺电流方向上桩; -1:逆电流方向上桩;)
    uint8_t normalize_flag;      ///< 是否归一化了的标志位
} ModWirePatrolFb;               ///< 沿线传感器模块， 同相位为正正，反相位为正负

typedef struct {
    int16_t cur_current;   ///< 电流
    int16_t cur_speed;     ///< 速度
    int16_t cur_pwm;   ///< 电机力度  [0.01%](主动轮：正为往前，负为往后；刀盘：正为顺时针，负为逆时针, 10000 = 100%)
    int16_t tar_current;     ///< 目标电流
    int16_t tar_speed;       ///< 目标速度
    int16_t tar_pwm;         ///< 目标力度 [0.01%]
    uint8_t work_state;      ///< 工作状态
    uint8_t protect_state;   ///< 电机保护状态
    uint8_t err_state;       ///< 电机报错状态
    uint8_t cur_err_cnt;     ///< 本次报错次数
    uint8_t last_err_cnt;    ///< 上次报错次数
} ModWheelLeftFb;

typedef struct {
    int16_t cur_current;   ///< 电流
    int16_t cur_speed;     ///< 速度
    int16_t cur_pwm;   ///< 电机力度 (主动轮：正为往前，负为往后；刀盘：正为顺时针，负为逆时针) [0.01%]
    int16_t tar_current;     ///< 目标电流
    int16_t tar_speed;       ///< 目标速度
    int16_t tar_pwm;         ///< 目标力度 [0.01%]
    uint8_t work_state;      ///< 工作状态
    uint8_t protect_state;   ///< 电机保护状态
    uint8_t err_state;       ///< 电机报错状态
    uint8_t cur_err_cnt;     ///< 本次报错次数
    uint8_t last_err_cnt;    ///< 本次报错次数
} ModWheelRightFb;           //

typedef struct {
    int16_t cur_current;   ///< 电流
    int16_t cur_speed;     ///< 速度
    int16_t cur_pwm;   ///< 电机力度 (主动轮：正为往前，负为往后；刀盘：正为顺时针，负为逆时针) [0.01%]
    int16_t tar_current;     ///< 目标电流
    int16_t tar_speed;       ///< 目标速度
    int16_t tar_pwm;         ///< 目标力度 [0.01%]
    uint8_t work_state;      ///< 工作状态
    uint8_t protect_state;   ///< 电机保护状态
    uint8_t err_state;       ///< 电机报错状态
    uint8_t cur_err_cnt;     ///< 本次报错次数
    uint8_t last_err_cnt;    ///< 本次报错次数
} ModMotorCutterFb;          //

// 定义FOC 电机调试信息模块
typedef struct {
	uint8_t  hall_now;				///< 霍尔输出
	uint8_t  temperature;			///< 电机温度
	int16_t  tar_speed;       		///< 目标速度
	int16_t  cur_speed;       		///< 实际速度
	int16_t  tar_current_d;   		///< 目标励磁电流
    int16_t  cur_current_d;   		///< 实际励磁电流
	int16_t  tar_current_q;   		///< 目标转矩电流
    int16_t  cur_current_q;   		///< 实际转矩电流
	int16_t  integral_speed;	 	///< 速度环积分
	int16_t  integral_current_d;	///< 励磁电流环积分
	int16_t  integral_current_q;	///< 转矩电流环积分
	int16_t  current_u;				///< U相电流
	int16_t  current_v;				///< V相电流
	int16_t  current_w;				///< W相电流
	uint16_t vm_voltage;			///< 母线电压
	uint16_t pwm_out_u;				///< U相PWM占空比输出百分比
	uint16_t pwm_out_v;				///< V相PWM占空比输出百分比
	uint16_t pwm_out_w;				///< W相PWM占空比输出百分比
	uint16_t adc_zero_u;			///< U相电流零点adc采样值
	uint16_t adc_zero_v;			///< V相电流零点adc采样值
	uint16_t adc_zero_w;			///< W相电流零点adc采样值
	uint16_t err_state;       		///< 电机故障代码
} MotorFocDebug;					///< 驱动轮左电机结构体

// typedef MotorFocDebug ModWheelLeftFb;                ///< 驱动轮左电机结构体
// typedef MotorFocDebug ModWheelRightFb;               ///< 驱动轮右电机结构体
typedef MotorFocDebug ModMotorCutterAFb;				///< 刀盘A电机结构体
typedef MotorFocDebug ModMotorCutterBFb;				///< 刀盘B电机结构体

typedef struct {
	int16_t  tar_height;      		///< 目标位置
    int16_t  cur_height;      		///< 实际位置
	int16_t  tar_speed;       		///< 目标速度
    int16_t  cur_speed;       		///< 实际速度
	int16_t  tar_current;     		///< 目标电流
    int16_t  cur_current;     		///< 实际电流
	int16_t  integral_height; 		///< 位置环积分
	int16_t  integral_speed;  		///< 速度环积分
	int16_t  integral_current;		///< 电流环积分
	int16_t  voltage_out;			///< 输出电压(占空比*母线电压)
	uint16_t err_state;       		///< 电机故障代码
} ModMotorLiftFb;					///< 升降电机结构体

typedef struct {
    float x;   // X [m]
    float y;   // Y [m]
    float z;   // Z [m]
} Position3D;

typedef struct {
    float roll_rad;    // 横滚角 [rad]
    float pitch_rad;   // 俯仰角 [rad]
    float yaw_rad;     // 航向角 [rad]
} Attitude3D;

typedef struct {
    Position3D position;   ///< 位置
    Attitude3D attitdue;   ///< 姿态
} ModMowerPose3dFb;

typedef ModMowerPose3dFb Pose3D;   // 机器的3d pose

typedef struct {
    uint8_t cur_height;        ///< 当前高度 (相对原始高度)
    uint8_t tar_height;        ///< 目标高度
    uint8_t last_tar_height;   ///< 上一次目标高度
    uint8_t damaged_or_not;    ///< 升降电机是否受损
    uint8_t is_reset;          ///< 升降电机是否处于复位状态
} ModCutterLiftFb;             // 抬升电机模块

typedef struct {
    double latitude;    ///< 纬度[度]
    double longitude;   ///< 经度[度]
    int16_t height;     ///< 高度[0.1m]
    uint8_t status;     ///< 定位状态
} ModGpsFb;

    #define IS_ONPILE(BatteryFb) (BatteryFb.charge_IsOnPile)
typedef struct {
    uint8_t charge_status;        ///< 充电状态  (0:无状态 1:正在充电 2：充满 3：禁止/停止充电)
    uint16_t charge_voltage;      ///< 充电电压
    uint8_t battery_status;       ///< 电池状态  显示电池的电量
    uint16_t battery_voltage;     ///< 电池电压
    uint8_t real_battery_level;   ///< 电池电量  显示电量计的电量
    uint8_t charge_IsOnPile;      /// 是否上桩   0 未上桩  1 上桩
    uint8_t power_off_status;     /// 桩断电状态
    uint8_t charge_is_inplace;    /// 充电桩已到位
    uint16_t real_bat_capacity;   // 电池实际总容量mAh
    uint16_t bat_capacity;        // 电池理论总容量mAh
} ModBatteryFb;                   ///< 电池模块

typedef struct {
    int8_t battery_temp;      ///< 电池温度 (旧，已废弃)
    uint8_t charge_i_level;   ///< 充电电流控制状态
    uint16_t bat_a_voltage;   // 电池a 电压
    uint16_t bat_b_voltage;   // 电池a 电压
    uint16_t real_bat_a_level;
    uint16_t real_bat_b_level;
    uint8_t bat_a_level;
    uint8_t bat_b_level;
    uint16_t sum_real_bat_level;
    uint8_t sum_bat_level;
    uint8_t bat_a_charge_chip_status;   // 电池状态
    uint8_t bat_b_charge_chip_status;
    uint8_t battery_a_exist;
    uint8_t battery_b_exist;
    uint8_t bat_a_prochotb;   // 电池保护状态
    uint8_t bat_b_prochotb;
    uint8_t charge_bat_a_low_temp;   // 大于10°C为0，小于10°C为1
    uint8_t charge_bat_a_high_temp;
    uint8_t charge_bat_b_low_temp;   // 大于10°C为0，小于10°C为1
    uint8_t charge_bat_b_high_temp;

    uint32_t bat_a_capacity;          // 当前电池a的容量mAh
    uint32_t bat_b_capacity;          // 当前电池b的容量mAh
    uint16_t bat_a_r;                 // 当前电池a的内阻mΩ
    uint16_t bat_b_r;                 // 当前电池a的内阻mΩ
    uint16_t bat_a_charge_full_vol;   // 当前电池A充满时的电压mV
    uint16_t bat_b_charge_full_vol;   // 当前电池A充满时的电压mV
    int8_t bat_a_temp;
    int8_t bat_b_temp;
    int32_t bat_a_cal_current_mA;     // 计算电流
    int32_t bat_b_cal_current_mA;     // 计算电流
    float bat_a_current_A;            // 实际采集电流
    float bat_b_current_A;            // 实际采集电流
    uint16_t bat_charge_low_vol_a;    // 充电过程3秒不充时电压
    uint16_t bat_charge_low_vol_b;    // 充电过程3秒不充时电压
    int8_t charge_ntc_state;          // 充电极片NTC状态
    uint16_t bat_charge_det_vol_a;    // 电池a充电与不充电的压差
    uint16_t bat_charge_det_vol_b;    // 电池b充电与不充电的压差
    int8_t bat_charge_gpio_state_a;   // 充电GPIO状态
    int8_t bat_charge_gpio_state_b;   // 充电GPIO状态

} ModBatteryDebugFb;   ///< 电池调试信息mod 用于多电池情况 慢包

typedef struct {       ///<
    uint8_t hours;     ///< 小时
    uint8_t day;       ///< 日期
    uint8_t month;     ///< 月份
    uint16_t year;     ///< 年份
} BuildCodeTimeType;   // 代码编译时间

typedef struct {
    uint16_t project_ver;                ///< 项目版本号
    uint16_t hw_board_ver;               ///< 主板硬件版本号
    uint16_t sw_board_ver;               ///< 软件版本号
    BuildCodeTimeType build_code_time;   ///< 代码编译时间
    uint8_t host_code;                   ///< 代码编译主机
} ModInfoFb;                             ///< 主板信息模块 (超慢包)

typedef struct {
    char version[16];
} ModUiBoardInfoFb;

typedef struct {
    char version[16];
    char model[16];
    char sn[32];
    uint32_t battery_capacity;
    uint16_t max_mow_area;
    uint8_t is_support_4g;
    uint8_t charge_adapt;
} ModProductInfoFb;
typedef union {
    struct CollisionState_T {
        uint8_t left : 1;    // 正左 (左上角方触发时，第0\1bit同时置位)
        uint8_t front : 1;   // 正前 (左上角方触发时，第0\1bit同时置位)
        uint8_t right : 1;   // 正右
        uint8_t back : 1;    // 正后
    } state;                 // 状态
    uint8_t data;            // 数据
} CollisionStateType;

typedef struct {
    uint16_t is_calibrated;         // 是否被校准过。1为校准过，2为没有
    int16_t x_calibration;          // X校准值
    int16_t y_calibration;          // Y校准值
    uint16_t calibration_version;   // 校准版本号
} ModCollision_CalibrationFb;       // 无碰撞校准模块(慢包)

typedef struct {
    uint16_t is_calibrated;         // 是否被校准过。1为校准过，2为没有
    int16_t x_calibration;          // X校准值
    int16_t y_calibration;          // Y校准值
    uint16_t calibration_version;   // 校准版本号
} ModCollision_CalibrationCtl;      // 无碰撞校准模块下行(慢包)

typedef union {
    struct PickUpState_T {
        uint8_t left : 1;    // 第0bit为:robot左边抬起
        uint8_t right : 1;   // 第1bit为:robot右边抬起
    } state;                 // 状态
    uint8_t data;            // 数据
} PickUpStateType;

typedef struct {
    uint8_t sys_state;              ///< 系统状态
    CollisionStateType collision;   ///< 碰撞
    PickUpStateType pick_up;        ///< 抬起
} ModSysStatusFb;                   ///< 系统状态，快包

typedef struct {
    uint16_t bg_adc;     // 背景值 (下电)
    uint16_t open_adc;   // 上电值
    uint16_t raw_adc;    // 实时原始值
    int16_t org_adc;     // 差值
} IrHall_AdcType;        // 红外、霍尔等传感器ADC采集数据

typedef struct {
    uint8_t bg_level;     // 背景值 (下电)
    uint8_t open_level;   // 上电值
    uint8_t raw_level;    // 实时原始值
    int8_t org_level;     // 差值
} IrHall_LevelType;       // 红外、霍尔等传感器电平level采集数据

typedef struct {
    CollisionStateType collision;   ///<
    uint8_t is_collision;           ///< 是否碰撞
    int16_t collision_angle;        ///< 碰撞触发角度 [mrad](赋值 MAX：-3141 ~ +3141与 is_ollision结合使用)
    IrHall_AdcType hall_x;          ///< X_HALL (robot 正前方为X正方向)
    IrHall_AdcType hall_y;          ///< X_HALL (robot 左边为Y正方向)
} ModCollisionFb;                   ///< 碰撞模块(慢包)

typedef struct {
    PickUpStateType pick_up;     ///<
    IrHall_LevelType ir_left;    ///< Left_IR
    IrHall_LevelType ir_right;   ///< Right_IR
} ModPickUpFb;                   ///< 抱起数据模块，慢包

typedef enum {
    KEY_NONE = 0,        ///< 无反应
    KEY_SHORT_PRESS,     ///< 按键短按
    KEY_SHORT_RELEASE,   ///< 按键短按释放
    KEY_LONG_PRESS,      ///< 按键长按
    KEY_LONG_RELEASE,    ///< 按键长按释放
    KEY_TIMEOUT,         ///< 超时
} KeyState;

typedef struct {
    uint8_t power;               ///< 电源按键
    uint8_t mow;                 ///< 割草按键
    uint8_t home;                ///< 回充按键
    uint8_t pin_code[4];         ///< PIN码
    uint8_t pin_input[4];        ///< 输入的PIN码
    uint8_t cur_num;             ///< 当前的数字
    uint8_t cur_pos;             ///< 当前的位数
    uint8_t correct_pin;         ///< 是否PIN码正确
    uint8_t pin_change_flag;     ///< PIN码是否修改
    uint8_t pin_change[4];       ///< 修改的PIN码
    uint8_t pin_first_correct;   ///< 第一次pin码成功
} ModKeyPinFb;

typedef struct {
    uint8_t stop_key_state;           ///< 急停按键
    IrHall_LevelType stop_key_data;   ///< 急停按键数据
} ModStopKeyFb;
typedef struct {
    uint8_t fill_light_status;        ///<补光灯状态，0：关闭，1：开启
} ModFillLightFb;

typedef struct {
    uint8_t israinOK;     ///< 是否有雨
    uint16_t adcmV;       ///< 雨量ADC [mV]
    uint16_t adcmVTemp;   ///< 温度ADC [mV]
} ModRaindetFb;           ///< 雨量&温度模块，慢包

typedef union {
    struct BatErrState_T {
        uint16_t bat_overvoltage : 1;         // 电池过压
        uint16_t bat_lackvoltage : 1;         // 电池欠压
        uint16_t bat_overcurrent : 1;         // 电池过流
        uint16_t bat_open : 1;                // 电池开路
        uint16_t bat_short : 1;               // 电池短路
        uint16_t bat_overtemp : 1;            // 电池过温
        uint16_t bat_charge_no_current : 1;   // 电池充电异常
    } state;
    uint16_t data;
} BatErrorStateType;

typedef union {
    struct MotorErrState_T {
        uint16_t motor_overvoltage : 1;    // 电机过压
        uint16_t motor_lackvoltage : 1;    // 电机欠压
        uint16_t motor_overcurrent : 1;    // 电机过流 (可以分为堵转、断相、短相、过载，这几种情况都会使得电流过大。)
        uint16_t motor_stall : 1;          // 电机堵转
        uint16_t motor_phase_out : 1;      // 电机断相
        uint16_t motor_short_phase : 1;    // 电机短相
        uint16_t motor_overload : 1;       // 电机过载
        uint16_t motor_base_voltage : 1;   // 基准电压判断
        uint16_t motor_hall : 1;           // 电机的霍尔异常
        uint16_t motor_temp : 1;           //  电机温度异常
        uint16_t motor_ocp : 1;            // 电机OCP触发
        uint16_t motor_overspeed : 1;      // 电机过速
    } state;
    uint16_t data;
} MotorErrorStateType;

typedef union {
    struct PeripheralErrState_T {
        uint32_t imu_init_com : 1;                  // 初始化通讯错误
        uint32_t imu_init_config : 1;               // 初始化配置错误
        uint32_t imu_no_data : 1;                   // 没有数据
        uint32_t collision_x : 1;                   // 碰撞前后异常
        uint32_t collision_y : 1;                   // 碰撞左右异常
        uint32_t lift_x : 1;                        // 抬起前后异常
        uint32_t lift_y : 1;                        // 抬起左右异常
        uint32_t wirepos_com : 1;                   // 定位通讯异常
        uint32_t wirepatrol_vol : 1;                // 沿线基准电压异常
        uint32_t wirepatrol_breakage : 1;           // 沿线检测断线
        uint32_t station_com : 1;                   // 基站通讯异常(无法连接)
        uint32_t station_start_charging : 1;        // 基站无法启动充电
        uint32_t station_start_signal_patrol : 1;   // 基站无法启动沿线信号
        uint32_t station_start_signal_pos : 1;      // 基站无法启动定位信号
        uint32_t ui_com : 1;                        // UI板通讯异常
    } state;
    uint32_t data;
} PeripheralErrStateType;

typedef union {
    struct EventErrState_T {
        uint16_t event_lift : 1;                       // 抬起事件
        uint16_t event_collision : 1;                  // 碰撞事件(具体哪个方向需要在ModCollisionFb中读取)
        uint16_t event_roll : 1;                       // 翻滚事件(横滚角roll超过一定角度)
        uint16_t event_dump : 1;                       // 倾斜事件(俯仰角pitch超过一定角度)
        uint16_t event_power_on : 1;                   // 开机事件(暂未用上)
        uint16_t event_stop_key : 1;                   // STOP_KEY按下事件
        uint16_t event_restart : 1;                    // 重启事件
        uint16_t event_charge : 1;                     // 充电事件
        uint16_t event_out_of_bounds : 1;              // 超出工作区域事件
        uint16_t event_short_recover : 1;              // 短抬起恢复事件
        uint16_t event_charging_power_off : 1;         // 充电中按键关机
        uint16_t event_mowarea_detect : 1;             // 圈内圈外判断失败
        uint16_t event_blade_is_faulty : 1;            // 刀片丢失或损坏
        uint16_t event_bat_charge_temp_low_err : 1;    // 电池充电低温异常
        uint16_t event_bat_charge_temp_high_err : 1;   // 电池充电高温异常
    } state;
    uint16_t data;
} EventStateType;

typedef struct {
    uint8_t error_flag;                           ///< 错误标记
    uint8_t safety_trigger_flag;                  ///< 安规触发标志
    BatErrorStateType bat_error_data;             ///< 电池错误
    MotorErrorStateType left_error_data;          ///< 左轮电机错误
    MotorErrorStateType right_error_data;         ///< 右轮电机错误
    MotorErrorStateType cutter_a_error_data;      ///< 刀盘a电机错误
	MotorErrorStateType cutter_b_error_data;      ///< 刀盘b电机错误
    MotorErrorStateType lift_error_data;          ///< 升降电机错误
    PeripheralErrStateType peripheral_err_data;   ///< 外设错误 (碰撞，通讯等错误)
    EventStateType event;                         ///< 事件触发
} ModErrorStateFb;                                ///< 系统报错状态，快包

typedef union {
    struct MapErrState_T {
        uint16_t map_boudarywire_overlong : 1;          ///< 边界线长度超出190m限制
        uint16_t map_start_withoutguide : 1;            ///< 未在桩上或边界线上启动割草
        uint16_t map_build_fail : 1;                    ///< 建图失败
        uint16_t map_build_obstacle : 1;                ///< 建图遇障碍物
        uint16_t map_build_no_ground_baseget : 1;       ///< 建图完成发现没地钉
        uint16_t map_build_no_dock_communication : 1;   ///< 建图下桩没检测到近卫信号
    } state;
    uint16_t data;
} MapErrorStateType;

typedef union {
    struct MowErrState_T {
        uint16_t back_to_dock_fail : 1;            ///< 回充失败
        uint16_t breakpoint_getfail_nowire : 1;    ///< 断点获取失败（没有连接围线）
        uint16_t breakpoint_getfail_timeout : 1;   ///< 断点获取失败（获取断点数据超时）
        uint16_t physical_trapped : 1;             ///< 机器被困
        uint16_t breakpoint_get_base604 : 1;       ///< 断点出现,桩上报604
        uint16_t baseget_no_ground : 1;            ///< 基站获取 没有地钉报错609
    } state;
    uint16_t data;
} MowErrorStateType;

typedef struct {
    uint8_t error_flag;                 ///< 错误标志
    MapErrorStateType map_error_data;   ///< 地图错误
    MowErrorStateType mow_error_data;   ///< 割草错误
} ModUiErrorStateFb;

typedef struct {
    uint8_t error_flag;                 ///< 错误标志
    ModErrorStateFb main_error_state;   ///< 主板错误
} ModAllErrorStateFb;

typedef struct {
    uint8_t cmdbuf[256];   ///< 每次只上传字符串的长度
} ModLogFb;                ///< 日志模块

typedef struct {
    uint8_t cmdbuf[32];   ///< 每次只上传字符串的长度
} ModMainboardLogFb;      ///< 主板日志模块

typedef struct {
    float x;             ///< 断点x 地图坐标
    float y;             ///< 断点y 地图坐标
    float z;             ///< 断点y 地图坐标
    float ratio;         ///< 断线值的比例(单位为10000,即给出122，则百分比为0.122%) 0，100为无效值
    float precision;     ///< 断点值的精度(单位为10000)
    float radius;        ///< 半径，给不出给0
} ModBreakPointDataFb;   // 断点数据

typedef struct {
    int32_t int32_data1;   ///< 32位整型数据1
    int32_t int32_data2;   ///< 32位整型数据2
    int32_t int32_data3;   ///< 32位整型数据3
    int32_t int32_data4;   ///< 32位整型数据4
} ModDebugInt32Fb;         ///< 32位整数调试模块，用于上传临时数据到上位机显示

typedef struct {
    float float_data1;   ///< 浮点型数据1
    float float_data2;   ///< 浮点型数据2
    float float_data3;   ///< 浮点型数据3
    float float_data4;   ///< 浮点型数据4
} ModDebugFloatFb;       ///< 单精度浮点调试模块，用于上传临时数据到上位机显示
typedef struct {
    uint16_t project_ver;                ///< 项目版本号
    uint16_t hw_board_ver;               ///< 主板硬件版本号
    uint16_t fw_ver;                     ///< 软件版本号
    BuildCodeTimeType build_code_time;   ///< 代码编译时间
    uint8_t host_code;                   ///< 代码编译主机
} ModSensorBoardInfoFb;                  ///< Sensor板的固件信息

typedef struct {
    char update_version[32];   ///< 正在升级的版本号
    int8_t update_step;        ///< 正在进行的升级步骤
    uint8_t total_progress;    ///< 整体进度
    uint8_t sub_progress;      ///< 子流程进度
    int8_t error_code;         ///< 错误码
} ModOtaProgressFb;

typedef struct {
    char model[32];         ///< 型号
    char version[32];       ///< 版本号
    uint32_t build_cnt;     ///< 构建计数
    char git_sha[32];       ///< git sha,取前8位
    char build_time[32];    ///< 编译时间
    char sys_version[32];   ///< 系统版本号
} ModFirmwareInfoFb;

typedef struct {        ///< 地图数据包头
    uint8_t map_type;   ///< 地图种类(不同类型的地图区分)
    uint8_t map_id;   ///< 每次上传地图的包id(一个地图分包的所有map_id是相同的，一个地图的所有分拆包发送完成后，map_id自增加一)
    uint16_t map_seg_cnt;   ///< 一个地图的分包数量
    uint16_t map_seg_id;    ///< 分包 id (map_seg_id == 0 表示第一个分包
                            ///< map_seg_id == map_seg_cnt -1表示是最后一个分包。)
    int16_t resolution;     ///< 栅格分辨率 [mm]
    int16_t pixel_height;   ///< 地图高度 [像素]
    int16_t pixel_width;    ///< 地图宽度 [像素]
    int32_t x_min;          ///< 地图原点在世界坐标系中X轴的表示 [mm]
    int32_t y_min;          ///< 地图原点在世界坐标系中Y轴的表示 [mm]
    int32_t payload_size;   ///< 本次分段携带的地图数据大小
} GridMapHeader;

/*
   地图数据：地图原点右上角，对于4*4的地图，索引分布如下所示
   3  2  1  0
   7  6  5  4
   11 10 9  8
   15 14 13 12
*/
typedef struct {
    GridMapHeader header;   // 包头
    uint8_t *data;          // 数据
} GridMap;

/*
  RTK 提供的坐标参考数据

*/

typedef struct {
    /* 时间戳 */
    double timestamp;   ///< Epoch
    /* 东北天坐标系 */
    double x_enu;   ///< X 轴坐标
    double y_enu;   ///< Y 轴坐标
    double z_enu;   ///< Z 轴坐标
    /* 工作信息 */
    uint8_t gnss_mode;              ///< GNSS 系统的工作模式
    uint8_t number_of_satellites;   ///< 当前收到的卫星数目
    /* 置信度 */
    double cov_trace_sqrt;   ///< 协方差矩阵的迹的平方根
} ModRTKxyzFb;               // 一代工控机RTK程序输出结构体

typedef struct {
    uint32_t ms_status;             ///< 割草机状态
    uint32_t last_event;            ///< 上一个事件
    uint32_t mower_global_status;   ///< 割草机全局状态
} ModMsStatusFb;

    #define RTK_LORA_SENDPACK_MAX 90   // 90个字节最大传输有效文本

typedef struct {
    uint8_t packnum;                              // 包序号
    uint8_t sendcmd;                              // 命令字
    uint8_t pagesize;                             // 总页数
    uint8_t pagenum;                              // 当前页码
    uint16_t matchaddr;                           // 过滤地址  // 协议层直接过滤   00为广播地址 所有设备都接收
    uint8_t sendlen;                              // 长度
    uint8_t senddatabuf[RTK_LORA_SENDPACK_MAX];   // 发送内容  // 最大长度
} ModRTKbasesendFb;                               // RTK base lora发送协议 一包最大不超过200个

typedef struct {
    uint8_t packnum;                              // 包序号
    uint8_t sendcmd;                              // 命令字
    uint8_t pagesize;                             // 总页数
    uint8_t pagenum;                              // 当前页码
    uint8_t sendlen;                              // 长度
    uint8_t senddatabuf[RTK_LORA_SENDPACK_MAX];   // 发送内容
} ModRTKbaseoldsendFb;                            // RTK base lora发送协议 一包最大不超过200个

typedef struct {
    uint8_t file_name[16]; // 文件名
    uint32_t file_size;
    uint32_t file_addr_pos; // 起始偏移地址
    uint32_t file_checksum; // 全文件和校验
    uint32_t file_checkbak;  // 备用校验
} rtkduf_info;

typedef struct {
    uint32_t addr;
    uint8_t len;
    uint8_t writebuf[80]; // 最大80字节
} RTKbase_ota_writeaddr_st;

typedef struct {
    uint32_t checkaddr; // 校验地址  ACK确认
    uint8_t checkOK;    // 校验OK
} rtkbase_ota_writeaddr_ack_st;

typedef struct {
    uint32_t checkaddr; // 校验地址  ACK确认
    uint8_t checkOK;    // 校验OK
} rtkdfu_ack_st;

typedef struct {
    uint32_t checkAddr; // 校验地址
    uint32_t checklen;  // 检验长度
} RTKbase_ota_check_st;

typedef struct {
    uint32_t checkAddr; // 校验地址
    uint32_t checklen;  // 检验长度
    uint32_t checksum;  // 校验值sum
    uint32_t checkcrc;  // 校验值crc
} RTKbase_ota_check_ack_st;

typedef struct {
    uint32_t startwaitms; // 升级启动延时ms
} RTKbase_ota_updata_st;

typedef struct {
    uint32_t startwaitms; // 升级启动延时ms确认 倒计时
} rtkbase_ota_updata_ack_st;

typedef union {
    struct BladeErrState_T {
        uint16_t blade_fault : 1;   // 刀片丢失或损坏
    } state;
    uint16_t data;
} BladeStateType;

typedef struct {
    uint8_t error_flag;                // 错误标记
    BladeStateType blade_error_data;   // 刀盘错误
} ModExtensionErrorStateFb;

typedef struct {
    uint8_t cmd_id; // 命令ID
    uint8_t result; // 0:失败 1:成功
} ModMobileLoraFb;

/////////////////////////////////////////////////////////////////////////////////////////

/**
 * @Brief : carrier & mcu data protocol (carrier 下行)
 */
typedef struct   //
{
    uint8_t mode;               ///< 运动控制模式 (0为IDIE模式; 1为机器break模式; 2为speed模式；)
    int16_t line_velocity;      ///< 线速度 [mm/s]
    int16_t angular_velocity;   ///< 角速度 [mrad/s]
    int16_t Vacc;               ///< 线加速度 [mm/s2] (0为默认值(默认轮子PID调节最大加速度)
    int16_t Wacc;               ///< 角加速度 [mrad/s2] (0为默认值(默认两轮PID调节最大加速度)
    int16_t current_max;        ///< 最大限制电流[mA] (0表示不限制)
    uint8_t work_or_not;        ///< 上层是否在工作标志位
} ModChassisCtl;

typedef struct   //
{
    uint8_t work_mode;   ///< 电机电机工作模式 (0：电机free状态，1：电机break刹车状态， 2：电机速度闭环模式
                         ///< 3：电机电流闭环模式 4：电机PWM开环模式)
    int16_t pwm;         ///< 开环模式下的电机PWM[0.01%]
    int16_t speed;       ///< 速度闭环模式下的电机速度[rpm]
    int16_t current;     ///< 电机电流[mA](1、电流闭环的目标电流; 2、速度闭环时：0为不限流，非0则为最大电流)
} ModMotorCtl;

typedef struct {
    uint8_t wheel_left_protect;     ///< 左轮电机保护控制(置1表示关闭 bit0：开路保护控制开关，bit1:
                                    ///< 堵转保护控制开关，bit2: 短路保护控制开关, bit3: 过流保护控制开关)
    uint8_t wheel_right_protect;    ///< 右轮电机保护控制(置1表示关闭 bit0：开路保护控制开关，bit1:
                                    ///< 堵转保护控制开关，bit2: 短路保护控制开关, bit3: 过流保护控制开关)
    uint8_t motor_cutter_protect;   ///< 刀盘电机保护功能控制(置1表示关闭 bit0：开路保护控制开关，bit1:
                                    ///< 堵转保护控制开关，bit2: 短路保护控制开关, bit3: 过流保护控制开关)
    uint8_t motor_lift_protect;     ///< 升降电机保护功能控制(置1表示关闭 bit0：开路保护控制开关，bit1:
                                    ///< 堵转保护控制开关，bit2: 短路保护控制开关, bit3: 过流保护控制开关)
} ModParamCtl;




typedef struct {
    int8_t FactorySN[16];
} ModFactorySNCtl;
typedef struct {
    uint8_t status;
    float err_dis[4];
    float err_angle[4];
} ModVslamFactoryTestFb;

    #define FACTORY_EXIT             (0)
    #define FACTORY_MODE             (1)
    #define FACTORY_PCBA_MODE        (2)
    #define FACTORY_UPGRADE_FCT_BIN  (3)
    #define FACTORY_UPGRADE_USER_BIN (4)

    #define FCT_INFOCTL_CHECKSUM_ERR (0XFFFF)
    #define FCT_INFOCTL_NVS_SET_ERR  (0XFFFE)
    #define FCT_INFOCTL_NVS_GET_ERR  (0XFFFD)

typedef enum {
    FCT_MACHINE_SN_WRITE,
    FCT_MACHINE_SN_READ,
    FCT_UI_SN_WRITE,
    FCT_UI_SN_READ,
    FCT_MAIN_BOARD_SN_READ,
    FCT_4G_SN_READ,
    FCT_NETWORK_LC_WRITE,
    FCT_NETWORK_LC_WRITE_DONE,
    FCT_NETWORK_LC_READ_START,
    FCT_NETWORK_LC_READ,
    FCT_WIFI_PING,
    FCT_QUERY_MQTT_CONNECT,
    FCT_RESTORE_FACTORY,
    FCT_BLE_DATA,
    FCT_WIFI_CONNECT,
    FCT_GET_BLE_ADDR,
    FCT_LORA_TEST,
    FCT_LORA_TEST_STOP,
    FCT_TEST_SPEAKER,
    FCT_TEST_SCREEN,
    FCT_TEST_IR,
    FCT_TEST_CAMERA,
    FCT_IMU_CAMERA_CALIBRATION,
    FCT_GET_VERSION,
    FCT_CHECK_CAMERA,
    FCT_CHECK_WIFI,
    FCT_CHECK_BLE,
    FCT_CHECK_MAINBOARD_UART,
    FCT_CHECK_LORA,
    FCT_CHECK_4G,
    FCT_TEST_4G,
    FCT_RESET_FACTORY,
    FCT_TEST_WIPER_START,
    FCT_TEST_WIPER_STOP,
    FCT_IOT_HOST_WRITE,
    FCT_IOT_PORT_WRITE,
    FCT_OPEN_FILL_LIGHT,
    FCT_GET_IMU_DATA,
    FCT_CHECK_RTK_LORA_UART,
    FCT_4G_ICCID_READ,
    FCT_CALIBRATE_MASK,
    FCT_WRITE_LORA_SN,
    FCT_READ_LORA_SN,
    FCT_4G_REGION_READ,
    FCT_CHECK_IMAGE,     // 44 检查标定图片状态
    FCT_SHUT_DOWN,       // 45 关机
    FCT_COMPACT_FIELS,   // 46 压缩标定文件
    FCT_IOT_HOST_READ,   // 47 读取iot host
    FCT_READ_RTK_SN,            // 48 读取rtk sn
    FCT_IMU_CALIBRATE,          // 49 IMU标定
    FCT_SIM_STATUS,             // 50 sim卡状态
    FCT_FACTORY_FLAG,           // 51 删除、创建产测标志
    FCT_4G_VERSION,             // 52 4G固件版本
    FCT_ROOT_PASSWD,            // 53 修改root用户密码
} FctInfoCmdType;
enum SimStatus {
    SIM_STATUS_UNREG = 0,   // 0 未注册-未搜索到运营商
    SIM_STATUS_REG_LOCAL,   // 1 已注册-归属地网络
    SIM_STATUS_TRYING,      // 2 尝试搜索网络
    SIM_STATUS_FOBBIDEN,    // 3 注册被拒绝
    SIM_STSTUS_UNKOWN,      // 4 未知
    SIM_STATUS_REG_ROAMING, // 注册-漫游
};
enum FactoryImuCalibrateCmd {
    FACTORY_IMU_CALIBRATE_X_CW_START,     // 0 x轴顺时针开始
    FACTORY_IMU_CALIBRATE_X_CW_END,       // 1 x轴顺时针结束
    FACTORY_IMU_CALIBRATE_X_CCW_START,    // 2 x轴逆时针开始
    FACTORY_IMU_CALIBRATE_X_CCW_END,      // 3 x轴逆时针结束
    FACTORY_IMU_CALIBRATE_Y_CW_START,     // 4 y轴顺时针开始
    FACTORY_IMU_CALIBRATE_Y_CW_END,       // 5 y轴顺时针结束
    FACTORY_IMU_CALIBRATE_Y_CCW_START,    // 6 y轴逆时针开始
    FACTORY_IMU_CALIBRATE_Y_CCW_END,      // 7 y轴逆时针结束
    FACTORY_IMU_CALIBRATE_Z_CW_START,     // 8 z轴顺时针开始
    FACTORY_IMU_CALIBRATE_Z_CW_END,       // 9 z轴顺时针结束
    FACTORY_IMU_CALIBRATE_Z_CCW_START,    // 10 z轴逆时针开始
    FACTORY_IMU_CALIBRATE_Z_CCW_END,      // 11 z轴逆时针结束
    FACTORY_IMU_CALIBRATE_START_PROCESS,  // 12 开始标定
    FACTORY_IMU_CALIBRATE_START_ROTATING, // 13 转盘开始转动
    FACTORY_IMU_CALIBRATE_END_ROTATING,   // 14 转盘结束转动
    FACTORY_IMU_CALIBRATE_LOAD_DATA,      // 15 加载数据(用于本地数据测试)
    FACTORY_IMU_CALIBRATE_SEND_RES_TO_BOARD, // 16发送结果
};


struct FactoryImuCalibrateResult {
    float wx0; // x轴零漂
    float wy0; // y轴零漂
    float wz0; // z轴零漂
    float skx; // x轴标定系数
    float sky; // y轴标定系数
    float skz; // z轴标定系数
    float kxy; // x轴对y轴标定系数
    float kxz; // x轴对z轴标定系数
    float kyx; // y轴对x轴标定系数
    float kyz; // y轴对z轴标定系数
    float kzx; // z轴对x轴标定系数
    float kzy; // z轴对y轴标定系数
};
struct FactoryImuCalibrateStd {
    float px; // x正转
    float nx;
    float py;
    float ny;
    float pz;
    float nz;
};
typedef struct FactoryImuCalibrateResult ModImuCalibrationCtl;

typedef enum {
    FCT_4G_UNKNOWN = 0,
    FCT_4G_EUROPE,
    FCT_4G_NORTH_AMERICA,
} Fct4GModuleRegionType;

typedef struct {
    uint16_t timeout_ms;
    uint8_t addr[16];
} FctPingCtlType;
typedef struct {
    uint8_t is_success;
    int32_t rssi;
} FctPingResultType;
typedef struct {
    uint8_t is_success;
    int16_t rssi;
    int16_t snr;
    int16_t avg_rssi;
} FctLoraTestResult;
typedef struct {
    uint8_t cmd;
    uint16_t offset;
    uint16_t len;
    uint8_t data[128];
} ModFactoryInfoCtl;

enum FactoryDataCmd : int32_t {
        FACTORY_DATA_STATION_INFO = 0,
        FACTORY_DATA_RTK_FACTORY_CTL, // 1: 下发rtk干扰测试
        FACTORY_DATA_RTK_FACTORY_FB,  // 2： rtk干扰测试上行
        FACTORY_DATA_GET_FILES_MD5,   // 3： 获取文件md5
        FACTORY_DATA_EXTRINSIC_CALIBRATION_RESPONSE, // 4: 外参标定响应
        FACTORY_DATA_SET_LORA_CHANNEL,
        FACTORY_DATA_RTK_FIX_RATE,
};
struct ModFactoryDataHead {
    FactoryDataCmd cmd;
    int type;
    uint32_t len;
};

struct FactoryExtrinsicCalibrationResult {
    float cam2robot_t[16]; // 相机到机器人的外参
    float cam2robot_side_left_t[16]; // 左侧相机到机器人的外参
    float cam2robot_side_right_t[16]; // 右侧相机到机器人的外参
    uint8_t enable_point_cloud; // 是否开启点云
    uint8_t has_cam2robot_t;
    uint8_t has_cam2robot_side_left_t;
    uint8_t has_cam2robot_side_right_t;
    uint8_t has_cam_model_side_left;
    uint8_t has_cam_model_side_right;
    uint8_t has_stereo_model;
    uint8_t left_right_camera_invert;
};
enum FactoryExtrinsicCalibrationErrorCode  {
    FE_CALIBRATION_TIMEOUT = -1,
    FE_CALIBRATION_FILE_NOT_EXIST = -2,
    FE_CALIBRATION_FAIL = -3,
};
enum FactoryExtrinsicCalibrationRespType  {
    FE_CALIBRATION_RESP_TYPE_SUCCESS = 0,
    FE_CALIBRATION_RESP_TYPE_ERROR = 1,
};
typedef struct {
    uint8_t mode;             // 1.修改pin码 2.进入屏保
    uint8_t Pin[4];           ///< 4位pin码
    uint8_t upload_success;   ///< 同步机制，等pin码上传成功发送给主板可以重启了，在解锁pin码前修改pin码才会重启
} ModPinRstCtl;

typedef struct {
    uint8_t pwroff;
    uint16_t delay_ms;
} ModPowerOffCtl;

typedef struct
{
    uint8_t stop_pwr_en;
    uint8_t collision_pwr_en;
    uint8_t lift_pwr_en;
    uint8_t mcu_to_ui_pwr_en;
    uint8_t ui_to_mcu_pwr_en;
    uint8_t buzzer_en;
    uint8_t lcd_bl_en;
    uint8_t lcd_pw_en;
    uint8_t ir_tx_en;
    uint8_t rgb_en;
    uint8_t sensor_sync_en;
} ModFactoryTestCtl;

typedef union {
    struct MainboardPinState_T {
        uint32_t lift_motor_det : 1;
        uint32_t lift_pos_bottom : 1;
        uint32_t hr_collision_det : 1;
        uint32_t hl_collision_det : 1;
        uint32_t lift_ir_l : 1;
        uint32_t lift_ir_r : 1;
        uint32_t stop_det : 1;
        uint32_t home_key_det : 1;
        uint32_t mow_key_det : 1;
        uint32_t line_fl_adc : 1;
        uint32_t line_fr_adc : 1;
        uint32_t bat_ntc : 1;
    } state;
    uint32_t data;
} MainboardPinStateType;

typedef union {
    struct UIboardPinState_T {
        uint32_t mow_key_det : 1;
        uint32_t home_key_det : 1;
        uint32_t vbus_det : 1;
        uint32_t con_stop_det : 1;
    } state;
    uint32_t data;
} UIboardPinStateType;

typedef struct {
    MainboardPinStateType pin;
    int8_t sn[16];
} FctMainboardFb;

typedef struct {
    UIboardPinStateType pin;
    int8_t sn[16];
    int8_t machine_sn[16];
} FctUIboardFb;

typedef struct {
    int8_t sn[16];
} FctBaseboardFb;

typedef struct {
    uint8_t chip_id;
    union FactoryTestFb_T {
        FctMainboardFb mainboardFb;
        FctUIboardFb uiboardFb;
        FctBaseboardFb baseboardFb;
    } fb;
} ModFactoryTestFb;

typedef ModMotorCtl ModWheelLeftCtl;     // 左轮电机模块
typedef ModMotorCtl ModWheelRightCtl;    // 右轮电机模块
typedef ModMotorCtl ModMotorCutterCtl;   // 刀盘电机模块
typedef ModMotorCtl ModMotorLiftCtl;     // 升价电机模块

//  设备-->UI板
//  上行 数据  mod里面的数据结构体
typedef struct {
    uint8_t ota_back;        // 命令回复
    uint8_t ota_back_flag;   // 回复标志  成功为0，其余为1
    uint8_t data[16];        // 固定16字节数据，前4个字节为当前操作地址
} ModOTAbackdataFb;

// UI板-->设备
// 下行 数据 mod里面的数据结构体
typedef struct {
    uint8_t ota_cmd;
    uint16_t ota_data_len;
    // uint8_t ota_data[];  // 最大256 为最小页的约数
} OTA_cmd_data_head;

typedef struct {
    int32_t zero_g;   // 陀螺仪零飘
    int32_t zero_a;   // 加速度计零飘
    float k_ccw;      // 逆时针旋转因子
    float k_cw;       // 顺时针旋转因子
} imu_cali_fac;

typedef struct {
    uint8_t Static_State;    // 静止状态
    uint8_t Static_Result;   // 静止校准结果
    uint8_t Cw_State;        // 顺时针ready标志位
    uint8_t Ccw_State;       // 逆时针ready标志位
    float x_k_ccw;           // 逆时针旋转因子
    float x_k_cw;            // 顺时针旋转因子
    float y_k_ccw;           // 逆时针旋转因子
    float y_k_cw;            // 顺时针旋转因子
    float z_k_ccw;           // 逆时针旋转因子
    float z_k_cw;            // 顺时针旋转因子
    float base_pitch;        // pitch基准
    float base_roll;         // roll基准
    float yaw;               // 产测上位机需要读取
    float temp;              // 静止标定温度
    uint32_t day;            // 静止标定日期
    uint32_t time;           // 静止标定时间
    float gx;                // x轴角速度
    float gy;                // y轴角速度
    float gz;                // z轴角速度
    float ax;                // x轴加速度
    float ay;                // y轴加速度
    float az;                // z轴加速度
    uint8_t done;            // 是否完成标定
} ModIMUCalibrationTestFb;

typedef struct {
    uint8_t Hours;
    uint8_t Minutes;
    uint8_t Seconds;
    uint8_t WeekDay;
    uint8_t Month;
    uint8_t Date;
    uint8_t Year;
    uint8_t config_times;
    uint8_t power;   // 0：RTC掉电；1：RTC未掉电
} ModRtcFb;

typedef struct {
    uint8_t r_w_tw;       // 读/写/测试写
    uint8_t mod_id;       // 操作模块
    uint16_t param[10];   // 最大支持读写10个参数 固定长度
} ModparamFb;

typedef ModRtcFb ModRtkUtcFb;
typedef ModRtcFb ModRtcCtl;   // RTC设置模块

typedef struct {
    uint8_t onoff;
    uint8_t Seconds;
    uint8_t Minutes;
    uint8_t Hours;
    uint8_t WeekDay;
} ModRtcAlarmCtl;

typedef struct {
    int16_t pwm;      ///< 	电机PWM[0.01%]
    uint8_t height;   ///< 电机高度设置
} ModCutterLiftCtl;   ///< 刀盘升降模块

typedef struct {
    int16_t pid1[3];   ///< PID1
    int16_t pid2[3];   ///< PID2
    int16_t pid3[3];   ///< PID3
} ModUIconfigCtlFb;

typedef struct {
    uint8_t FactoryCtl;   // ==1 进入生产模式; ==0 退出生产模式
} ModFactoryCtlFb;



typedef struct {
    uint8_t IMU_Mode;       // imu校准模式
    uint8_t Static_Start;   // 静止校准开始
    uint8_t Cw_Start;       // 顺时针校准开始
    uint8_t Ccw_Start;      // 逆时针校准开始
    uint8_t Cw_Result;      // 顺时针完成标志位
    uint8_t Ccw_Result;     // 逆时针完成标志位
    uint8_t Cw_success;     // 顺时针校准check成功
    uint8_t Ccw_success;    // 逆时针校准check成功
    float k_cw;             // 顺时针校准因子
    float k_ccw;            // 逆时针校准因子
    uint32_t Read_Start;    // 读取开始
    uint8_t Clean_all;      // 重新开始
    float temp;             // 静止标定温度
    uint32_t day;           // 静止标定日期
    uint32_t time;          // 静止标定时间
} ModIMUCalibrationTestCtl;

typedef struct {
    uint8_t MowerStatus;   // 0:停止 1:运行 2:回充 3:暂停
    uint8_t sub_status;    // [MOWER_SUB_STATUS]
} ModUIBoardStatusFb;

typedef struct {
    uint16_t ctrl_type;   //  1:开始/暂停割草 2:开始/暂停回充 3:前进 4:后退 5:向右 6:向左
} ModMowerCtl;

typedef struct {
    uint8_t packnum;                              // 包序号
    uint8_t backcmd;                              // 命令字
    uint16_t matchaddr;                           // 过滤地址  // 协议层直接过滤  00为广播地址  所有设备都接收
    uint8_t backlen;                              // 长度
    uint8_t backdatabuf[RTK_LORA_SENDPACK_MAX];   // 回传内容   // 最大长度
} ModRTKbasebackCtl;                              // RTK base lora接收协议

typedef struct {
    uint8_t packnum;                              // 包序号
    uint8_t backcmd;                              // 命令字
    uint8_t backlen;                              // 长度
    uint8_t backdatabuf[RTK_LORA_SENDPACK_MAX];   // 回传内容
} ModRTKbaseoldbackCtl;                           // RTK base lora接收协议

typedef struct {
    uint8_t ctl_cmd;             ///< 0[亮度调节];1[数码管显示];2[亮度、数码管都更新]
    uint8_t brightness_cmd;      ///< 显示控制命令设置（亮度）
    uint8_t display_data_[13];   ///< 地址命令设置（数码管）[0xc0 + 12byte]
    uint8_t beep_cmd;   ///< 蜂鸣器 [第7Bit位: 表示先放长音还是短音(1：先长后短, 0: 先短后长),
                        ///< 4~6Bits位长音次数，0~3Bits位短音次数]
} ModScreebCtl;

typedef struct {
    bool flag;
    uint32_t heart_cnt;
} ModHeartCtlType;

typedef struct {
    bool enable;     // 使能
} ModFillLightCtl;   // 补光灯控制

enum WiperID { WIPER_FRONT_LEFT, WIPER_LEFT, WIPER_RIGHT, WIPER_FRONT_RIGHT };

// typedef struct {
//     WiperID id;         // 雨刮id，范围0~3（前左，左侧，右侧，前右）
//     bool enable;        // 使能
// } ModWiperCtl;          // 雨刮控制

typedef struct {
    uint8_t cec_mode;   // 1.低功耗，2.CEC
    uint16_t param;     // 备用
} ModCecCtl;
typedef struct {
    uint8_t work_or_not;
} RobotWorkStatus;

// 割草相关结构体
enum MowType {
    MOW_TOTAL,   ///< 全局割草
    MOW_AREA,    ///< 区域割草
    MOW_POINT,   ///< 定点割草
    MOW_BORDER,  ///< 骑线割草
    MOW_AUTO_ZONE, ///< 自动分区割草
    MOW_MAX_TYPE,
};

typedef struct {
    uint16_t mow_time;         ///< 割草时长 [秒]
    uint16_t point_mow_time;   ///< 定点割草时长 [秒]
    uint16_t mow_area;         ///< 已割草总面积[平方米]
    uint16_t recharge_times;   ///< 低电回充次数
    uint16_t end_reason;       ///< 割草结束原因
    uint64_t start_time;       ///< 开始割草时间 [年-月-日-时-分-秒]
    uint64_t end_time;         ///< 结束割草时间 [年-月-日-时-分-秒]
} MowRecordInfo;

typedef struct {
    int16_t msensorData_a[3];   ///< 左磁力计数据
    int16_t msensorData_b[3];   ///< 右磁力计数据
} ModMagFb;

typedef struct {
    uint16_t data_sensor;   ///< 雨水传感器数据
} ModRainSensorFb;

typedef struct {
    uint8_t camera_status;   ///< 摄像头状态，0：全部正常，//bit 0:左；bit 1:左中；bit 2:右中；bit 3:右， 0：采集成功，
                             ///< 1：采集不成功
} ModCameraStatusFb;

// lora OTA 结构体 在已有OTA结构上增加包序号设计
typedef struct {
    uint8_t packnum;
    OTA_cmd_data_head otadatahead;
} Modlora_OTA_head;

typedef struct {
    uint8_t packnum;
    ModOTAbackdataFb otadatabackfb;
} Modlora_OTA_backFb;

typedef struct {
    double set_rtk_fixpos_param1;   // 大地坐标系下的纬度，单位度  double 占用8个字节
    double set_rtk_fixpos_param2;   // 大地坐标系下的经度，单位度
    double set_rtk_fixpos_param3;   // 大地坐标系下的椭球高，单位 m
} RTKbase_fixpos_data;

typedef struct {
    uint8_t fixstate; // 工作状态 7 为fix已成功
    uint8_t getsat;   // 搜星数  20以上可用
    uint8_t getscore; // 基站打分，动态获取数值
} RTKbase_workinfor;

typedef struct {
    uint8_t step;
    uint8_t progress;
} RTKbase_ota_progress;

typedef struct {
    uint16_t RTKlorabase_version;   // RTK基站版本号  （暂未定义）
    uint16_t RTKlorabase_ERRORcode; // RTK基站的错误信息  （暂未定义）
    char sn[16];                    // SN信息  16字节结构体
    char RTK_base_version[10];      // RTK基站模块版本号，连接基站后获取
    char RTK_mobile_version[10];    // RTK移动站模块版本号，初始化后获取
    uint8_t lora_mode;              // 0 未连接 1已连接 2 配对模式 3 工作模式  4异常断开
    uint8_t lora_channel;           // 默认lora通信信道
    uint8_t hopping_channel;        // 当前lora通信信道
    uint16_t lora_packover_age;     // lora传输系统认为的差分龄期，用来对比RTK 移动站的差分龄期
    uint16_t lora_getper20s;        // 最近的20s收到的数据包个数，通过包序号计算 不管任何协议
    uint16_t lora_lostper20s;       // 最近的20s丢失数据包个数，通过包序号计算 不管任何协议
    uint8_t lastgetRSSI;            // 最近数据包获取的RSSI  (信号强度)
    uint8_t lastgetSNR;             // 最近数据包获取的SNR (信噪比)
    RTKbase_fixpos_data fix_pos;
    RTKbase_workinfor work_info;
    RTKbase_ota_progress ota_progress;
} ModRtkDebugFb;

typedef struct {
    uint8_t status;  // 0,正常，1异常
} MainBoarCommunicationStatusFb;

typedef enum {
    RTK_IDLE = 0,     ///<   待机
    RTK_REINIT,       ///<  未初始化
    RTK_GETVER,       ///< 握手获取版本号
    RTK_CHECKCFG,     ///< 获取参数表 并校对
    RTK_VERSIONCFG,   ///< 根据版本号修改配置表
    RTK_SENDCFG,      ///< 配置参数
    RTK_CFGOK,        ///<  配置OK
    RTK_FIX_POS,      ///<  配置fix POS
    RTK_WAITWORK,     ///<  等待RTCM数据模式
    RTK_WORK,         ///<  工作模式
    RTK_ERROR,        ///<  错误模式

} RtkWorkStateType;
typedef struct {
    int16_t temp;

    int16_t acc_x;
    int16_t acc_y;
    int16_t acc_z;
} RTKbaseimuRawData_t;

typedef struct {
    RTKbaseimuRawData_t rawdata;
    float pitch;
    float roll;
} RTKbaseimu_SensorData;

typedef union {
    struct RTKbaseState_t {
        struct RTKbaseErrState_t {            // 低字节
            uint8_t RTKbaseErr_noRTK : 1;     ///< bit0 基站错误， 无RTK模块
            uint8_t RTKbaseErr_noIMU : 1;     ///< bit1 基站错误 无IMU 模块
            uint8_t RTKbaseErr_findmove : 1;  ///< bit2 基站提醒 发现移动
            uint8_t RTKbaseErr_findslope : 1; ///< bit3 基站提醒发现倾斜
            uint8_t none5 : 1;                ///< bit4 未使用
            uint8_t none6 : 1;                ///< bit5 未使用
            uint8_t none7 : 1;                ///< bit6 未使用
            uint8_t none8 : 1;                ///< bit7 未使用
        } err_state;

        struct RTKbaseWorkState_t {      // 高字节
            uint8_t RTKbaseScore : 1;    ///< bit8  基站打分
            uint8_t RTKbaseLowPower : 1; ///< bit9  基站低功耗
            uint8_t LORA_LowPower : 1;   ///< bit10 LORA低功率
            uint8_t none4 : 1;           ///< bit11 未使用
            uint8_t none5 : 1;           ///< bit12 未使用
            uint8_t none6 : 1;           ///< bit13 未使用
            uint8_t none7 : 1;           ///< bit14 未使用
            uint8_t none8 : 1;           ///< bit15 未使用
        } work_state;
    } state;
    uint16_t data;
} RTKbaseErrorStateType;

typedef enum {
    RTKBASE_MORD_RESET,         ///< 复位状态
    RTKBASE_MORD_MATCH,         ///< 配对模式
    RTKBASE_MORD_WAIT,          ///< 等待模式
    RTKBASE_MORD_IDLE,          ///< 空闲模式
    RTKBASE_MORD_OTA,           ///< OTA模式
    RTKBASE_MORD_WORKING,       ///< 工作模式 RTK 传输模式
    RTKBASE_MORD_FH,            ///< 跳频模式
    RTKBASE_MORD_FACTORYTEST,   ///< 工厂测试模式
    RTKBASE_MORD_WAIT_RESET,  ///< 等待绑定模式
} RTKbaseModeType;



typedef struct {
    RTKbaseErrorStateType cur_error_state;   // 当前错误码 及IMU 数据
    RTKbaseimu_SensorData imudata;
    uint16_t matchaddr;                   // lora 通信过滤地址
    uint8_t rtk_work_state;               // RTK模块的工作状态
    uint8_t rtk_base_work_mode;           // RTK基站的模式
    uint8_t cur_lora_channel;             // 当前lora通道  和前一版本的结构体保持一个位置
    uint8_t next_hf_lora_channel;         // 下一个跳频通道 0xFF无效
    uint16_t hf_timeout;                  // 跳频超时时间  ms记超时后跳频
    uint8_t rtkbase_infor[24];            // rtk基站的信息
    uint8_t rtkbase_inforcmd_str[6];      // rtk基站信息包字符串描述含义
    uint8_t RTKrebootinfor;               // 设备重启信息
    uint8_t boot_version;                 // 设备bootver
    uint16_t app_version;                 // 设备appver
    char sn[16];                          // SN信息  16字节结构体
} ModRTKbase_heartbeat_data_st;           // 每隔一次RTK 数据传输一次心跳数据

typedef struct {
    RTKbaseErrorStateType curErrorState;   // 当前错误码 及IMU 数据
    RTKbaseimu_SensorData imudata;
    uint8_t LORAcfg[10];      // RTK配置信息
    uint32_t code_uid_crc;    /**< 代码校验码 */
    uint16_t version;         /**< 软件版本号 */
    uint8_t hardware_version; /**< 硬件版本号 */
    uint32_t manufacture_date;
    uint32_t manufacture_time;
    int8_t sn[16];                    // SN信息
} ModRTKbase_old_heartbeat_data_st;   // 每隔一次RTK 数据传输一次心跳数据

typedef struct {
    uint16_t matchaddr;         // lora 通信过滤地址
    uint8_t lora_bak;           // 备用字节
    uint8_t rtk_base_work_mode; // RTK基站的模式
    uint8_t cur_lora_channel;   // 当前lora通道  和前一版本的结构体保持一个位置
    uint8_t bak[21];            // 备用数据
    uint16_t boot_version;      // 设备bootver
    uint16_t app_version;       // 设备appver
    char sn[16];                // SN信息  16字节结构体
} lorapair_data_st;

typedef struct {
    uint8_t LORAcfg[10];       // RTK配置信息
    uint32_t code_uid_crc;     /**< 代码校验码 */
    uint32_t version;          /**< 软件版本号 */
    uint32_t hardware_version; /**< 硬件版本号 */
    uint32_t manufacture_date;
    uint32_t manufacture_time;
    int8_t sn[16]; // SN信息
} old_lorapair_data_st;
typedef struct {
    uint8_t checkpacknum;                 // 校验包序号  ACK确认 需要和收到的发送报序号一致  主动发送的为00
    char checksn[16];                     // 校验设备SN， SN一致则认为命令有效  未配对则为0
    uint8_t lora_move_apply_cmd;          // 回传 命令字
    uint8_t lora_move_apply_cmd_data[20]; // 回传内容   // RTK GPS坐标 跳频需求
} rtkbase_Apply_data_st;

typedef struct {
    uint8_t checkpacknum;     // 校验包序号  ACK确认 需要和收到的发送报序号一致  主动发送的为00
    uint8_t aqc_list_cnt;     // 重传页码长度
    uint8_t aqc_list_buf[20]; // 重传页码内容 （最大20个）
} rtkbaseAqc_data_st;

typedef struct {
    uint8_t new_rf_ch;   // 目标跳频的新通道  0xFF无效
    uint16_t hf_timeout; // 跳频超时时间  ms记超时后跳频
} rtkbase_apply_HFRF_st;

typedef struct {
    uint8_t checkpacknum; // 校验包序号  ACK确认 需要和收到的发送报序号一致
} rtkbaseAck_data_st;

typedef struct {
    uint8_t self_power;    // 1.电源自锁 2.自锁释放
    uint8_t mode;          // 1.正常模式 2.低功耗模式
    int32_t wakeup_time;   // 唤醒时间，单位：s, -1表示不定时唤醒
} ModExtensionFb;
typedef ModExtensionFb ModExtensionCtl;

typedef struct {
    uint8_t power;   // 1.上电 2.掉电 3.重启
} ModRtkPowerCtl;
typedef struct {
    int16_t gyro_x;    ///< 	x轴角速度 [mrad/s]
    int16_t gyro_y;    ///< 	y轴角速度 [mrad/s]
    int16_t gyro_z;    ///< 	z轴角速度 [mrad/s]
    int16_t accel_x;   ///< 	x轴加速度 [1/2048 g]
    int16_t accel_y;   ///< 	y轴加速度 [1/2048 g]
    int16_t accel_z;   ///< 	z轴加速度 [1/2048 g]
} ModImuCtl;
typedef struct {
    uint32_t capacity;   // 电池容量
} ModBatCapacityCtl;

typedef struct {
    uint8_t cmd_id;          // 命令ID
    uint32_t LoRa_Freq;      // 中心频率
    uint16_t PreambleLength; // 前导码长度
    uint8_t BandWidth;       // 带宽：LORA_BW_500:6,LORA_BW_250:5,LORA_BW_125:4,LORA_BW_062:3,LORA_BW_041:10,LORA_BW_031:2,LORA_BW_020:9,LORA_BW_015:1,LORA_BW_010:8,LORA_BW_007:0,
    uint8_t SpreadingFactor; // 扩频因子，LORA_SF5 :0x05,LORA_SF6 :0x06,LORA_SF7 :0x07,LORA_SF8 :0x08,LORA_SF9 :0x09,LORA_SF10:0x0A,LORA_SF11:0x0B,LORA_SF12:0x0C,
    uint8_t CodingRate;      // 编码率，CR_4_5:0x01,CR_4_6:0x02,CR_4_7:0x03,CR_4_8:0x04
    int8_t PowerCfig;        // 模块功率，-3~22
    uint8_t HeaderType;      // 包头类型，0：显式包头，1：隐式包头
    uint8_t CrcMode;         // CRC校验，0：开启，1：关闭
    uint8_t InvertIQ;        // IQ信号格式，0：标准模式，1：反转模式；
    uint8_t PayloadLength;   // 数据包长度，用于隐式包头
} ModMobileLoraCtl;
//   三代 新增内容

    //  上行数据

    // 新增板子的系统配置块  周期上传 包含版本号,SN信息，用来获取识别 板子，OTA，等
    #define MOD_ID_BOARD_CHARGEBASE_VERINFO_FB 0x10   // 充电桩数据模块 [ModBoardChargeBaseVerInfoFb]

    #define MOD_ID_BOARD_MAIN_VERINFO_FB      0X66   // 主板系统配置信息模块(副MCU)[ModBoardMainVerInfoFb]
    #define MOD_ID_BOARD_CUTTER_VERINFO_FB    0X67   // 刀盘板系统配置信息模块(副MCU)[ModBoardCutterVerInfoFb]
    #define MOD_ID_BOARD_UI_VERINFO_FB        0x68   // UI板系统配置信息模块[ModBoardUiVerInfoFb]
    #define MOD_ID_BOARD_COLLECTOR_VERINFO_FB 0x69   // 集草框系统配置信息模块[ModBoardCollectorVerInfoFb]

    // 新增各个板子的运行状态信息
    #define MOD_ID_BOARD_CUTTER_SYSSTATE_FB    0X6A   // 刀盘板运行状态信息模块[ModBoardCutterSysStateInfoFb]
    #define MOD_ID_BOARD_UI_SYSSTATE_FB        0X6B   // UI板运行状态信息模块[ModBoardUiSysStateInfoFb]
    #define MOD_ID_BOARD_COLLECTOR_SYSSTATE_FB 0X6C   // 集草框运行状态信息模块[ModBoardCollectorSysStateInfoFb]

    // 功能单元
    #define MOD_ID_GRASSCOLLECTION_HALL_FB 0X6D   // 集草框到位hall [ModGrassCollectionHallFb]

	#define MOD_ID_BOARD_UI_SPINKEY_FB 0X6E   //旋转按键模块[ModBoardUiSpinKeyFb]
    #define MOD_ID_BOARD_UI_KEY_FB 	0X73   	//UI板的按键模块[ModUIKeyFb]
    #define MOD_ID_POWER_KEY_FB   0X74 	 	//主板的电源按键模块[ModPowerKeyFb]
    



    // 外扩模块参数获取函数
    #define MOD_ID_EXTERNPARAM_GET_FB 0X6F   // 外扩模块参数获取 [ModExternParamGetFb]
    
    
    #define MOD_ID_MOTOR_CUTTER_A_FB    0X70   // 刀盘板A运行信息 [ModMotorCutterAFb]
    #define MOD_ID_MOTOR_CUTTER_B_FB    0X71   // 刀盘板B运行信息 [ModMotorCutterBFb]
    

	#define MOD_ID_CHARGEIC_FB 0X72   // 充电IC调试信息[ModChargeIcInfFb]

	
// 最大  0x7F

    // 下行控制
    #define MOD_ID_CHARGEBASE_SEND_TARGET_CTL 0x86   // 充电桩控制指令 [ModChargeBaseSendtagetCtl] (充电桩配置模块)

    #define MOD_ID_BOARD_UI_CTL        0xAA   // UI板控制指令 [ModBoardUISendtagetCtl]
  
	#define MOD_ID_BOARD_COLLECTOR_CTL 0xAB   // 集草框板控制指令 [ModBoardCollectorSendtagetCtl]

	#define MOD_ID_BOARD_EXTERNPARAM_CTL 0xAC   // 板子配置 指令 [ModBoardExternParamCtl]

// 最大 0xFF

// 主板变更 =======================================================================================
// 版本信息块
typedef struct {
    uint32_t app_version;   ///<  大版本.发行版本.测试版本.用户定制版本
                            ///<  之前的U16版本号，会导致无法区分客户版本及用户定制版本。
    uint8_t boot_version;   ///<  boot的版本号
    char dev_sn[16];        ///<  SN 硬件版本号在这里面 生产信息批次都在这里
    uint8_t reserved[8];    ///< 备用数据
} ModBoardMainVerInfoFb;   ///< 主板配置信息模块

// 增加充电IC信息 
// 充电IC 信息 
typedef struct {
    uint16_t vbus;
    uint16_t ibus;
    uint16_t vbat;
    uint16_t ibat;
    uint16_t ntc;
    uint8_t  chip_id;
    uint8_t  chip_en;
    uint8_t  chip_pstop;
    uint8_t  i2c_status;
    uint8_t  chip_status0;
    uint8_t  chip_status1;
} ChargeIcInfo;

typedef struct {
    ChargeIcInfo IC_A;    /* 芯片A */
	ChargeIcInfo IC_B;    /* 芯片B */
	ChargeIcInfo IC_C;    /* 芯片C */
} ModChargeIcInfFb;

typedef struct {
	uint8_t power_key;    ///< 启动（电源）按键，1为触发按下，0为没有按下
} ModPowerKeyFb;

// 刀盘板变更内容  


// 副MCU  ========================================================================================
// 系统信息块
typedef struct {
    uint32_t app_version;     ///<  大版本.发行版本.测试版本.用户定制版本
                              ///<  之前的U16版本号，会导致无法区分客户版本及用户定制版本。
    uint8_t boot_version;     ///<  boot的版本号
    char dev_sn[16];          ///<  SN 硬件版本号在这里面 生产信息批次都在这里
    uint8_t reserved[8];      ///< 备用数据
} ModBoardCutterVerInfoFb;   ///< 刀盘板配置信息模块

// 上传副MCU 信息
typedef struct {
    uint8_t state;              // 0：未存在，1：純在集草框，2：存在挡草板
    uint8_t lift_hall_state;    // 0：未触发，1：触发
    uint8_t right_hall_state;   // 0：未触发，1：触发
} ModGrassCollectionHallFb;     // 主板副MCU检测

// 充电桩 =========================================================================================

// 信息数据包
// 上行
typedef struct {
    uint32_t app_version;         ///<  大版本.发行版本.测试版本.用户定制版本
                                  ///<  之前的U16版本号，会导致无法区分客户版本及用户定制版本。
    uint8_t boot_version;         ///<  boot的版本号
    char dev_sn[16];              ///<  SN 硬件版本号在这里面 生产信息批次都在这里
    uint16_t pack_num;            ///< 充电桩的包序号 通信用
    uint8_t cur_sys_state;        // 当前系统状态机状态
    uint16_t cur_sys_errorcode;   // 当前系统状态错误码
    uint32_t mcu_systick;         ///< 充电桩MCU tick ms
    uint8_t reserved[16];         ///< 备用数据
} ModBoardChargeBaseVerInfoFb;    ///< 充电桩模块 信息

// 下行
typedef struct {
    uint32_t chargebase;       ///<  充电桩控制编码 0x123456 为通信
    uint8_t basetaget_ID;      ///<  充电桩配置ID  0 通信握手 1 重启 2 FUN1 3 FUN2
    uint16_t pack_num;         ///< 发送包序号
    uint16_t tagetdata[4];     ///<  基站配置值 (最多支持4个)
} ModChargeBaseSendtagetCtl;   // 主板对充电板控制

//  UI板 增加 ========================================================================================
// 上行
// 系统配置结构体 慢包
typedef struct {
    uint32_t app_version;      ///<  大版本.发行版本.测试版本.用户定制版本
                               ///<  之前的U16版本号，会导致无法区分客户版本及用户定制版本。
    uint8_t boot_version;      ///<  boot的版本号
    char dev_sn[16];           ///<  SN 硬件版本号在这里面 生产信息批次都在这里
    uint8_t ui_show_style;     // UI风格 比如色彩对比 0 正常  1 高反差
    uint8_t ui_lcd_light100;   // 亮度百分比    0-100
    uint8_t ui_language;       // 当前配置语言类型  0-11种语言 0 默认英文
    uint8_t reserved[4];       ///< 备用数据
} ModBoardUiVerInfoFb;       ///< UI板模块 信息

// UI板系统信息结构体 快包
typedef struct {
    uint32_t Lora_Freq;             // 中心频率上传
    uint32_t systick_time;          // 系统tick

    uint16_t cur_sys_errorcode;     // 当前系统状态错误码
    uint16_t loraCfgPackCode;       // lora配置的串号  只要串号对，就证明配置OK
    uint16_t cur_UIShowFunCode;     // 当前UI显示的界面函数编号  只要UI显示号
    uint16_t cur_UIShowPackCode;    // 当前UI显示的包序号  只要包序号一致，就证明显示已刷新OK

    uint8_t cur_sys_state;          // 当前系统状态机状态
    uint8_t reserved[16];           ///< 备用数据
} ModBoardUiSysStateInfoFb;


// UI板功能mod
typedef struct {
    float angle_step;           // 单次旋转角度（正值顺时针，负值逆时针），单位：度
    float current_angle;        // 当前绝对角度（俯视正向上为0°，顺时针增加），单位：度
    float flux;                 // 磁场磁通量绝对值（单位：μT）
    uint32_t sys_timestamp;     // 时间戳
    uint8_t button_pressed;     // 按钮按下状态（1为按下，0为没有按下）
    uint8_t rotation_updated;   // 连续旋转标志（1为正在连续旋转，超过1s停止旋转则为0）

    enum ChipState {
        CHIP_IDLE           = 0x00,   // 空闲（未测量）
        CHIP_ERROR          = 0x01,   // 错误状态
        CHIP_MEASURE_CIR    = 0x02,   // 连续测量模式
        CHIP_MEASURE_SINGLE = 0x03,   // 单次测量模式
        CHIP_RESTART        = 0x04    // 重启
    } chip_state;                     // 当前芯片状态
} ModBoardUiSpinKeyFb;

typedef struct {
    uint8_t mow_key;    	///< 割草按键，1为触发按下，0为没有按下
    uint8_t back_key;   	///< 返回按键，1为触发按下，0为没有按下
    uint8_t home_key;   	///< 回充按键，1为触发按下，0为没有按下
	uint8_t spinkey_level;	///< 旋转按钮，当前按钮指向的档位
	uint8_t spinkey_press;	///< 旋转按钮下压按键，1为触发按下，0为没有按下
} ModUIKeyFb;

// 下行 控制模块

    #define BOARD_UI_CMD_ID_SET_LORA  1   // 配置lora模块
    #define BOARD_UI_CMD_ID_SET_UIFUN 2   // 配置UI显示内容

typedef struct {
    uint8_t cmd_id;            // 命令ID
    uint32_t LoRa_Freq;        // 中心频率
    uint16_t PreambleLength;   // 前导码长度
    uint8_t BandWidth;   // 带宽：LORA_BW_500:6,LORA_BW_250:5,LORA_BW_125:4,LORA_BW_062:3,LORA_BW_041:10,LORA_BW_031:2,LORA_BW_020:9,LORA_BW_015:1,LORA_BW_010:8,LORA_BW_007:0,
    uint8_t SpreadingFactor;    // 扩频因子，LORA_SF5 :0x05,LORA_SF6 :0x06,LORA_SF7 :0x07,LORA_SF8 :0x08,LORA_SF9
                                // :0x09,LORA_SF10:0x0A,LORA_SF11:0x0B,LORA_SF12:0x0C,
    uint8_t CodingRate;         // 编码率，CR_4_5:0x01,CR_4_6:0x02,CR_4_7:0x03,CR_4_8:0x04
    int8_t PowerCfig;           // 模块功率，-3~22
    uint8_t HeaderType;         // 包头类型，0：显式包头，1：隐式包头
    uint8_t CrcMode;            // CRC校验，0：开启，1：关闭
    uint8_t InvertIQ;           // IQ信号格式，0：标准模式，1：反转模式；
    uint8_t PayloadLength;      // 数据包长度，用于隐式包头
    uint16_t loraCfgPackCode;   // lora配置的串号
} UIboardcmd_setlora;

// LCD字体显示参数
typedef struct {
    uint16_t x;
    uint16_t y;
    uint32_t text_color;  // 字体颜色
    uint32_t bg_color;
    uint16_t str_len;     // 字符串实际长度
	uint16_t language;   
    char text[20];        // 字符串内容
} FontDisplayParams;

//控件ID枚举
typedef enum {
    FONT 	= 0,    ///< 文字
    COLOR,     		///< 颜色
    IMAGE,   		///< 图片
    MENU,      		///< 菜单
    FUNCTION,    	///< 功能
    FUNCTION_TEXT,  ///< 功能文本
} LcdCtrlType;

// 完整mod下行数据包
typedef struct {
	uint16_t ctrl_id;		// 控件ID：0x01=文字, 0x02=颜色, 0x03=图片，0x04=直接显示菜单，0x05=直接显示功能
	uint16_t color_id;  	// 显示颜色编号
	uint16_t image_id;  	// 显示图片编号
	uint16_t menu_id;    	// 显示菜单界面编号
	uint16_t function_id; 	// 显示功能界面编号
	char 	 fun_text[10]; 	// 显示功能界面文本 	
	FontDisplayParams font; // 显示文字
	
} ModBoardUISendtagetCtl;

// 外挂模块  ================================================================================

// 外挂功能ID
typedef enum {
    GRASS_EXTENSION_FUN_NONE = 0,     ///< 无外扩模块
    GRASS_EXTENSION_FUN_COLLECTOR,    ///< 集草框
    GRASS_EXTENSION_FUN_BLOCKER,      ///< 挡草板
    GRASS_EXTENSION_FUN_EDGECUTTER,   ///< 打边模块
    GRASS_EXTENSION_FUN_MANURE,       ///< 施肥模块

} GRASS_EXTENSION_FUN_TYPE;

//  ==========================================================================
// 上行

// 集草框信息结构体
typedef struct {
    uint32_t app_version;     ///<  大版本.发行版本.测试版本.用户定制版本
                              ///<  之前的U16版本号，会导致无法区分客户版本及用户定制版本。
    uint8_t boot_version;     ///<  boot的版本号
    char dev_sn[16];          ///<  SN 硬件版本号在这里面 生产信息批次都在这里
    uint8_t curboard_FunID;   //  每个板子根据板子的不同功能，上传对应的FUNID  GRASS_EXTENSION_FUN_COLLECTOR

    int16_t microwave_radar_thres;     // 微波雷達閾值
    int16_t microwave_radar_val;       // 微波雷達當前值
    uint16_t protect_curr_thres;       // 倒草电机堵转保护电流阈值
    uint8_t pwm_set;                   // 上层设置的PWM
    uint16_t protect_curr_thres_set;   // 上层设置的保护阈值

} ModBoardCollectorVerInfoFb;   ///< 集草框的设备信息
typedef struct {
    uint8_t cur_sys_state;      // 当前系统状态机状态
    uint16_t cur_sys_errorcode; // 当前系统状态错误码

} ModBoardCutterSysStateInfoFb; // 刀盘板运行状态信息模块

typedef struct {
    uint8_t cur_sys_state;        // 当前系统状态机状态
    uint16_t cur_sys_errorcode;   // 当前系统状态错误码
    uint8_t curboard_FunID;       //  每个板子根据板子的不同功能，上传对应的FUNID  GRASS_EXTENSION_FUN_COLLECTOR
    uint32_t mcu_systick;         // 系统mcu的时钟

    int8_t pour_grass_run_state;      // 0停止，1，集草框已復位，2、正在擡升.3、擡升完成，4、正在下降
    int8_t pour_grass_err_state;      // 0正常，1倒草电机堵转，2倒草电机打滑脱齿
    int16_t pour_motor_curr;          // 当前电流(正值为擡升，负值为降草)
    int16_t pour_motor_pwm;           // 当前PWM(正值为擡升，负值为降草)
    uint8_t Hall_bottom_state;        // 底部霍尔状态
    uint8_t Hall_top_state;           // 顶部霍尔状态
    int16_t pour_grass_weight;        // 集草框实时重量
    int16_t last_pour_grass_weight;   // 集草框上次重量
    uint8_t microwave_radar_state;    // 微波雷达状态
    int16_t microwave_radar_thres;    // 微波雷達閾值
    int16_t microwave_radar_val;      // 微波雷達當前值
    uint16_t protect_curr_thres;      // 倒草电机堵转保护电流阈值

} ModBoardCollectorSysStateInfoFb;   // 上行 运行状态信息

// 下行

typedef struct {
    int8_t sendcmd;   // 0：不控制，1：上升倒草，-1：下降复位
    uint8_t pwm_set;   // 设置PWM；0，不设置，1，设置为自动控制，10~100，设置固定值控制。其他值不响应
    uint16_t protect_curr_thres_set;
    // 倒草电机堵转保护电流设置mA,0为不修改，1为自动检测，（500~10000）为设定固定值，其他值不响应
    uint8_t reserved[4];           ///< 备用
} ModBoardCollectorSendtagetCtl;   // 集草框控制mod

//=================================================================================================
// 上位机算法板、配置单片机 参数配置 统一接口

// 下行  MOD_ID_PARAM_CTL  上位机下发参数 定义及解析规则
// 上行  MOD_ID_MODPARAM_FB                    0x61   // 模块参数上行 用来查看 底盘对应模块的 参数配置 [ModparamCtlFb]

/*
格式  ModparamCtlFb

*/
typedef struct {
    uint8_t r_w_tw;       // 0 读参数 1 写测试参数  2 写参数配置
    uint8_t mod_id;       // 操作模块
    uint16_t param[10];   // 最大支持读写10个参数 固定长度
} ModparamCtlFb;

// 读写定义
    #define PARAM_CTL_WR_R  0   // 读取参数列表
    #define PARAM_CTL_WR_TW 1   // 写参数环境变量 测试用
    #define PARAM_CTL_WR_W  2   // 写参数配置
                                // 参数模块
    #define PARAM_CTL_MOD_ID_ONOFF      0
    #define PARAM_CTL_MOD_ID_INPIN      1
    #define PARAM_CTL_MOD_ID_CHARGE     2
    #define PARAM_CTL_MOD_ID_RTC        3
    #define PARAM_CTL_MOD_ID_ERRORCODE  4
    #define PARAM_CTL_MOD_ID_WIREPATROL 5
    #define PARAM_CTL_MOD_ID_RAINCONFIG 6

    #define PARAM_CTL_SYS_ID_SN                  20   // 获取SN
    #define PARAM_CTL_SYS_ID_VERSION             21   // 获取版本号
    #define PARAM_CTL_SYS_ID_EVENTTEST           23   // 发消息测试
    #define PARAM_CTL_SYS_ID_WIFISEND_PERCNT     24   // WIFI 上传筛选比例 1 全量，10分之一
    #define PARAM_CTL_SYS_ID_WATER_MARK          25   // 水线log使能
    #define PARAM_CTL_SYS_ID_UIBOARD_SN          26
    #define PARAM_CTL_SYS_ID_MAINBOARD_SN        27
    #define PARAM_CTL_SYS_ID_BASEBOARD_SN        28
    #define PARAM_CTL_SYS_ID_POSBOARD_SN         29
    #define PARAM_CTL_SYS_ID_POSBACKBOARD_SN     30
    #define PARAM_CTL_SYS_ID_GETMAINBOARD_BAKDAT 31   // 获取主板BAKDAT 备份寄存器的值
    #define PARAM_CTL_SYS_ID_MACHINE_SN          32
    #define PARAM_CTL_SYS_ID_CHARGE_I_LEVEL      33

// UI板配置
    #define PARAM_CTL_UIBOARD_PARAM 40   //  UI板

// 集草框配置
    #define PARAM_CTL_COLLECTOR_PARAM 41   //集草框参数设置 

// UI板 配置参数表
typedef struct {
    uint16_t ui_show_style;     // UI风格 比如色彩对比 0 正常  1 高反差
    uint16_t ui_lcd_light100;   // 亮度百分比    0-100
    uint16_t ui_language;       // 当前配置语言类型  0-11种语言 0 默认英文
} UIBoard_ParamSet;

// 集草框配置参数表
typedef struct {
    uint16_t Collector_pwm_flash_set;
    // 设置PWM并写入flash；0，不设置，1，设置为自动控制，10~100，设置固定值控制。其他值不响应
    uint16_t Collector_protect_curr_thres_flash_set;
    // 倒草电机堵转保护电流设置,并写入flash,mA,0为不修改，1为自动检测，（500~10000）为设定固定值，其他值不响应
} CollectorBoard_ParamSet;

// ============================================

    // 协议命令
    #define OTA_CMD_APPLY           0x01   // 设备OTA申请
    #define OTA_CMD_ERASE           0x02   // 设备OTA擦除命令
    #define OTA_CMD_GET_ERASEWORK   0x03   // 设备OTA查询擦除进度命令
    #define OTA_CMD_WRITE_DATA      0x04   // 设备OTA写文件命令
    #define OTA_CMD_GET_CHECK       0x05   // 设备OTA文件校验命令
    #define OTA_CMD_RESET           0x06   // 设备OTA升级重启命令
    #define OTA_CMD_QUERY_VERSION   0x07   // 设备OTA查询版本号
    #define OTA_CMD_GET_BOOTVERSION 0x08   // 设备OTA查询boot版本号






// RTK传输lora协议

    #define RTK_LORA_CMD_NONE          0   // 无
    #define RTK_LORA_CMD_SENDBASE_DATA 1   // 基站发出RTK数据
    #define RTK_LORA_CMD_NONE2         2   // 无
    #define RTK_LORA_CMD_SENDLORAPAIR  3   // 基站发起配对命令
    #define RTK_LORA_CMD_SENDHEARTBEAT 4   // 基站发出的心跳握手命令

    #define RTK_LORA_CMD_APPLY_HF_RF             5   // 配置 RTK基站 跳频
    #define RTK_LORA_CMD_APPLY_GPS_POS_SET       6   // 配置 RTK基站 RTK坐标，直接出RCTM数据  rtkbase_apply_RTKGPS_data_st
    #define RTK_LORA_CMD_APPLY_OTA_GOWAIT        7    // 配置 RTK基站 进入OTA模式等待继续OTA   无数据
    #define RTK_LORA_CMD_APPLY_START_RTKMODE     8    // 配置 RTK基站 进入RTK 工作模式
    #define RTK_LORA_CMD_APPLY_FACTORY_TEST      9    // 配置 RTK基站 进入RTK基站测试模式 测试一项功能
#define RTK_LORA_CMD_APPLY_MOWER_ADDR     10 // 配置 RTK基站的绑定机器地址
    #define RTK_LORA_CMD_APPLY_RTKDFU_READ       11   // 读取RTK固件信息块
    #define RTK_LORA_CMD_APPLY_RTKDFU_WRITE      12   // 写入RTK固件缓冲区
    #define RTK_LORA_CMD_APPLY_RTKDFU_CHECK      13   // 校验RTK固件缓冲区完整性
    #define RTK_LORA_CMD_APPLY_RTKDFU_UPDATA     14   // RTK固件升级启动
#define RTK_LORA_CMD_APPLY_BASEDFU_UPDATA 15 // RTK基站OTA新指令
#define RTK_LORA_CMD_APPLY_RESET_STATE    16 // 复位RTK基站状态
#define RTK_LORA_CMD_APPLY_SET_STATE      17 // 置位RTK基站状态

    #pragma pack(pop)   // 取消1字节对齐，恢复为默认4字节对齐

#endif

/**
 * @}
 */
