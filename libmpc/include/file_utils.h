
/**
 * @file file_utils.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 文件/文件夹处理工具类
 * @version 0.1
 * @date 2021-05-08
 * @copyright Copyright (c) {2021} 深圳乐动机器人版权所有
 */

#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <stdint.h>

namespace FileUtils {

/**
 * @brief 判断文件是否存在
 * @param path
 * @return true
 * @return false
 */
bool FileExist(const std::string &path);

/**
 * @brief 创建目录
 * @param dir
 * @return true
 * @return false
 */
bool CreateDir(const std::string &dir);

/**
 * @brief 该函数删除文件夹(非空文件夹里面的文件也会直接删除)
 * 与rmdir不同,rmdir只能删除空文件夹
 * @param dir 
 * @return true 
 * @return false 
 */
bool RemoveDir(const std::string &dir);



/**
 * @brief 创建文件
 * @param file
 * @return true
 * @return false
 */
bool CreateEmptyFile(const std::string &file);

/**
 * @brief 删除文件
 * @param file
 * @return true
 * @return false
 */
bool RemoveFile(const std::string &file);

/**
 * @brief 删除某一文件夹下的所有文件
 * @param dir 
 * @return true 
 * @return false 
 */
bool RemoveAllFile(const std::string &folder);

/**
 * @brief 获得当前的程序路径
 * @return std::string
 */
std::string GetCurAppPath();

/**
 * @brief 获得当前的程序名称
 * @return const char * 
 */
const char * GetCurAppName();

/**
 * @brief 文件夹是否存在
 * @param path
 * @return true
 * @return false
 */
bool FileDirExists(const char *path);

int32_t WriteBinaryFile(const char *filename, const void *data, int32_t size);
int32_t ReadBinaryFile(const char *filename, void *data, int32_t size);

/**
 * @brief 追加数据到文件 二进制形式
 * @param fileName
 * @param buf
 * @param len
 * @return int
 */
int AppendBinaryToFile(const char *fileName, const char *buf, int len);

/**
 * @brief 追加数据到文件 文本形式
 * @param fileName 
 * @param buf 
 * @param len 
 * @return int 
 */
int AppendTextToFile(const char *fileName, const char *buf, int len);

/**
 * @brief 读文件到本地
 * @param fileName
 * @param buf
 * @param len
 * @return int
 */
int ReadStrFromFile(const char *fileName, char *buf, int len);

/**
 * @brief 读文件到本地
 * @param fileName
 * @param buf
 * @param len
 * @return int
 */
int ReadLineStrFromFile(const char *fileName, char *buf, int len);

/**
 * @brief 创建文件夹
 * @param file_directory
 * @return true
 * @return false
 */
bool CreateFileDirectory(const char *file_directory);

/**
 * @brief 获取文件夹下所有文件的总的大小
 * @param dir
 * @return long long int
 */
int64_t GetDirectorySize(const char *dir);

/**
 * @brief 获得文件的长度
 * @param fin
 * @return int
 */
int GetFileSize(std::ifstream &fin);

/**
 * @brief 获取文件大小
 * @param fileName
 * @return int
 */
int GetFileSize(const std::string &fileName);
/**
 * @brief 获取文件夹下的文件夹列表
 * 
 * @param folder 
 * @param files 
 * @return int 
 */
int GetRegDirList(const std::string &folder, std::vector<std::string> &files);

/**
 * @brief 获取文件夹下的文件列表
 *  // ptr->d_type;
    // DT_UNKNOWN = 0;    //未知类型
    // DT_FIFO    = 1;    //管道
    // DT_CHR     = 2;    //字符设备
    // DT_DIR     = 4;    //目录
    // DT_BLK     = 6;    //块设备
    // DT_REG     = 8;    //常规文件
    // DT_LNK     = 10;   //符号链接
    // DT_SOCK    = 12;   //套接字
    // DT_WHT     = 14;   //链接
 * 返回类型 == DT_REG 的文件名
 * @param folder
 * @param files
 * @return int
 */
int GetRegFileList(const std::string &folder, std::vector<std::string> &files);

/**
 * @brief 获取文件夹下的非目录的所有文件列表,包括软连接以及块设备和常规文件等
 * ptr->d_type != DT_DIR 的文件返回
 * @param folder
 * @param files
 * @return int
 */
int GetAllFileList(const std::string &folder, std::vector<std::string> &files);

/**
 * @brief 获取文件夹下的文件列表(输出结果不带后缀)
 * @param folder
 * @param files
 * @return int
 */
int GetRegFileListWaitoutDots(const std::string &folder, std::vector<std::string> &files);

/**
 * @brief 从带有(路径+文件名)的字符串中获得(文件名)字符串
 * @param fullPath
 * @return std::string
 */
std::string SplitNameFromFullPath(const std::string &fullPath);
const char *GetFileNameFromPath(const char *path);

/**
 * @brief 
 * @param file_name 
 * @param data 
 * @return true 
 * @return false 
 */
bool ReadFileToStr(const char * file_name, std::string &data);

/**
 * @brief Get the Oldest File in the folder, the old or new is decided by the file name
 * @param dir the folder to search
 * @param file_name the oldest file name buffer
 * @param file_name_len the length of the file name buffer
 * @return int64_t the total size of the folder
 */
int64_t GetOldestFile(const char *dir, char *oldest_file, int file_name_len);


/**
 * @brief Get the newest File in the folder, the old or new is decided by the file name
 * @param dir the folder to search
 * @param file_name the newest file name buffer
 * @param file_name_len the length of the file name buffer
 * @return int64_t the total size of the folder
 */
int64_t GetNewestFile(const char *dir, char *newest_file, int file_name_len);

/**
 * @brief 修改文件名
 * @param old_file_name 
 * @param new_file_name 
 * @return true 
 * @return false 
 */
bool RenameFile(const char *old_file_name, const char *new_file_name);

/**
 * @brief 检查是否插入U盘
 * @return true 
 * @return false 
 */
bool CheckUdiskInserted();

/**
 * @brief 获取U盘挂载目录
 * @param udisk_path 
 * @return true 
 * @return false 
 */
bool GetUdiskMountedPath(char *udisk_path, uint16_t udisk_path_len);

int GetDirectoryFileCnt(const char * dir);

/**
 * @brief 在指定目录中查找mcu固件
 * 
 * @param path 
 * @param file_mark 
 * @param cur_fw_ver 
 * @param cur_hw_ver 
 * @param out_name 
 * @param max_name_len 
 * @return int 
 */
int FindNewMcuBinFile(const char *path, const char *file_mark, int cur_fw_ver, int cur_hw_ver, char *out_name, int max_name_len);

};   // namespace FileUtils