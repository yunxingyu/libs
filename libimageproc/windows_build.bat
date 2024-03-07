@echo off

:: 注意 脚本要用 GBK 编码 不然中文会乱码

:: 在auto_pack_all 目录中执行 cmd windows_build.bat
:: cmake 的语法跟linux 中的语法一致

:: 命令行: D:\PROGRAM FILES (X86)\MICROSOFT VISUAL STUDIO\2017\COMMUNITY\COMMON7\IDE\COMMONEXTENSIONS\MICROSOFT\CMAKE\CMake\bin\cmake.exe  \
:: -G "Visual Studio 15 2017" 
:: -DCMAKE_INSTALL_PREFIX:PATH="C:\Users\Tanhuan_Work\CMakeBuilds\d2996ae9-95d8-5730-96c3-25d8062af514\install\x86-Debug"  \
:: -DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/HostX86/x86/cl.exe" \
::   -DCMAKE_C_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/HostX86/x86/cl.exe" \
:: /MP \
:: -DCMAKE_CONFIGURATION_TYPES="Debug" "D:\gits\auto_pack_all"

:: 把你的cmake.exe 路径添加到环境变量中
:: visual studio cmake 路径位置:
:: D:\Program Files (x86)\Microsoft Visual Studio\2017\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin

:: 把MSBuild.exe所在路径添加到环境变量(有两个x86跟amd64)
:: D:\Program Files (x86)\Microsoft Visual Studio\2017\Community\MSBuild\15.0\Bin
:: D:\Program Files (x86)\Microsoft Visual Studio\2017\Community\MSBuild\15.0\Bin\amd64



:: debug x86
set build_type=Debug
rd /s/q build
md build
cd build/
cmake.exe  -G  "Visual Studio 15 2017" ^
:: -DCMAKE_INSTALL_PREFIX:PATH="D:/gits/auto_pack_all/build/"  ^
-DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/Hostx86/x86/cl.exe" ^
-DCMAKE_C_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/Hostx86/x86/cl.exe" ^
-DBUILD_DEBUG=ON ^
-DBUILD_x64=OFF ^
-DCMAKE_CONFIGURATION_TYPES="%build_type%" ..

echo "------------- windows build start -------------"
MSBuild.exe ALL_BUILD.vcxproj -maxcpucount:8 -p:Configuration="%build_type%"
cd ..
echo "------------- windows build done -------------"

:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

:: debug x64
set build_type=Debug
rd /s/q build
md build
cd build/
cmake.exe  -G  "Visual Studio 15 2017 Win64" ^
:: -DCMAKE_INSTALL_PREFIX:PATH="D:/gits/auto_pack_all/build/"  ^
-DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/Hostx64/x64/cl.exe" ^
-DCMAKE_C_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/Hostx64/x64/cl.exe" ^
-DBUILD_DEBUG=ON ^
-DBUILD_x64=ON ^
-DCMAKE_CONFIGURATION_TYPES="%build_type%" ..

echo "------------- windows build start -------------"
MSBuild.exe ALL_BUILD.vcxproj -maxcpucount:8 -p:Configuration="%build_type%"
cd ..
echo "------------- windows build done -------------"



:: release x86
set build_type=Release
rd /s/q build
md build
cd build/
cmake.exe  -G  "Visual Studio 15 2017" ^
:: -DCMAKE_INSTALL_PREFIX:PATH="D:/gits/auto_pack_all/build/"  ^
-DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/HostX86/x86/cl.exe" ^
-DCMAKE_C_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/HostX86/x86/cl.exe" ^
-DBUILD_DEBUG=OFF ^
-DBUILD_x64=OFF ^
-DCMAKE_CONFIGURATION_TYPES="%build_type%" ..

echo "------------- windows build start -------------"
MSBuild.exe ALL_BUILD.vcxproj -maxcpucount:8 -p:Configuration="%build_type%"
cd ..
echo "------------- windows build done -------------"


:: release x64
set build_type=Release
rd /s/q build
md build
cd build/
cmake.exe  -G  "Visual Studio 15 2017 Win64" ^
:: -DCMAKE_INSTALL_PREFIX:PATH="D:/gits/auto_pack_all/build/"  ^
-DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/HostX64/x64/cl.exe" ^
-DCMAKE_C_COMPILER="D:/Program Files (x86)/Microsoft Visual Studio/2017/Community/VC/Tools/MSVC/14.16.27023/bin/HostX64/x64/cl.exe" ^
-DBUILD_DEBUG=OFF ^
-DBUILD_x64=ON ^
-DCMAKE_CONFIGURATION_TYPES="%build_type%" ..

echo "------------- windows build start -------------"
MSBuild.exe ALL_BUILD.vcxproj -maxcpucount:8 -p:Configuration="%build_type%"
cd ..
echo "------------- windows build done -------------"



:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:: 编译linux 库
bash create_all_lib.sh

