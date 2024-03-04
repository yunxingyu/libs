cmake_minimum_required(VERSION 3.5)
project(MQTT-C VERSION 1.1.2 LANGUAGES C)

# MQTT-C build options
option(MQTT_C_OpenSSL_SUPPORT "Build MQTT-C with OpenSSL support?" ON)
option(MQTT_C_MbedTLS_SUPPORT "Build MQTT-C with mbed TLS support?" OFF)
option(MQTT_C_BearSSL_SUPPORT "Build MQTT-C with Bear SSL support?" OFF)
option(MQTT_C_EXAMPLES "Build MQTT-C examples?" OFF)
option(MQTT_C_INSTALL_EXAMPLES "Install MQTT-C examples?" OFF)

list (APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# MQTT-C library
add_library(mqttc SHARED
    src/mqtt_pal.c
    src/mqtt.c
)
target_include_directories(mqttc PUBLIC include)
target_link_libraries(mqttc ssl crypto)

set(PROJECTNAME "mqttc")
IF (UNIX)
    message("BUILD_DEBUG ${BUILD_DEBUG}")
    if(BUILD_DEBUG)
      ADD_CUSTOM_COMMAND(TARGET ${PROJECTNAME}
              POST_BUILD
              # 原始文件保存为debug后缀文件
              COMMAND cp ${LIBRARY_OUTPUT_PATH}/libmqttc.so ${LIBRARY_OUTPUT_PATH}/libmqttc.so.debug
              # 压缩exe文件体积
              COMMAND ${CMAKE_STRIP} ${LIBRARY_OUTPUT_PATH}/libmqttc.so
      )
    endif(BUILD_DEBUG)
ENDIF (UNIX)


if(MQTT_C_BearSSL_SUPPORT)
    set(bearssl_root "$ENV{BEARSSL_ROOT}")

    set(bearssl_include "${bearssl_root}/include")
    find_file(bearinc NAMES bearssl.h PATHS "${bearssl_include}")

    if ("${bearinc}" STREQUAL "bearinc-NOTFOUND")
        MESSAGE(FATAL_ERROR "BEARSSL_ROOT does not contain include/bearssl.h")
    endif()

    set(bearssl_lib "${bearssl_root}/lib")
    find_library(bearlib NAMES libbearssl.a bearssl.lib PATHS "{bearssl_lib}")

    if("${bearlib}" STREQUAL "bearlib-NOTFOUND")
        MESSAGE(FATAL_ERROR "BEARSSL_ROOT does not contain lib with bearssl library")
    endif()

    get_filename_component(bearinc "${bearinc}" DIRECTORY)
    get_filename_component(bearlib2 "${bearlib}" DIRECTORY)

    target_include_directories(mqttc PUBLIC bearsslinc)
    target_link_libraries(mqttc INTERFACE "${bearlib}")
    target_compile_definitions(mqttc PUBLIC MQTT_USE_BEARSSL)
endif()

# Configure with OpenSSL support
if(MQTT_C_OpenSSL_SUPPORT)
    target_compile_definitions(mqttc PUBLIC MQTT_USE_BIO)
endif()

# Configure with mbed TLS support
if(MQTT_C_MbedTLS_SUPPORT)
    find_package(MbedTLS REQUIRED)
    target_include_directories(mqttc PUBLIC ${MBEDTLS_INCLUDE_DIRS})
    target_link_libraries(mqttc INTERFACE ${MBEDTLS_LIBRARY})
    target_compile_definitions(mqttc PUBLIC MQTT_USE_MBEDTLS)
endif()

# Build examples
if(MQTT_C_EXAMPLES)
    find_package(Threads REQUIRED)

    if(MQTT_C_OpenSSL_SUPPORT)
        if(MSVC)
            add_executable(bio_publisher examples/bio_publisher_win.c)
            add_executable(openssl_publisher examples/openssl_publisher_win.c)
        else()
            add_executable(bio_publisher examples/bio_publisher.c)
            add_executable(openssl_publisher examples/openssl_publisher.c)
        endif()
		if(MQTT_C_INSTALL_EXAMPLES)
			install(TARGETS bio_publisher openssl_publisher)
		endif()
        target_link_libraries(bio_publisher Threads::Threads mqttc)
        target_link_libraries(openssl_publisher Threads::Threads mqttc)

	elseif(MQTT_C_MbedTLS_SUPPORT)
        add_executable(mbedtls_publisher examples/mbedtls_publisher.c)
        target_link_libraries(mbedtls_publisher Threads::Threads mqttc ${MBEDX509_LIBRARY} ${MBEDCRYPTO_LIBRARY})
		if(MQTT_C_INSTALL_EXAMPLES)
			install(TARGETS mbedtls_publisher)
		endif()

    elseif(MQTT_C_BearSSL_SUPPORT)
        add_executable(bearssl_publisher examples/bearssl_publisher.c)
        target_link_libraries(bearssl_publisher mqttc bearssl)
		if(MQTT_C_INSTALL_EXAMPLES)
			install(TARGETS bearssl_publisher)
		endif()
    else()
        add_executable(simple_publisher examples/simple_publisher.c)
        target_link_libraries(simple_publisher Threads::Threads mqttc)
		if(MQTT_C_INSTALL_EXAMPLES)
			install(TARGETS simple_publisher)
		endif()
    endif()

	# Always install subscriber targets
    add_executable(simple_subscriber examples/simple_subscriber.c)
    target_link_libraries(simple_subscriber Threads::Threads mqttc)
    add_executable(reconnect_subscriber examples/reconnect_subscriber.c)
    target_link_libraries(reconnect_subscriber Threads::Threads mqttc)
	if(MQTT_C_INSTALL_EXAMPLES)
		install(TARGETS simple_subscriber reconnect_subscriber)
	endif()
endif()
