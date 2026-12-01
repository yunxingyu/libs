#pragma once

#include <cstdint>
#include <utility>

#include "data_embedded.h"
#include "model_info.h"
#include "shm_mod.h"

// MGS 机型沿用旧协议布局（SDK/data_embedded.h 末尾的 *MGS 结构体），
// 与通用协议同名模块的槽位大小/字段偏移不同；槽位尺寸由 mowpack_manager
// 按机型系列注册（AdjustModTableForMgs）。
//
// 这里把“按机型系列选结构体 + 校验槽位尺寸”收敛在一处：
// 业务代码只面对通用字段名，不再出现 *MGS 类型和系列分支。
//
// 覆盖《SDK分支合并适配及开发注意事项》的全部 11 个结构体：
//   ModSyncChassisPosFb    -> ReadSyncChassisPos
//   ModMotorLiftFb         -> ReadMotorLift
//   ModErrorStateFb        -> ReadErrorState
//   ModRTKFB               -> ReadRtk
//   CollisionStateType     -> DecodeCollisionState
//   ModCollisionFb         -> ReadCollision
//   MotorFocDebug          -> ReadMotorDebug（按 id） / ReadWheelLeftDebug 等具名入口
//   ModWheelLeftDebugFb    -> ReadWheelLeftDebug
//   ModWheelRightDebugFb   -> ReadWheelRightDebug
//   ModMotorCutterDebugFb  -> ReadMotorCutterDebug
//   ModMotorCutterBDebugFb -> ReadMotorCutterBDebug
//
// 用法：
//   int qual = 0;
//   int32_t ret = mod_compat::ReadRtk(shm_mod_, [&](const auto &rtk) {
//       qual = rtk.qual;   // 两种布局同名同义的字段直接访问
//   });
//   if (ret <= 0) { /* 读取失败/mpm 槽位尺寸与机型不符 */ }
namespace mod_compat {

// 槽位尺寸与当前机型系列不符（多为 carrier/mpm 版本不匹配），未拷贝任何数据
constexpr int32_t kSizeMismatch = -3;

inline bool IsMgs() {
    return model_info::GetModelInfo().series == model_info::Series::kMgs;
}

// 按当前机型系列读取 id 对应槽位，用对应结构体调用 fn。
// 返回值为 ShmMod::GetModByID 的结果（>0 = 槽位字节数）；尺寸不符返回 kSizeMismatch。
template <typename ModT, typename ModMgsT, typename Fn>
int32_t ReadBySeries(ShmMod &shm, int16_t id, Fn &&fn) {
    const int32_t size = shm.GetModByID(id, nullptr);
    if (size <= 0) {
        return size;
    }
    if (IsMgs()) {
        if (size != static_cast<int32_t>(sizeof(ModMgsT))) {
            return kSizeMismatch;
        }
        ModMgsT mod{};
        shm.GetModByID(id, &mod);
        fn(mod);
    } else {
        if (size != static_cast<int32_t>(sizeof(ModT))) {
            return kSizeMismatch;
        }
        ModT mod{};
        shm.GetModByID(id, &mod);
        fn(mod);
    }
    return size;
}

// ---- 各模块读取入口：模块 id 与结构体配对照旧协议文档 ----

template <typename Fn>
int32_t ReadErrorState(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModErrorStateFb, ModErrorStateFbMGS>(
        shm, MOD_ID_ERROR_STATE_FB, std::forward<Fn>(fn));
}

// CollisionStateType 的位域：两种布局 bit0 左 / bit1 正前 / bit2 右 相同，
// MGS 额外有 bit3 正后（通用协议中 bit1 的字段名是 middle，语义即正前）。
struct CollisionDir {
    bool left{false};
    bool front{false};   // 正前（通用协议中字段名为 middle）
    bool right{false};
    bool back{false};    // 仅 MGS 协议有
};

inline CollisionDir DecodeCollisionState(uint8_t data) {
    CollisionDir dir;
    dir.left  = (data & 0x01u) != 0;
    dir.front = (data & 0x02u) != 0;
    dir.right = (data & 0x04u) != 0;
    if (IsMgs()) {
        dir.back = (data & 0x08u) != 0;
    }
    return dir;
}

template <typename Fn>
int32_t ReadCollision(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModCollisionFb, ModCollisionFbMGS>(
        shm, MOD_ID_SENSOR_FB, std::forward<Fn>(fn));
}

template <typename Fn>
int32_t ReadRtk(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModRTKFB, ModRTKFBMGS>(
        shm, MOD_ID_RTK_XYZ_FB, std::forward<Fn>(fn));
}

template <typename Fn>
int32_t ReadSyncChassisPos(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModSyncChassisPosFb, ModSyncChassisPosFbMGS>(
        shm, MOD_ID_SYNC_CARRIER_POS_FB, std::forward<Fn>(fn));
}

template <typename Fn>
int32_t ReadMotorLift(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModMotorLiftFb, ModMotorLiftFbMGS>(
        shm, MOD_ID_MOTOR_LIFT_FB, std::forward<Fn>(fn));
}

// 四个电机调试 FB 共用 MotorFocDebug/MotorFocDebugMGS 这一对结构体；
// 具名入口与 SDK 文档的四个结构体一一对应
template <typename Fn>
int32_t ReadWheelLeftDebug(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModWheelLeftDebugFb, ModWheelLeftDebugFbMGS>(
        shm, MOD_ID_WHEEL_LEFT_DEBUG_FB, std::forward<Fn>(fn));
}

template <typename Fn>
int32_t ReadWheelRightDebug(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModWheelRightDebugFb, ModWheelRightDebugFbMGS>(
        shm, MOD_ID_WHEEL_RIGHT_DEBUG_FB, std::forward<Fn>(fn));
}

template <typename Fn>
int32_t ReadMotorCutterDebug(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModMotorCutterDebugFb, ModMotorCutterDebugFbMGS>(
        shm, MOD_ID_MOTOR_CUTTER_DEBUG_FB, std::forward<Fn>(fn));
}

template <typename Fn>
int32_t ReadMotorCutterBDebug(ShmMod &shm, Fn &&fn) {
    return ReadBySeries<ModMotorCutterBDebugFb, ModMotorCutterBDebugFbMGS>(
        shm, MOD_ID_MOTOR_CUTTER_B_DEBUG_FB, std::forward<Fn>(fn));
}

// 兼容按 id 传入的调用（id 须为上表四个之一）
template <typename Fn>
int32_t ReadMotorDebug(ShmMod &shm, int16_t id, Fn &&fn) {
    return ReadBySeries<MotorFocDebug, MotorFocDebugMGS>(shm, id, std::forward<Fn>(fn));
}

}  // namespace mod_compat
