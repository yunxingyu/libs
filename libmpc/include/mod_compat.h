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

// 四个电机调试 FB 共用同一对结构体，id 由调用方传入
template <typename Fn>
int32_t ReadMotorDebug(ShmMod &shm, int16_t id, Fn &&fn) {
    return ReadBySeries<MotorFocDebug, MotorFocDebugMGS>(shm, id, std::forward<Fn>(fn));
}

}  // namespace mod_compat
