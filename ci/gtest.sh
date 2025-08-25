#!/bin/bash
#在工程目录下执行ci/gtest.sh -n进行本地运行

# shellcheck source=./ci/include.sh
source ./ci/include.sh

# 本地运行模式
local_build=""
gtest_result=0

#解析-d参数
while getopts ":n" opt
do
    case $opt in
        n)
            echo "native mode"
            CI_PROJECT_DIR=$(pwd)
            local_build="-DLOCAL_BUILD=ON"
            ;;
        ?)
            echo "unknown parameter"
            exit 1;;
    esac
done

# 如果存在build目录则删除并新建
if [ -d "build/_deps" ]; then
    find ./build -name CMakeCache.txt -exec rm -f {} \;
else
    rm -rf build
    mkdir build
fi
cd build || echo_and_exit "cd build failed"
cmake .. -DENABLE_GTEST=ON $local_build
make -j
ret=$?
if [ $ret != 0 ]; then
    echo "make failed"
    mr_comment "单元测试编译失败！详情点击$CI_JOB_URL"
    exit 1
fi

# 运行测试
[ -e "${CI_PROJECT_DIR}"/unittest-reports ] || rm -rf "${CI_PROJECT_DIR}"/unittest-reports/
GTEST_OUTPUT=xml:${CI_PROJECT_DIR}/unittest-reports/ CTEST_OUTPUT_ON_FAILURE=TRUE GTEST_COLOR=TRUE ctest -V
gtest_result=$?

#输出覆盖率报告
[ -e "../coverage-report.xml" ] || rm ../coverage-report.xml
gcovr --sonarqube --exclude-unreachable-branches --print-summary -o ../coverage-report.xml --root "${CI_PROJECT_DIR}"

if [ $gtest_result != 0 ]; then
    echo "ctest failed! ret=$gtest_result"
    mr_comment "单元测试执行失败！详情点击$CI_JOB_URL"
    exit 1
fi
