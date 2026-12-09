#pragma once

#include <cstdint>

/// MGS 机型的板卡固件沿用 MGS 分支（旧协议）的 MOD_ID 编号，业务层统一使用通用协议编号：
/// 收到的 MGS 编号先翻译成通用协议编号再交给业务分发，下发的通用协议编号在发送前
/// 翻译回 MGS 编号。FB 段两边同名同值，无需翻译；CTL 段 MGS 比通用协议小 0x20。
/// 映射表见 mgs_convert.cpp。
///
/// carrier 串口收发、monitor 上位机控制命令入口都走这里做编号统一。
namespace mod_compat {

uint8_t MgsToCommonModId(uint8_t mgs_id);
uint8_t CommonToMgsModId(uint8_t common_id);

} // namespace mod_compat
