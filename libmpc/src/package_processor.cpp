
#include "package_processor.h"
#include "data_protocol.h"
#include "date_time.h"
#include "ld_log.h"
#include "string.h"

#define CRC_16_POLYNOMIALS 0x8005
// --------------------------------------------------------------
//                          CRC16校验
// --------------------------------------------------------------
static const uint8_t chCRCHTalbe[] = // CRC 校验数组
    {0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
     0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
     0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
     0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
     0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
     0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
     0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
     0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
     0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1,
     0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
     0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
     0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
     0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1,
     0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
     0x00, 0xC1, 0x81, 0x40};

static const uint8_t chCRCLTalbe[] = // CRC 校验数组
    {0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7, 0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C,
     0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09, 0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9,
     0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC, 0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17,
     0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3, 0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32,
     0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A,
     0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF,
     0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26, 0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21,
     0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1, 0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4,
     0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F, 0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8,
     0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA, 0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
     0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0, 0x50, 0x90, 0x91, 0x51, 0x93, 0x53,
     0x52, 0x92, 0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C, 0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E,
     0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89, 0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E,
     0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C, 0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83,
     0x41, 0x81, 0x80, 0x40};

static uint16_t CRC16_Cal(uint16_t inital, const uint8_t *pchMsg, int32_t offset, uint16_t wDataLen) {
    uint8_t chCRCHi = (inital >> 8);
    uint8_t chCRCLo = (inital & 0xff);
    uint16_t wIndex;
    pchMsg += offset;
    while (wDataLen--) {
        wIndex = chCRCLo ^ *pchMsg++;
        chCRCLo = chCRCHi ^ chCRCHTalbe[wIndex];
        chCRCHi = chCRCLTalbe[wIndex];
    }
    return ((chCRCHi << 8) | chCRCLo);
}

ComPackage::ComPackage(uint8_t *buffer, int32_t buffer_len) {
    robot_package_buffer_ = (uint8_t *)buffer;
    robot_package_buffer_len_ = buffer_len;
    use_outside_buffer_ = 1;
    timestamp_offset_ = 0;
    // Reset();
    robot_package_length_ = 8;
}

ComPackage::ComPackage(int32_t buffer_len, uint8_t target_id) {
    robot_package_buffer_ = new uint8_t[buffer_len];
    robot_package_buffer_len_ = buffer_len;
    use_outside_buffer_ = 0;
    timestamp_offset_ = 0;
    target_id_ = target_id;
    Reset();
}

ComPackage::~ComPackage() {
    if (!use_outside_buffer_) {
        delete[] robot_package_buffer_;
    }
}

void ComPackage::Reset() {
    robot_package_length_ = 8;
    // fill robot header
    robot_package_buffer_[0] = ADDR_ID_SOC;
    robot_package_buffer_[1] = target_id_;
}

int32_t ComPackage::GetTimeStamp() {
    int32_t *ts = (int32_t *)(robot_package_buffer_ + 4);
    return *ts;
}

void ComPackage::SetTimeStamp(int32_t time_stamp) {
    memcpy(robot_package_buffer_ + 4, &time_stamp, 4);
}

void ComPackage::SetTimeStampOffset(int32_t time_stamp_offset) {
    timestamp_offset_ = time_stamp_offset;
}

int32_t ComPackage::GetPackageData(const uint8_t **data) {
    *data = robot_package_buffer_;
    return robot_package_length_;
}

/**
 * @brief 添加Mod数据
 * 协议格式：RobotProtocolHeader(8bytes) + SmallPackHead(3bytes) + mod_data(sizeof(mod_struct))
 * robot_package_length_: 应用层数据包长度
 * @param mod_id
 * @param mod_data
 * @param mod_data_len
 */
void ComPackage::AddMod(uint8_t mod_id, const uint8_t *mod_data, uint16_t mod_data_len) {
    // fill protocol header
    RobotProtocolHeader protocol_head;
    protocol_head.start_chip_id = ADDR_ID_SOC;
    protocol_head.target_chip_id = target_id_;
    protocol_head.len = robot_package_length_ - 8 + sizeof(SmallPackHead) + mod_data_len;
    protocol_head.systick_ms = NowMs() + timestamp_offset_;
    memcpy(robot_package_buffer_, (void *)(&protocol_head), sizeof(protocol_head));
    // fill mod header
    SmallPackHead mod_head;
    mod_head.mod_type_id = mod_id;
    mod_head.mod_offset = mod_data_len / 256;
    mod_head.mod_len = mod_data_len % 256;
    memcpy(robot_package_buffer_ + robot_package_length_, (void *)(&mod_head), sizeof(mod_head));
    robot_package_length_ += sizeof(mod_head);
    // fill mod data
    if (mod_data != nullptr && mod_data_len != 0) {
        memcpy(robot_package_buffer_ + robot_package_length_, mod_data, mod_data_len);
        robot_package_length_ += mod_data_len;
    }
    // fill crc
    uint16_t crc = CRC16_Cal(CRC16_Cal(0xFFFF, robot_package_buffer_, 0, 8), robot_package_buffer_, 8, robot_package_length_ - 8);
    memcpy(robot_package_buffer_ + robot_package_length_, &crc, 2);
    robot_package_length_ += 2;
}

/**
 * @brief 获取Mod数据
 * 协议格式：mod_id(1byte), mod_offset(1byte), mod_len(1byte), mod_data(sizeof(mod_struct))
 * robot_package_length_: 应用层已读数据包长度
 * @param mod_id
 * @param mod_data
 * @param len
 * @return int32_t
 */
int32_t ComPackage::GetNextMod(uint8_t *mod_id, uint8_t **mod_data, uint16_t *len, uint8_t *mod_offset) {
    if (robot_package_length_ >= robot_package_buffer_len_) {
        return -1;
    }
    uint8_t *ptr = robot_package_buffer_ + robot_package_length_;
    *mod_id = *ptr; // mod_id
    ptr += 1;
    *mod_offset = *ptr; // mod_offset
    ptr += 1;
    *len = *ptr; // mod_len
    ptr += 1;
    *mod_data = ptr; // mod_data
    ptr += *len;
    robot_package_length_ = ptr - robot_package_buffer_;

    return 0;
}

#define COM_PACKAGE_FRAMEHEAD 0xaa
#define COM_PACKAGE_FRAMETAIL 0x55
#define COM_PACKAGE_FRAMECTRL 0xa5
PackageProcessor::PackageProcessor(const char *port_name, int32_t rx_package_buffer_size, int32_t tx_package_buffer_size) : port_name_(port_name) {
    rx_package_len_ = 0;
    rx_package_err_cnt_ = 0;
    last_rx_package_byte_ = 0;
    rx_package_checksum_ = 0;
    rx_package_started_flag_ = false;
    rx_package_ctrl_flag_ = false;

    total_rx_pacakge_cnt_ = 0;
    total_tx_package_cnt_ = 0;

    rx_package_buffer_size_ = rx_package_buffer_size;
    rx_package_buffer_ = new uint8_t[rx_package_buffer_size_];
    tx_package_buffer_size_ = tx_package_buffer_size;
    tx_package_buffer_ = new uint8_t[tx_package_buffer_size_];
}

PackageProcessor::~PackageProcessor() {
    if (rx_package_buffer_ != nullptr) {
        delete[] rx_package_buffer_;
        rx_package_buffer_ = nullptr;
    }
    if (tx_package_buffer_ != nullptr) {
        delete[] tx_package_buffer_;
        tx_package_buffer_ = nullptr;
    }
}

bool PackageProcessor::Filter(uint8_t data) {
    if (data == COM_PACKAGE_FRAMEHEAD && last_rx_package_byte_ == COM_PACKAGE_FRAMEHEAD) {
        rx_package_len_ = 0;
        rx_package_checksum_ = 0;
        rx_package_started_flag_ = true;
        return false;
    }

    if (rx_package_started_flag_) {
        if (data == COM_PACKAGE_FRAMETAIL && last_rx_package_byte_ == COM_PACKAGE_FRAMETAIL) {
            rx_package_started_flag_ = false;
            if (rx_package_len_ < 3) {
                rx_package_err_cnt_ += 1;
                LOGE("PackageProcessor too small fail rx_package_ctrl_flag_:%d rx_package_err_cnt_%d ",rx_package_len_,rx_package_err_cnt_);
                return false;
            }

            rx_package_len_ -= 2;
            rx_package_checksum_ = (rx_package_checksum_ - (COM_PACKAGE_FRAMETAIL + rx_package_buffer_[rx_package_len_])) & 0xff;
            
            uint16_t crc_cal     = CRC16_Cal(0xFFFF, rx_package_buffer_, 0, rx_package_len_ - 2);
            uint16_t read_crc    =  0;
            memcpy(&read_crc, rx_package_buffer_ + rx_package_len_ - 2  , 2);
            if (rx_package_checksum_ == rx_package_buffer_[rx_package_len_] && read_crc == crc_cal) {
                rx_package_len_ -= 2;
                total_rx_pacakge_cnt_ += 1;
                return true;
            } else {
                // check fail
                if (rx_package_checksum_ != rx_package_buffer_[rx_package_len_]) {
                    LOGE("PackageProcessor port_name_:%s rx_package_checksum_:%d rx_package_buffer_[%d]:%d check fail", port_name_, rx_package_checksum_, rx_package_len_, rx_package_buffer_[rx_package_len_]);
                }
                if (read_crc != crc_cal) {
                    LOGE("PackageProcessor port_name_:%s cal crc:%x read crc:%x check fail", port_name_, crc_cal, read_crc);
                }
                HEXDUMP(rx_package_buffer_, rx_package_len_+1);
                GetCheckFailData();
            }
        }

        if (rx_package_ctrl_flag_) {
            rx_package_ctrl_flag_ = false;
            if (data == COM_PACKAGE_FRAMEHEAD || data == COM_PACKAGE_FRAMETAIL || data == COM_PACKAGE_FRAMECTRL) {
                rx_package_buffer_[rx_package_len_] = data;
                rx_package_len_ += 1;
                rx_package_checksum_ += data;
                data = COM_PACKAGE_FRAMECTRL;
            } else {
                rx_package_started_flag_ = false;
                rx_package_err_cnt_ += 1;
                LOGE("PackageProcessor ctrl fail rx_package_ctrl_flag_:%d data:%d rx_package_err_cnt_:%d",rx_package_ctrl_flag_,data,rx_package_err_cnt_);
            }
        } else {
            if (data == COM_PACKAGE_FRAMECTRL) {
                rx_package_ctrl_flag_ = true;
            } else {
                rx_package_buffer_[rx_package_len_] = data;
                rx_package_len_ += 1;
                rx_package_checksum_ += data;
            }
        }
        if (rx_package_len_ >= rx_package_buffer_size_) {
            rx_package_started_flag_ = false;
            rx_package_err_cnt_ += 1;
            LOGE("PackageProcessor buffer over rx_package_buffer_size_:%d rx_package_len_:%d rx_package_err_cnt_:%d",rx_package_buffer_size_,rx_package_len_,rx_package_err_cnt_);
        }
    }

    last_rx_package_byte_ = data;
    return false;
}

int PackageProcessor::Build(uint8_t *tx_data, int32_t offset, int32_t length) {
    int pos = 0;
    int size = tx_package_buffer_size_;
    unsigned char check_sum = 0;

    if (length > size - 5) {
        return 0;
    }

    tx_package_buffer_[pos++] = COM_PACKAGE_FRAMEHEAD;
    tx_package_buffer_[pos++] = COM_PACKAGE_FRAMEHEAD;

    for (int i = offset; i < offset + length; i++) {
        unsigned char data = tx_data[i];
        if (data == COM_PACKAGE_FRAMECTRL || data == COM_PACKAGE_FRAMEHEAD || data == COM_PACKAGE_FRAMETAIL) {
            tx_package_buffer_[pos++] = COM_PACKAGE_FRAMECTRL;

            if (length - i + pos > size - 3) {
                return 0;
            }
        }
        tx_package_buffer_[pos++] = data;
        check_sum += data;
        check_sum &= 0xff;
    }

    if (check_sum == COM_PACKAGE_FRAMECTRL || check_sum == COM_PACKAGE_FRAMEHEAD || check_sum == COM_PACKAGE_FRAMETAIL) {
        tx_package_buffer_[pos++] = COM_PACKAGE_FRAMECTRL;
        if (pos > size - 3) {
            return 0;
        }
    }

    tx_package_buffer_[pos++] = check_sum;
    tx_package_buffer_[pos++] = COM_PACKAGE_FRAMETAIL;
    tx_package_buffer_[pos++] = COM_PACKAGE_FRAMETAIL;

    return pos;
}

int32_t PackageProcessor::Build(ComPackage *package) {
    const uint8_t *data;
    int32_t len = package->GetPackageData(&data);
    return Build((uint8_t *)data, 0, len);
}

int32_t PackageProcessor::GetTotalRxPackages() {
    return total_rx_pacakge_cnt_;
}

int32_t PackageProcessor::GetTotalTxPackages() {
    return total_tx_package_cnt_;
}

int32_t PackageProcessor::GetRxPackageErrorCnt() {
    return rx_package_err_cnt_;
}

int32_t PackageProcessor::GetRxPackageData(uint8_t **data) {
    *data = rx_package_buffer_;
    return rx_package_len_;
}

int32_t PackageProcessor::GetTxPackageData(uint8_t **data) {
    *data = tx_package_buffer_;
    return tx_package_buffer_size_;
}

void PackageProcessor::GetCheckFailData() {
    ComPackage sen_rx_package(rx_package_buffer_, rx_package_len_);
    ModSyncChassisPosFb odo;
    ModSyncImuFb imu;
    ModRTKFB rtk;
    while (1) {
        uint8_t mod_id;
        uint8_t mod_offset;
        uint16_t mod_len;
        uint8_t *mod_data = NULL;
        if (sen_rx_package.GetNextMod(&mod_id, &mod_data, &mod_len, &mod_offset) < 0) {
            break;
        }

        LOGE("GetCheckFailData, mod_id:0x%02X mod_len:%d", mod_id, mod_len);
        switch (mod_id) {
        case MOD_ID_SYNC_CARRIER_POS_FB:
            odo = *(ModSyncChassisPosFb *)mod_data;
            LOGE("check fail, cur_odo_time:%llu", odo.time_stamp);
            break;
        case MOD_ID_SYNC_IMU_FB:
            imu = *(ModSyncImuFb *)mod_data;
            LOGE("check fail, cur_imu_time:%llu", imu.time_stamp);
            break;
        case MOD_ID_RTK_XYZ_FB:
            rtk = *(ModRTKFB *)mod_data;
            LOGE("check fail, cur_rtk_time:%llu", rtk.timestamp);
            break;
        default:
            break;
        }
    }
}