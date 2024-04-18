#pragma once

/**
 * 除去MOD相关定义，其余公共定义部分放在此文件，便于管理
*/

typedef struct {
    bool occlusion_camera[4];   ///< 相机是否遮挡，0[双目左];1[侧面左];2[侧面右];3[双目右]
} CameraOcclusion;