#pragma once

#include "inttypes.h"
#include "event_def.h"
#include "event_bus.h"
#include <map>

typedef struct {
    EventEnum event_id;
    const char *event_name;
    uint8_t priority;          // 值越大，优先级越高，
    uint8_t beep_op;           // 第7Bit位: 表示先放长音还是短音(1：先长后短, 0: 先短后长);
                               // 4~6Bits位表示长音次数，0~3Bits位表示短音次数
    const char *music_name;    // 语音文件名
    uint16_t icon_op;          /* 背光代码 2bit 0-无操作 1-亮 2-灭
                                  4G代码 2bit 0-无操作 1-亮 2-灭
                                  GPS代码 2bit 0-无操作 1-亮 2-灭
                                  WIFI代码 4bit 0-无操作 1-亮 2-灭 3-闪 4-动
                                  BLE代码 2bit 0-无操作 1-亮 2-灭 3-闪
                                  电池代码 4bit 0-默认无操作 1-白显电量 2-白满红灭 3-白充电动 4-红亮白灭 5-红闪白灭 */
    uint8_t hold_long;         // 保持时间
    int8_t flash_op;           // 闪烁次数，0表示不闪烁，1表示闪烁一次，2表示闪烁两次，以此类推。
    const char *numerical_str; // 第一个字符如果时C，则显示时间，其他，则显示制定字符。
} UIEventItem;

#define ICON_BAT_BIT_NUM     0
#define ICON_BT_BIT_NUM      4
#define ICON_WIFI_BIT_NUM    6
#define ICON_GPS_BIT_NUM     10
#define ICON_FOUR_G_BIT_NUM  12
#define ICON_BK_BIT_NUM      14

#define ICON_MASK_BKLIGHT(x) (0x03 & ((x) >> ICON_BK_BIT_NUM))
#define ICON_MASK_4G(x)      (0x03 & ((x) >> ICON_FOUR_G_BIT_NUM))
#define ICON_MASK_GPS(x)     (0x03 & ((x) >> ICON_GPS_BIT_NUM))
#define ICON_MASK_WIFI(x)    (0x0F & ((x) >> ICON_WIFI_BIT_NUM))
#define ICON_MASK_BT(x)      (0x03 & ((x) >> ICON_BT_BIT_NUM))
#define ICON_MASK_BAT(x)     (0x0F & ((x) >> ICON_BAT_BIT_NUM))

#define ICON(BK, FOUR_G, GPS, WIFI, BT, BAT) (((BK) << ICON_BK_BIT_NUM) | ((FOUR_G) << ICON_FOUR_G_BIT_NUM) | ((GPS) << ICON_GPS_BIT_NUM) | \
                                              ((WIFI) << ICON_WIFI_BIT_NUM) | ((BT) << ICON_BT_BIT_NUM) | ((BAT) << ICON_BAT_BIT_NUM))

#define BEEP_LS       0x80
#define BEEP_L_CNT(x) ((x & 0x07) << 4)
#define BEEP_S_CNT(x) (x & 0x0F)

#define BK_ON  1
#define BK_OFF 2

#define WIFI_ON   1
#define WIFI_OFF  2
#define WIFI_SHAN 3
#define WIFI_DONG 4

#define BLE_ON   1
#define BLE_OFF  2
#define BLE_SHAN 3

#define FOUR_G_ON   1
#define FOUR_G_OFF  2
#define FOUR_G_SHAN 3

#define GPS_ON   1
#define GPS_OFF  2
#define GPS_SHAN  3

#define BAT_AUTO     1
#define BAT_FULL     2
#define BAT_CHARG    3
#define BAT_BAT_SHAN 4
#define BAT_LOW_SHAN 5

#define HOLD_NONE  0
#define HOLD_LONG  1
#define HOLD_1S    2
#define HOLD_10MIN 3

#define EAS(name) name, #name

#define EE_ITEM(event_id, priority, beep_op, music_name, icon_op, hold_long, flash_op, numerical_str)                        \
    {                                                                                                                   \
        event_id, { event_id, "" #event_id "", priority, beep_op, music_name, icon_op, hold_long, flash_op, numerical_str }  \
    }
#define INIT_MAP(X) std::map<EventEnum, UIEventItem>::value_type(X)

/**
 * @brief The event information map
 * key: event id; value: UIEventItem
 */
const std::map<EventEnum, UIEventItem> UIEventItemMap = {
    INIT_MAP(EE_ITEM(EV_NULL,                                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_BROADCAST,                                  0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_POWR_ON,                                    0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_USER_SHUTDOWN,                              0, BEEP_S_CNT(1), "A025", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888")),
    INIT_MAP(EE_ITEM(EV_SYSTEM_SHUTDOWN,                            0, BEEP_S_CNT(1), "A025", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888")),
    INIT_MAP(EE_ITEM(EV_FACTORY_RESET_SUCCESS,                      0, BEEP_S_CNT(2), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_SUCCESS,                        0, BEEP_S_CNT(2), "P003", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_RESET,                          0, BEEP_S_CNT(0), "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_CONNECTED_SUCCESS,                 0, BEEP_S_CNT(2), "", ICON(BK_ON, 0, 0, WIFI_ON, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_CONNECTING,                        0, BEEP_S_CNT(0), "", ICON(0, 0, 0, WIFI_SHAN, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_DISCONNECTED,                      0, BEEP_S_CNT(0), "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_AP_CREATE_SUCCESS,                     0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_NETWORK_CONNECTED,                          0, BEEP_S_CNT(2), "", ICON(BK_ON, 0, 0, WIFI_ON, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_NETWORK_DISCONNECTED,                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BT_CONNECTED,                               0, BEEP_S_CNT(2), "P001", ICON(BK_ON, 0, 0, 0, BLE_ON, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BT_CONNECTING,                              0, BEEP_S_CNT(0), "P002", ICON(0, 0, 0, 0, BLE_SHAN, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BT_DISCONNECTED,                            0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, BLE_OFF, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_4G_CONNECTED,                               0, BEEP_S_CNT(2), "", ICON(0, FOUR_G_ON, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_4G_CONNECTING,                              0, BEEP_S_CNT(0), "", ICON(0, FOUR_G_SHAN, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_4G_DISCONNECTED,                            0, BEEP_S_CNT(0), "", ICON(0, FOUR_G_OFF, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_GPS_CONNECTED,                              0, BEEP_S_CNT(2), "", ICON(0, 0, GPS_ON, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_GPS_CONNECTING,                             0, BEEP_S_CNT(0), "", ICON(0, 0, GPS_SHAN, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_GPS_DISCONNECTED,                           0, BEEP_S_CNT(0), "", ICON(0, 0, GPS_OFF, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BATTERY_POWER_CHANGE,                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, BAT_AUTO), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BATTERY_CHARGING,                           0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, BAT_CHARG), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BATTERY_FULL,                               0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, BAT_FULL), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BATTERY_MORE_80P,                           0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, BAT_AUTO), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BATTERY_LESS_15P,                           0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, BAT_BAT_SHAN), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BATTERY_LESS_5P,                            0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, BAT_LOW_SHAN), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_FINISH,                                 0, BEEP_S_CNT(1), "W003", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_CHARGING,                                   0, BEEP_S_CNT(0), "S013", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_DONE,                      0, BEEP_S_CNT(2), "S021", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_DOWNLOAD_SUCCESS,          0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_EXIT_DORMANT,                               0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_ENTER_SILENT_MODE,                          0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_EXIT_SILENT_MODE,                           0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_DISPLAY_OFF,                                0, BEEP_S_CNT(0), "", ICON(BK_OFF, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_DISPLAY_ON,                                 0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_LOG,                                        0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_HOME_KEY_PRESS,                             0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_KEY_PRESS,                              0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_STOP_KEY_PRESS,                             0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_ONOFF_KEY_PRESS,                            0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_ONOFF_KEY_LONG_PRESS,                       0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_HOME_MOW_KEY_LONG_PRESS,                    0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_LORA_CONFIGURE_MODE,                        0, BEEP_S_CNT(0), "P002", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_LORA_PAIR_SUCCESS,                          0, BEEP_S_CNT(0), "P008", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_LORA_PAIR_FAIL,                             0, BEEP_S_CNT(0), "P009", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_IDLE_TIMEOUT_10MIN,                         0, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_SLEEP_TIMEOUT_1HOUR,                        0, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_PAUSE_TIMEOUT_10MIN,                        0, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_RAIN,                                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_RAIN_END,                                   0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_CLOCK_UPDATA,                               0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "C")),
    INIT_MAP(EE_ITEM(EV_LOCATION_POSE_UPDATA,                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_LOCATION_PATH_UPDATA,                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_MS_UPDATA,                                  0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_BT_USER_DATA,                               1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_CARRIER_CTRL_MOD,                           1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_CARRIER_CTRL_DATA,                          1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_MODS_DATA_UPLOAD,                           1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_MAP_DATA_UPLOAD,                            1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_PATH_DATA_UPLOAD,                           1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_POSE3D_DATA_UPLOAD,                         1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_MAP_IOT_UPLOAD,                             1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_HOST_CTRL_MOD,                              1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_FACTORY_RESET_START,                        2, BEEP_S_CNT(0), "S016", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_BEGIN,                          2, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_BT_DISTRIBUTION_NETWORK,                    2, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_BT_USER_ID,                                 2, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_SEND_ERRORSTR,                              0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_BASE_INFO_UPLOAD,                           1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_ENTER_PIN,                                  2, BEEP_S_CNT(0), "A007", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "0000")),
    INIT_MAP(EE_ITEM(EV_PIN_RESET,                                  2, BEEP_S_CNT(1), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_PIN_RESET_FAIR,                             3, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_FACTORYTEST,                                1, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_FIND_ROBOT,                                 2, BEEP_S_CNT(3), "A004", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_FIND_ROBOT_SUCCESS,                         0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_REMOTE_CTRL_START,                          2, BEEP_S_CNT(1), "W015", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_REMOTE_CTRL_STOP,                           2, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL,                            0, BEEP_S_CNT(0), "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E304")),
    INIT_MAP(EE_ITEM(EV_LOW_BAT_POWEROFF,                           3, BEEP_S_CNT(3), "A009", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888")),
    //INIT_MAP(EE_ITEM(EV_TRY_POWEROFF_ON_CHARGER,                    3, BEEP_S_CNT(3), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888")),
    INIT_MAP(EE_ITEM(EV_REBOOT,                                     3, BEEP_S_CNT(3), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888")),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_PASSWD_ERROR,                   3, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "0000")),
    INIT_MAP(EE_ITEM(EV_LOW_BATTERY_FIND_CHARGER,                   3, BEEP_S_CNT(3), "S008", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "")),
    INIT_MAP(EE_ITEM(EV_TOO_LOW_BATTERY_TO_MOW,                     3, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "")),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_NO_CONDITION,              3, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_OPT,                       3, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_CHARGER_LOCATION,                           2, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_LCD_FLUSH,                                  0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_HOME_ONOFF_KEY_PRESS,                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_ONOFF_KEY_PRESS,                        0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_SHORT_ROCEVER,                              0, BEEP_S_CNT(4), "A029", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_NOINPUT_TIMEOUT_5MIN,                       0, BEEP_S_CNT(0), "", ICON(BK_OFF, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_PIN_ERROR,                                  3, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "0000")),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_CONNECTED_FAIL,                    3, BEEP_S_CNT(0), "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_CAN_NOT_DO_SCHEDULE_ON_WORK,                2, BEEP_S_CNT(1), "W005", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_START,                                  2, BEEP_S_CNT(1), "W006", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_CAN_NOT_OPERATE_DURING_OTA,                 2, BEEP_S_CNT(1), "S015", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_PAUSED,                                 2, BEEP_S_CNT(0), "S017", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_RESUME,                                 2, BEEP_S_CNT(1), "S018", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_END,                                    2, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_POINT_MOW_START,                            2, BEEP_S_CNT(1), "W001", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_AREA_MOW_START,                             2, BEEP_S_CNT(1), "W007", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_SCHEDULE_MOW_START,                         2, BEEP_S_CNT(1), "W011", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_SCHEDULE_AREA_MOW_START,                    2, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_START,                      2, BEEP_S_CNT(1), "W008", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_PAUSED,                     2, BEEP_S_CNT(1), "S017", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_RESUME,                     2, BEEP_S_CNT(1), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_END,                        2, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_CHARGE_OK_RESUME_MOW,                       2, BEEP_S_CNT(1), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_START,                     2, BEEP_S_CNT(1), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BUILD_MAP_DONE,                             0, BEEP_S_CNT(0), "C001", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_BUILD_FORBID_DONE,                          0, BEEP_S_CNT(0), "C003", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_REMOTE_CTRL_BUILD_MAP_START,                0, BEEP_S_CNT(0), "C008", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_START_AUTO_BUILD_MAP_WARNNING,              0, BEEP_S_CNT(0), "C010", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 启动自动建图提醒
    INIT_MAP(EE_ITEM(EV_AUTO_BUILD_MAP_START,                       0, BEEP_S_CNT(0), "C011", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_MOVE,                        0, BEEP_S_CNT(0), "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 基站移动提醒
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_SLOPE,                       0, BEEP_S_CNT(0), "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 基站移动提醒
    INIT_MAP(EE_ITEM(EV_BUILD_FORBID_START,                         0, BEEP_S_CNT(0), "C015", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), 
    // INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_HAS_MOVED_OR_TILT,           0, BEEP_S_CNT(0), "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 基站移动提醒
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_MOVED_NEED_DELETE_MAP,            0, BEEP_S_CNT(0), "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 基站移动删除地图提醒
    INIT_MAP(EE_ITEM(EV_ANTI_LOSS_POSE_UPDATE,                      0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), 
    INIT_MAP(EE_ITEM(EV_BUILD_MAP_START_FAIL_OFF_MAP,               0, BEEP_S_CNT(0), "C018", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),// 请在地图边界内启动扩建地图
    INIT_MAP(EE_ITEM(EV_GO_TARGET_POINT_START,                      0, BEEP_S_CNT(3), "S024", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")), // 开始前往指定位置
    INIT_MAP(EE_ITEM(EV_OTA_FIRMWARE_START,                         0, BEEP_S_CNT(3), "S025", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")), // 开始OTA固件升级
    INIT_MAP(EE_ITEM(EV_ERROR_START_POINT_ON_CHARGER,               0, BEEP_S_CNT(0), "A023", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 桩上不能启动定点割草
    INIT_MAP(EE_ITEM(EV_OTA_FIRMWARE_UPGRADING,                     0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 升级中，语音S015，由于硬件走线问题会影响底板通讯，暂时关闭
    INIT_MAP(EE_ITEM(EV_FACTORY_ENTER,                              2, BEEP_S_CNT(1), "T001", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_FACTORY_EXIT,                               2, BEEP_S_CNT(1), "T002", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_ERROR_CLEARCODE,                            2, BEEP_S_CNT(3), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")),
    INIT_MAP(EE_ITEM(EV_ERROR_LOW_BATTERY_TO_DO_TASK,               0, BEEP_S_CNT(0), "A008", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_MOW_CANNOT_ARRIVE,                          0, BEEP_S_CNT(0), "A013", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 割草区域不可达
    INIT_MAP(EE_ITEM(EV_RAINING_GO_BACK_CHARGE,                     0, BEEP_S_CNT(0), "A015", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),// 下雨返回充电桩
    INIT_MAP(EE_ITEM(EV_ERRO_RAIN_CAN_NOT_DO_TASK,                  0, BEEP_S_CNT(0), "A017", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),// 下雨不能启动任务
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_QUAL_LOW,                         0, BEEP_S_CNT(0), "A026", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // RTK信号差      
    INIT_MAP(EE_ITEM(EV_ENTER_CEC_MODE,                             0, BEEP_S_CNT(0), "",     ICON(BK_OFF, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 检测到CEC
    INIT_MAP(EE_ITEM(EV_ERROR_NO_MAP_START_GLOBAL_MOW,              0, BEEP_S_CNT(0), "E005", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 无地图不能启动全局割草
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_FAIL,                      4, BEEP_S_CNT(4), "E015", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "")), // 固件升级失败
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_DOWNLOAD_FAIL,             4, BEEP_S_CNT(4), "E015", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "")), // 固件下载失败
    INIT_MAP(EE_ITEM(EV_START_FORM_FORBID_AREA,                     4, BEEP_S_CNT(4), "E025", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "")), // 禁区不能启动割草
    INIT_MAP(EE_ITEM(EV_ERROR_NAVI_INTO_FORBID_AREA,                0, BEEP_S_CNT(0), "E025", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E025")), // 机器无法规划离开禁区
    INIT_MAP(EE_ITEM(EV_ERROR_START_TASK_OUT_BOUNDARY_MAP,          0, BEEP_S_CNT(0), "E026", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 界外不能启动任务
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_HARDWARE,                         0, BEEP_S_CNT(0), "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E101")), // RTK硬件异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM,                             0, BEEP_S_CNT(0), "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E102")), // RTK通讯异常
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL,                              0, BEEP_S_CNT(0), "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E103")), // RTK初始化失败
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_NOT_PAIR,                         0, BEEP_S_CNT(0), "E104", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E104")), // RTK未配对
    INIT_MAP(EE_ITEM(EV_ERROR_MAIN_BOARD_COMMUNICATION,             0, BEEP_S_CNT(0), "E105", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E105")), // 主板通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_COLLISION_STUCK,                      4, BEEP_S_CNT(4), "E201", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E201")), // 碰撞传感器卡住
    INIT_MAP(EE_ITEM(EV_ERROR_IMU_DATA,                             4, BEEP_S_CNT(4), "E202", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E202")), // IMU数据异常
    INIT_MAP(EE_ITEM(EV_ERROR_SENSOR_LIFT,                          4, BEEP_S_CNT(4), "E204", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E204")), // 设备悬空
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_TURNOVER,                    4, BEEP_S_CNT(4), "E204", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E204")), // 设备翻车
    INIT_MAP(EE_ITEM(EV_LIFT_UP,                                    4, BEEP_S_CNT(4), "E204", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E204")), // 工作中抱起设备或抱起状态下启动
    INIT_MAP(EE_ITEM(EV_ERROR_BLADE_LOST_DAMAGED,                   0, BEEP_S_CNT(0), "E205", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "")), // 刀片丢失或者损坏
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_FAIL,                       4, BEEP_S_CNT(4), "E301", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E301")), // 回充失败
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_TRAPPED,                     4, BEEP_S_CNT(4), "E302", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E302")), // 机器被困
    INIT_MAP(EE_ITEM(EV_ERROR_NAVI_PLAN_TRAPPED,                    0, BEEP_S_CNT(0), "E302", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E302")), // 机器无法规划离开困境
    INIT_MAP(EE_ITEM(EV_ERROR_CAN_NOT_DO_TASK_ON_SLOPE,             0, BEEP_S_CNT(0), "E303", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E303")), // 斜坡不能启动
    INIT_MAP(EE_ITEM(EV_LOCALIZATION_ERROR,                         4, BEEP_S_CNT(4), "E305", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E305")), // 定位异常
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_OUT_OF_MAP,                  0, BEEP_S_CNT(0), "E306", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E306")), // 机器出工作区域
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_OUT_OF_SAFETY_FENCE,         0, BEEP_S_CNT(0), "A003", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),     // 机器出安全栅栏
    INIT_MAP(EE_ITEM(EV_ERROR_MAP_BUILD_FAIL,                       0, BEEP_S_CNT(0), "C002", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "")), // 地图创建失败
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERVOLTAGE,                   4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_LACKVOLTAGE,                   4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERCURRENT,                   4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_STALL,                         4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_PHASEOUT,                      4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERVLOAD,                     4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_BASEVOLTAGE,                   4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_HALL,                          4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERSPEED,                     4, BEEP_S_CNT(4), "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E400")), // 左轮电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERVOLTAGE,                   4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_LACKVOLTAGE,                   4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERCURRENT,                   4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_STALL,                         4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_PHASEOUT,                      4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERVLOAD,                     4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_BASEVOLTAGE,                   4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_HALL,                          4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERSPEED,                     4, BEEP_S_CNT(4), "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E410")), // 右轮电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_MOTOR_STUCK,                     4, BEEP_S_CNT(4), "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E420")), // 升降电机卡住
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_MOTOR_OVERCURRENT,               4, BEEP_S_CNT(4), "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E420")), // 升降电机过流保护
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_MOTOR_STALL,                     4, BEEP_S_CNT(4), "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E420")), // 升降电机电机堵转保护
    INIT_MAP(EE_ITEM(EV_ERROR_KIT_LIFT_MOTOR_ERR,                   4, BEEP_S_CNT(4), "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E420")), // 升降电机开路或短路
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERVOLTAGE,                4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_UNDERVOLTAGE,               4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERCURRENT,                4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_STALL,                      4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_PHASEOUT,                   4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERVLOAD,                  4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_BASEVOLTAGE,                4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_HALL,                       4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_TEMP,                       4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERSPEED,                  4, BEEP_S_CNT(4), "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E430")), // 刀盘电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_WIPERMO_OVERCURRENT,                  4, BEEP_S_CNT(4), "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E440")),
    INIT_MAP(EE_ITEM(EV_ERROR_WIPERMO_SHORTPHASE,                   4, BEEP_S_CNT(4), "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E440")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_DISCONNECT,                   4, BEEP_S_CNT(4), "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E501")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_OVERVOLTAGE,                  4, BEEP_S_CNT(4), "E502", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E502")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_UNDERVOLTAGE,                 4, BEEP_S_CNT(4), "E503", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E503")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_OVERCURRENT,                  4, BEEP_S_CNT(4), "E504", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E504")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_CHARGING,                     4, BEEP_S_CNT(4), "E505", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E505")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_OVERTEMP,                     4, BEEP_S_CNT(4), "E506", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E506")),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_UNDERTEMP,                    4, BEEP_S_CNT(4), "E507", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E507")),
    INIT_MAP(EE_ITEM(EV_ERROR_BUILD_MAP_NOT_START_FROM_CHARGER,     4, BEEP_S_CNT(4), "C017", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "")),
    INIT_MAP(EE_ITEM(EV_DUAL_CAMERA_DIRTY_ERROR,                    0, BEEP_S_CNT(0), "E600", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E600")), // 摄像头异常,TODO:待分开
    INIT_MAP(EE_ITEM(EV_ERROR_CAMERA_HARD,                          0, BEEP_S_CNT(0), "E605", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E605")), // 摄像头异常,TODO:待分开
    INIT_MAP(EE_ITEM(EV_PERCEP_FRONT_LEFT_DIRTY,                    0, BEEP_S_CNT(0), "E601", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_PERCEP_FRONT_RIGHT_DIRTY,                   0, BEEP_S_CNT(0), "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_PERCEP_EDGE_LEFT_DIRTY,                     0, BEEP_S_CNT(0), "E603", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_PERCEP_EDGE_RIGHT_DIRTY,                    0, BEEP_S_CNT(0), "E604", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),
    INIT_MAP(EE_ITEM(EV_ERROR_STOP_KEY,                             0, BEEP_S_CNT(0), "E700", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E700")), // 急停触发
    INIT_MAP(EE_ITEM(EV_ERROR_EMERGENCY_STOP_NOT_RECOVERY,          0, BEEP_S_CNT(0), "E700", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E700")), // 安规未解除
    INIT_MAP(EE_ITEM(EV_ERROR_NO_SENSOR_DATA,                       0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E704")), // 感知异常，这种一般由程序bug导致，但是由于导航会停止机器，显示错误码，方便debug
    INIT_MAP(EE_ITEM(EV_ERROR_LEAVE_CHARGER_TIMEOUT,                0, BEEP_S_CNT(0), "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E705")), // 离桩超时，用于debug
    INIT_MAP(EE_ITEM(EV_ERROR_LEAVE_CHARGER_FAIL,                   0, BEEP_S_CNT(0), "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 3, "E103")), //下桩失败，下桩初始化RTK时被碰
    INIT_MAP(EE_ITEM(EV_MOW_NODE_EXIT,                              0, BEEP_S_CNT(0), "T100", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 节点崩溃事件
    INIT_MAP(EE_ITEM(EV_CUTTER_UP,                                  0, BEEP_S_CNT(0), "T101", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 刀盘上升提醒
    INIT_MAP(EE_ITEM(EV_CUTTER_DOWN,                                0, BEEP_S_CNT(0), "T102", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 刀盘下降提醒
    INIT_MAP(EE_ITEM(EV_CUTTER_STOP,                                0, BEEP_S_CNT(0), "T103", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 刀盘停止提醒
    INIT_MAP(EE_ITEM(EV_NETWORK_QUALITY_BAD,                        0, BEEP_S_CNT(0), "T104", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 当前网络环境不佳，连接服务器超时
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_SCORE_LOW,                   0, BEEP_S_CNT(0), "A031", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // RTK基站信号弱
    INIT_MAP(EE_ITEM(EV_VOLUME_CTRL,                                0, BEEP_S_CNT(0), "A030", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")),   // 音量设置
    INIT_MAP(EE_ITEM(EV_PIN_PROTECT,                                0, BEEP_S_CNT(0), "A032", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // PIN码保护
    INIT_MAP(EE_ITEM(EV_MAINTENANCE_MANUAL_SPEEKER,                 0, BEEP_S_CNT(0), "A001", ICON(0, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 喇叭检测，播放开机音乐
    INIT_MAP(EE_ITEM(EV_MAINTENANCE_MANUAL_SCREEN_START,            0, BEEP_S_CNT(0), "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_LONG, 0, "")), // 显示屏检测开始
};
