message("Process Project: ${CMAKE_CURRENT_SOURCE_DIR}")

file(GLOB_RECURSE SRC_LIST
"${CMAKE_CURRENT_SOURCE_DIR}/image_processing_library/*.cpp"
"${CMAKE_CURRENT_SOURCE_DIR}/image_processing_library/*/*.cpp"
)

INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/include)
INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/include/astar)

IF(WIN32)
	add_definitions(-DGIT_SHA1="WIN32 BUILD!")
ELSE()
exec_program(
    "git"
    ${CMAKE_CURRENT_SOURCE_DIR}
    ARGS "log --format='[sha1]:%h [branch]:%d' -1"
    OUTPUT_VARIABLE VERSION_SHA1 )

exec_program(
    "if"
    ${CMAKE_CURRENT_SOURCE_DIR}
    ARGS "git status | grep -q \"modified:\" ; then echo dirty ; else echo committed; fi"
    OUTPUT_VARIABLE CMT_INFO )

exec_program(
    "git"
    ${CMAKE_CURRENT_SOURCE_DIR}
    ARGS "log | grep -e 'commit [a-zA-Z0-9]*' | wc -l"
    OUTPUT_VARIABLE CMT_CNT )

add_definitions(-DGIT_SHA1="${VERSION_SHA1} [status]:${CMT_INFO} [cmt_cnt]:${CMT_CNT}")
ENDIF()

ADD_COMPILE_OPTIONS(-fPIC)
if (SHARED_LIB)
    ADD_LIBRARY(${PROJECT_NAME} SHARED ${SRC_LIST})
    if (CMAKE_STRIP)
        ADD_CUSTOM_COMMAND(TARGET ${PROJECT_NAME}
            POST_BUILD
            #COMMAND cp ${LIBRARY_OUTPUT_PATH}/lib${PROJECT_NAME}.so ${LIBRARY_OUTPUT_PATH}/lib${PROJECT_NAME}.so.debug
            COMMAND ${CMAKE_STRIP} ${LIBRARY_OUTPUT_PATH}/lib${PROJECT_NAME}.so
        )
        ADD_CUSTOM_COMMAND(TARGET ${PROJECT_NAME}
            POST_BUILD
            COMMAND ${CMAKE_STRIP} ${LIBRARY_OUTPUT_PATH}/lib${PROJECT_NAME}.so
        )
    endif()
else()
    IF(UNIX)
        ADD_LIBRARY(${PROJECT_NAME} ${SRC_LIST})
    ELSE()
        # windows 添加lib前缀
        ADD_LIBRARY(lib${PROJECT_NAME} ${SRC_LIST})
    ENDIF()
endif()
