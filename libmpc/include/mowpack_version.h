#ifndef _MOWER_PACK_VERSION_H_
#define _MOWER_PACK_VERSION_H_

#define MOWER_PACK_VERSION_NUMBER "0.0.7"

/// 获得当前SDK的版本号
/// @return 返回NaviPack对象的ID
/// @note 属性值由3个部分组成: 主版本号(Bits 24 ~31), 子版本号(Bits 16 ~ 23), 编译号(Bits 0 ~ 15)

#define MAIN_VER		0
#define CHILD_VER		0
#define COMPILE_VER		7
#define MOWERPACK_VERSION		(MAIN_VER<<24 | CHILD_VER << 16 | COMPILE_VER)
#define GIT_CNT			541

#define GIT_BRANCH              "master"
#define MOWER_PACK_BUILD_TIME   "20240327-115728"

#endif // !_MOWER_PACK_VERSION_H_
