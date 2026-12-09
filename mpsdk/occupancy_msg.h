#pragma once
// File: occupancy_msg.h
// Author: LuoJinHong
// Date: 2023-11-10
// updateDate: 2023-11-10
// Description: This file contains the implementation of perception map define

// #include "../pointcloudfunctions/config_and_common.h"
#include "data_common.h"
#include "data_protocol.h"

#include <math.h>
#include <string>
#include <vector>
#include <array>
#define gridmap_version 1.3

enum FillObjType {
    RTKGOOD,
    RTKBAD,
    CONTROLPATH,
    ISGRASS,
    ISBACKGROUND,
    ISLIDAROBSTACLE, // 原 ISROAD(路面) 槽位复用为雷达障碍物（原始雷达点，不参与规控避障）
    ISWATER,
    ISSOIL,
    ISANIMAL,
    ISHOLE,
    GROUND,
    OBSTACLE,
    CLIFF,
    SLOPE,
    UNKONWN
};

namespace perception_map {
    // 定义地图分辨率
// 单位改称mm，精度不会丢失
#define para_local_width 3000.0f    // 3.0m
#define para_local_height 3000.0f   // 3.0m
#define para_local_step 10.0f       // 0.01m
#define para_global_width 100000.0f // 100.0m
#define para_global_height 50000.0f // 50.0m
#define para_global_step 50.0f      // 0.05m
#define para_block_step 500.0f      // 0.5m

// 更新slope时候每一帧输入斜坡方向和斜率刷新角度。记录最大角度。当方向相等时候更新角度大小为（0～15）斜率大小为（0～15）
// 定义 障碍物mask
#define RTK_MASK 0b10000000           // 用于记录RTK信号有无
#define CONTRAL_PATH_MASK 0b01000000  // 记录遥控路径，导航规划用
#define AI_MASK 0b00111000            // 分割的类别 可以表示7类 目前使用了7类（1~7已全部占用）
#define AI_GRASS_MASK 0b00001000      // 1.草地
#define AI_BACKGROUND_MASK 0b00010000 // 2.背景
#define AI_LIDAR_OBS_MASK 0b00011000  // 3.雷达障碍物（原始雷达点，不参与规控避障；原路面槽位复用）
#define AI_ROAD_MASK AI_LIDAR_OBS_MASK // 兼容旧命名，语义已改为雷达障碍物
#define AI_WATER_MASK 0b00100000      // 4.水面
#define AI_SOIL_MASK 0b00101000       // 5.泥土
#define AI_ANIMAL_MASK 0b00110000     // 6.动物
#define AI_HOLE_MASK 0b00111000       // 7.坑洞
#define POINTCLOUD_MASK 0b00000111    // 点云的类别 可以表示7类 目前使用了4类 还能增加3类
#define GROUND_MASK 0b00000001        // 1.可行驶地面
#define OBSTACLE_MASK 0b00000010      // 2.点云障碍物
#define CLIFF_MASK 0b00000011         // 3.悬崖
// 斜坡法线值 mask
#define ANGLE_MASK 0b00000111     // 用于记录slope angle的值 大小
#define DIRECTION_MASK 0b11111000 // 用于记录slope direction的值 方位角

// 定义偏移量
#define RTK_SHIFT 7
#define CONTRAL_PATH_SHIFT 6
#define AI_SHIFT 3
#define POINTCLOUD_SHIFT 0

#define ANGLE_SHIFT 0     // angle位的偏移量
#define DIRECTION_SHIFT 3 // direction位的偏移量

#ifndef NAN
#define NAN (0.0f / 0.0f)
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846 /* pi */
#endif

    // 输入归一化的斜坡法线，计算编码，返回斜坡编码值
    // 编码大小 大小范围 0 ,18~30度，分辨率2度，3个位表示, 输入角度小于18度时，编码值为0
    // 编码方向（方位角，yaw） 方向范围 -180～180度, 分辨率11.25度，5个位表示
    inline unsigned char slopeEncode(float normal_x, float normal_y, float normal_z) {
        float value = std::acos(normal_z); // 计算夹角 0 ~ pi
        value = value * 180 / M_PI;
        float phi = std::atan2(normal_y, normal_x); // 计算夹角 -pi ~ pi
        phi = phi * 180 / M_PI;

        // 编码
        int value_en = (value - 16.0) / 2.0;
        value_en = value_en <= 0 ? 0 : value_en;
        value_en = value_en >= 7 ? 7 : value_en;

        int phi_en = (phi * 180 / M_PI + 180.0) / 11.25;

        unsigned char slope = 0;
        // 合并
        slope |= (static_cast<unsigned char>(value_en) << ANGLE_SHIFT);
        slope |= (static_cast<unsigned char>(phi_en) << DIRECTION_SHIFT);

        return slope;
    }

    // 返回的是degree角度单位
    // 返回大小范围：0 18 ～ 30
    // 返回方向范围：-180 ～ 180
    inline void getSlopeValue(unsigned char slope_en, float &value, float &phi) {
        unsigned char value_en = (slope_en & ANGLE_MASK) >> ANGLE_SHIFT;
        unsigned char phi_en = (slope_en & DIRECTION_MASK) >> DIRECTION_SHIFT;
        if (value_en == 0) {
            value = 0;
        } else {
            value = static_cast<float>(value_en) * 2.0 + 16.0 + 1.0; // 加上半个步长，表示区间中间
        }

        phi = static_cast<float>(phi_en) * 11.25 - 180.0 + 5.625; // 加上半个步长，表示区间中间
        return;
    }

    // //旋转斜坡
    // //输入斜坡位置编码斜坡值slopeIn;二维旋转矩阵
    // //输出更新斜坡方向角后的斜坡值slopeOut
    // inline void rotateSlope(unsigned char slopeIn, unsigned char& slopeOut, const Eigen::Matrix2f& yawRotate) {
    //     // 解码原始方位角
    //     float value, phi;
    //     getSlopeValue(slopeIn, value, phi);
    //     // 将方位角转换为弧度
    //     float phi_rad = phi * M_PI / 180.0;
    //     // 构建斜坡的原始方向向量（在XY平面上），以斜坡的中心为原点
    //     Eigen::Vector2f originalDirection(cos(phi_rad), sin(phi_rad));

    //     // 应用旋转矩阵到斜坡方向向量
    //     Eigen::Vector2f rotatedDirection = yawRotate * originalDirection;

    //     // 计算新的方位角
    //     float rotatedPhi = std::atan2(rotatedDirection.y(), rotatedDirection.x());
    //     rotatedPhi = rotatedPhi * 180 / M_PI;
    //     int phi_en = (rotatedPhi * 180 / M_PI + 180.0) / 11.25;
    //     // 清除旧的方向编码，并设置新的编码值
    //     slopeOut = slopeIn;//赋值大小
    //     slopeOut = (slopeIn & ~DIRECTION_MASK) | (static_cast<unsigned char>(phi_en) << DIRECTION_SHIFT);//赋值方向
    // }

    // 局部/全局地图里面的栅格元素，有两个成员分别是障碍物和斜坡。均被编码
    struct OccupancyGrid {
        unsigned char obstacles_;
        unsigned char slop_; //

        OccupancyGrid() : obstacles_(0), slop_(0) {}

        OccupancyGrid(const OccupancyGrid &other)
            : obstacles_(other.obstacles_), slop_(other.slop_) {}

        OccupancyGrid &operator=(const OccupancyGrid &other) {
            if (this != &other) {
                obstacles_ = other.obstacles_;
                slop_ = other.slop_;
            }
            return *this;
        }

        // 设置RTK信号
        inline void setRTKgood() {
            obstacles_ = obstacles_ | RTK_MASK;
        }
        inline void setRTKbad() {
            obstacles_ = obstacles_ & (~RTK_MASK);
        }
        // 设置路径
        inline void setControlPath() {
            obstacles_ = obstacles_ | CONTRAL_PATH_MASK;
        }
        inline void removeControlPath() {
            obstacles_ = obstacles_ & (~CONTRAL_PATH_MASK);
        }
        // 设置点云
        inline void setGround() {
            obstacles_ = obstacles_ & (~POINTCLOUD_MASK);
            obstacles_ = obstacles_ | GROUND_MASK; // 给地面标志位设置为1，给互斥项设为0
        }
        inline void setObstacle() {
            obstacles_ = obstacles_ & (~POINTCLOUD_MASK);
            obstacles_ = obstacles_ | OBSTACLE_MASK;
        }
        inline void setCliff() {
            obstacles_ = obstacles_ & (~POINTCLOUD_MASK);
            obstacles_ = obstacles_ | CLIFF_MASK;
        }
        inline void setPointCloudType(FillObjType type) {
            if (type == GROUND) {
                setGround();
            } else if (type == OBSTACLE) {
                setObstacle();
            } else if (type == CLIFF) {
                setCliff();
            }
        }

        // AI
        inline void setAIGrass() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_GRASS_MASK;
        }
        inline void setAIBackground() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_BACKGROUND_MASK;
        }
        inline void setAILidarObstacle() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_LIDAR_OBS_MASK;
        }
        // 兼容旧接口：语义已改为雷达障碍物
        inline void setAIRoad() {
            setAILidarObstacle();
        }
        inline void setAIWater() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_WATER_MASK;
        }
        inline void setAISoil() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_SOIL_MASK;
        }
        inline void setAIAnimal() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_ANIMAL_MASK;
        }
        inline void setAIHole() {
            obstacles_ = obstacles_ & (~AI_MASK);
            obstacles_ = obstacles_ | AI_HOLE_MASK;
        }
        inline void setAIType(FillObjType type) {
            if (type == ISGRASS) {
                setAIGrass();
            } else if (type == ISBACKGROUND) {
                setAIBackground();
            } else if (type == ISLIDAROBSTACLE) {
                setAILidarObstacle();
            } else if (type == ISWATER) {
                setAIWater();
            } else if (type == ISSOIL) {
                setAISoil();
            } else if (type == ISANIMAL) {
                setAIAnimal();
            } else if (type == ISHOLE) {
                setAIHole();
            }
        }

        // slope 输入斜坡法线赋值斜坡slop_
        inline void setSlope(float normal_x, float normal_y, float normal_z) {
            slop_ = slopeEncode(normal_x, normal_y, normal_z);
        }
        // 返回斜坡大小 和 方向角 degree
        inline void getSlope(float &angle, float &phi) {
            getSlopeValue(slop_, angle, phi);
        }

        // 判断编码值
        inline bool isRTKgood() const {
            return (obstacles_ & RTK_MASK) >> RTK_SHIFT;
        }
        inline bool isControlPath() const {
            return (obstacles_ & CONTRAL_PATH_MASK) >> CONTRAL_PATH_SHIFT;
        }

        // 读取点云分类值
        inline FillObjType getPointCloudType() const {
            unsigned char typeValue = (obstacles_ & POINTCLOUD_MASK) >> POINTCLOUD_SHIFT;
            if (typeValue == 0) {
                return UNKONWN;
            } else if (typeValue == 1) {
                return GROUND;
            } else if (typeValue == 2) {
                return OBSTACLE;
            } else if (typeValue == 3) {
                return CLIFF;
            }
            return UNKONWN;
        }

        // 读取点云障碍物值
        inline bool isGround() const {
            return getPointCloudType() == GROUND;
        }
        inline bool isObstacle() const {
            return getPointCloudType() == OBSTACLE;
        }
        inline bool isCliff() const {
            return getPointCloudType() == CLIFF;
        }

        // 读取AI分类值
        inline FillObjType getAIType() const {
            unsigned char typeValue = (obstacles_ & AI_MASK) >> AI_SHIFT;
            if (typeValue == 0) {
                return UNKONWN;
            } else if (typeValue == 1) {
                return ISGRASS;
            } else if (typeValue == 2) {
                return ISBACKGROUND;
            } else if (typeValue == 3) {
                return ISLIDAROBSTACLE;
            } else if (typeValue == 4) {
                return ISWATER;
            } else if (typeValue == 5) {
                return ISSOIL;
            } else if (typeValue == 6) {
                return ISANIMAL;
            } else if (typeValue == 7) {
                return ISHOLE;
            }
            return UNKONWN;
        }

        inline bool isGrass() const {
            return getAIType() == ISGRASS;
        }
        inline bool isBackground() const {
            return getAIType() == ISBACKGROUND;
        }
        inline bool isLidarObstacle() const {
            return getAIType() == ISLIDAROBSTACLE;
        }
        // 兼容旧接口：语义已改为雷达障碍物（路面不再使用）
        inline bool isRoad() const {
            return isLidarObstacle();
        }
        inline bool isWater() const {
            return getAIType() == ISWATER;
        }
        inline bool isSoil() const {
            return getAIType() == ISSOIL;
        }
        inline bool isAnimal() const {
            return getAIType() == ISANIMAL;
        }
        inline bool isHole() const {
            return getAIType() == ISHOLE;
        }
        inline bool isUnkonwn() const {
            return getAIType() == UNKONWN;
        }
    };

    // 用于局部地图避障逻辑
    struct GridWithHeight : public OccupancyGrid {
        unsigned char height_; // 表示范围0~255mm
        unsigned char  probabilityAI_; // 表示范围0 未知的 1-255为累计个数
        unsigned char  probabilityDepth_; // 表示范围0 未知的 1-255为累计个数        
        GridWithHeight() : height_(0), probabilityAI_(0), probabilityDepth_(0) {}

        GridWithHeight(const GridWithHeight &other)
            : height_(other.height_) {}

        // 输入单位mm
        inline void setHeight(float height) {
            int heightTmp = static_cast<int>(height);
            if (heightTmp > 255) {
                heightTmp = 255;
            } else if (heightTmp < 0) {
                heightTmp = 0;
            }
            height_ = static_cast<unsigned char>(heightTmp);
        }

        // 输出单位mm
        inline float getHeight() const {
            return static_cast<float>(height_);
        }

        // AI
        inline void setProbabilityAI(unsigned char  probabilityAI) {
            probabilityAI_ = static_cast<unsigned char >(probabilityAI);
        }  
        
        // Deoth
        inline void setProbabilityDepth(unsigned char probabilityDepth) {
            probabilityDepth_ = static_cast<unsigned char >(probabilityDepth);
        }

        // 
        inline unsigned char getProbabilityAi() const {
            return static_cast<unsigned char>(probabilityAI_);
        }

        inline unsigned char getProbabilityDepth() const {
            return static_cast<unsigned char>(probabilityDepth_);
        }
    };


    struct GridWithHeightAndProbability : public GridWithHeight {
        unsigned char  probabilityAI_; // 表示范围0 未知的 1-255为累计个数
        unsigned char  probabilityDepth_; // 表示范围0 未知的 1-255为累计个数
        GridWithHeightAndProbability() : probabilityAI_(0), probabilityDepth_(0) {}

        GridWithHeightAndProbability(const GridWithHeightAndProbability &other)
           : probabilityAI_(other.probabilityAI_), probabilityDepth_(other.probabilityDepth_) {}

        // AI
        inline void setProbabilityAI(unsigned char  probabilityAI) {
            probabilityAI_ = static_cast<unsigned char >(probabilityAI);
        }  
        
        // Deoth
        inline void setProbabilityDepth(unsigned char probabilityDepth) {
            probabilityDepth_ = static_cast<unsigned char >(probabilityDepth);
        }

        // 
        inline unsigned char getProbabilityAi() const {
            return static_cast<unsigned char>(probabilityAI_);
        }

        inline unsigned char getProbabilityDepth() const {
            return static_cast<unsigned char>(probabilityDepth_);
        }
    };

    // update In the process of update globalmap
    // 分块地图里面的元素
    struct BlockGrid {
        bool contain_ = false; // 是否已经到感知过
        int timeStamp_ = 0;    // 更新时间

        // 使用memcpy不可以有下面构造、赋值函数
        BlockGrid() : contain_(false), timeStamp_(0) {}

        BlockGrid(const BlockGrid &other)
            : contain_(other.contain_), timeStamp_(other.timeStamp_) {}

        BlockGrid &operator=(const BlockGrid &other) {
            contain_ = other.contain_;
            timeStamp_ = other.timeStamp_;
            return *this;
        }
    };

    // 充电板位姿信息
    // hasDetectedFlag_: 是否检测到充电板
    // chargeheadPixelOffsetX_: 充电头在图像中间的偏移 x的宽度为268
    // poseGoodFlag: 通过底板估计的位姿，含有所有位姿元素，如果为false，则应该调整机器人至flag为true。
    // chargeAngle_: 旋转角度，先旋转后平移
    // chargeX_:平移X 机器人前进方向
    // chargeY_:平移Y
    struct ChargeMsg {
        // charge
        bool hasDetectedFlag_ = false;
        bool poseGoodFlag_ = false;
        int chargeheadPixelOffsetX_ = -1000;
        int chargeheadPixelOffsetY_ = -1000;
        float chargeAngle_ = -1000;
        float chargeXByHead_ = -1000;
        float chargeYByHead_ = -1000;
        float chargeX_ = -1000;
        float chargeY_ = -1000;
    };

    // 当前帧的信息
    struct FrameMsg {
        uint64_t timeStamp_ = 0;     // 时间戳
        int rtkMode_ = 0;            // rtk信号模式
        ChargeMsg chargeMsg_;        // 回充位姿信息
        ModFusionPoseFb poseFusion_; // 当前帧对应机器人位姿
    };

    struct MapPoint2f {
        float x, y;
    };
    // 全局地图以及局部地图的地图信息
    struct MapInfoMeta {
        float version_ = 0;
        float stepLength_;      // 地图分辨率
        float width_ = 0;       // 地图物理宽度
        float height_ = 0;      // 地图物体高度
        int size_ = 0;          // width_*height_
        int maxsize_ = 0;       // 一次性申请全部大小，保持地图在内存中的位置
        MapPoint2f mapLeftTop_; // 地图空间的左上角
    };

    struct GridMapInfo {
        GridMapInfo() = default;
        GridMapInfo(float stepLength, float widthMeter, float heightMeter)
            : stepLength_(stepLength), widthMeter_(widthMeter), heightMeter_(heightMeter) 
        {
            width_ = widthMeter_ / stepLength_;
            height_ = heightMeter_ / stepLength_;
            size_ = width_ * height_;
            maxsize_ = size_;
            mapLeftTop_.x = -float(widthMeter_) / 2;
            mapLeftTop_.y = float(heightMeter_) / 2;
            // 构造2D到3D的映射表
            Generate2DTo3DMap(); // 构造2D到3D的映射表
            // 构造3D到2D的映射表
        }

        float stepLength_;      // 地图分辨率 单位mm
        float widthMeter_ = 0;  // 地图物理宽度 单位mm
        float heightMeter_ = 0; // 地图物体高度 单位mm
        int width_ = 0;         // 图像宽度
        int height_ = 0;        // 图像高度
        int size_ = 0;          // width_*height_
        int maxsize_ = 0;       // 一次性申请全部大小，保持地图在内存中的位置

        MapPoint2f mapLeftTop_;    // 地图空间的左上角,所有地图信息都是基于左上角，单位mm
        MapPoint2f drawLeftTop_;   // 实际地图的左上角
        MapPoint2f drawRightDown_; // 实际地图的右上角

        FrameMsg frameMsg_; // 当前帧信息
        std::vector<std::vector<std::array<float, 3>>> pixel2DTo3DMap; // 2D到3D的映射表
        // int pysicsXYToLocalMapXYMap[300][300];
        // std::vector<int> pysicsXYToLocalMapXYMap; // 3D到2D的映射表
        // int pysicsXYToLocalMapXYMap[300][300]; // 3D到2D的映射表
        int (*pysicsXYToLocalMapXYMap)[300];

        bool pysicsXYToLocalMapXYMap_isInited_ = false;

        void initliaze()
        {
            stepLength_ = para_local_step;    // 0.01m
            widthMeter_ = para_local_width;   // 3m
            heightMeter_ = para_local_height; // 3m
            width_ = widthMeter_ / stepLength_;
            height_ = heightMeter_ / stepLength_;
            size_ = width_ * height_;
            maxsize_ = size_;                        // 计算一次就固定大小
            mapLeftTop_.x = -float(widthMeter_) / 2; // X向右
            mapLeftTop_.y = float(heightMeter_) / 2; // Y向上
        }

        ~GridMapInfo()
        {
            if (pysicsXYToLocalMapXYMap_isInited_)
            {
                delete[] pysicsXYToLocalMapXYMap;
            }
        }

        inline int get1DIndex(int r, int c) const {
            return (r * width_ + c);
        }

        // 这个函数的作用是事先算出getPosition所有点位的3D坐标，然后存储在pixel2DTo3DMap中
        void Generate2DTo3DMap()
        {
            pixel2DTo3DMap.resize(height_);
            for (int r = 0; r < height_; ++r)
            {
                for (int c = 0; c < width_; ++c)
                {
                    pixel2DTo3DMap[r].emplace_back(std::array<float, 3>{static_cast<float>(mapLeftTop_.x + (c + 0.5) * stepLength_), 
                                                static_cast<float>(mapLeftTop_.y - (r + 0.5) * stepLength_), 
                                                0.f});
                }
            }
        }

        void GeneratepysicsXYToLocalMapXYMap() {
            if (pysicsXYToLocalMapXYMap_isInited_)
            {
                return ;
            }
            pysicsXYToLocalMapXYMap = new int[300][300];
            // pysicsXYToLocalMapXYMap.resize(height_*width_);
            for (float x = 0; x < heightMeter_; x+=para_local_step)
            {
                for (float y = 0; y < widthMeter_; y+=para_local_step)
                {
                    float robot_x = -1000, robot_y = -1000;
                    int local_map_r = -1000, local_map_c = -1000, local_map_index = -1000;
                    robot_x = heightMeter_/2 -  x;
                    robot_y = widthMeter_/2  -  y;
                    if (getIndex(robot_x,robot_y, local_map_r, local_map_c))
                    {
                        local_map_index = local_map_r * width_ + local_map_c;

                    }
                    pysicsXYToLocalMapXYMap[(int)(x/10)][(int)(y/10)] = local_map_index;
                    
                }
            }
            pysicsXYToLocalMapXYMap_isInited_ = true;
        }

        // 输入物理位置获得像素位置
        inline bool getIndex(float x, float y, int &r, int &c) const {
            int x_cal = (x - mapLeftTop_.x) / stepLength_;
            int y_cal = (mapLeftTop_.y - y) / stepLength_;
            r = y_cal;
            c = x_cal;

            if (x_cal < 0 || x_cal >= width_) {
                return false;
            }
            if (y_cal < 0 || y_cal >= height_) {
                return false;
            }

            return true;
        }

        // 输入像素位置获得物理位置
        inline void getPosition(float &x, float &y, int r, int c) const {
            x = mapLeftTop_.x + (c + 0.5) * stepLength_;
            y = mapLeftTop_.y - (r + 0.5) * stepLength_;
        }

        inline void getPosition(float &x, float &y, int index) const {
            int r = index / width_;
            int c = index % width_;
            getPosition(x, y, r, c);
        }

        inline void getCornerPosition(MapPoint2f &leftTop, MapPoint2f &rightDown, int r, int c) const {
            leftTop.x = mapLeftTop_.x + (c)*stepLength_;
            leftTop.y = mapLeftTop_.y - (r)*stepLength_;
            rightDown.x = mapLeftTop_.x + (c + 1.0) * stepLength_;
            rightDown.y = mapLeftTop_.y - (r + 1.0) * stepLength_;
        }

        inline void getCornerPosition(MapPoint2f &leftTop, MapPoint2f &rightDown, int index) const {
            int r = index / width_;
            int c = index % width_;
            getCornerPosition(leftTop, rightDown, r, c);
        }
    };

#ifdef USE_BOOST
    // current frame map Msg
    template <typename PtrType>
    struct MapInfo {
        double timestamp = 0;
        int rtkMode_ = 0;
        int imagecol_ = 0;
        int imagerow_ = 0;
        // std::vector<PtrType> image;
        boost::interprocess::offset_ptr<PtrType> sem_mapPtr_; // bip::offset_ptr<OccupancyGrid> myImg(mapPtr_);//得到图像共享内存的地址
    };
#endif
}
