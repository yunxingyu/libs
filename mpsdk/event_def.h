
#pragma once

/**
 * @brief 添加事件按照"EVENT_ID,  
 * // 注释”格式，不要在注释中写入以“EV_”开头的字符串
 */

typedef enum {
    EV_NULL = 0,                               // 空白事件

    // ================================ INFO EVENTS ===========================================
    EV_INFO_EVENT_START = 1000,
    EV_BROADCAST,                              // 广播事件
    EV_POWR_ON,                                // 上电开机
    EV_USER_SHUTDOWN,                          // 用户关机
    EV_SYSTEM_SHUTDOWN,                        // 系统主动关机
    EV_LOW_BAT_POWEROFF,                       // 电量过低，自动关机
    EV_EXIT_DORMANT,                           // 机器休眠唤醒
    EV_IDLE_TIMEOUT_10MIN,                     // 待机超时10分钟
    EV_SLEEP_TIMEOUT_1HOUR,                    // 睡眠超时1小时
    EV_PAUSE_TIMEOUT_10MIN,                    // 暂停超时10分钟
    EV_FACTORY_RESET_START,                    // 开始恢复出厂设置
    EV_FACTORY_RESET_SUCCESS,                  // 恢复出厂设置成功
    EV_FACTORY_RESET_FAIL,                     // 恢复出厂设置失败
    EV_REBOOT,                                 // 重启设备
    EV_FIND_ROBOT,                             // 查找机器人
    EV_FIND_ROBOT_SUCCESS,                     // 查找机器人成功
    EV_FIND_ROBOT_FAIL,                        // 查找机器人失败
    EV_ENTER_SILENT_MODE,                      // 进入勿扰模式
    EV_EXIT_SILENT_MODE,                       // 退出勿扰模式
    EV_FACTORYTEST,                            // 工厂测试
    EV_FACTORY_ENTER,                          // 进入工厂模式
    EV_FACTORY_EXIT,                           // 退出工厂模式
    EV_FACTORY_SN,                             // 工厂模式写SN
    EV_NETWORK_CONNECTED,                      // 上位机已连接
    EV_NETWORK_DISCONNECTED,                   // 上位机已断开
    EV_LOG,                                    // 日志消息
    EV_SAVE_EVENT_STATISTIC,                   // 保存事件统计信息
    EV_SAVE_CONFIG_TO_NVS,                     // 保存配置到FLASH
    EV_INDOOR_MODE_ENTER,                      // 进入室内测试模式
    EV_INDOOR_MODE_EXIT,                       // 退出室内测试模式
    EV_MAINTENANCE_ENTER,                      // 进入维修模式
    EV_MAINTENANCE_EXIT,                       // 退出维修模式
    EV_MAINTENANCE_CHECK,                      // 维修自检指令
    EV_MAINTENANCE_CHECK_STATE,                // 维修自检状态

    EV_WEBOTS_MODE_ENTER,                      // 进入Webots仿真模式
    EV_WEBOTS_MODE_EXIT,                       // 退出Webots仿真模式



    // carrier
    EV_CARRIER_EVENT_START = 1100,
    EV_CARRIER_CTRL_MOD,                       // 底盘控制事件(mod数据)
    EV_CARRIER_CTRL_DATA,                      // 底盘控制事件(透传数据)
    EV_EXTENSION_BOARD_CTRL,                   // 拓展板控制事件(mod数据)
    EV_LORA_PATTERN_MODE,                      // lora 设置一般模式
    EV_LORA_CONFIGURE_MODE,                    // lora 设置配置模式
    EV_LORA_PAIR_SUCCESS,                      // lora 配对成功
    EV_LORA_PAIR_FAIL,                         // lora 配对失败
    EV_RAIN,                                   // 感应到开始下雨
    EV_RAIN_END,                               // 感应到雨停了
    EV_FILL_LIGHT_CTRL,                        // 补光灯控制
    EV_WIPERS_CTRL,                            // 雨刮控制
    EV_ANTI_LOSS_MODE_ON,                      // 打开防丢模式
    EV_ANTI_LOSS_MODE_OFF,                     // 关闭防丢模式
    EV_RTK_POWER_CTL,                          // RTK电源控制
    EV_RTK_FACTORY_CTL,                        // RTK工厂数据控制
    EV_RTK_MODULE_CLOD_START,                  // RTK模块冷启动
    EV_RTK_MODULE_CONFIG_CMD,                  // RTK模块配置命令
    EV_LORA_HOPPING_CTRL,                      // lora跳频控制
    EV_MOWPACK_CONFIG_SET,                     // mowpack参数设置
    EV_MOWPACK_CONFIG_GET,                     // mowpack参数获取
    EV_SHORT_ROCEVER,                          // 短抬起恢复
    EV_BAT_CHARGE_TEMP_LOW,                    // 电池充电低温异常
    EV_BAT_CHARGE_TEMP_HIGH,                   // 电池充电高温异常
    EV_CARRIER_CHARGE_CTRL_MOD,                // 充电桩控制事件(mod数据)
    EV_UI_BOARD_CTRL_MOD,                      // UI板Mod控制
    EV_CUTTER_BOARD_CTRL_MOD,                  // 刀盘板Mod控制
    EV_COLLECTOR_BOARD_CTRL_MOD,               // 集草框板Mod控制
    EV_SHUTDOWN,                               // 关机事件
    EV_UPDATE_LIDAR_FIRMWARE,                  // 雷达固件升级
    EV_LIDAR_FIRMWARE_UPGRADE_SUCCESS,         // 雷达固件升级成功
    EV_LIDAR_FIRMWARE_UPGRADE_FAIL,            // 雷达固件升级失败
    EV_CTRL_LEFT_STEER_PCBA_FACTORY,           // 左轮舵机校准事件
    EV_CTRL_RIGHT_STEER_PCBA_FACTORY,          // 左轮舵机校准事件
    EV_CTRL_LEFT_STEER_CONTRL_FACTORY,         // 左轮舵机单独控制事件
    EV_CTRL_RIGHT_STEER_CONTRL_FACTORY,        // 右轮舵机单独控制事件
    EV_IR_THERMAL_CAL_REQUEST,                 // 红外热成像缺校准镜像，请求外围板下发 0x88
    EV_CTRL_EDGE_MODULE_FACTORY,               // 打边模组组件产测事件(标定写入/读取, 0x063)
    EV_CTRL_EDGE_LED_FACTORY,                  // 打边灯光产测控制事件(0x02D, 无回复)
    EV_CTRL_PERIPHERAL_THERMAL_CAL,            // 外设板热标定产测事件(写入/查询, 0xE1)
    EV_PERIPHERAL_THERMAL_CAL_FB,              // 外设板热标定回执事件(0x93 ModThermalCalFb, carrier→factory)
    EV_CTRL_EDGE_LED,                         // 打边灯光运行时控制事件(0x02D, 无回复，载荷 CanCtrlEdgeBoardLed)
    EV_LBAND_FACTORY_CTL,                      // L-BAND产测开始/停止 [ModLbandFactoryCtl]
    EV_LBAND_FACTORY_RESULT,                   // L-BAND产测结果 [ModLbandFactoryResult]

    // ui
    EV_UI_EVENT_START = 1200,
    EV_UI_START,                               // UI节点启动
    EV_ENTER_PIN,                              // 输入PIN码
    EV_PIN_RESET,                              // 重置PIN码
    EV_PIN_RESET_FAIR,                         // 重置PIN码失败
    EV_DISPLAY_OFF,                            // 面板灯关闭
    EV_DISPLAY_ON,                             // 面板灯开启
    EV_HOME_KEY_PRESS,                         // HOME键按下
    EV_MOW_KEY_PRESS,                          // MOW键按下
    EV_STOP_KEY_PRESS,                         // STOP键按下
    EV_ONOFF_KEY_PRESS,                        // ON/OFF键按下
    EV_ONOFF_KEY_LONG_PRESS,                   // ON/OFF键长按
    EV_HOME_MOW_KEY_LONG_PRESS,                // HOME与MOW键同时长按
    EV_HOME_ONOFF_KEY_PRESS,                   // HOME+ONOFF键按下
    EV_MOW_ONOFF_KEY_PRESS,                    // MOW+ONOFF键按下
    EV_HOME_KEY_LONG_PRESS,                    // HOME键长按5秒
    EV_MOW_KEY_LONG_PRESS,                     // MOW键长按5秒
    EV_ENTER_CEC_MODE,                         // 进入CEC模式
    EV_NOINPUT_TIMEOUT_5MIN,                   // 机器无按键或app指令输入后10min
    EV_LCD_FLUSH,                              // 显示并刷新LCD屏幕一次
    EV_UI_SCREEN_CTL,                          // 驱动数码管显示
    EV_UI_SCREEN_ERROR_CLEAR,                  // 屏显错误清除
    EV_UI_CUTTER_DONE,                         // 刀盘高度调整
    EV_HOME_KEY_LONG_PRESS_3S,                 // HOME键长按3秒
    EV_MUSIC_ON,                               // 打开语音
    EV_MUSIC_OFF,                              // 关闭语音
    EV_VOLUME_CTRL,                            // 音量控制
    EV_BATTERY_POWER_CHANGE,                   // 电池电量变化
    EV_BATTERY_CHARGING,                       // 电池充电中
    EV_BATTERY_FULL,                           // 电池充满
    EV_BATTERY_MORE_80P,                       // 电池电量大于80%
    EV_BATTERY_LESS_15P,                       // 电池电量小于等于15%
    EV_BATTERY_LESS_5P,                        // 电池电量小于等于5%
    EV_BATTERY_LOW,                            // 电池电量低
    EV_BATTERY_EMPTY,                          // 电池电量空
    EV_KEY_POINT_MOW_START,                    // 当前定点割草按键事件
    EV_CHILD_LOCK_CHANGE,                      // 童锁状态变化(短按home+长按mow3s切换)，data为1字节：0-解除童锁，1-开启童锁
    EV_PERSON_ALERT_ON,                        // 打边人检告警进入：喇叭提示一次 + 氛围灯红 + 打边灯红（整个告警周期仅一次）
    EV_PERSON_ALERT_OFF,                       // 打边人检告警解除：氛围灯回落基色、打边灯回绿

    // iot
    EV_IOT_EVENT_START = 1300,
    EV_WIFI_CONFIG_RESET,                      // 重置WiFi
    EV_WIFI_STA_CONNECTED_SUCCESS,             // WIFI 连接路由器成功
    EV_WIFI_STA_CONNECTING,                    // WIFI 连接路由器中
    EV_WIFI_STA_CONNECTED_FAIL,                // WIFI 连接路由器失败
    EV_WIFI_STA_DISCONNECTED,                  // WIFI 路由器连接断开
    EV_WIFI_AP_CREATE_SUCCESS,                 // WIFI AP设置成功
    EV_WIFI_CONFIG_SUCCESS,                    // 配网成功
    EV_WIFI_CONFIG_BEGIN,                      // 配网时APP给机器下发参数
    EV_BT_CONNECTED,                           // 蓝牙已连接
    EV_BT_CONNECTING,                          // 蓝牙连接中
    EV_BT_DISCONNECTED,                        // 蓝牙已断开
    EV_BT_DISTRIBUTION_NETWORK,                // 蓝牙请求配网
    EV_BT_USER_ID,                             // 蓝牙用户ID
    EV_BT_USER_DATA,                           // 蓝牙配网传递用户数据
    EV_TIMER_NET_TIME_UPDATE,                  // 网络时间更新
    EV_AWS_IOT_CONNECT_SUCCEED,                // aws-iot服务器连接成功
    EV_AWS_IOT_CONNECT_FAIL,                   // aws-iot服务器连接失败
    EV_AWS_IOT_PUBLISH_TIMEOUT,                // aws-iot服务器数据推送超时
    EV_4G_CONNECTED,                           // 4G已连接
    EV_4G_DISCONNECTED,                        // 4G已断开
    EV_4G_CONNECTING,                          // 4G连接中
    EV_GPS_CONNECTED,                          // GPS已连接
    EV_GPS_CONNECTING,                         // GPS连接中
    EV_GPS_DISCONNECTED,                       // GPS已断开
    EV_IOT_START,                              // iot起来事件
    EV_RTK_BASE_INPUT_CHANNEL_CTRL,            // RTK基站输入通道控制, [RTKBaseState],fusionP-->carrier
    EV_RTK_MODULE_FRAME_REQUEST,               // RTK模块融合坐标请求
    EV_RTK_MODULE_FRAME_RESPONSE,              // RTK模块融合坐标响应
    EV_RTK_MODULE_FRAME_SET,                   // RTK模块融合坐标设置
    EV_RTK_MODULE_FRAME_CLEAR,                 // RTK模块融合坐标清除
    EV_NRTK_INPUT_TYPE_CTRL,                   // NRTK输入类型控制
    EV_NRTK_CONTROL_CTRL,                      // NRTK坐标系切换控制, [int rtkbaseframe], fusionP-->base
    EV_NRTK_ON_OFF,                            // NRTK开关控制 [bool], fusionP-->carrier/app, 默认开启

    // data_update
    EV_DATA_EVENT_START = 1400,
    EV_MODS_DATA_UPLOAD,                       // 上传mod数据
    EV_MAP_DATA_UPLOAD,                        // 上传地图数据
    EV_PATH_DATA_UPLOAD,                       // 上传路径数据
    EV_POSE3D_DATA_UPLOAD,                     // 上传姿态数据
    EV_HOST_CTRL_MOD,                          // 主机下发控制MOD
    EV_CLOCK_UPDATA,                           // 时钟显示更新
    EV_LOCATION_POSE_UPDATA,                   // 位置信息更新
    EV_LOCATION_PATH_UPDATA,                   // 路径信息更新
    EV_MS_UPDATA,                              // 主机状态更新
    EV_MAP_IOT_UPLOAD,                         // 地图数据IOT更新
    EV_BASE_INFO_UPLOAD,                       // 基站数据更新消息
    EV_LINE_LIDAR_DATA_UPLOAD,                 // 线激光数据更新
    EV_BREAKPOINT_POS_DATA_UPLOAD,             // 断点数据更新（断点坐标）
    EV_PARAM_CTL,                              // 参数控制
    EV_CUTTER_DOWN,                            // 刀盘下降提醒
    EV_CUTTER_UP,                              // 刀盘上升提醒
    EV_CUTTER_STOP,                            // 刀盘停止提醒
    EV_NETWORK_QUALITY_BAD,                    // 网络状态很差
    EV_MAINTENANCE_CHECK_4G,                   // 4G自检指令
    EV_MAINTENANCE_CHECK_4G_RESULT,            // 4G自检结果
    EV_MAINTENANCE_MANUAL_SPEEKER,             // 喇叭检测
    EV_MAINTENANCE_MANUAL_SCREEN_START,        // 显示屏检测开始
    EV_MAINTENANCE_MANUAL_SCREEN_STOP,         // 显示屏检测停止
    EV_MOW_NODE_EXIT,                          // 检测到有节点崩溃，发送事件播语音
    EV_UPDATE_RTK_POINT_COLLECTION,            // RTK埋点数据更新事件
    EV_UPDATE_4G_MODULE_SOFT_REBOOT,           // 4G模块软重启埋点数据更新事件
	EV_REBOOT_ALGORITHM_BOARD,                 // 重启算法板
    EV_UPDATE_DATA_POINT_COLLECTION_SUCCESS,   // 云端埋点数据文件更新成功

    // app
    EV_APP_EVENT_START = 1500,
    EV_FACTORY_RESET_CMD,                      // 恢复出厂设置指令下发
    EV_START_MOW_CMD,                          // 开始割草的指令下发
    EV_PAUSE_MOW_CMD,                          // 暂停割草的指令下发
    EV_STOP_MOW_CMD,                           // 停止割草的指令下发
    EV_START_FIND_CHARGE_CMD,                  // 开始回充的指令下发
    EV_STOP_FIND_CHARGE_CMD,                   // 停止回充的指令下发
    EV_START_GO_TARGET_POINT_CMD,              // 到点运动的指令下发
    EV_START_CUSTOM_AREA_MOW_CMD,              // 划区割草的指令下发
    EV_STOP_CUSTIOM_AREA_MOW_CMD,              // 停止划区割草指令下发
    EV_APP_SET_SYSTEM_TIME,                    // APP设置系统时间
    EV_START_BUILD_FORBID_CMD,                 // 启动遥控建禁区
    EV_STOP_BUILD_FORBID_CMD,                  // 停止遥控建禁区
    EV_PREPROCESS_BUILD_FORBID_CMD,            // 预处理遥控建禁区
    EV_ACTIVE_FORBID_AREA,                     // 激活禁区
    EV_RESET_RTK_MOVE_FLAG,                    // 清掉基站移动标志位
    EV_SEND_ROBOT_STATUS_TO_MCU,               // 将机器工作状态发给MCU
    EV_START_SILENT_UPGRADE_CMD,               // iot下发静默升级指令
    EV_FACTORY_RESET_SHUTDOWN_CMD,             // iot恢复出厂关机指令
    EV_UPGRADE_MOVE_UNALLOWED,                 // 非充电状态和空闲状态不允许OTA升级
    EV_STOP_GO_TARGET_POINT_CMD,               // 到点运动结束的指令下发
    EV_UPDATE_TRACK_POINT,                     // 更新埋点数据mpmt发出
    EV_PAUSE_BUILD_MAP_CMD,                    // 暂停建图
    EV_REMOTE_CTRL_CMD,                        // app遥控命令
    EV_STOP_REMOTE_CTRL_CMD,                   // 停止遥控命令
    EV_MOW_COUNT_CHANGE,                       // 割草次数改变
    EV_APP_STOP_ALL_TASKS_CMD,                 // 结束当前任务指令
    EV_APP_SAFETY_FENCE_SET,                   // 安全栅栏距离设置
    EV_NEED_SET_SYSTEM_TIME,                   // 系统时间异常需要校时
    EV_APP_START_EDGE_LABEL_CMD,               // 开始骑线标记指令
    EV_APP_STOP_EDGE_LABEL_CMD,                // 停止骑线标记指令
    EV_SET_MOW_RIDE_BORDER_CMD,                // 设置骑线开关
    EV_APP_SET_CUSTOM_AREA,                    // app修改划区
    EV_APP_DARK_MODE_ENTER,                    // 进入夜间模式
    EV_APP_DARK_MODE_EXIT,                     // 退出夜间模式
    EV_APP_PIN_VERIFICATION,                   // 请求校验pin码事件
    EV_RESULT_PIN_VERIFICATION,                // 校验pin码事件结果
    EV_PIN_PROTECT,                            // PIN码保护
    EV_APP_PERCEPTION_OBSTACLE_UPDATE,         // 感知障碍物配置更新
    EV_START_BORDER_MOW_CMD,                   // 开始骑线割草
    EV_STOP_BORDER_MOW_CMD,                    // 停止骑线割草
    EV_MODIFY_RIDABLE_BORDER,                  // 修改可骑行边界
    EV_TURN_ON_CUTTER_CMD,                     // 开启刀盘
    EV_TURN_OFF_CUTTER_CMD,                    // 停止刀盘
    EV_CHANGE_REMOTE_CTL_CUTTER_HEIGHT_CMD,    // 修改遥控刀片高度
    EV_APP_INIT_REMOTE_CTRL_BUILD_BRIDGE,      // 初始化遥控电子桥
    EV_APP_START_REMOTE_CTRL_BUILD_BRIDGE,     // 开始遥控电子桥
    EV_APP_STOP_REMOTE_CTRL_BUILD_BRIDGE,      // 停止遥控电子桥
    EV_APP_DELETE_SUB_REGION,                  // app删除子区域
    EV_START_AUTO_ZONE_MOW_CMD,                // 开始自动分区割草
    EV_STOP_AUTO_ZONE_MOW_CMD,                 // 停止自动分区割草
    EV_APP_INIT_EDIT_MAP,                      // 初始化边界编辑地图任务
    EV_APP_START_EDIT_MAP,                     // 开始边界编辑地图
    EV_APP_EDIT_MAP_DONE,                      // 完成边界编辑地图
    EV_APP_STOP_EDIT_MAP,                      // 停止边界编辑地图
    EV_APP_START_GO_EDIT_MAP_POINT,            // 前往地图编辑点，参数
    EV_APP_STOP_GO_EDIT_MAP_POINT,             // 停止前往地图编辑点
    EV_GO_EDIT_MAP_POINT_SUCCESS,              // 编辑地图定点到达成功
    EV_GO_EDIT_MAP_POINT_FAIL,                 // 编辑地图定点到达失败
    EV_APP_SET_EDIT_MAP_REGION,                // 编辑边界完成选取设置
    EV_APP_WRITE_DRC_LOG,                      // 在桩记录drc日志
    EV_CLEAN_MODE_CMD,                         // 清洁模式
    EV_CLEAN_MODE_CMD_SUCCESS,                 // 进入清洁模式成功
    EV_CLEAN_MODE_CMD_FAIL,                    // 进入清洁模式失败
    EV_BRQ_RTK_DATA_TAG,                       // 请求获取rtk埋点数据
    EV_RTK_BASE_STATE_SWITCH,                  // RTK基站状态切换, [RTKBaseState],iot-->fusionP
    EV_START_MOW_CHARGER_REGION_CMD,           // 开始割窝边草
    EV_STOP_MOW_CHARGER_REGION_CMD,            // 停止割窝边草
    EV_CHANGE_CHARGER_MOW_HEIGHT,              // 更改割窝边草的刀盘高度
    EV_CHANGE_CHARGER_MOW_COUNT,               // 更改割窝边草的割草次数
    EV_SET_MOW_NEST_CMD,                       // 设置全局配置窝边草功能开关
    EV_CHANGE_CHARGER_MOW_MODE,                // 更改割窝边草的割草模式
    EV_FIERD_NEED_HANDLE,                      // 触发打火累计次数提醒用户清理充电桩
    EV_BUILD_OUT_DUMP_ZONE_CMD,                // 创建图外倒草区域
    EV_STOP_BUILD_DUMP_ZONE_CMD,               // 停止创建倒草区域
    EV_DUMP_GRASS_CMD,                         // 一键倒草
    EV_STOP_DUMP_GRASS_CMD,                    // 停止倒草
    EV_APP_SET_CREATE_DUMP_REGION_END,         // 设置遥控倒草点
    EV_APP_BUILD_DUMP_CONTINUE,                // 继续创建倒草区域
    EV_UPDATE_SYSTEM_TIME_DONE,                // 校时完成
    EV_VSLAM_FREQ_ERROR,                       // VSLAM频率异常事件，携带频率值int
    EV_FUSION_HANDLE_DELAY_ERROR,              // FUSION处理时延异常，携带延时次数int
    EV_PERCEPTION_FERQ_ERROR,                  // 感知频率异常事件
    EV_AT_TIMEOUT_4G_RESET,                    // AT指令超时硬重启4G模块
    EV_APP_REQ_RTK_BASE_INFO,                  // APP请求RTK基站信息(星图数据) 
    EV_UPDATE_RTK_BASE_INFO,                   // carrier节点回复基站星图数据
    EV_APP_SYNC_POSITION,                      // APP校准定位信息
    EV_APP_SET_OPENLIGHT,                      // 设置补光灯状态
    EV_USER_PREF_CHANGED,                      // 用户参数变更（ConfigManager，payload: key 路径字符串）

    // info event end
    EV_INFO_EVENT_END,    
    // ================================ TASKS EVENTS ===========================================
    // mow_task
    EV_TASK_EVENT_START = 2000,
    EV_MOW_START,                              // 开始割草
    EV_MOW_PAUSED,                             // 暂停割草
    EV_MOW_RESUME,                             // 继续割草
    EV_MOW_END,                                // 结束割草
    EV_MOW_FINISH,                             // 割草完成
    EV_POINT_MOW_START,                        // 开始定点割草
    EV_AREA_MOW_START,                         // 开始区域割草
    EV_SCHEDULE_MOW_START,                     // 开始预约全局割草
    EV_SCHEDULE_MOW_END,                       // 结束预约全局割草
    EV_SCHEDULE_AREA_MOW_START,                // 开始预约区域割草
    EV_CHARGE_OK_RESUME_MOW,                   // 充电时断点续割
    EV_LOW_BATTERY_FIND_CHARGER,               // 割草中电量不足
    EV_TOO_LOW_BATTERY_TO_MOW,                 // 低电无法割草
    EV_MOW_CANNOT_ARRIVE,                      // 割草区域无法到达
    EV_START_FORM_FORBID_AREA,                 // 从禁区启动割草
    EV_START_FROM_MAGNETIC_WALL,               // 从硬件虚拟墙启动割草
    EV_START_WITHOUTGUIDE,                     // 未在桩上或边界线上启动割草
    EV_RAIN_END_RESUME_MOW,                    // 雨停继续割草

    // charge_task
    EV_CHARGING,                               // 上桩完成并开始充电
    EV_BACK_TO_CHARGER_START,                  // 开始回充
    EV_BACK_TO_CHARGER_PAUSED,                 // 暂停回充
    EV_BACK_TO_CHARGER_RESUME,                 // 继续回充
    EV_BACK_TO_CHARGER_FAIL,                   // 回充失败
    EV_BACK_TO_CHARGER_END,                    // 结束回充
    EV_BACK_TO_CHARGER_DONE,                   // 回充完成
    EV_BACK_TO_CHARGER_NEARNESS,               // 回充到充电桩附近，任务结束
    EV_TRY_POWEROFF_ON_CHARGER,                // 充电中关机
    EV_CHARGER_LOCATION,                       // 在充电桩上摆好位姿

    // update_task
    EV_OTA_FIRMWARE_START,                     // 开始OTA固件升级
    EV_OTA_FIRMWARE_UPGRADING,                 // OTA固件升级中
    EV_OTA_CMDBACK_DATA_UPLOAD,                // OTA命令回复更新
    EV_FIRMWARE_UPGRADE_START,                 // 开始升级固件
    EV_FIRMWARE_UPGRADE_DONE,                  // 固件升级完成
    EV_FIRMWARE_UPGRADE_FAIL,                  // 固件升级失败
    EV_FIRMWARE_UPGRADE_DOWNLOAD_SUCCESS,      // 固件下载成功
    EV_FIRMWARE_UPGRADE_DOWNLOAD_FAIL,         // 固件下载失败
    EV_FIRMWARE_UPGRADE_NO_CONDITION,          // 不满足升级条件
    EV_FIRMWARE_UPGRADE_OPT,                   // 升级中进行其他操作
    EV_UPDATE_MAIN_BORAD_FIRMWARE,             // 升级底盘板MCU固件
    EV_UPDATE_SENSOR_BOARD_FIRMWARE,           // 升级扩展板MCU固件
    EV_UPDATE_RTK_BOARD_FIRMWARE,              // 升级基站板MCU固件
    EV_UPDATE_RTK_MODULE_FIRMWARE,             // 升级RTK移动站模块固件
    EV_UPDATE_RTK_BASE_MODULE_FIRMWARE,        // 升级RTK基站模块固件
    EV_STOP_UPDATE_RTK_BASE_MODULE_FIRMWARE,   // 停止升级RTK基站模块固件
    EV_UPDATE_MAIN_BORAD_FEEDBACK,             // 反馈底盘MCU固件升级进度
    EV_UPDATE_MCU_FIRMWARE_DONE,               // 子系统MCU固件升级完成
    EV_UPDATE_MCU_FIRMWARE_FAIL,               // 子系统MCU固件升级失败
    EV_DEBUGER_FIRMWARE_DOWNLOAD_START,        // Mower_Debuger固件下载
    EV_DEBUGER_FIRMWARE_DOWNLOAD_SUCCESS,      // Mower_Debuger固件下载成功
    EV_DEBUGER_FIRMWARE_DOWNLOAD_FAIL,         // Mower_Debuger固件下载失败
    EV_UPDATE_CHARGE_BOARD_FIRMWARE,           // 升级充电桩板MCU固件
    EV_UPDATE_UI_BOARD_FIRMWARE,               // 升级UI板MCU固件
    EV_UPDATE_CUTTER_BOARD_FIRMWARE,           // 升级刀盘板MCU固件
    EV_UPDATE_COLLECTOR_BOARD_FIRMWARE,        // 升级集草板MCU固件
    EV_UPDATE_CAN_MOTOR_BOARD_FIRMWARE,        // 升级电机MCU固件
    EV_UPDATE_CAN_LEFT_STEER_FIRMWARE,         // 升级左舵轮固件
    EV_UPDATE_CAN_RIGHT_STEER_FIRMWARE,        // 升级右舵轮固件
    EV_UPDATE_CAN_EDGE_FIRMWARE,               // 升级打边板固件
    EV_UPDATE_CAN_FRONT_WHEEL_FIRMWARE,        // 升级前驱动轮驱动板固件
    EV_UPDATE_PERIPHERAL_BOARD_FIRMWARE,       // 升级外设板固件

    // remote_task
    EV_REMOTE_CTRL_START,                      // 开始遥控
    EV_REMOTE_CTRL_STOP,                       // 退出遥控
    EV_REMOTE_CTRL,                            // 遥控控制

    EV_SET_TIMETACTICS,                        // 预约勿扰时间设置
    EV_CAN_NOT_DO_TIME_WORK_IN_SLIENT_MODE,    // 勿扰模式不能执行预约
    EV_SET_TIMETACTICS_DONE,
    EV_SET_TIMETACTICS_CHANGE,                 // 预约设置改变

    EV_REQ_SAVE_CLEAN_RECORD,                  // 请求保存清扫记录
    EV_SAVE_CLEAN_RECORD_DONE,                 // 保存清扫记录成功

    EV_START_REMOTE_CTRL_BUILD_MAP,            // 启动遥控建图
    EV_STOP_REMOTE_CTRL_BUILD_MAP,             // 停止遥控建图
    EV_REMOTE_CTRL_BUILD_MAP_DONE,             // 遥控建图完成

    EV_CUTTER_HIGH_CHANGE,                     // 刀盘高度变化
    EV_CUTTER_SPEED_CHANGE,                    // 刀盘转速变化              
    EV_RELOCATION_FAIL,                        // 定位失败
    EV_RTK_INIT_FAIL,                          // RTK初始化失败
    EV_LONG_TIME_NO_REMOTE_CTRL,               // 建图中长时间未遥控
    EV_ON_OFF_CUTTER,                          // 开关刀盘
    EV_LOST_CHARGE_ON_CHARGER,                 // 充电桩上掉桩
    
    // camera_clean_task
    EV_CAMERA_OCCLUSION,                       // 相机遮挡事件
    EV_CAMERA_OCCLUSION_ERROR,                 // 相机因遮挡异常（故障报错事件）
    EV_CAMERA_WIPER_START,                     // 相机开始清洁
    EV_CAMERA_WIPER_DONE,                      // 相机清洁完成
    EV_CAMERA_NAVI_CIRCLE,                     // 相机清洁完成通知规控转圈
    EV_CAMERA_NAVI_CIRCLE_DONE,                // 转圈完成
    EV_CAMERA_CLEAN_TIMEOUT,                   // 相机清洁超时
    EV_CAMERA_OCCU_CHECK,                      // 相机遮挡质检

    EV_APP_START_ACC_MAP,                      // 开始自动建图
    EV_BUILD_MAP_DONE,                         // 建图完成
    EV_LOW_BATTERY_TO_DO_WORK,                 // 低电无法继续工作
    EV_MOW_FINISH_NO_NEED_GO_CHARGER,          // 割草完成不回充
    EV_START_AUTO_BUILD_MAP_WARNNING,          // 启动自动建图提醒
    EV_BUILD_MAP_START,                        // 开始建图
    EV_GO_TARGET_POINT_START,                  // 到点运动开始
    EV_GO_TARGET_POINT_DONE,                   // 到点运动结束
    EV_ANTI_LOSS_POSE_REQUEST,                 // 防丢坐标请求
    EV_ANTI_LOSS_POSE_UPDATE,                  // 防丢坐标更新
    EV_APP_ANTI_LOSS_POSE_UPDATE,              // APP防丢坐标更新
    EV_DELETE_MAP,                             // 删除地图
    EV_RAINING_GO_BACK_CHARGE,                 // 下雨返回充电桩
    EV_CAN_NOT_DO_SCHEDULE_ON_WORK,            // 工作中不能执行预约
    EV_FIRMWARE_SILENT_UPGRADE_DONE,           // 静默升级完成
    EV_FIRMWARE_SILENT_UPGRADE_FAIL,           // 静默升级失败
    EV_START_SILENT_UPGRADE,                   // 开始静默升级
    EV_REMOTE_CTRL_BUILD_MAP_START,            // 开始遥控建地图
    EV_AUTO_BUILD_MAP_START,                   // 开始自动建地图
    EV_BUILD_FORBID_START,                     // 开始建禁区
    EV_BUILD_FORBID_DONE,                      // 禁区建立完成
    EV_BUILD_MAP_ACC_TO_REMOTE,                // acc建图切换到遥控建图
    EV_BUILD_MAP_REMOTE_TO_ACC,                // 遥控建图切换到acc建图
    EV_BUILD_MAP_START_FAIL_OFF_MAP,           // 扩建建图失败不在地图内
    EV_FIRMWARE_UPGRADE_DOWNLOAD_PROCESS,      // 固件下载进度
    EV_MOW_MODE_CHANGE,                        // 割草模式切换
    EV_LOST_CHARGE_ON_CHARGER_FORCE,           // 机器人为掉桩
    EV_MCU_NOT_SUPPORT_UPDATE,                 // MCU不支持升级固件
    EV_CHARGE_OK_RESUME_ZONE_MOW,              // 划区充电续割
    EV_CAN_NOT_OPERATE_DURING_OTA,             // OTA中不能操作机器
    EV_LOST_CHARGER_FIND_CHARGER,              // 掉桩回充
    EV_EDGE_MOW_START,                         // 开始骑线切割
    EV_EVENING_TO_CHARGE,                      // 夜晚回充
    EV_LOW_BATTERY_REMOTE_CTRL,                // 遥控电量低
    EV_CHARGING_SPARK_ERROR,                   // 充电桩打火的错误
    EV_EXIT_SILENT_RESUME_MOW,                 // 退出勿扰继续割草
    EV_TIME_ZONE_MOW_CAN_NOT_DO,               // 预约划区无法执行
    EV_DARK_GO_CHARGER_RESUME_MOW,             // 夜间模式回充继续工作
    EV_SCHEDULE_AREA_NOT_EXIST,                // 预约区域不存在
    EV_ACTIVE_MOW_REGION,                      // 激活割草区域
    EV_DUAL_CAMERA_DIRTY_ERROR,                // 双目相机脏污事件
    EV_BUILD_BRIDGE_START,                     // 开始建电子桥
    EV_BUILD_BRIDGE_DONE,                      // 电子桥建立完成
    EV_ERROR_MAP_BRIDGE_FAIL,                  // 电子桥建立失败
    EV_MOW_STATUS_CHANGE,                      // 割草状态改变
    EV_EDIT_MAP_START,                         // 开始编辑地图
    EV_EDIT_MAP_DONE,                          // 编辑地图完成
    EV_EDIT_MAP_FAIL,                          // 编辑地图失败
    EV_CHARGING_DETECT,                        // 检测到充电信号
    EV_LOAD_MAP,                               // 发送给各节点加载地图的事件
    EV_BUILD_OUT_DUMP_ZONE_START,              // 开始创建地图外倒草区域
    EV_DUMP_AREA_CHECK_OK,                     // 倒草区域检测合格
    EV_DUMP_AREA_CHECK_FAIL,                   // 倒草区域检测失败，带失败原因参数
    EV_DUMP_GRASS_FINISH,                      // 倒草完成
    EV_DUMP_GRASS_FAIL,                        // 倒草失败
    EV_GRASS_BOX_FULL,                         // 集草框满
    EV_GRASS_COLLECTOR_BLOCKED,                // 集草器堵塞
    EV_LIFT_UP_GRASS_BOX,                      // 升起集草框
    EV_RESET_DOWN_GRASS_BOX,                   // 下降基槽框
    EV_ERROR_GRASS_BOX_NOT_IN_POSITION,        // 集草框不在位
    EV_ERROR_GRASS_BAG_NOT_IN_POSITION,        // 集草袋不在位
    EV_GRASS_BOX_PLUG_IN,                      // 集草框插入
    EV_GRASS_BOX_PLUG_OUT,                     // 集草框取出
    EV_GRASS_BAG_PLUG_IN,                      // 集草袋插入
    EV_GRASS_BAG_PLUG_OUT,                     // 集草袋取出
    EV_MOW_PATH_ID_CHANGE,                     // 割草path_id改变
    EV_LONG_TIME_MOWING_NEED_DUMP_GRASS,       // 长时间割草需要倒草
    EV_CAMERA_AND_RTK_ERROR,                   // 镜头异常且RTK历史覆盖面积小于90%，报错上报给app
    EV_ACTIVE_MOW_AUTO_REGION,                 // 激活预约自动割草区域
    EV_ERROR_BUILD_FORBID_FAIL,                // 禁区建立失败
    EV_ERROR_NO_DUMP_AREA_TO_DO_WORK,          // 无倒草区无法工作
    EV_ERROR_NO_GRASS_BAG_AND_SHIELD_TO_DO_WORK, // 割草无集草器
    EV_MOW_START_WITH_GRASS_BAG,               // 带集草袋开始割草
    EV_MOW_FINISH_WITH_GRASS_BAG,              // 带集草袋完成割草
    EV_ERROR_NO_GRASS_BAG_TO_DO_WORK,          // 无集草袋无法工作 
    EV_DUMP_AREA_CAN_NOT_REACH,                // 倒草区域无法到达
    EV_GRASS_BAG_PLUG_OUT_WHILE_WORKING,       // 工作中集草袋被取出
    EV_BUILD_MAP_PAUSE,                        // 建图暂停
    EV_BUILD_MAP_RESUME,                       // 建图继续
    EV_BUILD_MAP_STOP,                         // 建图停止
    EV_BUILD_MAP_SUCCESS,                      // 建图成功
    EV_LIDAR_FAILURE_TIME_OUT,                 // 雷达失效失效超时
    EV_ERROR_BUILD_DUMP_ZONE_NOT_START_FROM_MAP, // 创建倒草区需要从图内启动
    EV_ZIGZAG_SPEED_CHANGE,                    // 行走速度变化的事件，带float的行走速度
    EV_ZIGZAG_GAP_CHANGE,                      // 弓字间距变化的事件，带float的弓字间距（导航暂时不支持
    EV_WORK_MODE_CHANGE,                       // 工作模式改变，带一字节的模式
    EV_GRASS_SHIELD_PLUG_IN,                   // 挡草板插入
    EV_GRASS_SHIELD_PLUG_OUT_WHILE_WORKING,    // 工作中挡草板被取出
    EV_GRASS_SHIELD_PLUG_OUT,                  // 挡草板取出
    
    EV_CPU_FREQUENCY_ABNORMAL,                 // CPU频率异常
    EV_CPU_FREQUENCY_RECOVERED,                // CPU频率恢复
    EV_CPU_TEMP_RECOVER_RESUME_MOW,            // CPU温度恢复继续工作
    EV_CUSTOM_AREA_PARAM_CHANGE,               // 划区参数改变事件
    EV_BORDER_PARAM_CHANGE,                    // 骑线参数改变事件
    EV_AUTO_AREA_PARAM_CHANGE,                 // 自动分区参数改变事件
    EV_RAIN_WHEN_BUILD_MAP,                    // 建图过程中下雨
    EV_BATTERY_TEMP_HIGH,                      // 电池温度过高
    EV_ERROR_BATTERY_TEMP_HIGH_CAN_NOT_WORK,   // 电池温度过高不能工作
    EV_BATTERY_TEMP_RECOVER_RESUME_MOW,        // 电池温度恢复继续工作
    EV_ERROR_TIMP_HIGH_CAN_NOT_WORK,           // 温度过高不能工作
    EV_CPU_TEMP_HIGH_CAN_NOT_WORK,             // CPU温度过高不能工作
    EV_RELOCATION_STATE_CHANGE,                // 是否需要重定位状态改变，0表示不需要重定位，1表示需要重定位
    // task event end 
    EV_TASK_EVENT_END,
    // ================================ PERCEPTION EVENTS =======================================
    EV_PERCEP_MAP_EVENT_START = 3000,
    //感知地图
    EV_PERCEP_MAP_NO_MAP_INIT,                 // 无地图初始化
    EV_PERCEP_MAP_NO_MAP_INIT_SUCCESSS,        // 初始化完成
    EV_PERCEP_MAP_STOP,                        // 地图停止更新
    EV_PERCEP_MAP_WORK,                        // 地图开始更新
    EV_PERCEP_MAP_SAVE_MAP,                    // 保存地图（）
    EV_PERCEP_MAP_SAVE_SUCCESS,                // 保存地图成功
    EV_PERCEP_MAP_SAVE_FAIL,                   // 保存地图失败
    EV_PERCEP_MAP_DELETE_MAP,                  // 删除地图
    EV_PERCEP_MAP_DELETE_MAP_SUCCESS,          // 删除地图成功
    EV_PERCEP_MAP_TRANFORM_MAP,                // 摆正地图
    EV_PERCEP_MAP_TRANFORM_MAP_SUCCESS,        // 摆正地图成功
    EV_CHARGEING_BEGIN,                        // 开始回充对位
    EV_CHARGEING_END,                          // 结束回充对位
    EV_PERCEP_OPEN_LEFT_SIDE_CAMERA,           // 开启左侧相机数据
    EV_PERCEP_OPEN_RIGHT_SIDE_CAMERA,          // 开启右侧相机数据
    EV_PERCEP_LIGHT_LOW,                       // 检测到暗光
    EV_PERCEP_OBSTACLE_AI,                     // 检测AI障碍物
    EV_PERCEP_OBSTACLE_POINTCLOUD,             // 检测点云障碍物
    EV_PERCEP_OCCULATION_WITHOUT_RTK,          // 安规事件相机被遮挡且无RTK信号
    EV_PERCEP_INSIDE_REMOTE_MAP,               // 检测在图内部（高草策略）
    EV_PERCEP_OUTSIDE_REMOTE_MAP,              // 检测在图外部（高草策略）
    EV_PERCEP_FRONT_LEFT_DIRTY,                // 前视左侧摄像头脏污
    EV_PERCEP_FRONT_RIGHT_DIRTY,               // 前视右侧摄像头脏污
    EV_PERCEP_EDGE_LEFT_DIRTY,                 // 左延边摄像头脏污
    EV_PERCEP_EDGE_RIGHT_DIRTY,                // 右延边摄像头脏污
    EV_PERCEP_STEREO_DIRTY,                    // 前视双目相机遮挡
    EV_PERCEP_STEREO_CAMERA_NO_DATA,           // 前视双目相机无数据
    EV_PERCEP_STEREO_OCCU,                     // 前视双目相机遮挡且未进入RTK模式
    EV_PERCEP_STEREO_LITTLE_OCCU,              // 前视双目相机轻微遮挡且未进入RTK模式
    EV_PERCEP_STEREO_MIDDLE_OCCU,              // 前视双目相机中度遮挡且未进入RTK模式
    EV_PERCEP_STEREO_FULL_OCCU,                // 前视双目相机严重遮挡且未进入RTK模式
    EV_PERCEP_STEREO_DIRTY_CLOSE,              // 用户未开启RTK模式
    EV_PERCEP_STEREO_DIRTY_NO_RTKMAP,          // 进入RTK模式且无RTK地图
    EV_PERCEP_STEREO_DIRTY_BAD_RTK,            // 进入RTK模式且RTK信号不稳定
    EV_PERCEP_STEREO_DIRTY_AFTER_MOW,          // RTK模式完成后前视双目相机仍被遮挡
    EV_PERCEP_MAP_EVENT_END,
    // ================================ NAVIGATOR EVENTS =======================================
    EV_NAVI_EVENT_START = 4000,
    //规控任务回复
    EV_NAVI_CONTROL,                           // 规控控制
    EV_NAVI_FORBID_AREA_UPDATE,                // 更新禁止区域
    EV_CHECK_CAN_START_MOW,                    // 检测是否能开启割草
    EV_NAVI_BACK_TO_CHARGER_SUCCESS,           // 回充成功
    EV_NAVI_BACK_TO_CHARGER_NEARNESS,          // 回充到充电桩附近，下桩点
    EV_NAVI_BACK_TO_CHARGER_FAIL,              // 回充导航失败
    EV_ALIGN_TO_CHARGER_FAIL,                  // 对准充电桩失败
    EV_RESET_NAVI_MAP,                         // 重置规控的地图
    EV_RESET_PATH,                             // 重置路径
    EV_NAVI_MOW_DONE,                          // 割草完成
    EV_NAVI_STEP_DONE,                         // 步进完成
    EV_NAVI_DOCK_SHELTERED,                    // 停靠点显示
    EV_NAVI_TARGET_SUCCESS,                    // 到点成功
    EV_NAVI_RELOCALIZATION_END,                // 重定位结束
    EV_NAVI_MOW_CANNOT_ARRIVE,                 // 割草区域无法到达
    EV_CHECK_CAN_START_MOW_RESULT,             // 启动割草前检测结果
    EV_RESET_MAP,                              // 重置地图与面积
    EV_LOCK_MAP,                               // 锁地图大小，不再增加
    EV_GET_COMPLETE_NAVIMAP,                   // 上位机获取完整地图
    EV_CLEAN_NAVIMAP,                   	   // 上位机清除shm和flash中的导航地图
    EV_CLEAN_NAVIMAP_DONE,                     // 地图删除完成
    EV_SAFETY_TEST,                            // 安规测试
    EV_SAFETY_TEST_DONE,                       // 安规测试完成
    EV_NAVI_GET_SIGNAL_MAP,                    // 上位机获取信号地图
    EV_NAVI_GOTO_DUMPING_FAIL,                 // 导航到倒草点失败
    EV_NAVI_MOW_SUSPEND_NO_DUMP_AREA,          // 无倒草区割草中止
    EV_NAVI_DUMP_GRASS_SUCCESS,                // 倒草成功
    EV_NAVI_DUMP_GRASS_FAIL,                   // 倒草失败
    
    // 规控过程
    EV_NAVI_BUILD_MAP,                          
    EV_NAVI_BUILD_MAP_RESUME,                 
    EV_NAVI_BUILD_MAP_END,
    EV_START_RECORD_REMOTE_CONTROL_PATH,       // 开始遥控建图标记地图
    EV_RECORD_REMOTE_CONTROL_PATH_DONE,        // 遥控建图标记地图完成
    EV_RECORD_REMOTE_CONTROL_PATH_FAIL,        // 遥控建图标记地图失败
    EV_STOP_RECORD_REMOTE_CONTROL_PATH,        // 结束遥控建图标记地图
    EV_CONTINUE_RECORD_REMOTE_CONTROL_PATH,     // 继续遥控建图标记地图
    EV_FINISH_RECORD_REMOTE_CONTROL_PATH,       // 完成遥控建图标记地图
    EV_RECORD_REMOTE_CONTROL_PATH_CLOSE,        // 遥控建图闭合
    EV_START_RECORD_REMOTE_FORBID_PATH,        // 开始遥控建图标记禁区
    EV_RECORD_REMOTE_FORBID_PATH_DONE,         // 遥控建图标记禁区完成
    EV_RECORD_REMOTE_FORBID_PATH_FAIL,         // 遥控建图标记禁区失败
    EV_STOP_RECORD_REMOTE_FORBID_PATH,         // 结束遥控建图标记禁区
    EV_START_ACC_MAPPING,                      // 开始自动沿边建图
    EV_STOP_ACC_MAPPING,                       // 结束自动沿边建图
    EV_BUILD_MAP_EXCEED_LIMIT,                 // 建图超过最大地图面积限制
    EV_START_RECORD_USER_AREA_TRANSITION_PATH, // 开始遥控标记区域间转场路径
    EV_STOP_RECORD_USER_AREA_TRANSITION_PATH,  // 结束遥控标记区域间转场路径
    EV_NAVI_NODE_EXIT,                         // 导航节点退出
    EV_NAVI_SPOT_RELOCALIZATION_START,         // 机器开始定点重定位运动事件
    EV_NAVI_RELOCALIZATION_START,              // 机器开始连续重定位运动事件
    EV_NAVI_RELOCALIZATION_FINISH,             // 机器结束重定位运动事件
    EV_NAVI_SAVE_TASK_INFO,                   // 保存总任务信息
    EV_NAVI_SAVE_TASK_INFO_DONE,               // 保存任务信息成功
    EV_NAVI_CMD_WHEEL_SPEED,                   // 设置规控速度
    EV_REMOTE_CLEAR_PATH_DONE,                 // 遥控清除路径完成
    EV_NAVI_MAP_EXTEND_NEAR_LIMIT,              // 扩图接近距离限制
    EV_NAVI_MAP_EXTEND_OUT_LIMIT,               // 扩图超过距离限制
    EV_NAVI_RESUME_TASK_FAIL,                   // 任务恢复失败
    EV_NAVI_CREATE_EBRIDGE_SUCCESS,             // 创建电子桥成功
    EV_NAVI_CREATE_EBRIDGE_FAIL,                // 创建电子桥失败
    EV_NAVI_DELETE_EBRIDGE,                     // 删除电子桥
    EV_NAVI_END_CREATE_EBGIDGE,                 // 结束创建电子桥
    EV_DELETE_SUB_REGION,                       // 删除子区域
    EV_NAVI_END_EDIT_MAP_BORDER,              // 结束编辑地图边界
    EV_NAVI_UPDATE_PARAM,                     // 更新属性
    EV_NAVI_UPDATE_EDGE_CUTTING_BORDER_PARAM,  // 更新打边区域属性
    EV_NAVI_CMD_ZIGZAG_GAP,                    // 设置规控弓字间距
    EV_NAVI_START_SAVE_LIDAR,                // 开始挽救雷达
    EV_NAVI_STOP_SAVE_LIDAR,                 // 结束挽救雷达
    EV_NAVI_LOAD_TASK_INFO,                   // 加载任务信息
    EV_NAVI_LOAD_TASK_INFO_DONE,              // 加载任务信息完成
    
    // 请求回应
    EV_NAVI_REQUEST_OUT_OF_REMOTE_REGION,      // 请求机器是否在遥控地图外
    EV_NAVI_RESPOND_OUT_OF_REMOTE_REGION,      // 应答机器是否在遥控地图外（true：外，false：内）
    EV_NAVI_REQUEST_SAFETY_FENCE,              // 请求机器是否在安全栅栏内
    EV_NAVI_RESPOND_SAFETY_FENCE,              // 应答机器是否在安全栅栏内（true：内，false：外） 
    EV_NAVI_REQUEST_REGION_ID,               // 请求机器当前所在区域ID
    EV_NAVI_RESPOND_REGION_ID,               // 应答机器当前所在区域ID
    
    EV_MARK_RIDABLE_BORDER_START,              // 开始标记可骑行边界
    EV_MARK_RIDABLE_BORDER_STOP,               // 停止标记可骑行边界
    EV_MODIFY_RIDABLE_BORDER_RESULT,           // 修改可骑行边界结果反馈
    EV_NAVI_RIDE_BIG_ALONG_WALL,               // 大沿边，改为骑线状态
    EV_REQ_BACK_TO_CHARGER_DIS,                // 请求回充的距离
    EV_RES_BACK_TO_CHARGER_DIS,                // 反馈回充距离结果
    EV_NAVI_IF_LEFT_ALONG_WALL,                // 此刻左沿边，开左相机。
    EV_NAVI_LOCALIZATION_WARN_ENABLE,          // 定位警告使能
    EV_NAVI_LOCALIZATION_WARN_DISABLE,         // 定位警告失能
    EV_NAVI_LOCALIZATION_WARN_FASTER,          // 定位警告加速,10min报警
    EV_DELETE_SUB_REGION_DONE,                 // 删除子地图完成
    EV_DELETE_SUB_REGION_FAIL,                 // 删除子地图失败
    EV_NAVI_UPDATE_RIDABLE_BORDER_PARAM,       // 更新骑线区域属性
    EV_NAVI_MAP_LOAD_SUCCESS,                  // 地图加载完成
    EV_NAVI_SET_DUMP_AREA,                     // 设置倒草区域
    EV_NAVI_SET_DUMP_AREA_FAIL,                // 设置倒草区域失败
    EV_NAVI_SET_DUMP_AREA_SUCCESS,             // 设置倒草区域成功
    EV_NAVI_SET_DUMP_AREA_STOP,                // 设置倒草区域停止
    EV_APP_UPDATE_DUMP_AREA,                   // 更新倒草区域
    EV_NAVI_START,                             // 导航节点启动事件，加载地图完成
    EV_NAVI_DUMP_GRASS_REMOVE_EID,             // 扩建地图时删除图内倒草区对应的电子桥
    EV_NAVI_CLEAR_PATH_DATA,                 // 清除路径数据
    EV_NAVI_DUMP_GRASS_REMOVE_REGION,          // 地图编辑时删除倒草区
    EV_NAVI_DUMP_GRASS_DISABLE_REGION,         // 地图编辑时设置失效倒草区域
    EV_AREA_REGION_SENSITIVITY_CHANGE,        // 划区分区灵敏度变更事件
    EV_NAVI_ELECTRONIC_BRIDGE_LENGTH_EXCEED_LIMIT,   // 建电子桥超过最大电子桥长度限制
    EV_NAVI_CREATE_EBRIDGE_STOP,            // 创建电子桥停止
    EV_NAVI_SAFETY_SIGNAL,

    // navigator event end
    EV_NAVI_EVENT_END,
    // ================================ VSLAM EVENTS =======================================
    EV_VSLAM_EVENT_START = 5000,
    // 双目vio：local_pose_provider
    EV_VSLAM_LPP_INIT,                       // 静止初始化，需要机器停下来静止，同时上位机提示
    EV_VSLAM_LPP_INIT_SUCCESS,               // 初始化成功，机器可以开始运动，同时上位机提示
    EV_VSLAM_LPP_INIT_FAILED,                // 初始化失败，机器继续保持静止，同时上位机提示
    EV_VSLAM_LPP_TRACKING_LOST,              // 跟踪丢失，上位机提示
    EV_VSLAM_LPP_TRACKING_EXCEPTION,         // 跟踪异常，上位机提示，同时需要机器停下来进行检查
    // 鱼眼vo：global_pose_provider
    EV_VSLAM_GPP_INIT,                      // 动态初始化, 需要机器进行指定运动，同时上位机提示
    EV_VSLAM_GPP_INIT_SUCCESS,              // 初始化成功，机器结束指定运动开始工作，同时上位机提示
    EV_VSLAM_GPP_INIT_FAILED,               // 初始化失败，机器继续保持指定运动，同时上位机提示
    EV_VSLAM_GPP_TRACKING_LOST,             // 跟踪丢失，上位机提示
    EV_VSLAM_GPP_TRACKING_EXCEPTION,        // 跟踪异常，上位机提示，同时需要机器停下来进行检查
    EV_VSLAM_GPP_RELOCALIZATION,            // 重定位，待定
    EV_VSLAM_GPP_RELOCALIZATION_SUCCESS,    // 重定位成功，待定
    EV_VSLAM_GPP_RELOCALIZATION_FAILED,     // 重定位失败，待定
    EV_VSLAM_GPP_MAP_UPDATE,                // 地图更新，待定
    // 产测
    EV_VSLAM_FACTORY_ARUCO_PLANNING_FIRST_CHECK, // 工厂测试，第一圈完成
    EV_VSLAM_FACTORY_ARUCO_PLANNING_END,         // 工厂测试，全部完成
    EV_VSLAM_FACTORY_ARUCO_RESULT,               // vslam返回数据显示

    // vslam event end
    EV_VSLAM_EVENT_END,
    // ================================ ERROR EVENTS ===========================================
    EV_ERROR_EVENT_START = 6000,
    EV_ERROR_LINE_SENSOR,                      // 线激光传感器异常
    EV_LIFT_UP,                                // 工作中抱起设备或抱起状态下启动
    EV_ERROR_COLLISION_STUCK,                  // 碰撞传感器卡住
    EV_ERROR_IMU_BIAS,                         // IMU偏置错误
    EV_ERROR_IMU_DATA,                         // IMU数据错误
    EV_ERROR_PHYSICAL_TRAPPED,                 // 机器被困
    EV_ERROR_PHYSICAL_TURNOVER,                // 设备翻车
    EV_LOCALIZATION_ERROR,                     // 定位错误
    EV_ERROR_KIT_LEFT_WHEEL_ERR,               // 左轮开路或短路
    EV_ERROR_KIT_RIGHT_WHEEL_ERR,              // 右轮开路或短路
    EV_ERROR_LEFT_WHEEL_STUCK,                 // 左轮卡住
    EV_ERROR_RIGHT_WHEEL_STUCK,                // 右轮卡住
    EV_ERROR_WHEELMOTOR_STALL,                 // 行走轮电机堵转保护
    EV_ERROR_WHEELMOTOR_OVERSPEED,             // 行走轮电机超速保护
    EV_ERROR_WHEELMOTOR_CALIBRATION,           // 行走轮电机校准错误
    EV_ERROR_WHEELMOTOR_CALIBRATION_CORRUPTED, // 行走轮电机校准损坏
    EV_ERROR_WHEELMOTOR_CONMUNICATION,         // 行走轮电机通信错误
    EV_ERROR_WHEELMOTOR_OVERTEMP,              // 行走轮电机温度过高
    EV_ERROR_LIFT_MOTOR_STUCK,                 // 升降电机卡住
    EV_ERROR_LIFT_MOTOR_OVERCURRENT,           // 升降电机过流保护
    EV_ERROR_LIFT_MOTOR_STALL,                 // 升降电机电机堵转保护
    EV_ERROR_KIT_LIFT_MOTOR_ERR,               // 升降电机开路或短路
    EV_ERROR_LIFT_TOP_LOSS,                    // 升降电机到顶检测故障
    EV_ERROR_CUT_MOTOR_STUCK,                  // 刀盘电机卡住
    EV_ERROR_KIT_CUT_MOTOR_ERR,                // 刀盘电机开路或短路
    EV_ERROR_CUT_MOTOR_INITIALIZATION,         // 刀盘电机初始化失败
    EV_ERROR_BATTERY_OVERVOLTAGE,              // 电池过压保护
    EV_ERROR_BATTERY_UNDERVOLTAGE,             // 电池欠压保护
    EV_ERROR_BATTERY_OVERCURRENT,              // 电池过流
    EV_ERROR_BATTERY_CHARGING,                 // 电池充电保护
    EV_ERROR_BATTERY_OVERTEMP,                 // 电池温度过高
    EV_ERROR_BATTERY_UNDERTEMP,                // 电池温度过低
    EV_ERROR_BATTERY_DISCONNECT,               // 充电中电池异常
    EV_ERROR_BATTERY_NO_INSTALL,               // 电池未安装
    EV_ERROR_DOCK_CONMUNICATION,               // 充电桩通信错误
    EV_ERROR_DOCK_WIRE,                        // 充电桩导线错误
    EV_ERROR_DOCK_OVERCV,                      // 充电桩过流或过压保护
    EV_ERROR_SAFETY,                           // 功能安全
    EV_ERROR_GROUND_APPGET,                    // 接地错误，由算法端获取
    EV_ERROR_GROUND_BASEGET,                   // 接地错误，由基站获取
    EV_ERROR_CLEARCODE,                        // 错误码清除
    EV_ERROR_OUTOFBOUNDS,                      // 超出工作区域事件
    EV_ERROR_SENSOR_LIFT,                      // 抬起传感器异常
    EV_ERROR_SENSOR_WIREPOS,                   // 定位传感器异常
    EV_ERROR_LMOTOR_OVERVOLTAGE,               // 左轮电机过压
    EV_ERROR_LMOTOR_LACKVOLTAGE,               // 左轮电机欠压
    EV_ERROR_LMOTOR_OVERCURRENT,               // 左轮电机过流
    EV_ERROR_LMOTOR_STALL,                     // 左轮电机堵转
    EV_ERROR_LMOTOR_PHASEOUT,                  // 左轮电机断相
    EV_ERROR_LMOTOR_SHORTPHASE,                // 左轮电机短相
    EV_ERROR_LMOTOR_OVERVLOAD,                 // 左轮电机过载
    EV_ERROR_LMOTOR_BASEVOLTAGE,               // 左轮电机基准电压异常
    EV_ERROR_LMOTOR_HALL,                      // 左轮电机霍尔异常
    EV_ERROR_LMOTOR_TEMP,                      // 左轮电机温度异常
    EV_ERROR_LMOTOR_OVERSPEED,                 // 左轮电机超速
    EV_ERROR_RMOTOR_OVERVOLTAGE,               // 右轮电机过压
    EV_ERROR_RMOTOR_LACKVOLTAGE,               // 右轮电机欠压
    EV_ERROR_RMOTOR_OVERCURRENT,               // 右轮电机过流
    EV_ERROR_RMOTOR_STALL,                     // 右轮电机堵转
    EV_ERROR_RMOTOR_PHASEOUT,                  // 右轮电机断相
    EV_ERROR_RMOTOR_SHORTPHASE,                // 右轮电机短相
    EV_ERROR_RMOTOR_OVERVLOAD,                 // 右轮电机过载
    EV_ERROR_RMOTOR_BASEVOLTAGE,               // 右轮电机基准电压异常
    EV_ERROR_RMOTOR_HALL,                      // 右轮电机霍尔异常
    EV_ERROR_RMOTOR_TEMP,                      // 右轮电机温度异常
    EV_ERROR_RMOTOR_OVERSPEED,                 // 右轮电机超速
    EV_ERROR_FLMOTOR_OVERVOLTAGE,              // 左前轮电机过压
    EV_ERROR_FLMOTOR_LACKVOLTAGE,              // 左前轮电机欠压
    EV_ERROR_FLMOTOR_OVERCURRENT,              // 左前轮电机过流
    EV_ERROR_FLMOTOR_STALL,                    // 左前轮电机堵转
    EV_ERROR_FLMOTOR_PHASEOUT,                 // 左前轮电机断相
    EV_ERROR_FLMOTOR_SHORTPHASE,               // 左前轮电机短相
    EV_ERROR_FLMOTOR_OVERVLOAD,                // 左前轮电机过载
    EV_ERROR_FLMOTOR_BASEVOLTAGE,              // 左前轮电机基准电压异常
    EV_ERROR_FLMOTOR_HALL,                     // 左前轮电机霍尔异常
    EV_ERROR_FLMOTOR_TEMP,                     // 左前轮电机温度异常
    EV_ERROR_FLMOTOR_OVERSPEED,                // 左前轮电机超速
    EV_ERROR_FRMOTOR_OVERVOLTAGE,              // 右前轮电机过压
    EV_ERROR_FRMOTOR_LACKVOLTAGE,              // 右前轮电机欠压
    EV_ERROR_FRMOTOR_OVERCURRENT,              // 右前轮电机过流
    EV_ERROR_FRMOTOR_STALL,                    // 右前轮电机堵转
    EV_ERROR_FRMOTOR_PHASEOUT,                 // 右前轮电机断相
    EV_ERROR_FRMOTOR_SHORTPHASE,               // 右前轮电机短相
    EV_ERROR_FRMOTOR_OVERVLOAD,                // 右前轮电机过载
    EV_ERROR_FRMOTOR_BASEVOLTAGE,              // 右前轮电机基准电压异常
    EV_ERROR_FRMOTOR_HALL,                     // 右前轮电机霍尔异常
    EV_ERROR_FRMOTOR_TEMP,                     // 右前轮电机温度异常
    EV_ERROR_FRMOTOR_OVERSPEED,                // 右前轮电机超速
    EV_ERROR_FLSTEER_OVERVOLTAGE,              // 左前舵机过压
    EV_ERROR_FLSTEER_LACKVOLTAGE,              // 左前舵机欠压
    EV_ERROR_FLSTEER_OVERCURRENT,              // 左前舵机过流
    EV_ERROR_FLSTEER_STALL,                    // 左前舵机堵转
    EV_ERROR_FLSTEER_PHASEOUT,                 // 左前舵机断相
    EV_ERROR_FLSTEER_SHORTPHASE,               // 左前舵机短相
    EV_ERROR_FLSTEER_OVERVLOAD,                // 左前舵机过载
    EV_ERROR_FLSTEER_BASEVOLTAGE,              // 左前舵机基准电压异常
    EV_ERROR_FLSTEER_HALL,                     // 左前舵机霍尔异常
    EV_ERROR_FLSTEER_TEMP,                     // 左前舵机温度异常
    EV_ERROR_FLSTEER_OVERSPEED,                // 左前舵机超速
    EV_ERROR_FRSTEER_OVERVOLTAGE,              // 右前舵机过压
    EV_ERROR_FRSTEER_LACKVOLTAGE,              // 右前舵机欠压
    EV_ERROR_FRSTEER_OVERCURRENT,              // 右前舵机过流
    EV_ERROR_FRSTEER_STALL,                    // 右前舵机堵转
    EV_ERROR_FRSTEER_PHASEOUT,                 // 右前舵机断相
    EV_ERROR_FRSTEER_SHORTPHASE,               // 右前舵机短相
    EV_ERROR_FRSTEER_OVERVLOAD,                // 右前舵机过载
    EV_ERROR_FRSTEER_BASEVOLTAGE,              // 右前舵机基准电压异常
    EV_ERROR_FRSTEER_HALL,                     // 右前舵机霍尔异常
    EV_ERROR_FRSTEER_TEMP,                     // 右前舵机温度异常
    EV_ERROR_FRSTEER_OVERSPEED,                // 右前舵机超速
    EV_ERROR_CUT_MOTOR_OVERVOLTAGE,            // 刀盘电机过压
    EV_ERROR_CUT_MOTOR_UNDERVOLTAGE,           // 刀盘电机欠压
    EV_ERROR_CUT_MOTOR_OVERCURRENT,            // 刀盘电机过流
    EV_ERROR_CUT_MOTOR_STALL,                  // 刀盘电机堵转
    EV_ERROR_CUT_MOTOR_OVERVLOAD,              // 刀盘电机过载
    EV_ERROR_CUT_MOTOR_PHASEOUT,               // 刀盘电机断相
    EV_ERROR_CUT_MOTOR_BASEVOLTAGE,            // 刀盘电机基准电压异常
    EV_ERROR_CUT_MOTOR_HALL,                   // 刀盘电机霍尔异常
    EV_ERROR_CUT_MOTOR_TEMP,                   // 刀盘电机温度异常
    EV_ERROR_CUT_MOTOR_OVERSPEED,              // 刀盘电机超速
    EV_ERROR_CUT_MOTOR_B_OVERVOLTAGE,          // 刀盘B电机过压
    EV_ERROR_CUT_MOTOR_B_UNDERVOLTAGE,         // 刀盘B电机欠压
    EV_ERROR_CUT_MOTOR_B_OVERCURRENT,          // 刀盘B电机过流
    EV_ERROR_CUT_MOTOR_B_STALL,                // 刀盘B电机堵转
    EV_ERROR_CUT_MOTOR_B_PHASEOUT,             // 刀盘B电机断相
    EV_ERROR_CUT_MOTOR_B_OVERVLOAD,            // 刀盘B电机过载
    EV_ERROR_CUT_MOTOR_B_BASEVOLTAGE,          // 刀盘B电机基准电压异常
    EV_ERROR_CUT_MOTOR_B_HALL,                 // 刀盘B电机霍尔异常
    EV_ERROR_CUT_MOTOR_B_TEMP,                 // 刀盘B电机温度异常
    EV_ERROR_CUT_MOTOR_B_OVERSPEED,            // 刀盘B电机超速
    EV_ERROR_EDGE_CUT_MOTOR_OVERVOLTAGE,       // 打边刀盘电机过压
    EV_ERROR_EDGE_CUT_MOTOR_LACKVOLTAGE,       // 打边刀盘电机欠压
    EV_ERROR_EDGE_CUT_MOTOR_OVERCURRENT,       // 打边刀盘电机过流
    EV_ERROR_EDGE_CUT_MOTOR_STALL,             // 打边刀盘电机堵转
    EV_ERROR_EDGE_CUT_MOTOR_PHASEOUT,          // 打边刀盘电机断相
    EV_ERROR_EDGE_CUT_MOTOR_SHORTPHASE,        // 打边刀盘电机短相
    EV_ERROR_EDGE_CUT_MOTOR_OVERVLOAD,         // 打边刀盘电机过载
    EV_ERROR_EDGE_CUT_MOTOR_BASEVOLTAGE,       // 打边刀盘电机基准电压异常
    EV_ERROR_EDGE_CUT_MOTOR_HALL,              // 打边刀盘电机霍尔异常
    EV_ERROR_EDGE_CUT_MOTOR_TEMP,              // 打边刀盘电机温度异常
    EV_ERROR_EDGE_CUT_MOTOR_OVERSPEED,         // 打边刀盘电机超速
    EV_ERROR_EDGE_STRETCH_MOTOR_OVERVOLTAGE,   // 打边伸缩电机过压
    EV_ERROR_EDGE_STRETCH_MOTOR_LACKVOLTAGE,   // 打边伸缩电机欠压
    EV_ERROR_EDGE_STRETCH_MOTOR_OVERCURRENT,   // 打边伸缩电机过流
    EV_ERROR_EDGE_STRETCH_MOTOR_STALL,         // 打边伸缩电机堵转
    EV_ERROR_EDGE_STRETCH_MOTOR_PHASEOUT,      // 打边伸缩电机断相
    EV_ERROR_EDGE_STRETCH_MOTOR_SHORTPHASE,    // 打边伸缩电机短相
    EV_ERROR_EDGE_STRETCH_MOTOR_OVERVLOAD,     // 打边伸缩电机过载
    EV_ERROR_EDGE_STRETCH_MOTOR_BASEVOLTAGE,   // 打边伸缩电机基准电压异常
    EV_ERROR_EDGE_STRETCH_MOTOR_HALL,          // 打边伸缩电机霍尔异常
    EV_ERROR_EDGE_STRETCH_MOTOR_TEMP,          // 打边伸缩电机温度异常
    EV_ERROR_EDGE_STRETCH_MOTOR_OVERSPEED,     // 打边伸缩电机超速
    EV_ERROR_CAMERA_HARD,                      // 摄像头硬件错误
    EV_ERROR_WIPERMO_OVERCURRENT,              // 雨刮器电机过流
    EV_ERROR_WIPERMO_SHORTPHASE,               // 雨刮器电机短路
    EV_ERROR_MAIN_BOARD_COMMUNICATION,         // 主板通讯异常
    EV_ERROR_CAMERA_FRONT_LEFT,                // 前视左侧摄像头硬件错误
    EV_ERROR_CAMERA_FRONT_RIGHT,               // 前视右侧摄像头硬件错误
    EV_ERROR_CAMERA_EDGE_LEFT,                 // 左延边摄像头硬件错误
    EV_ERROR_CAMERA_EDGE_RIGHT,                // 右延边摄像头硬件错误
    EV_ERROR_STOP_KEY,                         // 急停错误
    EV_ERROR_PHYSICAL_KEY_OFF,                 // 物理开关被拔离异常
    EV_ERROR_UI_BOARD_COMM,                    // UI板通讯异常
    EV_LIDAR_COMMUNICATION_ERROR,              // 雷达通信异常
    EV_LIDAR_PPS_LOSS,                         // 雷达PPS信号丢失
    EV_LIDAR_GNSS_LOSS,                        // 雷达同步时间数据丢失
    EV_LIDAR_RPM_ABNORMAL,                     // 雷达转速异常
    EV_LIDAR_STALL,                            // 雷达堵转
    EV_LIDAR_VOLTAGE_ABNORMAL,                 // 雷达供电电压异常
    EV_LIDAR_PHASE_LOSS,                       // 雷达相位丢失
    EV_LIDAR_LOW_TEMP,                         // 雷达低温异常
    EV_LIDAR_HIGH_TEMP,                        // 雷达高温异常
    EV_LIDAR_INTENSITY_19_ERROR,               // 雷达近距离障碍物
    EV_POSE_JUMP_WARNING,                      // 定位即将跳变
    EV_ERROR_BLADE_LOST_DAMAGED,               // 刀片丢失或者损坏事件
    // ============================== 以上是硬件错误 =============================================
    EV_HARD_ERROR_EVENT_END,                   // 硬件错误结束
    // ============================== 功能错误 ===================================================
    EV_PIN_ERROR,                              // PIN码输入错误
    EV_WIFI_CONFIG_PASSWD_ERROR,               // 配网密码错误
    EV_WIFI_CONFIG_ERROR,                      // 配网失败
    EV_WIFI_LINK_ERROR,                        // wifi连接错误
    EV_BT_LINK_ERROR,                          // 蓝牙连接错误
    EV_ERROR_MAP_BUILD_FAIL,                   // 建图失败
    EV_ERROR_MAP_BUILD_OBSTACLE,               // 首次建图时遇到障碍物
    EV_ERROR_SHUTDOWN_IN_CHARGING,             // 充电中按键关机
    EV_ERROR_LOW_BATTERY_TO_DO_TASK,           // 低电不能启动
    EV_ERROR_CAN_NOT_DO_TASK_ON_SLOPE,         // 斜坡不能启动
    EV_ERROR_START_POINT_ON_CHARGER,           // 桩上不能启动定点割草
    EV_ERROR_NO_MAP_START_GLOBAL_MOW,          // 无地图不能启动全局割草
    EV_ERROR_START_TASK_OUT_BOUNDARY_MAP,      // 界外不能启动任务
    EV_ERRO_RAIN_CAN_NOT_DO_TASK,              // 下雨不能启动任务            
    EV_ERROR_NAVI_PLAN_TRAPPED,                // 机器无法规划离开困境
    EV_ERROR_NAVI_INTO_FORBID_AREA,            // 机器无法规划离开禁区
    EV_ERROR_PHYSICAL_OUT_OF_MAP,              // 机器出工作区域
    EV_ERROR_PHYSICAL_OUT_OF_SAFETY_FENCE,     // 机器出安全栅栏
    EV_ERROR_START_GLOBAL_MOW_BEYOND_MAP,      // 地图外不能进行全局割草 

    //传感器数据读取失败错误事件
    EV_ERROR_FAIL_READ_RTK_DATA,                //读取RTK数据失败
    EV_ERROR_FAIL_READ_IMU_DATA,                //读取IMU数据失败
    EV_ERROR_FAIL_READ_ODO_DATA,                //读取odo数据失败
    EV_ERROR_FAIL_READ_VIO_DATA,     

    // RTK异常检测事件
    EV_ERROR_RTK_BASE_RTK_COMM,                // RTK基站RTK模块通讯异常
    EV_ERROR_RTK_BASE_IMU_COMM,                // RTK基站IMU通讯异常
    EV_ERROR_RTK_BASE_MOVE,                    // RTK基站异常移动
    EV_ERROR_RTK_BASE_SLOPE,                   // RTK基站异常倾斜
    EV_ERROR_LORA_MOBILE_LORA_COMM,            // LORA移动站LORA模块通讯异常
    EV_ERROR_LORA_MOBILE_NOT_PAIR,             // LORA移动站未配对
    EV_ERROR_LORA_MOBILE_BASE_COMM,            // LORA移动站基站通讯异常
    EV_ERROR_LORA_MOBILE_PAGE_TIMEOUT,         // LORA移动站数据分包超时
    EV_ERROR_LORA_MOBILE_PACKAGE_TIMEOUT,      // LORA移动站数据整包超时
    EV_ERROR_LORA_MOBILE_BASE_COMM_TIMEOUT,    // LORA移动站基站通讯超时
    EV_ERROR_RTK_MOBILE_RTK_COMM,              // RTK移动站RTK模块通讯异常
    EV_ERROR_RTK_MOBILE_RTK_TIMEOUT,           // RTK移动站RTK模块通讯超时
    EV_ERROR_RTK_MOBILE_POSE_QUAL,             // RTK移动站无差分数据
    EV_ERROR_RTK_HARDWARE,                     // RTK移动站硬件异常
    EV_ERROR_RTK_COMM,                         // RTK移动站通讯异常
    EV_ERROR_RTK_NOT_PAIR,                     // RTK未进行配对
    EV_ERROR_RTK_QUAL_LOW,                     // RTK信号差
    EV_ERROR_RTK_BASE_SCORE_LOW,               // RTK基站打分低
    EV_ERROR_RTK_FAILURE_TIMEOUT,              // RTK失效超时
    EV_ERROR_RTK_FAILURE_TIMEOUT_RECOVERY,     // RTK失效超时恢复
    EV_ERROR_LIDAR_FAILURE_TIMEOUT,            // lidar失效超时
    EV_ERROR_LIDAR_LOAD_FILE,                  // lidar加载文件失败

    EV_ERROR_EMERGENCY_STOP_NOT_RECOVERY,      // 急停未解除安规
    EV_ERROR_NO_SENSOR_DATA,                   // 导航检测到无感知数据时发出
    EV_ERROR_RTK_MOVED_NEED_DELETE_MAP,        // RTK基站被搬动，需要用户删除地图               
    EV_ERROR_LEAVE_CHARGER_TIMEOUT,            // 离桩超时
    EV_ERROR_BUILD_MAP_NOT_START_FROM_CHARGER, // 新建地图未从充电桩启动
    EV_ERROR_RTK_BASE_HAS_MOVED_OR_TILT,       // RTK基站移动或倾斜  
    EV_ERROR_LEAVE_CHARGER_FAIL,               // 下桩失败
    // 倒草框电机异常
    EV_ERROR_RX_STATE,                          // 倒草电机接收总线断线
    EV_ERROR_MOTORBREAK_300MA_UP,               // 倒草电机上行失效
    EV_ERROR_MOTORBREAK_300MA_DOWN,             // 倒草电机下行失效
    EV_ERROR_OVER_CURRENT,                      // 倒草电机过流
    EV_ERROR_MOTORBREAK_ADC,                    // 倒草电机ADC检测线断
    EV_ERROR_MOTORBREAK_MOTOR_6000MA,           // 倒草电机motord断线6A
    EV_ERROR_POWLOW_FG,                         // 倒草电机低电压标志位
    EV_ERROR_MILLIMETER_WAVE_BREAK,             // 毫米波损坏
    EV_ERROR_MILLIMETER_WAVE_BLIND_LONGTIME,    // 毫米波长时间盲区触发
    EV_ERROR_MILLIMETER_WAVE_NO_IRON,           // 毫米波无底部铁片

    EV_ERROR_UP_OC_BREAK,                       // 上行光耦损坏 
    EV_ERROR_DOWN_OC_BREAK,                     // 下行光耦损坏
    EV_ERROR_GRASS_HALL_BREAK,                  // 集草框霍尔损坏
    EV_ERROR_DEFLECTOR_HALL_BREAK,              // 集草框霍尔损坏
    // error event end
    EV_ERROR_EVENT_END,

    // ================================ FUSION EVENTS ===========================================
    EV_FUSION_EVENT_START = 7000,                     //融合事件开始
    EV_FUSION_RTK_INITIALIZATION,                     //RTK初始化请求事件
    EV_FUSION_RTK_RELOCATION,                         //RTK重定位请求事件
    EV_FUSION_RTK_INITIALIZATION_STATE,               //RTK初始化状态事件
    EV_FUSION_RTK_RELOCATION_STATE,                   //RTK重定位状态事件
    EV_FUSION_RTK_INIT_STOP,                          //结束rtk初始化
    EV_ERROR_RTK_AND_LIDAR_FAIL_VIO_TIMEOUT,          // RTK和雷达失效，VIO干20分钟后未恢复报错
    EV_FUSION_EVENT_END,                              //融合事件结束
    // ================================ FACTORY EVENTS ===========================================
    EV_FACTORY_EVENT_START = 8000,             //工厂事件开始
    EV_IR_CONTROL,                             // 红外遥控数据
    EV_MAIN_BOARD_SN,                          // 主板SN
    EV_BOARD_VERSION,                          // 版本号
    EV_SENSOR_BOARD_CTRL_MOD,                  // 430板控制mod
    EV_CAMERA_IMU_FAIL,                        // 相机IMU异常
    EV_ALGORITHM_FACTORY_START,                // 算法产测开始
    EV_BOOT_VERSION,                           // boot版本号
    EV_CTRL_BOARD_FACTORY_MODE,                // 单板产测模式请求：[CAN板号, 模式]
    EV_BOARD_FACTORY_MODE_RESULT,              // 单板产测模式结果：[CAN板号, 模式, 成功标志]
    EV_CTRL_WHOLE_MACHINE_FACTORY,             // 整机产测请求：[CAN板号, CanCtrlWholeMachineFactory]
    EV_WHOLE_MACHINE_FACTORY_RESULT,           // 整机产测反馈：[源板号, CanCtrlWholeMachineFactoryAck]
    EV_QUERY_CHARGE_BASE,                     // 充电桩信息查询请求
    EV_CHARGE_BASE_RESULT,                    // 充电桩查询反馈：ModBoardChargeBaseVerInfoFb
    EV_IMU_CALIB_DATA,                         // IMU标定采样数据：ModIMUCalibrationTestFb
    EV_FACTORY_NRTK_START,                    // 请求 PPP RTK 冷启动并开始采集 GGA
    EV_FACTORY_NRTK_STOP,                     // 停止采集
    EV_FACTORY_NRTK_START_RESULT,             // 冷启动指令写入结果，uint8_t
    EV_FACTORY_NRTK_GGA,                      // 已校验 GGA，FctNrtkGgaSample
    EV_PCBA_UART_CHECK,                       // 短接回环请求：uint8_t 端口号 2/3/7
    EV_PCBA_UART_RESULT,                      // 短接回环结果：[端口号, 成功标志]
    EV_PCBA_CAN_TX,                           // CAN 测试帧发送请求：uint8_t 序号
    EV_PCBA_CAN_TX_RESULT,                    // CAN 测试帧发送结果：[序号, 成功标志]
    EV_FACTORY_EVENT_END,                      // 工厂事件结束
    // ================================ MONITOR EVENTS ===========================================
    EV_MONITOR_EVENT_START = 9000,             // monitor事件开始
    EV_MOWER_DEBUGGER_AREA_SET,                // 支持上位机对割草区域操作；
    EV_MOWER_DEBUGGER_AREA_SET_RESPONSE,       // 支持上位机对割草区域操作的应答；
    EV_ROBOT_MAINTENANCE,                      // 设备维护功能数据统计上报；
    EV_ROBOT_MAINTENANCE_START,                // 设备维护功能启动；
    EV_ROBOT_MAINTENANCE_STOP,                 // 设备维护功能停止；
    EV_ROBOT_MAINTENANCE_RESET,                // 设备维护功能数据重置；
    EV_DEBUGER_FIRMWARE_DOWNLOAD_PROGRESS,     // OTA固件下载进度；
    EV_LIDAR_POINT_CLOUD_UPLOAD,               // 雷达点云上报；
    EV_MONITOR_EVENT_END,                      // monitor事件结束
    EV_FUSION_RTK_RELOCATION_REQUEST,          // 融合RTK重定位请求
    EV_UI_BORAD_INFO_REQUEST,                  //ui面板信息获取请求
    EV_UI_BORAD_INFO_RESPONSE,                 //ui面板信息获取响应
    EV_CPU_USAGE_HIGH,                         // CPU使用率过高
    EV_OEM_SPACE_FULL,                         // /oem空间写满
    EV_USERDATA_SPACE_FULL,                    // /userdata空间写满
    EV_TMP_SPACE_FULL,                         // /tmp空间写满
    EV_NODE_EXIT_MPMT,                         // mpmt节点退出
    EV_NODE_EXIT_ZHUB,                         // zhub节点退出
    EV_NODE_EXIT_CARRIER,                      // carrier节点退出
    EV_NODE_EXIT_MPSLAM,                       // mpslam节点退出
    EV_NODE_EXIT_FUSIONP,                      // fusionp节点退出
    EV_NODE_EXIT_SENSOR_NODE,                  // sensor_node节点退出
    EV_NODE_EXIT_MPTASK,                       // mptask节点退出
    EV_NODE_EXIT_UI,                           // ui节点退出
    EV_NODE_EXIT_IOT,                          // iot节点退出
    EV_ERROR_KERNEL_CRASH_REBOOT,              // 内核崩溃重启
    // ================================ LDSLAM EVENTS ===========================================
    EV_LDSLAM_EVENT_START = 10000, // LDSLAM事件开始
    EV_LDSLAM_BUILD_MAP_FAIL,      // 建图失败事件
    EV_LDSLAM_RELOCATION_SUCCESS,  // 融合RTK重定位成功
    EV_LDSLAM_EVENT_END,           // LDSLAM事件结束

    // 埋点相关
    // vio Lost
    EV_LDSLAM_VLOST_DATA_LOST,       // 前后两帧camera的时间差过大
    EV_LDSLAM_VLOST_POSE_DRIFT,      // VIO 漂移
    EV_LDSLAM_VLOST_CONT_DRIFT,      // VIO位姿与odom差异过大
    EV_LDSLAM_VLOST_LOW_FEATURE,     // 特征点数过少
    EV_LDSLAM_VLOST_BIAS_ERR,        // IMU偏移优化错误
    EV_LDSLAM_VLOST_EXT_ERR,         // 外参优化错误

    // vio 耗时相关
    EV_LDSLAM_VTIME_PROC_OVERTIME,    // 每帧处理耗时过大
    EV_LDSLAM_TIME_OUT_DELAY,        // 输出时延过大
    EV_LDSLAM_TIME_FRAME_DROP,       // 丢帧

    // 雷达重定位相关
    EV_LDSLAM_RELOC_PT_LACK,         // 点数过少
    EV_LDSLAM_RELOC_FAIL,            // 达不到阀值要求

    // 传感器数据相关
    EV_LDSLAM_SENSOR_IMU_TS,         // IMU时间戳跳变或倒序
    EV_LDSLAM_SENSOR_LIDAR_TS,       // 雷达时间戳跳变或倒序
    EV_LDSLAM_SENSOR_CAM_TS,         // 相机时间戳跳变或倒序
    EV_LDSLAM_SENSOR_ODOM_TS,        // odom时间戳跳变或倒序
    EV_LDSLAM_SENSOR_LIDAR_LESS,     // 雷达点数过少
    EV_LDSLAM_SENSOR_IMU_OVER,       // IMU数据超限
    EV_LDSLAM_SENSOR_ODOM_INVALID,   // ODOM数据无效

    // lio耗时相关
    EV_LDSLAM_LTIME_PROC_OVERTIME,   // 雷达单帧处理时间过长
    EV_LDSLAM_LTIME_OUT_DELAY,       // 输出时延过大

    EV_LDSLAM_QUAL_INIT_FAIL,        // 雷达初始化失败 
    EV_LDSLAM_MAP_STATUS_ERR,        // 建图报错
    // E102
    EV_ERROR_RTK_COMM_LORA_DISCONNECT,
    EV_ERROR_RTK_COMM_LOW_CONFIDENCE,
    EV_ERROR_RTK_COMM_NO_FIX,
    EV_ERROR_RTK_COMM_RTKVIO_FAIL,
    EV_ERROR_RTK_COMM_RTK_STATE,
    // E103
    EV_RTK_INIT_FAIL_LORA_DISCONNECT,
    EV_RTK_INIT_FAIL_LOW_CONFIDENCE,
    EV_RTK_INIT_FAIL_NO_FIX,
    EV_RTK_INIT_FAIL_NO_DONE,
    EV_RTK_INIT_FAIL_NRTK,
    EV_RTK_INIT_FAIL_RTK_STATE,
    // E304
    EV_RELOCATION_FAIL_LORA_DISCONNECT,
    EV_RELOCATION_FAIL_LOW_CONFIDENCE,
    EV_RELOCATION_FAIL_NO_FIX,
    EV_RELOCATION_FAIL_NO_ACTION,
    EV_RELOCATION_FAIL_RTK_STATE,
    
    EV_UPDATE_CAN_LEFT_WHEEL_FIRMWARE,  // 升级左驱动板固件
    EV_UPDATE_CAN_RIGHT_WHEEL_FIRMWARE,  // 升级右驱动板固件
    EV_FB_LEFT_STEER_MODULE_FACTORY,    // 左舵机组件产测回复(0x1E0), carrier转factory回上位机
    EV_FB_RIGHT_STEER_MODULE_FACTORY,   // 右舵机组件产测回复(0x1E1), carrier转factory回上位机

    // ================================ WEBOTS EVENTS ===========================================
    EV_WEBOTS_EVENT_START = 20000,// WEBOTS事件开始
    EV_WEBOTS_EVENT_RESET, // WEBOTS重置事件

    // max event id
    EV_MAX
} EventEnum;

#define EV_CNT_INFO (EV_INFO_EVENT_END - EV_INFO_EVENT_START)
#define EV_CNT_TASK (EV_TASK_EVENT_END - EV_TASK_EVENT_START)
#define EV_CNT_NAVIGATOR (EV_NAVI_EVENT_END - EV_NAVI_EVENT_START)
#define EV_CNT_VSLAM (EV_VSLAM_EVENT_END - EV_VSLAM_EVENT_START)
#define EV_CNT_ERROR (EV_ERROR_EVENT_END - EV_ERROR_EVENT_START)
#define EV_CNT_FUSION (EV_FUSION_EVENT_END - EV_FUSION_EVENT_START)
#define EV_CNT_FACTORY (EV_FACTORY_EVENT_END - EV_FACTORY_EVENT_START)
#define EV_CNT_MONITOR (EV_MONITOR_EVENT_END - EV_MONITOR_EVENT_START)
#define EV_CNT_LDSLAM (EV_LDSLAM_EVENT_END - EV_LDSLAM_EVENT_START)

#define EV_CNT_TOTAL (EV_CNT_INFO + EV_CNT_TASK + EV_CNT_NAVIGATOR + EV_CNT_VSLAM + EV_CNT_ERROR + EV_CNT_FUSION + EV_CNT_FACTORY + EV_CNT_MONITOR + EV_CNT_LDSLAM)
