cmake_minimum_required(VERSION 3.8)
project(periphery C)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Check Linux kernel header files for character device GPIO support
include(CheckSourceCompiles)
check_source_compiles(C "#include <linux/gpio.h>\nint main(void) { GPIO_V2_LINE_FLAG_EVENT_CLOCK_REALTIME; return 0; }" HAVE_GPIO_CDEV_V2)
include(CheckSymbolExists)
check_symbol_exists(GPIO_GET_LINEEVENT_IOCTL linux/gpio.h HAVE_GPIO_CDEV_V1)
if(HAVE_GPIO_CDEV_V2)
    set(GPIO_CDEV_SUPPORT 2)
elseif(HAVE_GPIO_CDEV_V1)
    set(GPIO_CDEV_SUPPORT 1)
else()
    set(GPIO_CDEV_SUPPORT 0)
    message(WARNING "Missing character device GPIO support in Linux kernel header files. c-periphery will be built with legacy sysfs GPIO support only.")
endif()
add_definitions(-DPERIPHERY_GPIO_CDEV_SUPPORT=${GPIO_CDEV_SUPPORT})

# Library version
set(periphery_COMMIT_ID "91f9678")
set(periphery_VERSION "2.4.2")

# Glob sources, headers, tests
file(GLOB_RECURSE periphery_SOURCES src/*.c)
file(GLOB_RECURSE periphery_HEADERS *.h)

# Define C flags and include directories
add_definitions(-DPERIPHERY_VERSION_COMMIT="${periphery_COMMIT_ID}")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu99 -pedantic -Wall -Wextra -Wno-stringop-truncation -fPIC")
set(CMAKE_C_FLAGS_DEBUG "-g")
set(CMAKE_C_FLAGS_RELEASE "-O3")
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Declare library target
# add_library(periphery SHARED ${periphery_SOURCES} ${periphery_HEADERS})
# set_target_properties(periphery PROPERTIES SOVERSION ${periphery_VERSION})


set(PROJECTNAME "periphery")

IF (WIN32)
    add_library(${PROJECTNAME} SHARED ${periphery_SOURCES} ${periphery_HEADERS})
    set_target_properties(${PROJECTNAME} PROPERTIES SOVERSION ${periphery_VERSION})
elseif(UNIX)
    add_library(${PROJECTNAME} SHARED ${periphery_SOURCES} ${periphery_HEADERS})
    set_target_properties(${PROJECTNAME} PROPERTIES SOVERSION ${periphery_VERSION})
    message("BUILD_DEBUG ${BUILD_DEBUG}")
    if(BUILD_DEBUG)
      ADD_CUSTOM_COMMAND(TARGET ${PROJECTNAME}
              POST_BUILD
              # 原始文件保存为debug后缀文件
              COMMAND cp ${LIBRARY_OUTPUT_PATH}/libperiphery.so ${LIBRARY_OUTPUT_PATH}/libperiphery.so.debug
              # 压缩exe文件体积
              COMMAND ${CMAKE_STRIP} ${LIBRARY_OUTPUT_PATH}/libperiphery.so
      )
    endif(BUILD_DEBUG)
ENDIF (WIN32)

