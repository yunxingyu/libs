CMAKE_MINIMUM_REQUIRED(VERSION 3.8)
option (BUILD_NATIVE        "BUILD_NATIVE"  OFF)
option (BUILD_MTK           "BUILD_MTK"     OFF)
option (BUILD_RK            "BUILD_RK"      OFF)
option (BUILD_AW            "BUILD_AW"      OFF)
option (BUILD_RV1126        "BUILD_RV1126"  OFF)
option (BUILD_A113L         "BUILD_A113L"   OFF)
option (BUILD_SSD222D       "BUILD_SSD222D"  OFF)
option (SHARED_LIB          "Build shared library"  OFF)
option (BUILD_GTEST         "BUILD_GTEST"   OFF)
option (BUILD_SAMPLES       "BUILD_SAMPLES" OFF)
option (BUILD_DEBUG         "BUILD_DEBUG"   OFF)
option (BUILD_x64           "BUILD_x64"     OFF)
option (BUILD_MR527         "BUILD_MR527"   OFF)
option (BUILD_RK3576        "BUILD_RK3576"  OFF)


message("------------------------------------")
message("BUILD_NATIVE = ${BUILD_NATIVE}")
message("BUILD_MTK = ${BUILD_MTK}")
message("BUILD_RK = ${BUILD_RK}")
message("BUILD_AW = ${BUILD_AW}")
message("BUILD_RV1126 = ${BUILD_RV1126}")
message("BUILD_A113L = ${BUILD_A113L}")
message("BUILD_SSD222D = ${BUILD_SSD222D}")
message("SHARED_LIB = ${SHARED_LIB}")
message("BUILD_GTEST = ${BUILD_GTEST}")
message("BUILD_SAMPLES = ${BUILD_SAMPLES}")
message("BUILD_DEBUG = ${BUILD_DEBUG}")
message("BUILD_x64 = ${BUILD_x64}")
message("BUILD_MR527 = ${BUILD_MR527}")
message("BUILD_RK3576 = ${BUILD_RK3576}")
message("------------------------------------")


set(PROJECT_NAME imageprocess)

ADD_COMPILE_OPTIONS(-fPIC)
IF (WIN32)
    MESSAGE("windows BUILD.")
    if(BUILD_x64)
        set(PLATFORM_NAME "windows/x64")
    ELSE()
        set(PLATFORM_NAME "windows/x86")
    ENDIF()
    ##################################################################
    set(OPENCV_PATH "D:\\windwos_lib\\opencv340")
    if ((BUILD_x64) OR (NOT EXISTS ${OPENCV_PATH}))
        message("No Opencv340")
    else()
        message("Opencv340 Exist. define OPENCV")
        add_definitions(-DOPENCV)	
        message("use opencv ...")
        include_directories("${OPENCV_PATH}/include")
        link_directories("${OPENCV_PATH}/x86/vc15/lib")
        if(BUILD_DEBUG)
            message("debug")
            file(GLOB_RECURSE CV_LIB_LIST "${OPENCV_PATH}/x86/vc15/lib/debug/*.lib")
        else()
            message("release")
            file(GLOB_RECURSE CV_LIB_LIST "${OPENCV_PATH}/x86/vc15/lib/release/*.lib")
        endif()
        LINK_LIBRARIES(${CV_LIB_LIST})
    endif()
    ##################################################################
    set(GTEST_PATH "D:\\windwos_lib\\gtest")
    if ((NOT BUILD_GTEST) OR (NOT EXISTS ${GTEST_PATH}))
        message("No GTEST_PATH")
    else()
        message("GTEST Exist. define GTEST")
        add_definitions(-DGTEST)	
        message("use GTEST ...")
        include_directories("${GTEST_PATH}/include")
        link_directories("${GTEST_PATH}/x86/vc15/lib")
        if(BUILD_DEBUG)
            message("debug")
            file(GLOB_RECURSE GTEST_LIB_LIST "${GTEST_PATH}/x86/vc15/lib/debug/*.lib")
        else()
            message("release")
            file(GLOB_RECURSE GTEST_LIB_LIST "${GTEST_PATH}/x86/vc15/lib/release/*.lib")
        endif()
        LINK_LIBRARIES(${GTEST_LIB_LIST})
    endif()
    ##################################################################

    # 参数参照visual studio cl.exe用法  
    # /W0 指定日志等级
    # /EHsc 取消warning输出
    set(MY_CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 /W0 /EHsc") 

    set(CMAKE_CXX_FLAGS ${MY_CMAKE_CXX_FLAGS})

    project (${PROJECT_NAME})
    ADD_DEFINITIONS(-D_WINDOWS)
    ADD_DEFINITIONS(-D_WIN32_WINNT=0x0A00)
ELSE()
    IF (BUILD_NATIVE)
        SET(PLATFORM_NAME "native")
        SET(CMAKE_CXX_COMPILER  "g++")
        SET(CMAKE_C_COMPILER    "gcc")
        set(CMAKE_STRIP "strip")
        set(MY_CMAKE_CXX_FLAGS " -std=c++11 -O2 -Wall  \
            -fpermissive -g -Wno-error=unused-result -Werror=return-type -fno-strict-aliasing \
            ${CMAKE_CXX_FLAGS}")

    ELSEIF (BUILD_MTK)
        SET(PLATFORM_NAME "mips_linux")
        SET(CMAKE_CXX_COMPILER  "/home/peter/sdk/staging_dir/toolchain-mipsel_24kec+dsp_gcc-4.8-linaro_uClibc-0.9.33.2/bin/mipsel-openwrt-linux-g++")
        SET(CMAKE_C_COMPILER    "/home/peter/sdk/staging_dir/toolchain-mipsel_24kec+dsp_gcc-4.8-linaro_uClibc-0.9.33.2/bin/mipsel-openwrt-linux-gcc")
        set(CMAKE_STRIP "/home/peter/sdk/staging_dir/toolchain-mipsel_24kec+dsp_gcc-4.8-linaro_uClibc-0.9.33.2/bin/mipsel-openwrt-linux-strip")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -Wall -pipe -mno-branch-likely -mips32r2 -mtune=24kec -mdsp -fno-caller-saves ${CMAKE_CXX_FLAGS}")

    ELSEIF (BUILD_RK)
        SET(PLATFORM_NAME "rk")
        SET(CMAKE_CXX_COMPILER  "/home/peter/rk3308_sdk/bin/aarch64-rockchip-linux-gnu-g++")
        SET(CMAKE_C_COMPILER    "/home/peter/rk3308_sdk/bin/aarch64-rockchip-linux-gnu-gcc")
        set(CMAKE_STRIP "/home/peter/rk3308_sdk/bin/aarch64-rockchip-linux-gnu-strip")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -fstack-protector-all -Wall -Werror -mcpu=cortex-a35+crc+crypto \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-error=unused-result -Wno-error=unused-value ${CMAKE_CXX_FLAGS}")
    ELSEIF (BUILD_AW)
        SET(PLATFORM_NAME "allwin")
        SET(CMAKE_CXX_COMPILER  "/home/peter/r328_sdk/bin/arm-openwrt-linux-g++")
        SET(CMAKE_C_COMPILER    "/home/peter/r328_sdk/bin/arm-openwrt-linux-gcc")
        INCLUDE_DIRECTORIES("/home/peter/r328_sdk//usr/include")
        INCLUDE_DIRECTORIES("/home/peter/r328_sdk/include")
        LINK_DIRECTORIES("/home/peter/r328_sdk/lib")
        LINK_DIRECTORIES("/home/peter/r328_sdk/usr/lib")
        INCLUDE_DIRECTORIES("/home/peter/r328_sdk/usr/include")
        set(CMAKE_STRIP "/home/peter/r328_sdk/bin/arm-openwrt-linux-strip")
        #-mfpu=neon -march=armv8-a+crc -mcpu=cortex-a35
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -fstack-protector-all -Wall \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-psabi -Werror=format ${CMAKE_CXX_FLAGS}")
    ELSEIF (BUILD_RV1126)
        SET(PLATFORM_NAME "rv1126")
        SET(CMAKE_CXX_COMPILER  "/home/peter/rv1126_sdk/bin/arm-linux-g++")
        SET(CMAKE_C_COMPILER    "/home/peter/rv1126_sdk/bin/arm-linux-gcc")
        INCLUDE_DIRECTORIES("/home/peter/rv1126_sdk/usr/include")
        INCLUDE_DIRECTORIES("/home/peter/rv1126_sdk/include")
        LINK_DIRECTORIES("/home/peter/rv1126_sdk/lib")
        LINK_DIRECTORIES("/home/peter/rv1126_sdk/usr/lib")
        set(CMAKE_STRIP "/home/peter/rv1126_sdk/bin/arm-linux-strip")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -fstack-protector-all -Wall -Werror \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-error=unused-result -Wno-error=unused-value \
        -ffunction-sections -fdata-sections\
        ${CMAKE_CXX_FLAGS}")
    ELSEIF (BUILD_A113L)
        SET(PLATFORM_NAME "a113l")
        SET(CMAKE_CXX_COMPILER  "/home/peter/a113l_sdk/bin/arm-linux-gnueabihf-g++")
        SET(CMAKE_C_COMPILER    "/home/peter/a113l_sdk/bin/arm-linux-gnueabihf-gcc")
        INCLUDE_DIRECTORIES("/home/peter/a113l_sdk/usr/include")
        INCLUDE_DIRECTORIES("/home/peter/a113l_sdk/include")
        LINK_DIRECTORIES("/home/peter/a113l_sdk/lib")
        LINK_DIRECTORIES("/home/peter/a113l_sdk/usr/lib")
        set(CMAKE_STRIP "/home/peter/a113l_sdk/bin/arm-linux-gnueabihf-strip")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -fstack-protector-all -Wall -Werror \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-error=unused-result -Wno-error=unused-value \
        -ffunction-sections -fdata-sections\
        ${CMAKE_CXX_FLAGS}")
    ELSEIF (BUILD_SSD222D)
        SET(PLATFORM_NAME "ssd222d")
        SET(CMAKE_CXX_COMPILER  "/home/peter/ssd222d_sdk/bin/arm-buildroot-linux-gnueabihf-g++")
        SET(CMAKE_C_COMPILER    "/home/peter/ssd222d_sdk/bin/arm-buildroot-linux-gnueabihf-gcc")
        INCLUDE_DIRECTORIES("/home/peter/ssd222d_sdk/usr/include")
        INCLUDE_DIRECTORIES("/home/peter/ssd222d_sdk/include")
        LINK_DIRECTORIES("/home/peter/ssd222d_sdk/lib")
        LINK_DIRECTORIES("/home/peter/ssd222d_sdk/usr/lib")
        set(CMAKE_STRIP "/home/peter/ssd222d_sdk/bin/arm-buildroot-linux-gnueabihf-strip")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -fstack-protector-all -Wall -Werror \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-error=unused-result -Wno-error=unused-value \
        -ffunction-sections -fdata-sections\
        ${CMAKE_CXX_FLAGS}")
    ELSEIF (BUILD_MR527)
        SET(PLATFORM_NAME "mr527")
        SET(CMAKE_CXX_COMPILER  "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/bin/aarch64-openwrt-linux-gnu-g++")
        SET(CMAKE_C_COMPILER    "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/bin/aarch64-openwrt-linux-gnu-gcc")
        INCLUDE_DIRECTORIES("${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/usr/include")
        INCLUDE_DIRECTORIES("${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/include")
        LINK_DIRECTORIES("${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/lib")
        LINK_DIRECTORIES("${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/usr/lib")
        set(CMAKE_STRIP "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/mr527-aarch64-gcc-12.3/bin/aarch64-openwrt-linux-gnu-strip")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -fstack-protector-all -Wall -Werror \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-error=unused-result -Wno-error=unused-value \
        -ffunction-sections -fdata-sections\
        ${CMAKE_CXX_FLAGS}")
    ELSEIF (BUILD_RK3576)
        SET(PLATFORM_NAME "rk3576")
        SET(RK3576_SDK "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchains/aarch64-buildroot-linux-gnu_sdk-buildroot")
        SET(CMAKE_SYSTEM_NAME "Linux")
        SET(CMAKE_SYSTEM_PROCESSOR "aarch64")
        SET(CMAKE_SYSROOT "${RK3576_SDK}/aarch64-buildroot-linux-gnu/sysroot")
        SET(CMAKE_CXX_COMPILER "${RK3576_SDK}/bin/aarch64-buildroot-linux-gnu-g++")
        SET(CMAKE_C_COMPILER "${RK3576_SDK}/bin/aarch64-buildroot-linux-gnu-gcc")
        SET(CMAKE_STRIP "${RK3576_SDK}/bin/aarch64-buildroot-linux-gnu-strip")
        INCLUDE_DIRECTORIES("${CMAKE_SYSROOT}/usr/include")
        set(MY_CMAKE_CXX_FLAGS "-g -std=c++11 -O2 -Wall -Werror \
        -Wno-misleading-indentation -Wno-unused-value \
        -Wno-error=unused-result -Wno-error=unused-value \
        -ffunction-sections -fdata-sections \
        --sysroot=${CMAKE_SYSROOT} \
        ${CMAKE_CXX_FLAGS}")
    ENDIF(BUILD_NATIVE)

    
    set(CMAKE_CXX_FLAGS ${MY_CMAKE_CXX_FLAGS})

    # 放在Set选项 之后
    project(${PROJECT_NAME})

ENDIF(WIN32)


message("CXX FLAGS: ${CMAKE_CXX_FLAGS}")
SET(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin/${PLATFORM_NAME})
SET(LIBRARY_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin/${PLATFORM_NAME})
SET(TOP_CMAKE_DIR ${CMAKE_CURRENT_SOURCE_DIR})


# 指定debug/release
if(DEBUG_BUILD)
    set(CMAKE_BUILD_TYPE "Debug")
else()
    set(CMAKE_BUILD_TYPE "Release")
endif(DEBUG_BUILD)
if(NOT BUILD_RK3576)
    SET(CMAKE_SYSTEM_NAME "Generic")
endif()



# Set Source Files
ADD_SUBDIRECTORY(src)

IF(BUILD_SAMPLES)
    ADD_SUBDIRECTORY(samples)
ENDIF()

IF(BUILD_GTEST)
    ADD_SUBDIRECTORY(gtest)
ENDIF()

