#pragma once

#include "inttypes.h"
#include "event_def.h"
#include "event_bus.h"
#include "data_embedded.h"
#include <map>

typedef struct {
    EventEnum event_id;
    const char *event_name;
    uint8_t priority;          // 值越大，优先级越高，
    uint8_t beep_serial_num;   // 蜂鸣器发声编号
    const char *music_name;    // 语音文件名
    uint16_t icon_op;          /* 背光代码 2bit 0-无操作 1-亮 2-灭
                                  4G代码 2bit 0-无操作 1-亮 2-灭
                                  GPS代码 2bit 0-无操作 1-亮 2-灭
                                  WIFI代码 4bit 0-无操作 1-亮 2-灭 3-闪 4-动
                                  BLE代码 2bit 0-无操作 1-亮 2-灭 3-闪
                                  电池代码 4bit 0-默认无操作 1-白显电量 2-白满红灭 3-白充电动 4-白闪红灭 5-白灭红闪 */
    uint8_t hold_long;         // 保持时间
    int8_t flash_op;           // 闪烁次数，0表示不闪烁，1表示闪烁一次，2表示闪烁两次，以此类推。
    const char *numerical_str; // 第一个字符如果时C，则显示时间，其他，则显示制定字符。
    ModCanUIRgbLedCtl rgb_led; // 氛围灯(RGB)控制，RGB_LED_OFF_INIT=不显示颜色且亮度为0
    bool rgb_enable;           // true=该事件允许改变氛围灯（特殊事件）；false=不改，沿用当前颜色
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

#define BK_ON  1
#define BK_OFF 2

#define WIFI_ON    1
#define WIFI_OFF   2
#define WIFI_BLINK 3
#define WIFI_DONG  4

#define BLE_ON    1
#define BLE_OFF   2
#define BLE_BLINK 3

#define FOUR_G_ON    1
#define FOUR_G_OFF   2
#define FOUR_G_BLINK 3

#define GPS_ON    1
#define GPS_OFF   2
#define GPS_BLINK 3

#define BAT_AUTO     1
#define BAT_FULL     2
#define BAT_CHARG    3
#define BAT_LOW      4
#define BAT_EMPTY    5

#define HOLD_NONE  0
#define HOLD_LONG  1
#define HOLD_1S    2
#define HOLD_10MIN 3

#define EAS(name) name, #name

/* RGB 氛围灯动效模式：同步嵌入式 SDK 映射层定义（comm_soc->ctl_led.rgb_led），勿改值
   业务逻辑：有效灯数 led_count 定死 4 颗；mode=0 时 color/bright 字段生效(静态显示)，
   mode!=0 时嵌入式按动效模式动态显示，color 不生效
   mode 4bit：0=关(无动效) 1=常亮 2=闪烁 3=呼吸 4=呼吸双色 5=彩虹渐变
              6=流星 7=流水 8=频闪 9=跳跃 10=波浪 11=呼吸彩虹
              12=赛博扫描（往返扫描端点+拖长彩色光晕） 13=中间向两边脉冲扩展
              14=逆向流星（从最后一灯向第一灯流动） 15=脉冲（关机灯效） */
#define MOD_RGB_CTL_MODE_OFF             0  // 关(无动效)：color 字段生效，按 color 静态显示
#define MOD_RGB_CTL_MODE_ON              1  // 常亮(嵌入式动效，color 不生效)
#define MOD_RGB_CTL_MODE_BLINK           2  // 闪烁
#define MOD_RGB_CTL_MODE_BREATH          3  // 呼吸
#define MOD_RGB_CTL_MODE_BREATH_DUAL     4  // 呼吸双色
#define MOD_RGB_CTL_MODE_RAINBOW         5  // 彩虹渐变
#define MOD_RGB_CTL_MODE_METEOR          6  // 流星
#define MOD_RGB_CTL_MODE_FLOW            7  // 流水
#define MOD_RGB_CTL_MODE_STROBE          8  // 频闪
#define MOD_RGB_CTL_MODE_JUMP            9  // 跳跃
#define MOD_RGB_CTL_MODE_WAVE            10 // 波浪
#define MOD_RGB_CTL_MODE_BREATH_RAINBOW  11 // 呼吸彩虹
#define MOD_RGB_CTL_MODE_CYBER_SCAN      12 // 赛博扫描
#define MOD_RGB_CTL_MODE_MID_PULSE       13 // 中间向两边脉冲扩展
#define MOD_RGB_CTL_MODE_METEOR_REVERSE  14 // 逆向流星
#define MOD_RGB_CTL_MODE_PULSE           15 // 脉冲（关机灯效，产品表指定 mode 15）
#define MOD_RGB_CTL_MODE_MAX             16 // 模式总数（MAX 本身不是可用模式）

/* 氛围灯配置宏：对应 ModCanUIRgbLedCtl(mode_count + color + bright)
   业务逻辑：有效灯数 led_count 定死 4 颗；
   mode=0(OFF) 时 color/bright 字段生效，按配置静态显示；
   mode!=0 时由嵌入式按动效模式动态显示，color 不生效(可全配 RGB_COLOR_OFF)
   mode: 动效模式 MOD_RGB_CTL_MODE_xxx；c0~c3: LED0~3颜色 (RgbColorType)；b0~b3: LED0~3亮度 0-100% */
static_assert(sizeof(ModCanUIRgbLedCtl) == 12, "ModCanUIRgbLedCtl layout changed, recheck RGB_LED packing");
static_assert(MOD_RGB_CTL_MODE_MAX <= 16, "RGB mode overflow 4bit");
#define RGB_LED(mode, c0, c1, c2, c3, b0, b1, b2, b3) \
    { \
        { (uint8_t)(0x04 | (((mode) & 0x0F) << 4)) }, /* mode_count: led_count=4(定死4颗)+动效mode */ \
        { (uint32_t)(((c0) & 0x07) | (((c1) & 0x07) << 3) | (((c2) & 0x07) << 6) | (((c3) & 0x07) << 9)) }, /* LED0~LED3颜色，每灯3bit；LED4~6=0 */ \
        { (b0), (b1), (b2), (b3), 0, 0, 0 } /* LED0~LED3亮度 0-100%；LED4~6=0 */ \
    }
/* 4灯统一灯效：同色、同亮度、同动效（事件表常用形式） */
#define RGB_LED_ALL(mode, color, bright) \
    RGB_LED(mode, color, color, color, color, bright, bright, bright, bright)
/* 童锁氛围灯：4 灯全红（童锁开启时覆盖状态基色，解除后恢复基色） */
#define RGB_LED_CHILD_LOCK RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100)
/* 整组不下发(沿用当前颜色)：必须保持全 0，ui_processor 以全 0 判定"事件不带 RGB 配置"；
   注意与 mode=0 的静态配置区分——宏生成的配置带 led_count=4，会下发 */
#define RGB_LED_OFF_INIT { { 0x00 }, { 0x00000000u }, { 0, 0, 0, 0, 0, 0, 0 } }
#define EE_ITEM(event_id, priority, beep_op, music_name, icon_op, hold_long, flash_op, numerical_str, rgb_led)                   \
    {                                                                                                                       \
        event_id, { event_id, "" #event_id "", priority, beep_op, music_name, icon_op, hold_long, flash_op, numerical_str, rgb_led, false } \
    }
#define EE_ITEM_RGB(event_id, priority, beep_op, music_name, icon_op, hold_long, flash_op, numerical_str, rgb_led)                  \
    {                                                                                                                       \
        event_id, { event_id, "" #event_id "", priority, beep_op, music_name, icon_op, hold_long, flash_op, numerical_str, rgb_led, true } \
    }
#define INIT_MAP(X) std::map<EventEnum, UIEventItem>::value_type(X)

/**
 * @brief The event information map
 * key: event id; value: UIEventItem
 */
const std::map<EventEnum, UIEventItem> UIEventItemMap = {
    INIT_MAP(EE_ITEM(EV_NULL,                                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BROADCAST,                                  0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM_RGB(EV_POWR_ON,                                0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 70))), // 开机：绿灯（原白灯，产品要求 RGB 全绿）
    INIT_MAP(EE_ITEM_RGB(EV_USER_SHUTDOWN,                              0, 2, "A025", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888", RGB_LED_ALL(MOD_RGB_CTL_MODE_PULSE, RGB_COLOR_GREEN, 100))), // 关机：绿色脉冲灯效
    INIT_MAP(EE_ITEM_RGB(EV_SYSTEM_SHUTDOWN,                            0, 0, "A025", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888", RGB_LED_ALL(MOD_RGB_CTL_MODE_PULSE, RGB_COLOR_GREEN, 100))), // 关机：绿色脉冲灯效
    INIT_MAP(EE_ITEM(EV_FACTORY_RESET_SUCCESS,                      0, 2, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_SUCCESS,                        0, 0, "P003", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_RESET,                          0, 0, "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_CONNECTED_SUCCESS,                 0, 0, "", ICON(BK_ON, 0, 0, WIFI_ON, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_CONNECTING,                        0, 0, "", ICON(0, 0, 0, WIFI_BLINK, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_DISCONNECTED,                      0, 0, "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_AP_CREATE_SUCCESS,                     0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_NETWORK_CONNECTED,                          0, 0, "", ICON(BK_ON, 0, 0, WIFI_ON, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_NETWORK_DISCONNECTED,                       0, 0, "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM_RGB(EV_BT_CONNECTED,                           0, 0, "P001", ICON(BK_ON, 0, 0, 0, BLE_ON, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))), // 蓝牙连上：绿灯常亮（终止配对绿闪）
    INIT_MAP(EE_ITEM_RGB(EV_BT_CONNECTING,                          0, 0, "P002", ICON(0, 0, 0, 0, BLE_BLINK, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_BLINK, RGB_COLOR_GREEN, 100))), // 配对中：氛围灯绿灯闪烁（连上由 EV_BT_CONNECTED 切常亮）
    INIT_MAP(EE_ITEM(EV_BT_DISCONNECTED,                            0, 0, "", ICON(0, 0, 0, 0, BLE_OFF, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_4G_CONNECTED,                               0, 0, "", ICON(0, FOUR_G_ON, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_4G_CONNECTING,                              0, 0, "", ICON(0, FOUR_G_BLINK, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_4G_DISCONNECTED,                            0, 0, "", ICON(0, FOUR_G_OFF, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_GPS_CONNECTED,                              0, 0, "", ICON(0, 0, GPS_ON, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_GPS_CONNECTING,                             0, 0, "", ICON(0, 0, GPS_BLINK, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_GPS_DISCONNECTED,                           0, 0, "", ICON(0, 0, GPS_OFF, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_POWER_CHANGE,                       0, 0, "", ICON(0, 0, 0, 0, 0, BAT_AUTO), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_CHARGING,                           0, 0, "", ICON(0, 0, 0, 0, 0, BAT_CHARG), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_FULL,                               0, 0, "", ICON(0, 0, 0, 0, 0, BAT_FULL), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_MORE_80P,                           0, 0, "", ICON(0, 0, 0, 0, 0, BAT_AUTO), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_LESS_15P,                           0, 0, "", ICON(0, 0, 0, 0, 0, BAT_LOW), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_LESS_5P,                            0, 0, "", ICON(0, 0, 0, 0, 0, BAT_EMPTY), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_LOW,                                0, 0, "", ICON(0, 0, 0, 0, 0, BAT_LOW), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BATTERY_EMPTY,                              0, 0, "", ICON(0, 0, 0, 0, 0, BAT_EMPTY), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MOW_FINISH,                                 0, 0, "W003", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CHARGING,                                   0, 1, "S013", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_DONE,                      0, 1, "S021", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_DOWNLOAD_SUCCESS,          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_EXIT_DORMANT,                               0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ENTER_SILENT_MODE,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_EXIT_SILENT_MODE,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_DISPLAY_OFF,                                0, 0, "", ICON(BK_OFF, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_DISPLAY_ON,                                 0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LOG,                                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_HOME_KEY_PRESS,                             0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM_RGB(EV_MOW_KEY_PRESS,                              0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 70))), // 按键反馈：绿灯（原白灯）
    INIT_MAP(EE_ITEM_RGB(EV_STOP_KEY_PRESS,                             0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 70))), // 按键反馈：绿灯（原白灯）
    INIT_MAP(EE_ITEM(EV_ONOFF_KEY_PRESS,                            0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ONOFF_KEY_LONG_PRESS,                       0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_HOME_MOW_KEY_LONG_PRESS,                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM_RGB(EV_CHILD_LOCK_CHANGE,                          0, 0, "A030", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_CHILD_LOCK)), // 童锁：氛围灯 4 灯全红（提示音在 ui_processor 直接播，这里不配语音/蜂鸣）
    INIT_MAP(EE_ITEM(EV_PERSON_ALERT_ON,                         0, 2, "A004", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 打边人检告警进入：语音A004(临时借用寻找机器人音)，整个告警周期只响一次；氛围灯红由 MowerLed 标志位驱动
    INIT_MAP(EE_ITEM(EV_PERSON_ALERT_OFF,                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 打边人检告警解除：清标志位，氛围灯回落基色
    INIT_MAP(EE_ITEM(EV_LORA_CONFIGURE_MODE,                        0, 1, "P002", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LORA_PAIR_SUCCESS,                          0, 2, "P008", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LORA_PAIR_FAIL,                             0, 0, "P009", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_IDLE_TIMEOUT_10MIN,                         0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_SLEEP_TIMEOUT_1HOUR,                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PAUSE_TIMEOUT_10MIN,                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RAIN,                                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RAIN_END,                                   0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CLOCK_UPDATA,                               0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "C", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LOCATION_POSE_UPDATA,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LOCATION_PATH_UPDATA,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MS_UPDATA,                                  0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BT_USER_DATA,                               0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CARRIER_CTRL_MOD,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CARRIER_CTRL_DATA,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MODS_DATA_UPLOAD,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MAP_DATA_UPLOAD,                            0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PATH_DATA_UPLOAD,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_POSE3D_DATA_UPLOAD,                         0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MAP_IOT_UPLOAD,                             0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_HOST_CTRL_MOD,                              0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FACTORY_RESET_START,                        0, 1, "S016", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_BEGIN,                          0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BT_DISTRIBUTION_NETWORK,                    0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BT_USER_ID,                                 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BASE_INFO_UPLOAD,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ENTER_PIN,                                  0, 0, "A007", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PIN_RESET,                                  0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PIN_RESET_FAIR,                             0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FACTORYTEST,                                0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FIND_ROBOT,                                 0, 2, "A004", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FIND_ROBOT_SUCCESS,                         0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_REMOTE_CTRL_START,                          0, 0, "W015", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_REMOTE_CTRL_STOP,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL,                            0, 3, "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E304", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LOW_BAT_POWEROFF,                           0, 0, "A009", ICON(BK_ON, 0, 0, 0, 0, BAT_EMPTY), HOLD_NONE, 3, "8888", RGB_LED_OFF_INIT)),
    //INIT_MAP(EE_ITEM(EV_TRY_POWEROFF_ON_CHARGER,                    0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_REBOOT,                                     0, 2, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 3, "8888", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_PASSWD_ERROR,                   0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "0000", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_LOW_BATTERY_FIND_CHARGER,                   0, 2, "S008", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_TOO_LOW_BATTERY_TO_MOW,                     0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 70))),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_NO_CONDITION,              0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_OPT,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CHARGER_LOCATION,                           0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_LCD_FLUSH,                                  0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_HOME_ONOFF_KEY_PRESS,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MOW_ONOFF_KEY_PRESS,                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_SHORT_ROCEVER,                              0, 101, "A029", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 刀盘恢复
    INIT_MAP(EE_ITEM(EV_NOINPUT_TIMEOUT_5MIN,                       0, 0, "", ICON(BK_OFF, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PIN_ERROR,                                  0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "0000", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_WIFI_STA_CONNECTED_FAIL,                    0, 0, "", ICON(0, 0, 0, WIFI_OFF, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CAN_NOT_DO_SCHEDULE_ON_WORK,                0, 0, "W005", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MOW_START,                                  0, 0, "W006", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_CAN_NOT_OPERATE_DURING_OTA,                 0, 0, "S015", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MOW_PAUSED,                                 0, 1, "S017", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_MOW_RESUME,                                 0, 1, "S018", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_MOW_END,                                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_POINT_MOW_START,                            0, 0, "W001", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_AREA_MOW_START,                             0, 1, "W007", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_SCHEDULE_MOW_START,                         0, 1, "W011", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_SCHEDULE_AREA_MOW_START,                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_START,                      0, 1, "W008", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_PAUSED,                     0, 1, "S017", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_RESUME,                     0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_END,                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_CHARGE_OK_RESUME_MOW,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_START,                     0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BUILD_MAP_DONE,                             0, 0, "C001", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_BUILD_FORBID_DONE,                          0, 0, "C003", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_REMOTE_CTRL_BUILD_MAP_START,                0, 0, "C008", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_START_AUTO_BUILD_MAP_WARNNING,              0, 0, "C010", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 启动自动建图提醒
    INIT_MAP(EE_ITEM(EV_AUTO_BUILD_MAP_START,                       0, 0, "C011", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_MOVE,                        0, 0, "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 基站移动提醒
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_SLOPE,                       0, 0, "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 基站移动提醒
    INIT_MAP(EE_ITEM(EV_BUILD_FORBID_START,                         0, 0, "C015", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), 
    // INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_HAS_MOVED_OR_TILT,           0, 0, "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 基站移动提醒
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_MOVED_NEED_DELETE_MAP,            0, 0, "C014", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 基站移动删除地图提醒
    INIT_MAP(EE_ITEM(EV_ANTI_LOSS_POSE_UPDATE,                      0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), 
    INIT_MAP(EE_ITEM(EV_BUILD_MAP_START_FAIL_OFF_MAP,               0, 0, "C018", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),// 请在地图边界内启动扩建地图
    INIT_MAP(EE_ITEM(EV_GO_TARGET_POINT_START,                      0, 0, "S024", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 开始前往指定位置
    INIT_MAP(EE_ITEM(EV_OTA_FIRMWARE_START,                         0, 1, "S025", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 开始OTA固件升级
    INIT_MAP(EE_ITEM(EV_ERROR_START_POINT_ON_CHARGER,               0, 2, "A023", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 桩上不能启动定点割草
    INIT_MAP(EE_ITEM(EV_OTA_FIRMWARE_UPGRADING,                     0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 升级中，语音S015，由于硬件走线问题会影响底板通讯，暂时关闭
    INIT_MAP(EE_ITEM(EV_FACTORY_ENTER,                              0, 0, "T001", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_FACTORY_EXIT,                               0, 0, "T002", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ERROR_CLEARCODE,                            0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_GREEN, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_LOW_BATTERY_TO_DO_TASK,               0, 0, "A008", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_MOW_CANNOT_ARRIVE,                          0, 1, "A013", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 割草区域不可达
    INIT_MAP(EE_ITEM(EV_RAINING_GO_BACK_CHARGE,                     0, 1, "A015", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),// 下雨返回充电桩
    INIT_MAP(EE_ITEM(EV_ERRO_RAIN_CAN_NOT_DO_TASK,                  0, 0, "A017", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),// 下雨不能启动任务
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_QUAL_LOW,                         0, 2, "A026", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK信号差      
    INIT_MAP(EE_ITEM(EV_ENTER_CEC_MODE,                             0, 0, "",     ICON(BK_OFF, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 检测到CEC
    INIT_MAP(EE_ITEM(EV_ERROR_NO_MAP_START_GLOBAL_MOW,              0, 1, "E005", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 无地图不能启动全局割草
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_FAIL,                      0, 2, "E015", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 固件升级失败
    INIT_MAP(EE_ITEM(EV_FIRMWARE_UPGRADE_DOWNLOAD_FAIL,             0, 0, "E015", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 固件下载失败
    INIT_MAP(EE_ITEM(EV_START_FORM_FORBID_AREA,                     0, 0, "E025", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 禁区不能启动割草
    INIT_MAP(EE_ITEM(EV_ERROR_NAVI_INTO_FORBID_AREA,                0, 4, "E025", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E025", RGB_LED_OFF_INIT)), // 机器无法规划离开禁区
    INIT_MAP(EE_ITEM(EV_ERROR_START_TASK_OUT_BOUNDARY_MAP,          0, 4, "E026", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 界外不能启动任务
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_HARDWARE,                         0, 4, "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E101", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK硬件异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_RTK_COMM,                    0, 4, "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E101", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK基站RTK模块通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_IMU_COMM,                    0, 4, "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E101", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK基站IMU模块通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_LORA_MOBILE_LORA_COMM,                0, 4, "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E101", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // LORA移动站LORA模块通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_MOBILE_RTK_COMM,                  0, 4, "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E101", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK移动站RTK模块通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_MOBILE_RTK_TIMEOUT,               0, 4, "E101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E101", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK移动站RTK模块通讯超时
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM,                             0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_FAILURE_TIMEOUT,                  0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_OFF_INIT)), // RTK失效超时
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL,                              0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)), // RTK初始化失败
    INIT_MAP(EE_ITEM(EV_ERROR_LEAVE_CHARGER_FAIL,                   0, 2, "S029", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), //下桩失败，下桩初始化RTK时被碰
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_NOT_PAIR,                         0, 0, "E104", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E104", RGB_LED_OFF_INIT)), // RTK未配对
    INIT_MAP(EE_ITEM(EV_ERROR_LORA_MOBILE_NOT_PAIR,                 0, 0, "E104", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E104", RGB_LED_OFF_INIT)), // LORA移动站未配对
    INIT_MAP(EE_ITEM(EV_ERROR_MAIN_BOARD_COMMUNICATION,             0, 4, "E105", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E105", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 主板通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_AND_LIDAR_FAIL_VIO_TIMEOUT,       0, 4, "E108", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E108", RGB_LED_OFF_INIT)), // RTK和雷达失效，VIO干20分钟后未恢复报错
    INIT_MAP(EE_ITEM(EV_ERROR_COLLISION_STUCK,                      0, 3, "E201", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E201", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 碰撞传感器卡住
    INIT_MAP(EE_ITEM(EV_ERROR_IMU_DATA,                             0, 3, "E202", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E202", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // IMU数据异常
    INIT_MAP(EE_ITEM(EV_ERROR_SENSOR_LIFT,                          0, 4, "E204", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E204", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 设备悬空
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_TURNOVER,                    0, 4, "E204", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E204", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 设备翻车
    INIT_MAP(EE_ITEM(EV_LIFT_UP,                                    0, 4, "E204", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E204", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 工作中抱起设备或抱起状态下启动
    INIT_MAP(EE_ITEM(EV_ERROR_BLADE_LOST_DAMAGED,                   0, 3, "E205", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀片丢失或者损坏
    INIT_MAP(EE_ITEM(EV_BACK_TO_CHARGER_FAIL,                       0, 3, "E301", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E301", RGB_LED_OFF_INIT)), // 回充失败
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_TRAPPED,                     0, 3, "E302", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E302", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 机器被困
    INIT_MAP(EE_ITEM(EV_ERROR_NAVI_PLAN_TRAPPED,                    0, 3, "E302", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E302", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 机器无法规划离开困境
    INIT_MAP(EE_ITEM(EV_ERROR_CAN_NOT_DO_TASK_ON_SLOPE,             0, 3, "E303", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E303", RGB_LED_OFF_INIT)), // 斜坡不能启动
    INIT_MAP(EE_ITEM(EV_LOCALIZATION_ERROR,                         0, 3, "E305", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E305", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 定位异常
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_OUT_OF_MAP,                  0, 4, "E306", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E306", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 机器出工作区域
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_OUT_OF_SAFETY_FENCE,         0, 4, "A003", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),     // 机器出安全栅栏
    INIT_MAP(EE_ITEM(EV_ERROR_MAP_BUILD_FAIL,                       0, 0, "C002", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 地图创建失败
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERVOLTAGE,                   0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_LACKVOLTAGE,                   0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERCURRENT,                   0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_STALL,                         0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_PHASEOUT,                      0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERVLOAD,                     0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_BASEVOLTAGE,                   0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_HALL,                          0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_OVERSPEED,                     0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERVOLTAGE,                   0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_LACKVOLTAGE,                   0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERCURRENT,                   0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_STALL,                         0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_PHASEOUT,                      0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERVLOAD,                     0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_BASEVOLTAGE,                   0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_HALL,                          0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_OVERSPEED,                     0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_MOTOR_STUCK,                     0, 4, "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E420", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 升降电机卡住
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_MOTOR_OVERCURRENT,               0, 4, "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E420", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 升降电机过流保护
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_MOTOR_STALL,                     0, 4, "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E420", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 升降电机电机堵转保护
    INIT_MAP(EE_ITEM(EV_ERROR_KIT_LIFT_MOTOR_ERR,                   0, 4, "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E420", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 升降电机开路或短路
    INIT_MAP(EE_ITEM(EV_ERROR_LIFT_TOP_LOSS,                        0, 4, "E420", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E420", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 升降电机到顶检测故障
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERVOLTAGE,                0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_UNDERVOLTAGE,               0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERCURRENT,                0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_STALL,                      0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_PHASEOUT,                   0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERVLOAD,                  0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_BASEVOLTAGE,                0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_HALL,                       0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_TEMP,                       0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_OVERSPEED,                  0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_OVERVOLTAGE,              0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_UNDERVOLTAGE,             0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_OVERCURRENT,              0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_STALL,                    0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_PHASEOUT,                 0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_OVERVLOAD,                0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_BASEVOLTAGE,              0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_HALL,                     0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_TEMP,                     0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_B_OVERSPEED,                0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘B电机超速
    /* ===== 前驱/驱动/舵机电机故障（MGA 新增板卡）：氛围灯红 + 上报云端，屏显 E 码口径待与 App 对齐 ===== */
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_OVERVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_LACKVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_OVERCURRENT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_STALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_PHASEOUT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_SHORTPHASE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机短相
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_OVERVLOAD, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_BASEVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_HALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_TEMP, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_FLMOTOR_OVERSPEED, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前轮电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_OVERVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机过压
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_LACKVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_OVERCURRENT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_STALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_PHASEOUT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机断相
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_SHORTPHASE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机短相
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_OVERVLOAD, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机过载
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_BASEVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_HALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_TEMP, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_FRMOTOR_OVERSPEED, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前轮电机超速
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_OVERVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机过压
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_LACKVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_OVERCURRENT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机过流
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_STALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_PHASEOUT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机断相
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_SHORTPHASE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机短相
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_OVERVLOAD, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机过载
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_BASEVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_HALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_TEMP, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_FLSTEER_OVERSPEED, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左前舵机超速
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_OVERVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机过压
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_LACKVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机欠压
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_OVERCURRENT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机过流
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_STALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机堵转
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_PHASEOUT, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机断相
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_SHORTPHASE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机短相
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_OVERVLOAD, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机过载
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_BASEVOLTAGE, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机基准电压异常
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_HALL, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机霍尔异常
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_TEMP, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_FRSTEER_OVERSPEED, 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右前舵机超速
    INIT_MAP(EE_ITEM(EV_ERROR_WIPERMO_OVERCURRENT,                  0, 0, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E441", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_WIPERMO_SHORTPHASE,                   0, 0, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_DISCONNECT,                   0, 0, "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E501", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_OVERVOLTAGE,                  0, 0, "E502", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E502", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_UNDERVOLTAGE,                 0, 0, "E503", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E503", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_OVERCURRENT,                  0, 0, "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E504", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_CHARGING,                     0, 0, "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E505", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_OVERTEMP,                     0, 0, "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E506", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_UNDERTEMP,                    0, 0, "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E507", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_ERROR_BATTERY_NO_INSTALL,                   0, 4, "E501", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E508", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ERROR_BUILD_MAP_NOT_START_FROM_CHARGER,     0, 0, "C017", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),
    INIT_MAP(EE_ITEM(EV_DUAL_CAMERA_DIRTY_ERROR,                    0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)), // 摄像头异常,TODO:待分开
    INIT_MAP(EE_ITEM(EV_ERROR_CAMERA_HARD,                          0, 4, "E605", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E605", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 摄像头异常,TODO:待分开
    INIT_MAP(EE_ITEM(EV_PERCEP_FRONT_LEFT_DIRTY,                    0, 2, "E601", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_FRONT_RIGHT_DIRTY,                   0, 2, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_EDGE_LEFT_DIRTY,                     0, 0, "E603", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_EDGE_RIGHT_DIRTY,                    0, 0, "E604", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_ERROR_STOP_KEY,                             0, 4, "E700", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E700", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 急停触发
    INIT_MAP(EE_ITEM(EV_ERROR_EMERGENCY_STOP_NOT_RECOVERY,          0, 4, "E700", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E700", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 安规未解除
    INIT_MAP(EE_ITEM(EV_ERROR_PHYSICAL_KEY_OFF,                     0, 4, "E700", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E700", RGB_LED_OFF_INIT)), // 物理开关被拔离异常
    INIT_MAP(EE_ITEM(EV_ERROR_UI_BOARD_COMM,                        0, 4, "E106", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E106", RGB_LED_OFF_INIT)), // UI板通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_NO_SENSOR_DATA,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E704", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 感知异常，这种一般由程序bug导致，但是由于导航会停止机器，显示错误码，方便debug
    INIT_MAP(EE_ITEM(EV_ERROR_LEAVE_CHARGER_TIMEOUT,                0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E705", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 离桩超时，用于debug
    INIT_MAP(EE_ITEM(EV_MOW_NODE_EXIT,                              0, 0, "T100", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 节点崩溃事件
    INIT_MAP(EE_ITEM(EV_CUTTER_UP,                                  0, 0, "T101", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 刀盘上升提醒
    INIT_MAP(EE_ITEM(EV_CUTTER_DOWN,                                0, 0, "TF102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 刀盘下降提醒
    INIT_MAP(EE_ITEM(EV_CUTTER_STOP,                                0, 0, "T103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 刀盘停止提醒
    INIT_MAP(EE_ITEM(EV_NETWORK_QUALITY_BAD,                        0, 0, "T104", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 当前网络环境不佳，连接服务器超时
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_BASE_SCORE_LOW,                   0, 0, "A031", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // RTK基站信号弱
    INIT_MAP(EE_ITEM(EV_VOLUME_CTRL,                                0, 2, "A030", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),   // 音量设置
    INIT_MAP(EE_ITEM(EV_PIN_PROTECT,                                0, 0, "A032", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // PIN码保护
    INIT_MAP(EE_ITEM(EV_MAINTENANCE_MANUAL_SPEEKER,                 0, 0, "A001", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 喇叭检测，播放开机音乐
    INIT_MAP(EE_ITEM(EV_MAINTENANCE_MANUAL_SCREEN_START,            0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 显示屏检测开始
    INIT_MAP(EE_ITEM(EV_CLEAN_NAVIMAP_DONE,                         0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 删除地图完成
    INIT_MAP(EE_ITEM(EV_LOW_BATTERY_REMOTE_CTRL,                    0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 低电量不能遥控割草
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_DIRTY,                        0, 4, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 前视双目相机遮挡
    INIT_MAP(EE_ITEM(EV_ERROR_NO_DUMP_AREA_TO_DO_WORK,              0, 0, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 无倒草区无法工作
    INIT_MAP(EE_ITEM(EV_GRASS_BAG_PLUG_OUT_WHILE_WORKING,           0, 2, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 工作中集草框被取出
    INIT_MAP(EE_ITEM(EV_GRASS_SHIELD_PLUG_OUT_WHILE_WORKING,        0, 2, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 工作中挡草板被取出
    INIT_MAP(EE_ITEM(EV_ERROR_NO_GRASS_BAG_AND_SHIELD_TO_DO_WORK,   0, 2, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 割草无集草器
    INIT_MAP(EE_ITEM(EV_ERROR_NO_GRASS_BAG_TO_DO_WORK,              0, 2, "", ICON(BK_ON, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)), // 无集草袋无法工作

    INIT_MAP(EE_ITEM(EV_ERROR_RX_STATE,                             0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机接收总线断线
    INIT_MAP(EE_ITEM(EV_ERROR_MOTORBREAK_300MA_UP,                  0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机上行失效
    INIT_MAP(EE_ITEM(EV_ERROR_MOTORBREAK_300MA_DOWN,                0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机下行失效
    INIT_MAP(EE_ITEM(EV_ERROR_OVER_CURRENT,                         0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机过流
    INIT_MAP(EE_ITEM(EV_ERROR_MOTORBREAK_ADC,                       0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机ADC检测线断
    INIT_MAP(EE_ITEM(EV_ERROR_MOTORBREAK_MOTOR_6000MA,              0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机motord断线6A
    INIT_MAP(EE_ITEM(EV_ERROR_POWLOW_FG,                            0, 4, "E440", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E440", RGB_LED_OFF_INIT)), // 倒草电机低电压标志位

    INIT_MAP(EE_ITEM(EV_ERROR_MILLIMETER_WAVE_BREAK,                0, 0, "E205", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E205", RGB_LED_OFF_INIT)), // 毫米波损坏
    INIT_MAP(EE_ITEM(EV_ERROR_MILLIMETER_WAVE_BLIND_LONGTIME,       0, 0, "E206", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E206", RGB_LED_OFF_INIT)), // 毫米波长时间盲区触发
    INIT_MAP(EE_ITEM(EV_ERROR_MILLIMETER_WAVE_NO_IRON,              0, 0, "E206", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E206", RGB_LED_OFF_INIT)), // 毫米波无底部铁片
    INIT_MAP(EE_ITEM(EV_ERROR_UP_OC_BREAK,                          0, 4, "E210", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E210", RGB_LED_OFF_INIT)), // 上行光耦损坏
    INIT_MAP(EE_ITEM(EV_ERROR_DOWN_OC_BREAK,                        0, 4, "E211", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E211", RGB_LED_OFF_INIT)), // 下行光耦损坏
    INIT_MAP(EE_ITEM(EV_ERROR_GRASS_HALL_BREAK,                     0, 4, "E212", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E212", RGB_LED_OFF_INIT)), // 集草框霍尔损坏
    INIT_MAP(EE_ITEM(EV_ERROR_DEFLECTOR_HALL_BREAK,                 0, 4, "E213", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E213", RGB_LED_OFF_INIT)), // 挡草板霍尔损坏 

    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_STUCK,                      0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_OFF_INIT)), // 刀盘电机卡住
    INIT_MAP(EE_ITEM(EV_ERROR_CUT_MOTOR_INITIALIZATION,             0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机初始化失败
    INIT_MAP(EE_ITEM(EV_ERROR_KIT_CUT_MOTOR_ERR,                    0, 4, "E430", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E430", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 刀盘电机开路或短路
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_TEMP,                          0, 4, "E400", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E400", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 左轮电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_SHORTPHASE,                    0, 4, "E410", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E410", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 右轮电机短相
    INIT_MAP(EE_ITEM(EV_CAN_NOT_DO_TIME_WORK_IN_SLIENT_MODE,        0, 1, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),         // 勿扰模式不能执行预约
    INIT_MAP(EE_ITEM(EV_CHARGING_SPARK_ERROR,                       0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),         // 充电桩打火的错误
    INIT_MAP(EE_ITEM(EV_BAT_CHARGE_TEMP_LOW,                        0, 3, "E503", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E503", RGB_LED_OFF_INIT)), // 电池充电低温异常
    INIT_MAP(EE_ITEM(EV_BAT_CHARGE_TEMP_HIGH,                       0, 3, "E502", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "E502", RGB_LED_OFF_INIT)), // 电池充电高温异常
    INIT_MAP(EE_ITEM(EV_FIERD_NEED_HANDLE,                          0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),         // 触发打火累计次数提醒用户清理充电桩
    INIT_MAP(EE_ITEM(EV_NAVI_GOTO_DUMPING_FAIL,                     0, 2, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_OFF_INIT)),         // 导航到倒草点失败
    INIT_MAP(EE_ITEM(EV_LIDAR_COMMUNICATION_ERROR,                  0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达通信异常
    INIT_MAP(EE_ITEM(EV_LIDAR_PPS_LOSS,                             0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达PPS信号丢失
    INIT_MAP(EE_ITEM(EV_LIDAR_GNSS_LOSS,                            0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达同步时间数据丢失
    INIT_MAP(EE_ITEM(EV_LIDAR_RPM_ABNORMAL,                         0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达转速异常
    INIT_MAP(EE_ITEM(EV_LIDAR_STALL,                                0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 雷达堵转
    INIT_MAP(EE_ITEM(EV_LIDAR_VOLTAGE_ABNORMAL,                     0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达供电电压异常
    INIT_MAP(EE_ITEM(EV_LIDAR_PHASE_LOSS,                           0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达相位丢失
    INIT_MAP(EE_ITEM(EV_LIDAR_LOW_TEMP,                             0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达低温异常
    INIT_MAP(EE_ITEM(EV_LIDAR_HIGH_TEMP,                            0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达高温异常
    INIT_MAP(EE_ITEM(EV_LIDAR_INTENSITY_19_ERROR,                   0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达近距离障碍物
    INIT_MAP(EE_ITEM(EV_LIDAR_FAILURE_TIME_OUT,                     0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // 雷达失效超时
    INIT_MAP(EE_ITEM(EV_CPU_TEMP_HIGH_CAN_NOT_WORK,                 0, 4, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "", RGB_LED_OFF_INIT)), // CPU温度过高不能工作

    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_CAMERA_NO_DATA,               0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_OCCU,                         0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_LITTLE_OCCU,                  0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_MIDDLE_OCCU,                  0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_FULL_OCCU,                    0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_DIRTY_CLOSE,                  0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_DIRTY_NO_RTKMAP,              0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_DIRTY_BAD_RTK,                0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_PERCEP_STEREO_DIRTY_AFTER_MOW,              0, 0, "E602", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E600", RGB_LED_OFF_INIT)),

    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL_LORA_DISCONNECT,            0, 3, "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E304", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL_LOW_CONFIDENCE,             0, 3, "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E304", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL_NO_FIX,                     0, 3, "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E304", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL_NO_ACTION,                  0, 3, "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E304", RGB_LED_OFF_INIT)),
    INIT_MAP(EE_ITEM(EV_RELOCATION_FAIL_RTK_STATE,                  0, 3, "E304", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E304", RGB_LED_OFF_INIT)),

    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM_LORA_DISCONNECT,             0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), 
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM_LOW_CONFIDENCE,              0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), 
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM_NO_FIX,                      0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), 
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM_RTKVIO_FAIL,                 0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), 
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_COMM_RTK_STATE,                   0, 4, "E102", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E102", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), 

    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL_LORA_DISCONNECT,              0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)), 
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL_LOW_CONFIDENCE,               0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)), 
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL_NO_FIX,                       0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)), 
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL_NO_DONE,                      0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)), 
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL_NRTK,                         0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)), 
    INIT_MAP(EE_ITEM(EV_RTK_INIT_FAIL_RTK_STATE,                    0, 4, "E103", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 3, "E103", RGB_LED_OFF_INIT)),

    /* ===== 氛围灯颜色定义表补充（2026-10-21）：颜色表里有、上方缺失的事件，统一按表配置 ===== */
    INIT_MAP(EE_ITEM(EV_ERROR_LINE_SENSOR,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 线激光传感器异常
    INIT_MAP(EE_ITEM(EV_ERROR_IMU_BIAS,                             0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // IMU偏置错误
    INIT_MAP(EE_ITEM(EV_ERROR_KIT_LEFT_WHEEL_ERR,                   0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 左轮开路或短路
    INIT_MAP(EE_ITEM(EV_ERROR_KIT_RIGHT_WHEEL_ERR,                  0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 右轮开路或短路
    INIT_MAP(EE_ITEM(EV_ERROR_LEFT_WHEEL_STUCK,                     0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 左轮卡住
    INIT_MAP(EE_ITEM(EV_ERROR_RIGHT_WHEEL_STUCK,                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 右轮卡住
    INIT_MAP(EE_ITEM(EV_ERROR_WHEELMOTOR_STALL,                     0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 行走轮电机堵转保护
    INIT_MAP(EE_ITEM(EV_ERROR_WHEELMOTOR_OVERSPEED,                 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 行走轮电机超速保护
    INIT_MAP(EE_ITEM(EV_ERROR_WHEELMOTOR_CALIBRATION,               0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 行走轮电机校准错误
    INIT_MAP(EE_ITEM(EV_ERROR_WHEELMOTOR_CALIBRATION_CORRUPTED,     0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 行走轮电机校准损坏
    INIT_MAP(EE_ITEM(EV_ERROR_WHEELMOTOR_CONMUNICATION,             0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 行走轮电机通信错误
    INIT_MAP(EE_ITEM(EV_ERROR_WHEELMOTOR_OVERTEMP,                  0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 行走轮电机温度过高
    INIT_MAP(EE_ITEM(EV_ERROR_DOCK_CONMUNICATION,                   0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 充电桩通信错误
    INIT_MAP(EE_ITEM(EV_ERROR_DOCK_WIRE,                            0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 充电桩导线错误
    INIT_MAP(EE_ITEM(EV_ERROR_DOCK_OVERCV,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 充电桩过流或过压保护
    INIT_MAP(EE_ITEM(EV_ERROR_SAFETY,                               0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 功能安全
    INIT_MAP(EE_ITEM(EV_ERROR_GROUND_APPGET,                        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 接地错误，由算法端获取
    INIT_MAP(EE_ITEM(EV_ERROR_GROUND_BASEGET,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 接地错误，由基站获取
    INIT_MAP(EE_ITEM(EV_ERROR_OUTOFBOUNDS,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 超出工作区域事件
    INIT_MAP(EE_ITEM(EV_ERROR_SENSOR_WIREPOS,                       0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 定位传感器异常
    INIT_MAP(EE_ITEM(EV_ERROR_LMOTOR_SHORTPHASE,                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 左轮电机短相
    INIT_MAP(EE_ITEM(EV_ERROR_RMOTOR_TEMP,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 右轮电机温度异常
    INIT_MAP(EE_ITEM(EV_ERROR_CAMERA_FRONT_LEFT,                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 前视左侧摄像头硬件错误
    INIT_MAP(EE_ITEM(EV_ERROR_CAMERA_FRONT_RIGHT,                   0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 前视右侧摄像头硬件错误
    INIT_MAP(EE_ITEM(EV_ERROR_CAMERA_EDGE_LEFT,                     0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 左延边摄像头硬件错误
    INIT_MAP(EE_ITEM(EV_ERROR_CAMERA_EDGE_RIGHT,                    0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // 右延边摄像头硬件错误
    INIT_MAP(EE_ITEM(EV_ERROR_LORA_MOBILE_BASE_COMM,                0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // LORA移动站基站通讯异常
    INIT_MAP(EE_ITEM(EV_ERROR_LORA_MOBILE_PAGE_TIMEOUT,             0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // LORA移动站数据分包超时
    INIT_MAP(EE_ITEM(EV_ERROR_LORA_MOBILE_PACKAGE_TIMEOUT,          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // LORA移动站数据整包超时
    INIT_MAP(EE_ITEM(EV_ERROR_LORA_MOBILE_BASE_COMM_TIMEOUT,        0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // LORA移动站基站通讯超时
    INIT_MAP(EE_ITEM(EV_ERROR_RTK_MOBILE_POSE_QUAL,                 0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))),    // RTK移动站无差分数据
    INIT_MAP(EE_ITEM(EV_WIFI_CONFIG_ERROR,                          0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 配网失败
    INIT_MAP(EE_ITEM(EV_WIFI_LINK_ERROR,                            0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // wifi连接错误
    INIT_MAP(EE_ITEM(EV_BT_LINK_ERROR,                              0, 0, "", ICON(0, 0, 0, 0, 0, 0), HOLD_NONE, 0, "", RGB_LED_ALL(MOD_RGB_CTL_MODE_OFF, RGB_COLOR_RED, 100))), // 蓝牙连接错误
};
