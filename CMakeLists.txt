CMAKE_MINIMUM_REQUIRED(VERSION 3.8)

# include cmake/Utils.cmake
#INCLUDE(cmake/Utils.cmake)

# include SDK
INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/SDK)

# Build libs
####################################
# Third party libs
TRY_ADD_SUBDIRECTORY(libperiphery)
TRY_ADD_SUBDIRECTORY(mqtt_c)

# LDROBOT's libmpc(mowpack common lib)
TRY_ADD_SUBDIRECTORY(libmpc)

if(PLATFORM_mr527)
    TRY_ADD_SUBDIRECTORY(libprivacyai)
endif()


