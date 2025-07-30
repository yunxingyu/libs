cmake_minimum_required(VERSION 3.15)

project(mowpack_common)

file(GLOB_RECURSE SRC_LIST
  "${PROJECT_SOURCE_DIR}/src/*.cpp"
  "${PROJECT_SOURCE_DIR}/src/*.c"
)

INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/include)
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/include/jsoncpp)

# -ffast-math 是一个编译器选项，用于启用快速数学库。快速数学库是一种优化数学运算的库，可以提高计算性能。
# 当使用 -ffast-math 时，编译器会尝试对数学运算进行优化，以提高性能。
# 但是，请注意，快速数学库可能会导致一些数学结果的不精确性，因此在某些情况下，您可能需要禁用此选项。
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}  -ffast-math")

set(MPC_VERSION "1.0.0")

# MAKE_BINARY_OBJECT(${PROJECT_SOURCE_DIR}/../mpsdk/event_def.h)
# ADD_LIBRARY(mpc SHARED ${SRC_LIST} ${CMAKE_BINARY_DIR}/event_def.h.o)

# TARGET_LINK_LIBRARIES(mpc pthread rt dl zmq crypto)
# set_target_properties(mpc PROPERTIES SOVERSION ${MPC_VERSION})
set(PROJECTNAME "mpc")

IF(WIN32)
  MAKE_BINARY_OBJECT(${PROJECT_SOURCE_DIR}/../mpsdk/event_def.h)
  ADD_LIBRARY(${PROJECTNAME} SHARED ${SRC_LIST} ${CMAKE_BINARY_DIR}/event_def.h.o)
  TARGET_LINK_LIBRARIES(${PROJECTNAME} pthread rt dl zmq crypto opencv_core opencv_highgui opencv_imgcodecs)
  set_target_properties(${PROJECTNAME} PROPERTIES SOVERSION ${MPC_VERSION})
  target_include_directories(${PROJECTNAME} PUBLIC ${TOP_CMAKE_DIR}/third_party/opencv-4.6.0/include/opencv4)
elseif(UNIX)
  MAKE_BINARY_OBJECT(${PROJECT_SOURCE_DIR}/../mpsdk/event_def.h)
  ADD_LIBRARY(${PROJECTNAME} SHARED ${SRC_LIST} ${CMAKE_BINARY_DIR}/event_def.h.o)

  # target_link_directories(
  #   ${PROJECTNAME}
  #   PUBLIC
  #   ${TOP_CMAKE_DIR}/third_party/opencv-4.6.0/lib/${PLATFORM_NAME}
  #   ${TOP_CMAKE_DIR}/third_party/npu/lib_aarch64
  # )
  # list(APPEND THIRD_PARTY_LIBS
  #   opencv_core.so # ${OpenCV_LIBRARIES}
  #   opencv_imgcodecs.so
  #   opencv_imgproc.so
  #   opencv_highgui.so
  #   VIPlite.so
  #   VIPuser.so
  # )
  TARGET_LINK_LIBRARIES(${PROJECTNAME} pthread rt dl zmq crypto)
  set_target_properties(${PROJECTNAME} PROPERTIES SOVERSION ${MPC_VERSION})
  # target_include_directories(${PROJECTNAME}
  #   PUBLIC
  #   ${TOP_CMAKE_DIR}/third_party/opencv-4.6.0/include/opencv4
  #   ${TOP_CMAKE_DIR}/third_party/npu/include)
  message("BUILD_DEBUG ${BUILD_DEBUG}")

  if(BUILD_DEBUG)
    ADD_CUSTOM_COMMAND(TARGET mpc
      POST_BUILD

      # 原始文件保存为debug后缀文件
      COMMAND cp ${LIBRARY_OUTPUT_PATH}/libmpc.so ${LIBRARY_OUTPUT_PATH}/libmpc.so.debug

      # 压缩exe文件体积
      COMMAND ${CMAKE_STRIP} ${LIBRARY_OUTPUT_PATH}/libmpc.so
    )
  endif(BUILD_DEBUG)
ENDIF(WIN32)
