message("Process Project: ${CMAKE_CURRENT_SOURCE_DIR}")


#需要编译的cpp文件
file(GLOB_RECURSE SRC_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/image_processing_library/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    )

#头文件索引路径
INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/include)

#库链接路径
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/../bin/${BUILD_SYS_PATH})

ADD_EXECUTABLE(gtest_image_process ${SRC_LIST})
TARGET_LINK_LIBRARIES(gtest_image_process)
add_definitions( -DGIT_SHA1="WINDOWS_BUILD")