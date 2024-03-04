
/**
 * @file map_data.h
 * @author TanHuan (th@ldrobot.com)
 * @brief map_data类
 * @version 0.1
 * @date 2021-05-10
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <inttypes.h>

#include <string>
#include "pose2d.h"
#include "map_param.h"



#pragma pack(push, 1)

class MapData {
 public:
    struct Rect {
        int x = 0, y = 0, w = 0, h = 0;
        Rect(int x_, int y_, int w_, int h_) {
            x = x_;
            y = y_;
            w = w_;
            h = h_;
        }
    };

 public:
    MapData();
    ~MapData();

    MapData(const MapData& copy);
    MapData(const MapData& copy, const Rect& rect);   ///< get roi
    MapData(MapParam param, uint8_t val = 0);
    MapData(MapParam param, uint8_t* map_data);   ///< will copy buf (map_data copy to map_data_)

    /**
     * @brief 回炉重造函数
     * @param param
     * @param map_data
     */
    void Reconstruction(const MapParam& param, uint8_t* map_data);   ///< will copy buf (map_data copy to map_data_)

    MapData& operator=(const MapData& map);

    /**
     * @brief 浮点坐标转整型坐标 y方向
     * @param x
     * @return int
     */
    int x2idx(float x) const;

    /**
     * @brief 浮点坐标转整型坐标 x方向
     * @param y
     * @return int
     */
    int y2idx(float y) const;

    /**
     * @brief 整型转floa坐标 x方向
     * @param cx
     * @return float
     */
    float idx2x(unsigned int cx) const;

    /**
     * @brief 整型转floa坐标 y方向
     * @param cy
     * @return float
     */
    float idx2y(unsigned int cy) const;

    /**
     * @brief Get the Map Data Value object
     * 获得像素值
     * @param x
     * @param y
     * @return uint8_t
     */
    uint8_t GetMapDataValue(uint32_t x, uint32_t y);
    
    inline void SetMapDataValue(int x, int y, uint8_t value)
    {
        map_data_[x + y * param_.width_] = value;
    }

    /**
     * @brief Get the Id object
     * 获得地图ID
     * @return uint64_t
     */
    uint64_t GetId();

    /**
     * @brief Set the Id object
     * 设置地图ID
     * @param id
     */
    void SetId(uint64_t id);

    /**
     * @brief 改变图像宽高
     * @param param_new
     * @param ext_val
     */
    void Resize(MapParam param_new, uint8_t ext_val = 0);

    /**
     * @brief 获取图像指针
     * @return uint8_t
     */
    uint8_t* GetMapDataPtr() const;

    /**
     * @brief Get the Map Param object
     * @return uint8_t*
     */
    MapParam GetMapParam() const;

    int Width() const { return param_.width_; };
    int Height() const { return param_.height_; };

    /**
     * @brief
     * @param file_name
     * @param version   ///<读取方式，0为直接MapData,1为压缩的ls4格式
     * @return true
     * @return false
     */
    bool Read(const std::string& file_name);

    /**
     * @brief
     * @param file_name
     * @param version  ///<写入方式，0为直接MapData,1为压缩的ls4格式
     * @return true
     * @return false
     */
    bool Write(const std::string& file_name);

    /**返回图像的大小 宽乘以高
     * @brief
     * @return uint32_t
     */
    uint32_t MapSize() const;

    /**
     * @brief 得到整个MapData的大小
     * @return uint32_t
     */
    uint32_t DataSize() const;

    /**
     * @brief Get the Bin object
     * 序列化 dst 需要预先分配好内存 大小为DataSize();
     */
    void Serialize(uint8_t* dst);

    /**
     * @brief 序列化
     * 注意：外部如果不释放内存会有泄漏!!!!
     * @param len
     * @return uint8_t*
     */
    uint8_t* Serialize(uint32_t& len);

    /**
     * @brief 反序列化
     * @param src
     */
    void Deserialize(uint8_t* src);

    //  /**
    //   * @brief 旋转地图
    //   * 该函数旋转后返回的地图尺寸大小是扩大之后的地图大小，可以防止丢失原图的像素，
    //   * 该函数在外围部分填充值默认为0，需要根据使用场景给出填充值
    //   * @param old_to_new_coord
    //   * @return _TMapData
    //   */
    //  MapData RotateMap1(Pose2D old_to_new_coord, uint8_t grayScale = 0);

    //  /**
    //   * @brief 旋转地图
    //   * @param old_to_new_coord
    //   * @param defValue
    //   * @return MapData
    //   */
    //  MapData RotateMap(Pose2D old_to_new_coord, uint8_t defValue = 127);

#ifdef OPENCV
    MapData(cv::Mat grayPic);
    cv::Mat GetOpencvMat();
#endif
 private:
    MapParam param_;
    uint8_t* map_data_ = nullptr;
};

#pragma pack(pop)
