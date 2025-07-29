file(GLOB_RECURSE LIB_PRIVACYAI_SRC_LIST
    CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)
add_library(privacyai SHARED ${LIB_PRIVACYAI_SRC_LIST})
target_include_directories(privacyai
    PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>

    PRIVATE
    $<BUILD_INTERFACE:${TOP_CMAKE_DIR}/third_party/opencv-4.8.0/include/opencv4>
    $<BUILD_INTERFACE:${TOP_CMAKE_DIR}/third_party/npu/include>
)

target_link_directories(
    privacyai
    PUBLIC
    ${TOP_CMAKE_DIR}/third_party/opencv-4.8.0/lib/${PLATFORM_NAME}
    ${TOP_CMAKE_DIR}/third_party/npu/lib_aarch64
)
list(APPEND THIRD_PARTY_LIBS
    opencv_core.so # ${OpenCV_LIBRARIES}
    opencv_imgcodecs.so
    opencv_imgproc.so
    opencv_highgui.so
    libjpeg.so.62
    libz.so.1
    libwebp.so.7
    VIPlite.so
    VIPuser.so
)
target_link_libraries(privacyai
    PUBLIC
    ${THIRD_PARTY_LIBS}
)
message(STATUS "privacyai include dir: ${PROJECT_SOURCE_DIR}/include")

# target_compile_features(privacyai PRIVATE cxx_std_20)
# set_target_properties(privacyai PROPERTIES
# CXX_STANDARD 20
# CXX_STANDARD_REQUIRED ON)
target_compile_definitions(privacyai PRIVATE FMT_HEADER_ONLY)

# Disable SIMD optimizations for cross-platform compatibility
if(WIN32)
    target_compile_definitions(privacyai PRIVATE CV_DISABLE_OPTIMIZATION)
    target_compile_definitions(privacyai PRIVATE OPENCV_DISABLE_SIMD)
endif()

if(UNIX AND BUILD_DEBUG)
    add_custom_command(TARGET privacyai
        POST_BUILD

        # 原始文件保存为debug后缀文件
        COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:privacyai>
        "$<TARGET_FILE:privacyai>.debug"

        # 压缩库文件体积
        COMMAND ${CMAKE_STRIP} $<TARGET_FILE:privacyai>
    )
endif()