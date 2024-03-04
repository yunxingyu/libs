/**
 * @file enum_reflect.h
 * @author TanHuan (th@ldrobot.com)
 * @brief 将枚举转String类型映射起来
 * @version 0.1
 * @date 2021-04-26
 * @example sample_enum_string.cpp
 * @example gtest_enum_string.cpp
 * @copyright Copyright (c) 2021
 *
 */

//  来源
//  https://github.com/tapika/cppscriptcore/blob/master/SolutionProjectModel/EnumReflect.h
//  https://stackoverflow.com/questions/5093460/how-to-convert-an-enum-type-variable-to-a-string

#pragma once
#include <stdio.h>

#include <map>
#include <string>
// #include <regex>
#include <mutex>   // NOLINT
#include <vector>

#include "string_utils.h"

// -------------------------------------------------------------
// To Read Basic usage
/**
 * @brief DECLARE_ENUM
 */
#define DECLARE_ENUM(name, prefix, ...)                        \
    enum name { __VA_ARGS__ };                                 \
    template <>                                                \
    class EnumReflect<name> : public EnumReflectBase<name> {   \
     public:                                                   \
        static const char* getPrefix() { return prefix; }      \
        static const char* getEnums() { return #__VA_ARGS__; } \
    }; 
// -------------------------------------------------------------

/*
//// build error.
//// build error "does not give a valid preprocessing token"
#define DECLARE_ENUM(name, prefix, ...)                               \
    enum name { __VA_ARGS__ };                                        \
    template <>                                                       \
    class EnumReflect<##name>: public EnumReflectBase<##name> {       \
    public:                                                           \
        static const char* getPrefix() { return prefix; }             \
        static const char* getEnums()  { return #__VA_ARGS__; }       \
    };
*/

// -------------------------------------------------------------
// Basic usage:
// Declare enumeration:
// DECLARE_ENUM( enumName,
// // Prefix for all enums, "" if no prefix used.
// "myenum_",
// myenum_enumValue1,
// myenum_enumValue2,
// myenum_enumValue3 = 5,
// // comment
// myenum_enumValue4
// );
// Conversion logic:
// From enumeration to string:
// printf( EnumToString(myenum_enumValue3).c_str() );
// => "enumValue3"
// From string to enumeration:
// enumName value;
// if( !StringToEnum("enumValue4", value) )
//     printf("Conversion failed...");
// =>
// value == myenum_enumValue4
// -------------------------------------------------------------

template <class Enum>
class EnumReflect {
 public:
    static const char* getPrefix() { return ""; }
    static const char* getEnums() { return ""; }
};

//
//  Just a container for each enumeration type.
//
template <class Enum>
class EnumReflectBase {
 public:
    static std::map<std::string, int> enum2int;
    static std::map<int, std::string> int2enum;
    static std::mutex init_mutex_;

    static void EnsureEnumMapReady(const char* enumsInfo, const char* prefix) {
        std::lock_guard<std::mutex> lock(init_mutex_);
        if (*enumsInfo == 0 || enum2int.size() != 0)
            return;

        // // 原始函数使用的方法 程序体积大
        // // Should be called once per
        // // each enumeration.
        // std::string senumsInfo(enumsInfo);
        // std::regex re("^([a-zA-Z_][a-zA-Z0-9_]+) *=? *([^,]*)(,|$) *"); //
        // C++ identifier to optional " = <value>" std::smatch sm; int value =
        // 0; auto prefixLen = strlen(prefix); for (; regex_search(senumsInfo,
        // sm, re); senumsInfo = sm.suffix(), value++)
        // {
        //     std::string enumName = sm[1].str();
        //     std::string enumValue = sm[2].str();
        //     if (prefixLen != 0 && enumName.length() >= prefixLen)
        //         enumName = enumName.substr(prefixLen);
        //     if (enumValue.length() != 0) {
        //         value = atoi(enumValue.c_str());
        //     }
        //     enum2int[enumName] = value;
        //     int2enum[value] = enumName;
        // }

        //// TH写的解析函数 程序体积小
        // 注意,在注释内的字段已经被编译器过滤,不需要考虑处理注释字段
        // eg enum test{
        //     val1, // val2,
        //     val3, /*val4*/
        // }
        std::string all_str = std::string(enumsInfo);
        // setp 1 通过',' 将字符分割
        std::string pattern          = ",";
        std::vector<std::string> res = StringUtils::StringSplit(all_str, pattern);
        // 去掉str中头尾的空格
        for (size_t i = 0; i < res.size(); i++) {
            res[i] = StringUtils::Trim(res[i].c_str());
        }
        std::string pattern2 = "=";
        int value            = 0;
        for (size_t i = 0; i < res.size(); i++) {
            // 去掉str中头尾的空格
            res[i] = StringUtils::Trim(res[i].c_str());
            if (res[i] == "") {
            } else {
                // 通过'=' 将字符分割
                std::vector<std::string> sub_res = StringUtils::StringSplit(res[i], pattern2);
                if (sub_res.size() == 2) {
                    std::string enumName = sub_res[0];
                    // 去掉str中头尾的空格
                    enumName              = StringUtils::Trim(enumName.c_str());
                    std::string enumValue = sub_res[1];
                    value                 = atoi(enumValue.c_str());
                    enum2int[enumName]    = value;
                    int2enum[value]       = enumName;
                } else {
                    std::string enumName = res[i];
                    // 去掉str中头尾的空格
                    enumName           = StringUtils::Trim(enumName.c_str());
                    enum2int[enumName] = value;
                    int2enum[value]    = enumName;
                }
                value++;
            }
        }
    }
};

template <class Enum>
std::map<std::string, int> EnumReflectBase<Enum>::enum2int;

template <class Enum>
std::map<int, std::string> EnumReflectBase<Enum>::int2enum;

template <class Enum>
std::mutex EnumReflectBase<Enum>::init_mutex_;

/**
 * @brief Converts enumeration to string, if not found - empty string is returned.
 * @tparam T
 * @param t
 * @return std::string
 */
template <class T>
std::string EnumToString(T t) {
    EnumReflect<T>::EnsureEnumMapReady(EnumReflect<T>::getEnums(), EnumReflect<T>::getPrefix());
    auto& int2enum = EnumReflect<T>::int2enum;
    auto it        = int2enum.find(t);

    if (it == int2enum.end())
        return "";

    return it->second;
}

/**
 * @brief Converts string to enumeration, if not found - false is returned.
 * @tparam T
 * @param enumName
 * @param t
 * @return true
 * @return false
 */
template <class T>
bool StringToEnum(const char* enumName, T& t) {   // NOLINT
    EnumReflect<T>::EnsureEnumMapReady(EnumReflect<T>::getEnums(), EnumReflect<T>::getPrefix());
    auto& enum2int = EnumReflect<T>::enum2int;
    auto it        = enum2int.find(enumName);

    if (it == enum2int.end())
        return false;

    t = (T)it->second;
    return true;
}

