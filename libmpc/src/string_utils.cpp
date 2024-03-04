#include "string_utils.h"

#include <stdarg.h>
#include <stdlib.h>

#include <algorithm>
#include <regex>

std::string StringUtils::format(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(nullptr, 0, fmt, ap);
    va_end(ap);
    std::string buf(len + 1, '\0');
    va_start(ap, fmt);
    vsnprintf(&buf[0], buf.size(), fmt, ap);
    va_end(ap);
    buf.pop_back();
    return buf;
}

std::string StringUtils::LeftTrim(const char* source) {
    std::string copy(source);
    copy.erase(copy.begin(), std::find_if(copy.begin(), copy.end(), [](unsigned char ch) { return !::isspace(ch); }));
    return copy;
}

std::string StringUtils::RightTrim(const char* source) {
    std::string copy(source);
    copy.erase(std::find_if(copy.rbegin(), copy.rend(), [](unsigned char ch) { return !::isspace(ch); }).base(),
               copy.end());
    return copy;
}

std::string StringUtils::Trim(const char* source) { return LeftTrim(RightTrim(source).c_str()); }

bool StringUtils::IsLetter(std::string& in) {
    std::regex reg("^[A-Za-z]+$");
    bool bValid = std::regex_match(in, reg);
    return bValid;
}

bool StringUtils::IsNumber(std::string& in) {
    std::regex reg("^(\\-|\\+)?\\d+$");
    bool bValid = std::regex_match(in, reg);
    return bValid;
}

// 通过正则式pattern分割字符串
void StringUtils::SplitStringByRegex(std::string str, std::string reg, std::vector<std::string>& vect) {
    std::regex pattern(reg);
    const std::sregex_token_iterator end;
    for (std::sregex_token_iterator i(str.begin(), str.end(), pattern); i != end; ++i) {
        vect.push_back(*i);
    }
}

/*
    按照指定格式创建字符串并替换
    str:源字符串
    format:格式如下，其中的MAC字段随便填，不做解析
    {MAC:0:6} 0表示左边第一个字符开始，6表示字符的总个数
    {MAC:2:4} 2表示左边第二个字符开始，4表示字符的总个数
    {MAC:-6:4} -6表示右边第六个字符开始，4表示字符的总个数
    {MAC:-6} -6表示右边第六个字符开始 一直到结束
    e.g:
    CreatStringByFormat("12345678ABCD", "{MAC:-6}") -> 78ABCD
*/
bool StringUtils::CreatStringByFormat(std::string str, std::string& format) {
    if (str.length() == 0 || format.length() == 0) {
        return false;
    }

    std::vector<std::string> tempv;
    SplitStringByRegex(format, "[^:]+", tempv);

    // 解析长度
    if (tempv.size() < 2) {
        return false;
    }

    if (tempv.size() == 2) {
        if (!IsNumber(tempv[1])) {
            return false;
        }
        int curt_pos = atoi(tempv[1].c_str());

        if (curt_pos < 0) {
            if ((int)str.length() >= abs(curt_pos)) {
                curt_pos = str.length() - abs(curt_pos);
            } else {
                return false;
            }
        }

        if (curt_pos < (int)str.length()) {
            std::string curtString = str.substr(curt_pos, str.length() - curt_pos);
            format                 = curtString;
            return true;
        }

    } else if (tempv.size() == 3) {
        if (!IsNumber(tempv[1]) || !IsNumber(tempv[2])) {
            return false;
        }
        int curt_pos    = atoi(tempv[1].c_str());
        int curt_length = atoi(tempv[2].c_str());

        if (curt_pos < 0) {
            if ((int)str.length() >= abs(curt_pos)) {
                curt_pos = str.length() - abs(curt_pos);
            } else {
                return false;
            }
        }

        if (curt_pos < (int)str.length()) {
            std::string curtString = str.substr(
                    curt_pos, curt_length <= (int)(str.length() - curt_pos) ? curt_length : (str.length() - curt_pos));
            format = curtString;
            return true;
        }
    }

    return false;
}

std::vector<std::string> StringUtils::StringSplit(const std::string& s, const std::string& delim) {
    std::vector<std::string> elems;
    size_t pos       = 0;
    size_t len       = s.length();
    size_t delim_len = delim.length();
    if (delim_len == 0)
        return elems;
    while (pos < len) {
        int find_pos = s.find(delim, pos);
        if (find_pos < 0) {
            elems.push_back(s.substr(pos, len - pos));
            break;
        }
        elems.push_back(s.substr(pos, find_pos - pos));
        pos = find_pos + delim_len;
    }
    return elems;
}

/**
 * @brief 根据"/xx/文件名.后缀"分割出文件名和后缀
 * 
 * @param file_path 
 * @param file_name 
 * @param suffix 
 * @return true 
 * @return false 
 */
bool StringUtils::SplitFileName(std::string file_path, std::string &file_name, std::string &suffix)
{
    std::string::size_type pos = file_path.find_last_of('/');

    if(pos==std::string::npos) {
        pos = 0;
    } else {
        pos = pos + 1;
    }

    std::string file_name_tmp = file_path.substr(pos, file_path.length() - pos);
    std::string name = file_name_tmp.substr(0, file_name_tmp.rfind("."));
    std::string suffix_str = file_name_tmp.substr(file_name_tmp.find_last_of('.') + 1);

    file_name = name;
    suffix = suffix_str;
    return true;
}

void StringUtils::TrimBlanks(std::string &str) 
{
    std::string blanks("\f\v\r\t\n ");
    str.erase(0, str.find_first_not_of(blanks));
    str.erase(str.find_last_not_of(blanks) + 1);
}
