message("Process Project: ${CMAKE_CURRENT_SOURCE_DIR}")

file(GLOB_RECURSE SRC_LIST
"${CMAKE_CURRENT_SOURCE_DIR}/image_processing_library/*.cpp"
)

INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/include)
INCLUDE_DIRECTORIES(${TOP_CMAKE_DIR}/include/astar)

IF(WIN32)
    add_definitions(-DGIT_SHA1="WIN32 BUILD!")
ELSE()
    execute_process(
        COMMAND git log --format="[sha1]:%h [branch]:%d" -1
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE VERSION_SHA1
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE GIT_RET1
    )
    if(NOT GIT_RET1 EQUAL 0)
        set(VERSION_SHA1 "unknown")
    endif()
    execute_process(
        COMMAND bash -c "git status | grep -q 'modified:' && echo dirty || echo committed"
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE CMT_INFO
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE GIT_RET2
    )
    if(NOT GIT_RET2 EQUAL 0)
        set(CMT_INFO "unknown")
    endif()
    execute_process(
        COMMAND bash -c "git log | grep -e 'commit [a-zA-Z0-9]*' | wc -l"
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE CMT_CNT
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE GIT_RET3
    )
    if(NOT GIT_RET3 EQUAL 0)
        set(CMT_CNT "0")
    endif()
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
