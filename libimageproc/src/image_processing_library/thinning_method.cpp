#include "thinning_method.h"

#include <math.h>
#ifdef _WINDOWS
    #include <corecrt_math_defines.h>
#endif   // _WINDOWS

#define round(d) (floor((d) + 0.5))

#define DEG2RAD(x) ((x)*0.017453292519943)

namespace LDCV {

void ThinningMethod::ThinningZhangSuenIteration(unsigned char *map, int width, int height, int iter) {
    // Method called while performing a specific
    // iteration of the Zhang Suen thinning.

    // TMap里只有0和1两种元素，1代表有元素，0代表空白
    int size = width * height;

    vector<unsigned char> marker(size, 0);

    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            unsigned char p2 = map[(i - 1) * width + j];
            unsigned char p3 = map[(i - 1) * width + (j + 1)];
            unsigned char p4 = map[i * width + (j + 1)];
            unsigned char p5 = map[(i + 1) * width + (j + 1)];
            unsigned char p6 = map[(i + 1) * width + j];
            unsigned char p7 = map[(i + 1) * width + (j - 1)];
            unsigned char p8 = map[i * width + (j - 1)];
            unsigned char p9 = map[(i - 1) * width + (j - 1)];

            int A = (p2 == 0 && p3 == 1) + (p3 == 0 && p4 == 1) + (p4 == 0 && p5 == 1) + (p5 == 0 && p6 == 1) +
                    (p6 == 0 && p7 == 1) + (p7 == 0 && p8 == 1) + (p8 == 0 && p9 == 1) + (p9 == 0 && p2 == 1);
            int B  = p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9;
            int m1 = iter == 0 ? (p2 * p4 * p6) : (p2 * p4 * p8);
            int m2 = iter == 0 ? (p4 * p6 * p8) : (p2 * p6 * p8);

            if (A == 1 && (B >= 2 && B <= 6) && m1 == 0 && m2 == 0)   // 标记为要删除的
                marker[i * width + j] = 1;
        }
    }
    // 按位取反再与
    for (int i = 0; i < size; i++) {
        map[i] &= ~marker[i];
    }
}

int ThinningMethod::CountNonZero(const vector<int> &vec) {
    int count = 0;
    for (auto val : vec) {
        if (val) {
            count++;
        }
    }
    return count;
}

void ThinningMethod::ZhangSuenThinning(unsigned char *map, int width, int height) {
    // Zhang Suen Thinning Method for perfoming image skeletonization.

    // TMapData map_in:只存在0和1两种元素，TMapData map_out对应0和255
    // TMapParam mapParam;
    // mapParam.width = width;
    // mapParam.height = height;
    // TMapData map0;
    // map0 = TMapData(mapParam, map);

    int size = width * height;

    vector<unsigned char> prev(size, 0);
    vector<int> diff(size, 0);

    do {
        ThinningZhangSuenIteration(map, width, height, 0);   // 处理步骤1
        ThinningZhangSuenIteration(map, width, height, 1);   // 处理步骤2
#ifdef _WINDOWS
        // cv::Mat test_mat = map.GetOpencvMat();
#endif

        for (int i = 0; i < size; i++) {
            diff[i] = abs(map[i] - prev[i]);   // map_out prev 差值的绝对值
        }
        for (int i = 0; i < size; i++) {
            prev[i] = map[i];
        }
        // prev.assign(map.map.begin(), map.map.end()); // 保存当前的map_outd的数据在prev中
        //  LOGD("thinning ................");
    } while (CountNonZero(diff) > 0);   // diff中全为0停止，意味着map经过处理不再变化，处理完毕
#ifdef _WINDOWS
    // cv::Mat test_mat = map.GetOpencvMat();
#endif
    for (int i = 0; i < size; i++) {
        map[i] *= 255;
    }
}

//八连通分量各个方向
const int compent[8][2] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}, {-1, 1}, {1, 1}, {1, -1}, {-1, -1}};

//更新细化地图，将所有的分叉点改成不分叉的情况
void ThinningMethod::FindSkeletons(unsigned char *map, int width, int height, vector<vector<Point>> &skeletons) {
    skeletons.clear();
    int size = width * height;

    vector<Point> skeleton;   // 单条
    int skeletons_size = 0;
    vector<unsigned char> marker(size, 0);
    vector<unsigned char> node_map(size, 0);
    vector<int> open_list;
    int start_id = 0;
    while (start_id < size) {
        if (open_list.empty()) {
            if (skeleton.size() > 0) {
                skeletons.push_back(skeleton);
                skeletons_size++;
                skeleton.clear();
            }
            for (int id = start_id; id < size; id++) {
                if (marker[id]) {   // 已探索过的点继续
                    continue;
                }
                if (map[id] == 255) {   // 找到第一个点
                    int i        = id / width;
                    int j        = id % width;
                    int neibor_i = 0, neibor_j = 0;
                    int expand_neibor_count = 0;
                    int total_neibor_count  = 0;
                    for (int counts = 0; counts < 8; ++counts) {
                        neibor_i = i + compent[counts][0];
                        neibor_j = j + compent[counts][1];
                        // 判断数组越界
                        if (neibor_i < 0 || neibor_j < 0 || neibor_i >= height || neibor_j >= width) {
                            continue;
                        }
                        int neibor_p = neibor_i * width + neibor_j;

                        if (map[neibor_p] == 255) {
                            total_neibor_count++;
                            if (!marker[neibor_p]) {
                                open_list.push_back(neibor_p);
                                expand_neibor_count++;
                                skeleton.push_back(Point(neibor_j, neibor_i));
                                marker[neibor_p] = skeletons_size + 1;
                            }
                        }
                    }
                    marker[id] = skeletons_size + 1;
                    if (expand_neibor_count) {   // 单独的一个点不作为骨架
                        skeleton.push_back(Point(j, i));
                    }
                    if (total_neibor_count > 2) {
                        node_map[id] = 2;
                    }
                    if (total_neibor_count == 1) {
                        node_map[id] = 1;
                    }
                }
                if (!open_list.empty()) {
                    start_id = id + 1;
                    break;
                }
                if (id >= size - 1) {
                    start_id = id + 1;
                }
            }
        } else {
            int expand_node = open_list.back();
            open_list.pop_back();
            int i        = expand_node / width;
            int j        = expand_node % width;
            int neibor_i = 0, neibor_j = 0;
            int expand_neibor_count = 0;
            int total_neibor_count  = 0;
            for (int counts = 0; counts < 8; ++counts) {
                neibor_i = i + compent[counts][0];
                neibor_j = j + compent[counts][1];
                // 判断数组越界
                if (neibor_i < 0 || neibor_j < 0 || neibor_i >= height || neibor_j >= width) {
                    continue;
                }
                int neibor_p = neibor_i * width + neibor_j;
                if (map[neibor_p] == 255) {
                    total_neibor_count++;
                    if (!marker[neibor_p]) {
                        open_list.push_back(neibor_p);
                        expand_neibor_count++;
                        skeleton.push_back(Point(neibor_j, neibor_i));
                        marker[neibor_p] = skeletons_size + 1;
                    }
                }
            }

            if (total_neibor_count > 2) {
                node_map[expand_node] = 2;
            }
            if (total_neibor_count == 1) {
                node_map[expand_node] = 1;
            }
        }
    }

    printf("Found skeletons size = %d\n", (int)skeletons.size());

    FilterSkeletons(marker, node_map, width, height, skeletons);

    printf("Found skeletons size = %d\n", (int)skeletons.size());
}

void ThinningMethod::FilterSkeletons(vector<unsigned char> &marker_map, vector<unsigned char> &node_map, int width,
                                     int height, vector<vector<Point>> &skeletons) {
    // 过滤短骨架
    vector<vector<Point>> new_skeletons;
    vector<Point> new_skeleton;
    int size = width * height;
    vector<bool> is_extend(size, 0);
    for (int i = 0; i < int(skeletons.size()); i++) {
        if (skeletons[i].size() < 10) {
            for (auto pt : skeletons[i]) {
                marker_map[pt.y * width + pt.x] = 0;
                node_map[pt.y * width + pt.x] == 0;
            }
        } else {
            new_skeleton.clear();
            vector<int> open_list;
            vector<int> cur_line;
            vector<int> delete_line;
            int start_id     = 0;
            bool delete_flag = false;
            while (start_id < int(skeletons[i].size()) + 1) {
                if (open_list.empty()) {   //由于第一个找到的不一定是端点，所以需要记录open list
                    if (delete_flag && cur_line.size() <= 2) {
                        for (auto delete_pt : cur_line) {
                            delete_line.push_back(delete_pt);
                        }
                    }
                    cur_line.clear();
                    if (start_id >= int(skeletons[i].size())) {
                        start_id++;   //跳出循环
                    }
                    for (int index = start_id; index < int(skeletons[i].size());
                         index++) {   // index为骨架的索引，map_index为地图的索引
                        int map_index = skeletons[i][index].y * width + skeletons[i][index].x;
                        if (node_map[map_index] != 2 && (!is_extend[map_index])) {   //非节点，未扩展
                            if (node_map[map_index] == 1) {
                                delete_flag = true;
                            } else {
                                delete_flag = false;
                            }
                            is_extend[map_index] = 1;
                            open_list.push_back(map_index);
                            cur_line.push_back(map_index);
                            start_id = index + 1;
                            break;
                        }
                        if (index >= int(skeletons[i].size() - 1)) {
                            start_id = index + 1;
                        }
                    }
                } else {
                    int expand_node = open_list.back();
                    open_list.pop_back();
                    int map_i    = expand_node / width;
                    int map_j    = expand_node % width;
                    int neibor_i = 0, neibor_j = 0;

                    for (int counts = 0; counts < 8; ++counts) {
                        neibor_i = map_i + compent[counts][0];
                        neibor_j = map_j + compent[counts][1];
                        //判断数组越界
                        if (neibor_i < 0 || neibor_j < 0 || neibor_i >= height || neibor_j >= width) {
                            continue;
                        }
                        int neibor_p = neibor_i * width + neibor_j;
                        if (node_map[neibor_p] == 1) {   //线段端点
                            is_extend[neibor_p] = 1;
                            cur_line.push_back(neibor_p);
                            delete_flag = true;
                        } else if (node_map[neibor_p] == 2) {   //到达节点
                            is_extend[neibor_p] = 1;
                            cur_line.push_back(neibor_p);
                        } else {
                            if (marker_map[neibor_p] && (!is_extend[neibor_p])) {
                                is_extend[neibor_p] = 1;
                                open_list.push_back(neibor_p);
                                cur_line.push_back(neibor_p);
                            }
                        }
                    }
                }
            }

            for (auto skeleton_pt : skeletons[i]) {
                bool is_delete = false;
                int cur_pt     = skeleton_pt.y * width + skeleton_pt.x;
                for (auto delte_pt : delete_line) {
                    if (cur_pt == delte_pt) {
                        is_delete = true;
                    }
                }
                if (is_delete) {
                    node_map[cur_pt] == 0;
                    marker_map[cur_pt] == 0;
                } else {
                    new_skeleton.push_back(skeleton_pt);
                }
            }
            if (new_skeleton.size() > 10) {
                new_skeletons.push_back(new_skeleton);
            }
        }
    }
    skeletons.swap(new_skeletons);
}

}   // namespace LDCV
