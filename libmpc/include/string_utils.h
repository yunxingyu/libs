
/**
 * @file string_utils.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 字符处理工具类
 * @version 0.1
 * @date 2021-05-08
 *
 * @copyright Copyright (c) 2021
 *
 */

#pragma once

#include <string>
#include <vector>

namespace StringUtils {
std::string format(const char* fmt, ...);

/**
 * @brief 得到删除起始空格的字符串
 *
 * @param source
 * @return std::string
 */
std::string LeftTrim(const char* source);

/**
 * @brief 得到删除结尾空格的字符串
 *
 * @param source
 * @return std::string
 */
std::string RightTrim(const char* source);

/**
 * @brief 得到删除起始结尾空格的字符串
 *
 * @param source
 * @return std::string
 */
std::string Trim(const char* source);

/**
 * @brief 判断是否是字母(包含大小写)
 *
 * @param in
 * @return true
 * @return false
 */
bool IsLetter(std::string& in);

/**
 * @brief 判断字符串是否是一个数字
 *
 * @param in
 * @return true
 * @return false
 */
bool IsNumber(std::string& in);

/**
 * @brief 通过正则关系公式分割字符串
 *
 * @param str
 * @param reg
 * @param vect
 */
void SplitStringByRegex(std::string str, std::string reg, std::vector<std::string>& vect);

bool CreatStringByFormat(std::string str, std::string& format);

/**
 * @brief 字符串分割
 *
 * @param s
 * @param delim
 * @return std::vector<std::string>
 */
std::vector<std::string> StringSplit(const std::string& s, const std::string& delim = ",");

/**
 * @brief 根据"/xx/文件名.后缀"分割出文件名和后缀
 *
 * @param file_path
 * @param file_name
 * @param suffix
 * @return true
 * @return false
 */
bool SplitFileName(std::string file_path, std::string& file_name, std::string& suffix);

/**
 * @brief 去除字符串中首尾的空白字符
 * @param str 
 */
void TrimBlanks(std::string &str);

};   // namespace StringUtils
