#!/bin/bash

# shellcheck source=./ci/include.sh
source ./ci/include.sh

# 本地运行模式
local_build=""
build_with_asan=""

#解析-d参数
while getopts ":a:n" opt
do
    case $opt in
        a)
            echo "build with asan"
            build_with_asan="-DBUILD_WITH_ASAN=ON"
            ;;
        n)
            echo "本地独立编译模式"
            local_build="-DLOCAL_BUILD=ON"
            ;;
        ?)
            echo "未知参数"
            exit 1;;
    esac
done

rm -rf bin
# 如果存在build目录则删除并新建
if [ -d "build/_deps" ]; then
    find ./build -name CMakeCache.txt -exec rm -f {} \;
else
    rm -rf build
    mkdir build
fi
cd build || echo_and_exit "cd build failed"
cmake .. $build_with_asan $local_build
make -j
ret=$?
if [ $ret != 0 ]; then
    echo "make failed"
    mr_comment "编译失败！详情点击$CI_JOB_URL"
    exit 1
fi