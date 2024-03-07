/**
 * @file samples_image_process.cpp
 * @author your name (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2021-09-26
 *
 * @copyright Copyright (c) 2021 深圳乐动机器人版权所有
 *
 */
#include <inttypes.h>

#include <algorithm>
#include <fstream>
#include <opencv2/opencv.hpp>
#include <sstream>
#include <string>
#include <vector>
#include <fstream>

#include "ldcv.h"

using cv::imread;
using cv::imwrite;


#include <Windows.h>
#include <shlwapi.h>

#include <chrono>


using namespace cv;
using namespace std;
#pragma pack(push, 1)

#define MIN_MAP_WIDTH  90
#define MIN_MAP_HEIGHT 90
#define MIN_MAP_SIZE   (MIN_MAP_WIDTH * MIN_MAP_HEIGHT)

#define EXTEND_MORE_DIS 2.0f

#define DEFAULT_RESOLUTION 0.05f

typedef struct _TMapParam {
public:
	_TMapParam() {
		width = MIN_MAP_WIDTH;
		height = MIN_MAP_HEIGHT;
		resolution = DEFAULT_RESOLUTION;
		xMin = -MIN_MAP_WIDTH * resolution * 0.5;
		yMin = -MIN_MAP_HEIGHT * resolution * 0.5;
		// min align pixel
		xMin = ((int)(xMin / resolution + 0.5f)) * resolution;
		yMin = ((int)(yMin / resolution + 0.5f)) * resolution;
		id_ = 0;
	}
	_TMapParam(float minX, float minY, int w, int h) {
		width = w;
		height = h;
		resolution = DEFAULT_RESOLUTION;
		xMin = minX;
		yMin = minY;
		// min align pixel
		xMin = ((int)(xMin / resolution + 0.5f)) * resolution;
		yMin = ((int)(yMin / resolution + 0.5f)) * resolution;
		id_ = 0;
	}

public:
	int width;
	int height;
	float resolution;
	float xMin;
	float yMin;
	int x2idx(float x) const {
		int tempX = static_cast<int>((x - xMin) / resolution /* + 0.5f*/);   // float 转 int 去尾
		tempX = tempX < width - 1 ? tempX : width - 1;                   // 防止溢出
		tempX = tempX > 0 ? tempX : 0;
		return tempX;
	}
	int y2idx(float y) const {
		int tempY = static_cast<int>((y - yMin) / resolution /* + 0.5f*/);   // float 转 int 去尾
		tempY = tempY < height - 1 ? tempY : height - 1;                 // 防止溢出
		tempY = tempY > 0 ? tempY : 0;
		return tempY;
	}
	float idx2x(const unsigned int cx) const { return xMin + (cx + 0.5f) * resolution; }   // 加上半个像素
	float idx2y(const unsigned int cy) const { return yMin + (cy + 0.5f) * resolution; }   // 加上半个像素
private:
	uint64_t id_;
} TMapParam;



typedef struct _TMapData {
	TMapParam mapParam;
	std::vector<unsigned char> map;   // 60*60米 //unsigned char* map;	//60*60米
									  // 拷贝构造函数
	_TMapData(const _TMapData &copy) {
		mapParam = copy.mapParam;
		map = copy.map;
	}

	//_TMapData(unsigned char data)
	//{
	//	map.resize(MIN_MAP_SIZE);
	//	memset(&map[0], data, MIN_MAP_SIZE);
	//}

	_TMapData() {
		mapParam = TMapParam();
		map.resize(mapParam.width * mapParam.height);
		memset(&map[0], 0, map.size());
	}

	~_TMapData() { map.clear(); }

	_TMapData(TMapParam param, uint8_t val) {
		mapParam = param;
		map.resize(mapParam.width * mapParam.height, val);
	}

	inline int x2idx(float x) const {
		int tempX = static_cast<int>((x - mapParam.xMin) / mapParam.resolution /* + 0.5f*/);
		tempX = tempX < mapParam.width - 1 ? tempX : mapParam.width - 1;   // 防止溢出
		tempX = tempX > 0 ? tempX : 0;
		return tempX;
	}
	inline int y2idx(float y) const {
		int tempY = static_cast<int>((y - mapParam.yMin) / mapParam.resolution /* + 0.5f*/);
		tempY = tempY < mapParam.height - 1 ? tempY : mapParam.height - 1;   // 防止溢出
		tempY = tempY > 0 ? tempY : 0;
		return tempY;
	}

	inline float idx2x(const unsigned int cx) const { return mapParam.xMin + (cx + 0.5f) * mapParam.resolution; }
	inline float idx2y(const unsigned int cy) const { return mapParam.yMin + (cy + 0.5f) * mapParam.resolution; }

	// get TMapData size
	int GetDataSize() {
		int mapDataSize = sizeof(TMapParam) + mapParam.width * mapParam.height * sizeof(unsigned char);
		return mapDataSize;
	}

	bool ReadTMapDataAndMapIdFromRawDataFile(const char *path, uint64_t *mapId) {
		ifstream fin;
		fin.open(path, ios_base::in | ios_base::binary);

		if (fin.is_open()) {
			fin.read((char *)mapId, sizeof(uint64_t));
			fin.read((char *)&mapParam, sizeof(TMapParam));
			map.resize(mapParam.width * mapParam.height);
			fin.read((char *)&map[0], mapParam.width * mapParam.height);
			fin.close();
			return true;
		}
		return false;
	}

	bool WriteTMapDataAndMapIdToRawDataFile(const char *path, uint64_t *mapId) {
		ofstream ofs;
		ofs.open(path, ios_base::out | ios_base::binary);
		if (ofs.is_open()) {
			ofs.write((char *)mapId, sizeof(uint64_t));
			ofs.write((char *)&mapParam, sizeof(TMapParam));
			ofs.write((char *)&map[0], mapParam.width * mapParam.height);
			ofs.flush();
			ofs.close();
			return true;
		}
		return false;
	}

	bool ReadTMapDataFromRawDataFile(const char *path) {
		// LOGD("ReadTMapDataFromRawDataFile...");
		ifstream fin;
		fin.open(path, ios_base::in | ios_base::binary);

		if (fin.is_open()) {
			fin.read((char *)&mapParam, sizeof(TMapParam));
			map.resize(mapParam.width * mapParam.height);
			fin.read((char *)&map[0], mapParam.width * mapParam.height);
			fin.close();
			// LOGD("ReadTMapDataFromRawDataFile Done.");
			return true;
		}
		return false;
	}

	bool WriteTMapDataToRawDataFile(const char *path) {
		// Write to file
		// LOGD("LoadTMapDataFromeRawDataFile...");
		ofstream ofs;
		ofs.open(path, ios_base::out | ios_base::binary);
		if (ofs.is_open()) {
			ofs.write((char *)&mapParam, sizeof(TMapParam));
			ofs.write((char *)&map[0], mapParam.width * mapParam.height);
			ofs.flush();
			ofs.close();
			// LOGD("SaveTMapDataToRawDataFile Done.");
			return true;
		}
		// SaveTMapDataToFile(&mTmapShow, path);
		return false;
	}

	void GetPixelCount(size_t *whitePixelCnt, size_t *grayPixelCnt, size_t *blackPixelCnt) {
		size_t bCnt = 0, wCnt = 0, gCnt = 0;
		for (size_t i = 0; i < map.size(); i++) {
			if (map[i] < 50)
				bCnt++;
			if (map[i] > 100 && map[i] < 150)
				gCnt++;
			if (map[i] > 200)
				wCnt++;
		}
		if (whitePixelCnt != NULL)
			*whitePixelCnt = wCnt;
		if (blackPixelCnt != NULL)
			*blackPixelCnt = bCnt;
		if (grayPixelCnt != NULL)
			*grayPixelCnt = gCnt;
	}

#ifdef OPENCV
	_TMapData(cv::Mat grayPic) {
		mapParam.width = grayPic.cols;
		mapParam.height = grayPic.rows;
		mapParam.resolution = DEFAULT_RESOLUTION;
		mapParam.xMin = 0;
		mapParam.yMin = 0;
		map.resize(mapParam.height * mapParam.width);
		std::memcpy(&map[0], grayPic.data, mapParam.height * mapParam.width);
	}

	cv::Mat GetOpencvMat() { return cv::Mat(mapParam.height, mapParam.width, CV_8U, &map[0]); }
#endif

} TMapData;

#pragma pack(pop)

int main() {
    // while (true) {
    //    LDCV::Mat a(100, 100);
    //    LDCV::Mat c(100, 100);
    //    LDCV::Mat b = a;
    //    b = c;
    //    b = a.clone();

    //    int aaaa = 0;
    //}
	TMapData slamSrc;
	slamSrc.ReadTMapDataFromRawDataFile(
		"D:\\mapg");
	cv::Mat slamMat = slamSrc.GetOpencvMat();
	int x = slamSrc.x2idx(0.605133);
	int y = slamSrc.y2idx(0.95315);
	int y1 = slamSrc.y2idx(1.25000);
	TMapData slam(slamMat);
	slamSrc.ReadTMapDataFromRawDataFile(
		"D:\\mapf");
	cv::Mat srcSlam = slam.GetOpencvMat();

    cv::Mat pic = imread("..//..//..//..//samples//test.bmp", 0);
    imwrite("OpencvGrap.bmp", pic);

    LDCV::Mat aa(slamMat.rows,slamMat.cols,slamMat.data);
    cv::Mat aacv = cv::Mat(aa.rows, aa.cols, CV_8U, aa.data);
	LDCV::Mat a1(srcSlam.rows, srcSlam.cols, srcSlam.data);

    LDCV::CAStar astar(aa.cols, aa.rows);
    LDCV::erode(aa.data, aa.cols, aa.rows, 3);
    LDCV::Point start(208, 211), goal(270, 220);
    // astar.updateMap(&aa, &start);
    astar.updateMap(&aa, aa.cols, aa.rows, 0, aa.cols - 1, 0, aa.rows - 1, start, false);

    std::vector<LDCV::Point> path;
    float maxR = 0;
    LDCV::Mat trapMat(aa.cols, aa.rows);
	TMapData astar_trap_area(slamSrc.mapParam, 255);
	TMapData last_start_search_area(slamSrc.mapParam, 0);
    cv::Mat tarpcv = cv::Mat(aa.rows, aa.cols, CV_8U, trapMat.data);
    LDCV::CAStar::AstarResult res;
	LDCV::Mat mat_search(slamSrc.mapParam.height, last_start_search_area.mapParam.width,
		&last_start_search_area.map[0]);
	LDCV::Mat mat_trap(astar_trap_area.mapParam.height, astar_trap_area.mapParam.width, &astar_trap_area.map[0]);
	LDCV::Point rect_min(0, 0);
	LDCV::Point rect_max(slamSrc.mapParam.width - 1, slamSrc.mapParam.height - 1);
	std::vector<LDCV::Point> paths;
	astar.updateErrorMapGrayCost(&slamSrc.map[0], 1);
	int astar_re = astar.FindNearestPointToTargetMap(rect_min, rect_max, start, &a1, goal, mat_search,
		mat_trap, nullptr, &paths);
    for (int i = 0; i < int(path.size()) - 1; i++) {
        LDCV::CCommonAlg::drawLineByDeltaVal(aa.data, nullptr, aa.cols, aa.rows, path[i].x, path[i].y, path[i + 1].x,
                                             path[i + 1].y, -100, 0, 1);
    }

    LDCV::Mat mypic(pic.rows, pic.cols, pic.data);
    LDCV::imwrite("./aaa.bmp", mypic);

    return 0;
}
