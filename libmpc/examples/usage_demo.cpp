#include <cstdint>
#include <iostream>
#include <vector>

#include "config_manager.hpp"

int main() {
    double kp = GLOBAL_CONFIG().Get("kp_lateral", 0.8);
    std::cout << "kp_lateral = " << kp << "\n";

    auto strategy = GLOBAL_CONFIG().Get<std::string>("path.strategy", "zigzag");
    std::cout << "path.strategy = " << strategy << "\n";

    auto speeds = GLOBAL_CONFIG().Get("cutter.speed_table", std::vector<int32_t>{30, 50, 70});
    std::cout << "cutter.speed_table = [";
    for (size_t i = 0; i < speeds.size(); ++i) {
        std::cout << speeds[i] << (i + 1 < speeds.size() ? ", " : "");
    }
    std::cout << "]\n";

    auto matrix = GLOBAL_CONFIG().Get<std::vector<std::vector<double>>>("control.gain_matrix");
    std::cout << "control.gain_matrix loaded, rows = " << matrix.size() << "\n";

    return 0;
}
