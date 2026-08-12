
#pragma once

#include <inttypes.h>
#include "data_protocol.h"
class ComPackage{

public:
    ComPackage(uint8_t *buffer, int32_t buffer_len);
    ComPackage(int32_t buffer_len = 512, uint8_t target_id = ADDR_ID_MAINBOARD);
    ~ComPackage();

    void Reset();
    int32_t GetTimeStamp();
    void SetTimeStamp(int32_t time_stamp);
    void SetTimeStampOffset(int32_t time_stamp_offset);
    int32_t GetPackageData(const uint8_t **data);
    void AddMod(uint8_t mod_id, const uint8_t *mod_data, uint16_t mod_data_len);
    int32_t GetNextMod(uint8_t *mod_id, uint8_t **data_cmd_struct, uint16_t *len, uint8_t *mod_offset);
private:
   uint8_t target_id_;
   uint8_t *robot_package_buffer_;
   int32_t robot_package_buffer_len_;
   int32_t use_outside_buffer_;
   int32_t robot_package_length_;
   int32_t timestamp_offset_;
};

class PackageProcessor{

public:
    PackageProcessor(const char* port_name,int32_t rx_package_buffer_size = 1024, int32_t tx_package_buffer_size = 1024);
    ~PackageProcessor();

    bool Filter(uint8_t data);
    int32_t Build(uint8_t *tx_data, int32_t offset, int32_t length);
    int32_t Build(ComPackage *package);

    int32_t GetTotalRxPackages();
    int32_t GetTotalTxPackages();
    int32_t GetRxPackageErrorCnt();

    int32_t GetRxPackageData(uint8_t **data);
    int32_t GetTxPackageData(uint8_t **data);
    void GetCheckFailData();
private:
    uint8_t *tx_package_buffer_;
    int32_t tx_package_buffer_size_;
    int32_t rx_package_len_;
    int32_t rx_package_err_cnt_;
    uint8_t *rx_package_buffer_;
    int32_t rx_package_buffer_size_;
    uint8_t last_rx_package_byte_;
    uint8_t rx_package_checksum_;
    bool rx_package_started_flag_;
    bool rx_package_ctrl_flag_;

    int32_t total_rx_pacakge_cnt_;
    int32_t total_tx_package_cnt_;
    const char* port_name_;
};
