#ifndef LDCV_THINNING_METHOD_H_
#define LDCV_THINNING_METHOD_H_

#include <vector>

#include "type_def.h"

using namespace std;

namespace LDCV {

class ThinningMethod {
 public:
    // Constructor
    ThinningMethod(){};

    // Disable copy and assign constructors.
    ThinningMethod(const ThinningMethod &) = delete;
    ThinningMethod operator=(const ThinningMethod &) = delete;

    // Destructor
    ~ThinningMethod(){};

    /**
     * @brief zhangSuen Thinning
     * 
     * @param map 
     * @param width 
     * @param height 
     */
    void ZhangSuenThinning(unsigned char *map, int width, int height);

    /**
     * @brief 查骨架
     * 
     * @param map 
     * @param width 
     * @param height 
     * @param sleletons 
     */
    void FindSkeletons(unsigned char *map, int width, int height, vector<vector<Point>> &sleletons);

 private:
    void ThinningZhangSuenIteration(unsigned char *map, int width, int height, int iter);

    int CountNonZero(const vector<int> &vec);

    void FilterSkeletons(vector<unsigned char> &marker_map, vector<unsigned char> &node_map, int width, int height,
                         vector<vector<Point>> &skeletons);
};

}  // namespace LDCV

#endif   // LDCV_THINNING_METHOD_H_
