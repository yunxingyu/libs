
#pragma once

//////////////////////////////////////////////////////////////
// Hardware Configurations
//////////////////////////////////////////////////////////////
#if defined(PLATFORM_ssd222d)
    #ifndef ADC_RAIN_SENSOR_PATH
        #define ADC_RAIN_SENSOR_PATH "/dev/sar0"
    #endif
    #ifndef ADC_TEMPERATURE_SENSOR_PATH
        #define ADC_TEMPERATURE_SENSOR_PATH "/dev/sar1"
    #endif
    #ifndef LED_SPI_DEVICE_NAME
        #define LED_SPI_DEVICE_NAME "/dev/spidev0.0"
    #endif
    #ifndef LED_POWER_GPIO_NAME
        #define LED_POWER_GPIO_NAME "/dev/gpiochip0"
    #endif
    #ifndef LED_POWER_GPIO_PIN
        #define LED_POWER_GPIO_PIN 48
    #endif
    #ifndef MAIN_BOARD_SERIAL_PORT
        #define MAIN_BOARD_SERIAL_PORT "/dev/ttyS2"
    #endif    
    #ifndef CARRIER_MCU_SERIAL_PORT
        #define CARRIER_MCU_SERIAL_PORT "/dev/ttyAS2"
    #endif
    #ifndef SENSOR_SYNC_GPIO_NAME
        #define SENSOR_SYNC_GPIO_NAME "/dev/gpiochip0"
    #endif
    #ifndef SENSOR_SYNC_GPIO_PIN
        #define SENSOR_SYNC_GPIO_PIN
    #endif
    #define LORA_SERIAL_RX_PORT ""
    #define LORA_SERIAL_TX_PORT ""
    #define LORA_GPIO_PATH ""
    #define M0_LORA_GPIO_PIN 288
    #define M1_LORA_GPIO_PIN 289
#elif defined(PLATFORM_ssu9386)
    #define ADC_RAIN_SENSOR_PATH ""
    #define ADC_TEMPERATURE_SENSOR_PATH ""
    #define LED_SPI_DEVICE_NAME ""
    #define LED_POWER_GPIO_NAME ""
    #define LED_POWER_GPIO_PIN 48

// 新板子串口
#elif defined(PLATFORM_mr527)
    #ifndef ADC_RAIN_SENSOR_PATH
        #define ADC_RAIN_SENSOR_PATH "/dev/sar0"
    #endif
    #ifndef ADC_TEMPERATURE_SENSOR_PATH
        #define ADC_TEMPERATURE_SENSOR_PATH "/dev/sar1"
    #endif
    #ifndef LED_SPI_DEVICE_NAME
        #define LED_SPI_DEVICE_NAME "/dev/spidev0.0"
    #endif
    #ifndef LED_POWER_GPIO_NAME
        #define LED_POWER_GPIO_NAME "/dev/gpiochip0"
    #endif
    #ifndef LED_POWER_GPIO_PIN
        #define LED_POWER_GPIO_PIN 48
    #endif
    #ifndef MAIN_BOARD_SERIAL_PORT
        #define MAIN_BOARD_SERIAL_PORT "/dev/ttyAS7"
    #endif
    #ifndef CARRIER_MCU_SERIAL_PORT
        #define CARRIER_MCU_SERIAL_PORT "/dev/ttyAS6"
    #endif
    #ifndef UI_BOARD_SERIAL_PORT
        #define UI_BOARD_SERIAL_PORT "/dev/ttyAS3"
    #endif
    #ifndef SENSOR_SYNC_GPIO_NAME
        #define SENSOR_SYNC_GPIO_NAME "/dev/gpiochip1"
    #endif
    #ifndef SENSOR_SYNC_GPIO_PIN
        #define SENSOR_SYNC_GPIO_PIN  224
    #endif
    #ifndef LTE_SERIAL_PORT
        #define LTE_SERIAL_PORT "/dev/ttyUSB2"
    #endif
    #ifndef LORA_SERIAL_RX_PORT
        #define LORA_SERIAL_RX_PORT "/dev/ttyAS3"
    #endif
    #ifndef LORA_SERIAL_TX_PORT
        #define LORA_SERIAL_TX_PORT "/dev/ttyAS5"
    #endif
    #ifndef LORA_GPIO_PATH
        #define LORA_GPIO_PATH "/dev/gpiochip1"
    #endif
    #ifndef M0_LORA_GPIO_PIN
        #define M0_LORA_GPIO_PIN 100
    #endif
    #ifndef M1_LORA_GPIO_PIN
        #define M1_LORA_GPIO_PIN 101
    #endif
    #ifndef FILL_LIGHT_GPIO_NAME
        #define FILL_LIGHT_GPIO_NAME "/dev/gpiochip1"
    #endif
    #ifndef FILL_LIGHT_GPIO_PIN
        #define FILL_LIGHT_GPIO_PIN 103
    #endif
    #ifndef PWM_MOTOR_POWER_GPIO_NAME
        #define PWM_MOTOR_POWER_GPIO_NAME "/dev/gpiochip1"
    #endif
    #ifndef PWM_MOTOR_POWER_GPIO_PIN
        #define PWM_MOTOR_POWER_GPIO_PIN 102
    #endif
    #ifndef PWM_MOTOR_CHIP_ID
        #define PWM_MOTOR_CHIP_ID 0
    #endif
    #ifndef PWM_MOTOR1_CHANNEL
        #define PWM_MOTOR1_CHANNEL 7
    #endif
    #ifndef PWM_MOTOR2_CHANNEL
        #define PWM_MOTOR2_CHANNEL 11
    #endif
    #ifndef PWM_MOTOR3_CHANNEL
        #define PWM_MOTOR3_CHANNEL 10
    #endif
    #ifndef PWM_MOTOR4_CHANNEL
        #define PWM_MOTOR4_CHANNEL 13
    #endif
    #ifndef WIPER1_GPIO_NAME
        #define WIPER1_GPIO_NAME 32
    #endif
    #ifndef WIPER2_GPIO_NAME
        #define WIPER2_GPIO_NAME 33
    #endif
    #ifndef WIPER3_GPIO_NAME
        #define WIPER3_GPIO_NAME 357
    #endif
    #ifndef WIPER4_GPIO_NAME
        #define WIPER4_GPIO_NAME 358
    #endif
// 老板子串口
// #elif defined(PLATFORM_mr527)
//     #ifndef ADC_RAIN_SENSOR_PATH
//         #define ADC_RAIN_SENSOR_PATH "/dev/sar0"
//     #endif
//     #ifndef ADC_TEMPERATURE_SENSOR_PATH
//         #define ADC_TEMPERATURE_SENSOR_PATH "/dev/sar1"
//     #endif
//     #ifndef LED_SPI_DEVICE_NAME
//         #define LED_SPI_DEVICE_NAME "/dev/spidev0.0"
//     #endif
//     #ifndef LED_POWER_GPIO_NAME
//         #define LED_POWER_GPIO_NAME "/dev/gpiochip0"
//     #endif
//     #ifndef LED_POWER_GPIO_PIN
//         #define LED_POWER_GPIO_PIN 48
//     #endif
//     #ifndef MAIN_BOARD_SERIAL_PORT
//         #define MAIN_BOARD_SERIAL_PORT "/dev/ttyAS7"
//     #endif
//     #ifndef CARRIER_MCU_SERIAL_PORT
//         #define CARRIER_MCU_SERIAL_PORT "/dev/ttyAS3"
//     #endif
//     #ifndef SENSOR_SYNC_GPIO_NAME
//         #define SENSOR_SYNC_GPIO_NAME "/dev/gpiochip1"
//     #endif
//     #ifndef SENSOR_SYNC_GPIO_PIN
//         #define SENSOR_SYNC_GPIO_PIN  290
//     #endif
//     #ifndef LORA_SERIAL_RX_PORT
//         #define LORA_SERIAL_RX_PORT "/dev/ttyAS2"
//     #endif
//     #ifndef LORA_SERIAL_TX_PORT
//         #define LORA_SERIAL_TX_PORT "/dev/ttyAS4"
//     #endif
//     #ifndef LORA_GPIO_PATH
//         #define LORA_GPIO_PATH "/dev/gpiochip1"
//     #endif
//     #ifndef M0_LORA_GPIO_PIN
//         #define M0_LORA_GPIO_PIN 288
//     #endif
//     #ifndef M1_LORA_GPIO_PIN
//         #define M1_LORA_GPIO_PIN 289
//     #endif
#elif defined(PLATFORM_rk3576)
    #ifndef ADC_RAIN_SENSOR_PATH
        #define ADC_RAIN_SENSOR_PATH "/dev/sar0"
    #endif
    #ifndef ADC_TEMPERATURE_SENSOR_PATH
        #define ADC_TEMPERATURE_SENSOR_PATH "/dev/sar1"
    #endif
    #ifndef LED_SPI_DEVICE_NAME
        #define LED_SPI_DEVICE_NAME "/dev/spidev0.0"
    #endif
    #ifndef LED_POWER_GPIO_NAME
        #define LED_POWER_GPIO_NAME "/dev/gpiochip0"
    #endif
    #ifndef LED_POWER_GPIO_PIN
        #define LED_POWER_GPIO_PIN 48
    #endif
    #ifndef MAIN_BOARD_SERIAL_PORT
        #define MAIN_BOARD_SERIAL_PORT "/dev/ttyS5"
    #endif
    #ifndef CARRIER_MCU_SERIAL_PORT
        #define CARRIER_MCU_SERIAL_PORT "/dev/ttyS9"
    #endif
    #ifndef UI_BOARD_SERIAL_PORT
        #define UI_BOARD_SERIAL_PORT "/dev/ttyS3"
    #endif
    #ifndef SENSOR_SYNC_GPIO_NAME
        #define SENSOR_SYNC_GPIO_NAME "/dev/gpiochip1"
    #endif
    #ifndef SENSOR_SYNC_GPIO_PIN
        #define SENSOR_SYNC_GPIO_PIN 224
    #endif
    #ifndef LTE_SERIAL_PORT
        #define LTE_SERIAL_PORT "/dev/ttyUSB2"
    #endif
    #ifndef LORA_SERIAL_RX_PORT
        #define LORA_SERIAL_RX_PORT "/dev/ttyAS3"
    #endif
    #ifndef LORA_SERIAL_TX_PORT
        #define LORA_SERIAL_TX_PORT "/dev/ttyS1"
    #endif
    #ifndef LORA_GPIO_PATH
        #define LORA_GPIO_PATH "/dev/gpiochip1"
    #endif
    #ifndef M0_LORA_GPIO_PIN
        #define M0_LORA_GPIO_PIN 100
    #endif
    #ifndef M1_LORA_GPIO_PIN
        #define M1_LORA_GPIO_PIN 101
    #endif
    #ifndef FILL_LIGHT_GPIO_NAME
        #define FILL_LIGHT_GPIO_NAME "/dev/gpiochip4"
    #endif
    #ifndef FILL_LIGHT_GPIO_PIN
        #define FILL_LIGHT_GPIO_PIN 10
    #endif
    #ifndef PWM_MOTOR_POWER_GPIO_NAME
        #define PWM_MOTOR_POWER_GPIO_NAME "/dev/gpiochip1"
    #endif
    #ifndef PWM_MOTOR_POWER_GPIO_PIN
        #define PWM_MOTOR_POWER_GPIO_PIN 102
    #endif
    #ifndef PWM_MOTOR_CHIP_ID
        #define PWM_MOTOR_CHIP_ID 0
    #endif
    #ifndef PWM_MOTOR1_CHANNEL
        #define PWM_MOTOR1_CHANNEL 7
    #endif
    #ifndef PWM_MOTOR2_CHANNEL
        #define PWM_MOTOR2_CHANNEL 11
    #endif
    #ifndef PWM_MOTOR3_CHANNEL
        #define PWM_MOTOR3_CHANNEL 10
    #endif
    #ifndef PWM_MOTOR4_CHANNEL
        #define PWM_MOTOR4_CHANNEL 13
    #endif
    #ifndef WIPER1_GPIO_NAME
        #define WIPER1_GPIO_NAME 32
    #endif
    #ifndef WIPER2_GPIO_NAME
        #define WIPER2_GPIO_NAME 33
    #endif
    #ifndef WIPER3_GPIO_NAME
        #define WIPER3_GPIO_NAME 357
    #endif
    #ifndef WIPER4_GPIO_NAME
        #define WIPER4_GPIO_NAME 358
    #endif
#elif defined(PLATFORM_host)
#ifndef ADC_RAIN_SENSOR_PATH
#define ADC_RAIN_SENSOR_PATH "/dev/sar0"
#endif
#ifndef ADC_TEMPERATURE_SENSOR_PATH
#define ADC_TEMPERATURE_SENSOR_PATH "/dev/sar1"
#endif
#ifndef LED_SPI_DEVICE_NAME
#define LED_SPI_DEVICE_NAME "/dev/spidev0.0"
#endif
#ifndef LED_POWER_GPIO_NAME
#define LED_POWER_GPIO_NAME "/dev/gpiochip0"
#endif
#ifndef LED_POWER_GPIO_PIN
#define LED_POWER_GPIO_PIN 48
#endif
#ifndef MAIN_BOARD_SERIAL_PORT
#define MAIN_BOARD_SERIAL_PORT "/dev/ttyAS7"
#endif
#ifndef CARRIER_MCU_SERIAL_PORT
#define CARRIER_MCU_SERIAL_PORT "/dev/ttyAS6"
#endif
#ifndef SENSOR_SYNC_GPIO_NAME
#define SENSOR_SYNC_GPIO_NAME "/dev/gpiochip1"
#endif
#ifndef SENSOR_SYNC_GPIO_PIN
#define SENSOR_SYNC_GPIO_PIN 224
#endif
#ifndef LTE_SERIAL_PORT
#define LTE_SERIAL_PORT "/dev/ttyUSB2"
#endif
#ifndef LORA_SERIAL_RX_PORT
#define LORA_SERIAL_RX_PORT "/dev/ttyAS3"
#endif
#ifndef LORA_SERIAL_TX_PORT
#define LORA_SERIAL_TX_PORT "/dev/ttyAS5"
#endif
#ifndef LORA_GPIO_PATH
#define LORA_GPIO_PATH "/dev/gpiochip1"
#endif
#ifndef M0_LORA_GPIO_PIN
#define M0_LORA_GPIO_PIN 100
#endif
#ifndef M1_LORA_GPIO_PIN
#define M1_LORA_GPIO_PIN 101
#endif
#ifndef FILL_LIGHT_GPIO_NAME
#define FILL_LIGHT_GPIO_NAME "/dev/gpiochip1"
#endif
#ifndef FILL_LIGHT_GPIO_PIN
#define FILL_LIGHT_GPIO_PIN 265
#endif
#ifndef PWM_MOTOR_POWER_GPIO_NAME
#define PWM_MOTOR_POWER_GPIO_NAME "/dev/gpiochip1"
#endif
#ifndef PWM_MOTOR_POWER_GPIO_PIN
#define PWM_MOTOR_POWER_GPIO_PIN 102
#endif
#ifndef PWM_MOTOR_CHIP_ID
#define PWM_MOTOR_CHIP_ID 0
#endif
#ifndef PWM_MOTOR1_CHANNEL
#define PWM_MOTOR1_CHANNEL 7
#endif
#ifndef PWM_MOTOR2_CHANNEL
#define PWM_MOTOR2_CHANNEL 11
#endif
#ifndef PWM_MOTOR3_CHANNEL
#define PWM_MOTOR3_CHANNEL 10
#endif
#ifndef PWM_MOTOR4_CHANNEL
#define PWM_MOTOR4_CHANNEL 13
#endif
#ifndef WIPER1_GPIO_NAME
#define WIPER1_GPIO_NAME 32
#endif
#ifndef WIPER2_GPIO_NAME
#define WIPER2_GPIO_NAME 33
#endif
#ifndef WIPER3_GPIO_NAME
#define WIPER3_GPIO_NAME 357
#endif
#ifndef WIPER4_GPIO_NAME
#define WIPER4_GPIO_NAME 358
#endif
#else
    #error "No ADC rain sensor path defined"
#endif

#ifndef MAIN_BOARD_SERIAL_BAUDRATE
    #define MAIN_BOARD_SERIAL_BAUDRATE 460800
#endif

#ifndef MCU_BOARD_SERIAL_BAUDRATE
    #define MCU_BOARD_SERIAL_BAUDRATE 460800
#endif

#ifndef LORA_SERIAL_BAUDRATE
    #define LORA_SERIAL_BAUDRATE 115200
#endif

#ifndef RTK_SERIAL_BAUDRATE
    #define RTK_SERIAL_BAUDRATE 460800
#endif

#ifndef LTE_SERIAL_BAUDRATE
    #define LTE_SERIAL_BAUDRATE 115200
#endif

#ifndef UI_BOARD_SERIAL_BAUDRATE
    #define UI_BOARD_SERIAL_BAUDRATE 460800
#endif

//////////////////////////////////////////////////////////////
// ZMQ Default Configurations
//////////////////////////////////////////////////////////////
#ifndef ZMQ_EVENT_BUS_PUSH_URL
    #define ZMQ_EVENT_BUS_PUSH_URL "tcp://127.0.0.1:27788"
#endif

#ifndef ZMQ_EVENT_BUS_PULL_URL  //18031. 关闭外部端口
    #define ZMQ_EVENT_BUS_PULL_URL "tcp://127.0.0.1:27788"
#endif

#ifndef ZMQ_EVENT_BUS_SUB_URL
    #define ZMQ_EVENT_BUS_SUB_URL "tcp://127.0.0.1:27789"
#endif

#ifndef ZMQ_EVENT_BUS_PUB_URL  //18031. 关闭外部端口
    #define ZMQ_EVENT_BUS_PUB_URL "tcp://127.0.0.1:27789"
#endif

#ifndef ZMQ_LOG_PUSH_URL
    #define ZMQ_LOG_PUSH_URL "tcp://127.0.0.1:27790"
#endif

#ifndef ZMQ_LOG_PULL_URL
    #define ZMQ_LOG_PULL_URL "tcp://127.0.0.1:27790"
#endif

#ifndef ZMQ_MONITOR_PUB_URL
    #define ZMQ_MONITOR_PUB_URL "tcp://*:27791"
#endif

#ifndef ZMQ_MONITOR_PUSH_URL // for cloud stream
    #define ZMQ_MONITOR_PUSH_URL "tcp://log.anthbot.com:30011"
#endif

#ifndef ZMQ_MONITOR_PULL_URL // for control mod from host
    #define ZMQ_MONITOR_PULL_URL "tcp://*:27793"
#endif

#ifndef ZMQ_APP_PULL_URL // for control mod from host
#define ZMQ_APP_PULL_URL "tcp://*:27795"
#endif

#ifndef ZMQ_APP_PUB_URL
#define ZMQ_APP_PUB_URL "tcp://*:27796"
#endif
//////////////////////////////////////////////////////////////
// File Default Configurations
//////////////////////////////////////////////////////////////

#ifndef SHM_MOD_FILE
    #define SHM_MOD_FILE "/tmp/shm/mp_mod"
#endif

#ifndef SHM_PERCEPTIONMAP_FILE
    #define SHM_PERCEPTIONMAP_FILE "/tmp/shm/perception_mp"
#endif

#ifndef SHM_PERCEPTION_LOG_FILE
    #define SHM_PERCEPTION_LOG_FILE "/tmp/shm/perception_log"
#endif

#ifndef SHM_PERCEPTION_POINT_CLOUD_LOG_FILE
    #define SHM_PERCEPTION_POINT_CLOUD_LOG_FILE "/tmp/shm/perception_point_cloud_log"
#endif

#ifndef SHM_PERCEPTION_CLOSE_LOOP_FILE
    #define SHM_PERCEPTION_CLOSE_LOOP_FILE "/tmp/shm/perception_close_loop"
#endif

#ifndef SHM_NAVIMAP_FILE
    #define SHM_NAVIMAP_FILE "/tmp/shm/navi_mp"
#endif

#ifndef SHM_NAVIMAP_SHOW_FILE
    #define SHM_NAVIMAP_SHOW_FILE "/tmp/shm/navi_mp_show"
#endif

#ifndef SHM_CFG_FILE
    #define SHM_CFG_FILE "/tmp/shm/mp_cfg"
#endif

#ifndef SHM_STA_FILE
    #define SHM_STA_FILE "/tmp/shm/mp_sta"
#endif

#ifndef SHM_PATH_FILE
    #define SHM_PATH_FILE "/tmp/shm/mp_path"
#endif

#ifndef SHM_AREA_FILE
    #define SHM_AREA_FILE "/tmp/shm/mp_area"
#endif

#ifndef SHM_LIDAR_MAP_QUEUE_FILE
    #define SHM_LIDAR_MAP_QUEUE_FILE "/tmp/shm/mp_lidar_map"
#endif

#ifndef SHM_LIDAR_STATUS_QUEUE_FILE
    #define SHM_LIDAR_STATUS_QUEUE_FILE "/tmp/shm/mp_lidar_status"
#endif

#ifndef SHM_SYSTEM_LOG_FILE
    #define SHM_SYSTEM_LOG_FILE "/tmp/shm/mp_system_log"
#endif

#ifndef SHM_SYSTEM_LOG_SIZE
    #define SHM_SYSTEM_LOG_SIZE 1024*1024
#endif

#ifndef SHM_CAMERA_ORIGIN
    #define SHM_CAMERA_ORIGIN "/tmp/shm/mp_double_camera_origin"
#endif

#ifndef SHM_CAMERA_HALF
    #define SHM_CAMERA_HALF  "/tmp/shm/mp_double_camera_half"
#endif

#ifndef SHM_CAMERA_QUARTER  
    #define SHM_CAMERA_QUARTER "/tmp/shm/mp_double_camera_quarter"
#endif

#ifndef SHM_RTK_QUEUE
    #define SHM_RTK_QUEUE  "/tmp/shm/mp_rtk_queue"
#endif

#ifndef SHM_IMU_QUEUE
    #define SHM_IMU_QUEUE  "/tmp/shm/mp_imu_queue"
#endif

#ifndef SHM_ENCODE_QUEUE
    #define SHM_ENCODE_QUEUE  "/tmp/shm/mp_encode_queue"
#endif

#ifndef SHM_LIDAR_IMU_QUEUE
    #define SHM_LIDAR_IMU_QUEUE "/tmp/shm/mp_lidar_imu_queue"
#endif

#define SHM_LIDAR_QUEUE "/tmp/shm/mp_lidar_queue"


#ifndef EVENT_STATISTIC_FILE
    #define EVENT_STATISTIC_FILE "/tmp/event_statistic.txt"
#endif

#ifndef UPDATE_PACKAGE_DIR
    #define UPDATE_PACKAGE_DIR "/tmp/mowpack_tmp/"
#endif

#ifndef MAIN_BOARD_UPDATE_FIRMWARE_PATH
    #define MAIN_BOARD_UPDATE_FIRMWARE_PATH   UPDATE_PACKAGE_DIR "mcu_bins/main_board_bins/"
#endif

#ifndef EXTENSION_BOARD_UPDATE_FIRMWARE_PATH
    #define EXTENSION_BOARD_UPDATE_FIRMWARE_PATH   UPDATE_PACKAGE_DIR "mcu_bins/exten_board_bins/"
#endif

#ifndef RTK_BOARD_UPDATE_FIRMWARE_PATH
    #define RTK_BOARD_UPDATE_FIRMWARE_PATH   UPDATE_PACKAGE_DIR "mcu_bins/rtk_board_bins/"
#endif

#ifndef RTK_MOBILE_MODULE_FIRMWARE_PATH
    #define RTK_MOBILE_MODULE_FIRMWARE_PATH   UPDATE_PACKAGE_DIR "mcu_bins/rtk_module_bins/"
#endif

#define CHARGER_FIRMWARE_PATH     UPDATE_PACKAGE_DIR "mcu_bins/charge_board_bins/"

#ifndef UPDATE_BASE_RTK_MODULE_FLAG
    #define UPDATE_BASE_RTK_MODULE_FLAG  RTK_MOBILE_MODULE_FIRMWARE_PATH "update_base_rtk_module_flag"
#endif

#define UI_BOARD_UPDATE_FIRMWARE_PATH   UPDATE_PACKAGE_DIR "mcu_bins/ui_board_bins/"

#define CUTTER_BOARD_UPDATE_FIRMWARE_PATH UPDATE_PACKAGE_DIR "mcu_bins/cutter_board_bins/"

#define GRASS_COLLECT_BOARD_UPDATE_FIRMWARE_PATH UPDATE_PACKAGE_DIR "mcu_bins/grass_collection_board_bins/"

#define LIDAR_FIRMWARE_PATH   UPDATE_PACKAGE_DIR "mcu_bins/lidar_bins/"

//配置文件
#ifndef JSON_CONFIG_NVS_FILE
    #define JSON_CONFIG_NVS_FILE "/userdata/mp_data/mowpack_config.json"   
#endif

#ifndef JSON_DEFAULT_CONFIG_NVS_FILE
    #define JSON_DEFAULT_CONFIG_NVS_FILE "/userdata/mp_data/default_config.json"   
#endif

#ifndef LOG_FILE_DIR
    #define LOG_FILE_DIR "/userdata/mp_data/logs"
#endif

#ifndef MOD_FILE_DIR
    #define MOD_FILE_DIR "/userdata/mp_data/mods"
#endif

#ifndef STA_FILE_DIR
    #define STA_FILE_DIR "/userdata/mp_data/statistics"
#endif

#ifndef MAP_FILE_DIR
    #define MAP_FILE_DIR "/userdata/mp_data/maps"
#endif

#ifndef ELEC_BRIDGE_FILE_DIR
    #define ELEC_BRIDGE_FILE_DIR "/userdata/mp_data/maps/elec_bridge.json"
#endif

#ifndef BLUETOOTH_MAP_DIR
    #define BLUETOOTH_MAP_DIR "/userdata/mp_data/maps/bluetooth_map.bin"
#endif

#ifndef BLUETOOTH_BRIDGE_DIR
    #define BLUETOOTH_BRIDGE_DIR "/userdata/mp_data/maps/bluetooth_bridge.bin"
#endif

#ifndef RTK_EPHEMERIS_FILE_DIR
    #define RTK_EPHEMERIS_FILE_DIR "/userdata/mp_data/rtk_ephemeris"
#endif

// rtk基站模块静默升级的文件
#ifndef TRACK_POINTS_PATH
#define TRACK_POINTS_PATH   "/userdata/mp_data/data_point_collection.json"      // 设备当前版本
#define TRACK_POINTS_PATH2  "/oem/mowpack/scripts/data_point_collection.json"   // ota升级新协议
#endif

#ifndef TASK_FILE_DIR
    #define TASK_FILE_DIR "/userdata/mp_data/tasks"
#endif

#ifndef TOTAL_TASK_MOW_PATH_FILE
    #define TOTAL_TASK_MOW_PATH_FILE "/userdata/mp_data/tasks/task_total_mow/path.bin"
#endif

#ifndef AREA_TASK_MOW_PATH_FILE
    #define AREA_TASK_MOW_PATH_FILE "/userdata/mp_data/tasks/task_area_mow/path.bin"
#endif

#ifndef REGION_TASK_MOW_PATH_FILE
    #define REGION_TASK_MOW_PATH_FILE "/userdata/mp_data/tasks/task_region_mow/path.bin"
#endif

#ifndef RTK_MODLUE_FIRMWARE_DIR
    #define RTK_MODLUE_FIRMWARE_DIR  "/userdata/mp_data/rtk_module_firmwares/"
#endif

// rtk基站静默升级的文件
#ifndef RTK_BASE_FIRMWARE_DIR
    #define RTK_BASE_FIRMWARE_DIR    "/userdata/mp_data/rtk_base_firmware/"
#endif

// 开机升级mowpack all的文件夹
#ifndef MOWPACK_FIRMWARE_DIR
#define MOWPACK_FIRMWARE_DIR  "/userdata/mp_data/mowpack_firmware/"
#endif

// 多地图的目录
#define MULTI_MAP_DIR  "/userdata/mp_data/multi_maps/"

// 多地图列表目录
#define MULTI_MAP_LIST_INFO "/userdata/mp_data/multi_maps/map_list.json"

#define LIDAR_VERSION_INFO_FILE "/userdata/mp_data/lidar_version_info.json"

#ifndef MUSIC_FILE_DIR
#define MUSIC_FILE_DIR "/tmp/music"
#endif

#ifndef MAX_LOG_DIR_SIZE
    #define MAX_LOG_DIR_SIZE (5 * 1024 * 1024) 
#endif

#ifndef MAX_MOD_DIR_SIZE
    #define MAX_MOD_DIR_SIZE (10 * 1024 * 1024)
#endif

#ifndef MAX_STA_DIR_SIZE
    #define MAX_STA_DIR_SIZE (5 * 1024 * 1024)
#endif

#ifndef MAX_PERCEPTION_LOG_SIZE
    #define MAX_PERCEPTION_LOG_SIZE (640 * 544 * 3 * 4)
#endif

#ifndef MAX_PERCEPTION_CLOSE_LOOP_SIZE
    #define MAX_PERCEPTION_CLOSE_LOOP_SIZE (640 * 544 * 3 * 2)
#endif

//markdata校验文件
#ifndef MARK_DATA_FILE
    #define MARK_DATA_FILE "/data/bin/sys_data/mark.data"
#endif

//记录wifi模式的文件
#ifndef WIFI_MODE
    #define WIFI_MODE "/data/cfg/wifi/wifi_mode"
#endif

//跑机模式文件
#define RUNNING_MODE_FILE  "/data/cfg/running_mode"

// 产测模式文件
#define FACTORY_TESTING_FILE "/oem/bin/factory_testing"

#define MACHINE_INFO_FILE  "/oem/bin/sys_data/factory/machine_info.json"

#define TIMING_CONFIG      "/tmp/run/config/time_setting.json" //时间设置的文件

#define AREA_SETTING       "/tmp/run/config/area_setting.json" //区域设置的文件
#define REMOTE_FORBID_AREA  "/tmp/run/config/remote_forbid_area.json" // 遥控禁区设置的文件
#define RIDABLE_AREA_SETTING    "/tmp/run/config/ridable_area_setting.json" //区域设置的文件

#ifndef TIME_RECORD_FILE
    #define TIME_RECORD_FILE "/userdata/records/time_record"
#endif

#define CLEAR_SERVER_DATA_FLAG_PATH     "/oem/bin/sys_data/factory/factory_reset.txt"   // 恢复出厂标志位

// RTC对时成功的标志
#define RTC_ADJUST_TIME_FLAG "/tmp/tmp/rtc_adjust_time_flag"

// RTK对时成功的标志
#define RTK_ADJUST_TIME_FLAG "/tmp/tmp/rtk_adjust_time_flag"

// APP对时成功的标志
#define APP_ADJUST_TIME_FLAG "/tmp/run/config/app_adjust_time_flag"

//(读写) /tmp/run/record/:存放需要关机保存的文件
#define RTK_INIT_POSE_FILE   "/tmp/run/last_record/rtk_init_pose.json"     // rtk初始化位姿

// 割草信息文件
#define   TOTAL_MOW_INFO_PATH    "/tmp/run/last_record/mow_task_info.json"
#define   CUSTOM_MOW_INFO_PATH   "/tmp/run/last_record/custom_mow_task_info.json" 
#define   BORDER_MOW_INFO_PATH   "/tmp/run/last_record/border_mow_task_info.json"
#define   AUTO_MOW_INFO_PATH     "/tmp/run/last_record/auto_mow_task_info.json"

// 系统信息文件
#define SYS_INFO_FILE "/userdata/mp_data/system_info.json"

#define OTA_ON_CHARGER_FLAG  "/userdata/mp_data/ota_on_charger_flag"

//保存内存中的文件到falsh中的脚本文件
#define SAVE_TMP_TO_FLASH_FILE    "/data/mowpack/scripts/save_all_to_flash.sh"

//恢复出厂设置的脚本文件
#define FACTORY_RESET_FILE        "/data/mowpack/scripts/factory_reset.sh"

//打包多地图的脚本文件
#define SAVE_MULTI_MAP_FILE   "/data/mowpack/scripts/save_multi_map.sh"

//还原多地图脚本文件
#define RECOVER_MAP_FILE  "/data/mowpack/scripts/recover_multi_map.sh"

//（读）/oem/bin/sys_data/:记录多个传感器坐标与车体坐标系的结构外参
#define SENSOR_EXTRINSICS_FILE "/oem/bin/sys_data/sensor_extrinsics.json"

//////////////////////////////////////////////////////////////
// Network Default Configurations
//////////////////////////////////////////////////////////////
#ifndef WIFI_NETWORK_INTERFACE
    #define WIFI_NETWORK_INTERFACE "wlan0"
#endif
#ifndef NET4G_NETWORK_INTERFACE
    #define NET4G_NETWORK_INTERFACE "usb0"
#endif

#ifndef IOT_TYPE
    #define IOT_TYPE AwsIot
#endif

#ifndef IOT_AWS_URL
    #define IOT_AWS_URL "https://mower-ay.s3.amazonaws.com/"
#endif

#ifndef CLOUD_AES128_KEY
    #define CLOUD_AES128_KEY "LDROBOTmower9416"
#endif

#ifndef CUTTER_MAX_HEIGHT
    #define CUTTER_MAX_HEIGHT  70
#endif

// 异常日志备份目录
#ifndef BACKUP_DRC_FILE_DIR
#define BACKUP_DRC_FILE_DIR "/mnt/UDISK/mp_data/backup_drcs"
#define BACKUP_DRC_NUMS 100
#endif

// 异常日志脱敏处理后存储目录
#ifndef UNSENSITIVE_BACKUP_DRC_FILE_DIR
#define UNSENSITIVE_BACKUP_DRC_FILE_DIR "/mnt/UDISK/mp_data/unsensitive_backup_drcs"
#define UNSENSITIVE_BACKUP_DRC_NUMS 200
#endif

#ifndef LADAR_DATA_DIR
#define LADAR_DATA_DIR "/mnt/UDISK/lidar_data/log"
#define LADAR_RAW_POINT_LOG "/mnt/UDISK/lidar_data/log/lidar_raw_point.log"     // 雷达单体点数帧率
#define LADAR_ODOM_TRAJ_LOG "/mnt/UDISK/lidar_data/log/odom_traj.log"           // 整机雷达算法帧率
#define LADAR_CPU_MONITOR_LOG "/mnt/UDISK/lidar_data/log/cpu_monitor.log"       // CPU主频 占用率 温度 电池仓温度
#define LADAR_DATA_TAR_LOG "/mnt/UDISK/lidar_data/log/lidar_data.tar.gz"        // 全部数据压缩包
#endif