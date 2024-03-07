message("Process Project: ${CMAKE_CURRENT_SOURCE_DIR}")


#需要编译的cpp文件
file(GLOB_RECURSE IMAGE_PROCESS_SRC_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/image_processing_library/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/samples_image_process.cpp"
    )

file(GLOB_RECURSE LINE_DETECTER_SRC_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/image_processing_library/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/samples_line_detecter.cpp"
)

#头文件索引路径
INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/include)

#库链接路径
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/../bin/${BUILD_SYS_PATH})

ADD_EXECUTABLE(samples_image_process ${IMAGE_PROCESS_SRC_LIST})
TARGET_LINK_LIBRARIES(samples_image_process)

ADD_EXECUTABLE(samples_line_detecter ${LINE_DETECTER_SRC_LIST})
TARGET_LINK_LIBRARIES(samples_line_detecter)

add_definitions( -DGIT_SHA1="WINDOWS_BUILD")