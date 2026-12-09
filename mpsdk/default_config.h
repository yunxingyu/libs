
#pragma once

//////////////////////////////////////////////////////////////
// Hardware Configurations
//////////////////////////////////////////////////////////////
#if defined(PLATFORM_mr527)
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

    //////////////////////////////////////////////////////////////
    // mr527无这些硬件配置，定义为空/0，避免编译报错
    //////////////////////////////////////////////////////////////
    #ifndef EDGE_LIDAR_POWER_GPIO_NAME
        #define EDGE_LIDAR_POWER_GPIO_NAME ""
    #endif
    #ifndef EDGE_LIDAR_POWER_GPIO_PIN
        #define EDGE_LIDAR_POWER_GPIO_PIN 0
    #endif
    #ifndef EDGE_LIDAR_SERIAL_PORT
        #define EDGE_LIDAR_SERIAL_PORT ""
    #endif
    #ifndef EDGE_LIDAR_SERIAL_BAUDRATE
        #define EDGE_LIDAR_SERIAL_BAUDRATE 0
    #endif
    #ifndef PERIPHERAL_BOARD_SERIAL_PORT
        #define PERIPHERAL_BOARD_SERIAL_PORT ""
    #endif
      #ifndef PERIPHERAL_BOARD_SERIAL_BAUDRATE
        #define PERIPHERAL_BOARD_SERIAL_BAUDRATE 0
    #endif
    #ifndef POWER_GPIO_NAME
        #define POWER_GPIO_NAME ""
    #endif
    #ifndef POWER_GPIO_PIN
        #define POWER_GPIO_PIN 0
    #endif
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
        #define MAIN_BOARD_SERIAL_PORT ""
    #endif
    #ifndef CARRIER_MCU_SERIAL_PORT
        #define CARRIER_MCU_SERIAL_PORT "/dev/ttyS9"
    #endif
    #ifndef UI_BOARD_SERIAL_PORT
        #define UI_BOARD_SERIAL_PORT "/dev/ttyS7"
    #endif
    #ifndef EDGE_LIDAR_SERIAL_PORT
        #define EDGE_LIDAR_SERIAL_PORT "/dev/ttyS11"   // 沿边割草 2D 线激光雷达
    #endif
    #ifndef EDGE_LIDAR_SERIAL_BAUDRATE
        #define EDGE_LIDAR_SERIAL_BAUDRATE 921600
    #endif
    #ifndef EDGE_LIDAR_POWER_GPIO_NAME
        #define EDGE_LIDAR_POWER_GPIO_NAME "/dev/gpiochip4"  // RK3576 GPIO4_C2（全局 146）
    #endif
    #ifndef EDGE_LIDAR_POWER_GPIO_PIN
        #define EDGE_LIDAR_POWER_GPIO_PIN 18                  // GPIO4_C2: bank C(2)*8 + pin2 = 18
    #endif
    #ifndef IR_IMG_SERIAL_PORT
        #define IR_IMG_SERIAL_PORT "/dev/ttyACM0"   // MLX90642 红外热成像 (USB CDC ACM)
    #endif
    #ifndef IR_IMG_SERIAL_BAUDRATE
        #define IR_IMG_SERIAL_BAUDRATE 115200
    #endif
    #ifndef PERIPHERAL_BOARD_SERIAL_PORT
        #define PERIPHERAL_BOARD_SERIAL_PORT "/dev/ttyS1"
    #endif
      #ifndef PERIPHERAL_BOARD_SERIAL_BAUDRATE
        #define PERIPHERAL_BOARD_SERIAL_BAUDRATE 460800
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
        #define LORA_SERIAL_TX_PORT "/dev/ttyS8"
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
        #define FILL_LIGHT_GPIO_NAME "/dev/gpiochip2"
    #endif
    #ifndef FILL_LIGHT_GPIO_PIN
        #define FILL_LIGHT_GPIO_PIN 18
    #endif
    // 主板 OTA 期间算法板电源保持 GPIO：主板升级复位重启时其电源输出会跌落，
    // 会把算法板（SoC）带掉电；升级前拉高保持算法板供电，升级结束/失败后拉低释放
    #ifndef POWER_GPIO_NAME
        #define POWER_GPIO_NAME "/dev/gpiochip2"
    #endif
    #ifndef POWER_GPIO_PIN
        #define POWER_GPIO_PIN 10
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

//////////////////////////////////////////////////////////////
// 主板 OTA 期间算法板电源保持 GPIO
// 主板升级复位重启时其电源输出会跌落，会把算法板（SoC）带掉电；
// 升级前拉高保持算法板供电，升级结束/失败后拉低释放。
// 实际值在 rk3576 平台段给出；此处为其他平台的兜底，可在构建时用 -D 覆盖。
//////////////////////////////////////////////////////////////
#ifndef POWER_GPIO_NAME
    #define POWER_GPIO_NAME "/dev/gpiochip2"
#endif
#ifndef POWER_GPIO_PIN
    #define POWER_GPIO_PIN 10
#endif

//////////////////////////////////////////////////////////////
// RS (RoboSense) Lidar GPIO Configurations
// 默认按 RK3576 引脚给出,其他平台若使用 RS 雷达,请在构建时用 -D 覆盖。
//////////////////////////////////////////////////////////////
#ifndef RK_LIDAR_POWER_GPIO_NAME
    #define RK_LIDAR_POWER_GPIO_NAME "/dev/gpiochip4"  // RK3576 GPIO4_C1（全局 145）
#endif
#ifndef RK_LIDAR_POWER_GPIO_PIN
    #define RK_LIDAR_POWER_GPIO_PIN 17
#endif
#ifndef RK_LIDAR_WORK_GPIO1_NAME
    #define RK_LIDAR_WORK_GPIO1_NAME "/dev/gpiochip4"  // GPIO4_A5（全局 133）
#endif
#ifndef RK_LIDAR_WORK_GPIO1_PIN
    #define RK_LIDAR_WORK_GPIO1_PIN 5
#endif
#ifndef RK_LIDAR_WORK_GPIO2_NAME
    #define RK_LIDAR_WORK_GPIO2_NAME "/dev/gpiochip4"  // GPIO4_A7（全局 135）
#endif
#ifndef RK_LIDAR_WORK_GPIO2_PIN
    #define RK_LIDAR_WORK_GPIO2_PIN 7
#endif
#ifndef RK_LIDAR_WORK_GPIO3_NAME
    #define RK_LIDAR_WORK_GPIO3_NAME "/dev/gpiochip3"  // GPIO3_A2（全局 98）
#endif
#ifndef RK_LIDAR_WORK_GPIO3_PIN
    #define RK_LIDAR_WORK_GPIO3_PIN 2
#endif
#ifndef RK_LIDAR_WORK_GPIO4_NAME
    #define RK_LIDAR_WORK_GPIO4_NAME "/dev/gpiochip3"  // GPIO3_A3（全局 99）
#endif
#ifndef RK_LIDAR_WORK_GPIO4_PIN
    #define RK_LIDAR_WORK_GPIO4_PIN 3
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

#ifndef CAMERA_COUNT
    #define CAMERA_COUNT 2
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


#ifndef ZMQ_VIR_SERIAL_RX_URL
#define ZMQ_VIR_SERIAL_RX_URL "tcp://*:27797"
#endif

#ifndef ZMQ_VIR_SERIAL_TX_URL
#define ZMQ_VIR_SERIAL_TX_URL "tcp://*:5556"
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

#ifndef CONFIG_MANAGER_GLOBAL_PATH
    #define CONFIG_MANAGER_GLOBAL_PATH "/oem/mowpack/configs/global.json"
#endif

// 机型配置文件路径（按 SN 候选码命中机型条目），由 model_info.cpp 首次调用一次性加载
#ifndef MODEL_CONFIG_PATH
    #define MODEL_CONFIG_PATH "/oem/mowpack/configs/model_config.json"
#endif

#ifndef CONFIG_MANAGER_USER_PATH
    #define CONFIG_MANAGER_USER_PATH "/userdata/mp_data/user_config.json"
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

#ifndef SHM_BACK_CAMERA_QUEUE
    #define SHM_BACK_CAMERA_QUEUE "/tmp/shm/mp_back_camera_queue"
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
#define SHM_EDGE_LIDAR_QUEUE "/tmp/shm/mp_edge_lidar_queue"   // 沿边割草 2D 线激光雷达点云
#define SHM_IR_IMG_QUEUE "/tmp/shm/mp_ir_img_queue"           // MLX90642 红外热成像数据


#ifndef EVENT_STATISTIC_FILE
    #define EVENT_STATISTIC_FILE "/tmp/event_statistic.txt"
#endif

#ifndef UPDATE_PACKAGE_DIR
    #define UPDATE_PACKAGE_DIR "/tmp/mowpack_tmp/"
#endif

#ifndef SILENT_UPDATE_PACKAGE_DIR
    // 静默升级固件路径（持久化分区，区别于正常OTA的 /tmp 临时区）：
    // - 正常OTA：UPDATE_PACKAGE_DIR(/tmp/mowpack_tmp/)，用户在场，重启可重新下载
    // - 静默OTA：SILENT_UPDATE_PACKAGE_DIR(/userdata/ota/)，后台下载需跨重启持久化续传
    #define SILENT_UPDATE_PACKAGE_DIR "/userdata/ota/"
#endif

// MCU 固件包子目录（相对 OTA 解压根目录），由 update_task 按 update_mode_ 拼接根前缀
// (UPDATE_PACKAGE_DIR / SILENT_UPDATE_PACKAGE_DIR)，以支持正常/静默OTA固件路径分离。
// 正常模式下 update_dir_+SUBDIR 与下方 *_UPDATE_FIRMWARE_PATH 绝对宏等价，行为不变。
#define MCU_BINS_MAIN_BOARD_SUBDIR          "mcu_bins/main_board_bins/"
#define MCU_BINS_EXTEN_BOARD_SUBDIR         "mcu_bins/exten_board_bins/"
#define MCU_BINS_RTK_BOARD_SUBDIR           "mcu_bins/rtk_board_bins/"
#define MCU_BINS_RTK_MODULE_SUBDIR          "mcu_bins/rtk_module_bins/"
#define MCU_BINS_CHARGE_BOARD_SUBDIR        "mcu_bins/charge_board_bins/"
#define MCU_BINS_UI_BOARD_SUBDIR            "mcu_bins/ui_board_bins/"
#define MCU_BINS_CUTTER_BOARD_SUBDIR        "mcu_bins/cutter_board_bins/"
#define MCU_BINS_GRASS_COLLECT_BOARD_SUBDIR "mcu_bins/grass_collection_board_bins/"
#define MCU_BINS_EDGE_BOARD_SUBDIR          "mcu_bins/edge_cutter_board_bins/"
#define MCU_BINS_PERIPHERAL_BOARD_SUBDIR    "mcu_bins/peripheral_board_bins/"
#define MCU_BINS_STEER_BOARD_SUBDIR         "mcu_bins/steer_board_bins/"
#define MCU_BINS_DRIVE_BOARD_SUBDIR         "mcu_bins/drive_board_bins/"
#define MCU_BINS_LIDAR_SUBDIR               "mcu_bins/lidar_bins/"
#define UPDATE_BASE_RTK_MODULE_FLAG_NAME    "update_base_rtk_module_flag"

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
#define REMOTE_MAP  "/userdata/mp_data/maps/remote_map.json"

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
#define RTK_INIT_PARA_FILE   "/tmp/run/last_record/rtk_init_para.json"     // rtk初始化参数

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