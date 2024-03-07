#include "line_detector.h"
#include "thinning_method.h"

#ifdef OPENCV
    #include <opencv2/opencv.hpp>
using namespace cv;
#endif

#define MIN_MAP_WIDTH  90
#define MIN_MAP_HEIGHT 90
#define MIN_MAP_SIZE   (MIN_MAP_WIDTH * MIN_MAP_HEIGHT)

#define DEFAULT_RESOLUTION 0.05f

#pragma pack(push, 1)

typedef struct _TMapParam {
 public:
    _TMapParam() {
        width      = MIN_MAP_WIDTH;
        height     = MIN_MAP_HEIGHT;
        resolution = DEFAULT_RESOLUTION;
        x_min      = -MIN_MAP_WIDTH * resolution * 0.5;
        y_min      = -MIN_MAP_HEIGHT * resolution * 0.5;
        // min align pixel
        x_min = ((int)(x_min / resolution + 0.5f)) * resolution;
        y_min = ((int)(y_min / resolution + 0.5f)) * resolution;
    }
    _TMapParam(float minX, float minY, int w, int h) {
        width      = w;
        height     = h;
        resolution = DEFAULT_RESOLUTION;
        x_min      = minX;
        y_min      = minY;
        // min align pixel
        x_min = ((int)(x_min / resolution + 0.5f)) * resolution;
        y_min = ((int)(y_min / resolution + 0.5f)) * resolution;
    }

 public:
    int width;
    int height;
    float resolution;
    float x_min;
    float y_min;
    int x2idx(float x) const {
        int temp_x = static_cast<int>((x - x_min) / resolution /* + 0.5f*/);   // float ת int ȥβ
        temp_x     = temp_x < width - 1 ? temp_x : width - 1;                  //ֹ
        temp_x     = temp_x > 0 ? temp_x : 0;
        return temp_x;
    }
    int y2idx(float y) const {
        int temp_y = static_cast<int>((y - y_min) / resolution /* + 0.5f*/);   // float ת int ȥβ
        temp_y     = temp_y < height - 1 ? temp_y : height - 1;                //ֹ
        temp_y     = temp_y > 0 ? temp_y : 0;
        return temp_y;
    }
    float idx2x(const unsigned int cx) const { return x_min + (cx + 0.5f) * resolution; }   //ϰ
    float idx2y(const unsigned int cy) const { return y_min + (cy + 0.5f) * resolution; }   //ϰ
} TMapParam;

#pragma pack(pop)

typedef struct _TMapData {
    TMapParam map_param;
    std::vector<unsigned char> map;   // 60*60 //unsigned char* map;	//60*60
                                      //캯
    _TMapData(const _TMapData &copy) {
        map_param = copy.map_param;
        map       = copy.map;
    }

    //_TMapData(unsigned char data)
    //{
    //	map.resize(MIN_MAP_SIZE);
    //	memset(&map[0], data, MIN_MAP_SIZE);
    //}

    _TMapData() {
        map_param = TMapParam();
        map.resize(map_param.width * map_param.height);
        memset(&map[0], 0, map.size());
    }

    ~_TMapData() { map.clear(); }

    _TMapData(TMapParam param, unsigned char val) {
        map_param = param;
        map.resize(map_param.width * map_param.height, val);
    }

    inline int x2idx(float x) const {
        int temp_x = static_cast<int>((x - map_param.x_min) / map_param.resolution /* + 0.5f*/);
        temp_x     = temp_x < map_param.width - 1 ? temp_x : map_param.width - 1;   //ֹ
        temp_x     = temp_x > 0 ? temp_x : 0;
        return temp_x;
    }
    inline int y2idx(float y) const {
        int temp_y = static_cast<int>((y - map_param.y_min) / map_param.resolution /* + 0.5f*/);
        temp_y     = temp_y < map_param.height - 1 ? temp_y : map_param.height - 1;   //ֹ
        temp_y     = temp_y > 0 ? temp_y : 0;
        return temp_y;
    }

    inline float idx2x(const unsigned int cx) const { return map_param.x_min + (cx + 0.5f) * map_param.resolution; }
    inline float idx2y(const unsigned int cy) const { return map_param.y_min + (cy + 0.5f) * map_param.resolution; }

    // get TMapData size
    int GetDataSize() {
        int mapDataSize = sizeof(TMapParam) + map_param.width * map_param.height * sizeof(unsigned char);
        return mapDataSize;
    }

    bool ReadTMapDataFromRawDataFile(const char *path) {
        // LOGD("ReadTMapDataFromRawDataFile...");
        ifstream fin;
        fin.open(path, ios_base::in | ios_base::binary);

        if (fin.is_open()) {
            fin.read((char *)&map_param, sizeof(TMapParam));
            map.resize(map_param.width * map_param.height);
            fin.read((char *)&map[0], map_param.width * map_param.height);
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
            ofs.write((char *)&map_param, sizeof(TMapParam));
            ofs.write((char *)&map[0], map_param.width * map_param.height);
            ofs.flush();
            ofs.close();
            // LOGD("SaveTMapDataToRawDataFile Done.");
            return true;
        }
        // SaveTMapDataToFile(&mTmapShow, path);
        return false;
    }

    void GetPixelCount(size_t *white_pixel_cnt, size_t *gray_pixel_cnt, size_t *black_pixel_cnt) {
        size_t bCnt = 0, wCnt = 0, gCnt = 0;
        for (size_t i = 0; i < map.size(); i++) {
            if (map[i] < 50)
                bCnt++;
            if (map[i] > 100 && map[i] < 150)
                gCnt++;
            if (map[i] > 200)
                wCnt++;
        }
        if (white_pixel_cnt != NULL)
            *white_pixel_cnt = wCnt;
        if (black_pixel_cnt != NULL)
            *black_pixel_cnt = bCnt;
        if (gray_pixel_cnt != NULL)
            *gray_pixel_cnt = gCnt;
    }

#ifdef OPENCV
    _TMapData(cv::Mat grayPic) {
        map_param.width      = grayPic.cols;
        map_param.height     = grayPic.rows;
        map_param.resolution = DEFAULT_RESOLUTION;
        map.resize(map_param.height * map_param.width);
        std::memcpy(&map[0], grayPic.data, map_param.height * map_param.width);
    }

    cv::Mat GetOpencvMat() {
        cv::Mat re(map_param.height, map_param.width, CV_8U);
        std::memcpy(re.data, &map[0], map_param.height * map_param.width);
        return re.clone();
    }
#endif

} TMapData;

#ifdef OPENCV
void DrawArrow(Mat &mat, const LDCV::LineSegment *seg, Scalar bgr, int thickness, bool directed) {
    Point2i p1;

    double gap         = 10.0;
    double ang         = (double)seg->angle;
    double arrow_angle = 30.0;

    p1.x = round(seg->x2 - gap * cos(arrow_angle * CV_PI / 180.0 + ang));
    p1.y = round(seg->y2 - gap * sin(arrow_angle * CV_PI / 180.0 + ang));
    // PointInboardTest(mat, &p1);

    line(mat, cv::Point(round(seg->x1), round(seg->y1)), cv::Point(round(seg->x2), round(seg->y2)), bgr, thickness, 1);
    if (directed)
        line(mat, cv::Point(round(seg->x2), round(seg->y2)), p1, bgr, thickness, 1);
}
#endif

int main(int argc, char **argv) {
    // TMapRawData
    // "/home/max/project/line_detector/data/test.tmp"

    // string data_file(argv[1]);
    TMapData src_map;
    // src_map.ReadTMapDataFromRawDataFile("C:/Users/86150/Desktop/gits/line_detector/data/lower_obst_map_3");
    src_map.ReadTMapDataFromRawDataFile(
            "I:/cleanpack3_new_server/standard_alg_all/image_processing_library/samples//data/LZ_LowerObsMap-14990");
    /*cv::Mat src_mat1;
    src_mat1 = imread("C:/Users/86150/Desktop/gits/line_detector/data/img_1.jpg", 0);

    TMapParam src_mapParam(0, 0, src_mat1.cols, src_mat1.rows);
    TMapData src_map(src_mapParam, 255);
    memcpy(&src_map.map[0], src_mat1.data, src_mat1.cols*src_mat1.rows);*/

//	//
#ifdef OPENCV
    Mat src_mat = src_map.GetOpencvMat();
    // Mat thined_mat = thined_map.GetOpencvMat();
    // imwrite("src_image.jpg", src_mat);
#endif

    int width  = src_map.map_param.width;
    int height = src_map.map_param.height;
    int size   = width * height;

    TMapData save_map = src_map;

    for (int i = 0; i < size; i++) {
        if (save_map.map[i] == 210) {
            // if (save_map.map[i] == 1) {
            src_map.map[i] = 1;
        } else {
            src_map.map[i] = 0;
        }
    }

    Mat src_mat2 = src_map.GetOpencvMat();
    LDCV::ThinningMethod thin_method;
    TMapData thined_map(src_map);   // ȿһ
    thin_method.ZhangSuenThinning(&thined_map.map[0], thined_map.map_param.width, thined_map.map_param.height);

    //
#ifdef OPENCV
    Mat thinmat = thined_map.GetOpencvMat();
    // imwrite("thined_image.jpg", thined_mat);
#endif

    vector<vector<LDCV::Point>> skeletons;
    thin_method.FindSkeletons(&thined_map.map[0], thined_map.map_param.width, thined_map.map_param.height, skeletons);

    vector<vector<LDCV::Point>> carpet_skeletons;
    for (size_t i = 0; i < skeletons.size(); i++) {
        vector<LDCV::Point> skeleton = skeletons[i];
        if (skeleton.size() < 10)
            continue;
        // ̺ Ϳ255'
        vector<LDCV::Point> skeleton_vec;
        for (auto skeleton_point : skeleton) {
            skeleton_vec.push_back(skeleton_point);
        }
        carpet_skeletons.push_back(skeleton_vec);
    }

    char a;
    cin >> a;
    return 0;
}
