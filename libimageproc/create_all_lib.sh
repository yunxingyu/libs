#!/bin/sh
SHELL_FOLDER=$(dirname $(readlink -f "$0"))

if [ ! -d $SHELL_FOLDER/build ] ; then
    mkdir -p $SHELL_FOLDER/build
fi

cd $SHELL_FOLDER/build
pwd

create_lib(){
    platform_type=$1
    extern_cmd=$2
    rm ./* -rf
    cmake $extern_cmd ..
    make -j
#    mkdir -p ../libmapcut/$platform_type
#    cp source/libmapcut.a ../libmapcut/$platform_type/
}

# create_lib "native"         "-DBUILD_NATIVE=ON"
# # create_lib "mips_linux"     "-DBUILD_MTK=ON"
# create_lib "rk"             "-DBUILD_RK=ON"
# create_lib "rk3576"         "-DBUILD_RK3576=ON"
# create_lib "allwin"         "-DBUILD_AW=ON"
# create_lib "rv1126"         "-DBUILD_RV1126=ON"
# create_lib "a113l"          "-DBUILD_A113L=ON"
# create_lib "ssd222d"        "-DBUILD_SSD222D=ON"
create_lib "mr527"			"-DBUILD_MR527=ON"

# create_lib "native"         "-DBUILD_NATIVE=ON -DSHARED_LIB=ON"
# create_lib "mips_linux"     "-DBUILD_MTK=ON -DSHARED_LIB=ON"
# create_lib "rk"             "-DBUILD_RK=ON -DSHARED_LIB=ON"
# create_lib "allwin"         "-DBUILD_AW=ON -DSHARED_LIB=ON"
# create_lib "rv1126"         "-DBUILD_RV1126=ON -DSHARED_LIB=ON"
# create_lib "a113l"          "-DBUILD_A113L=ON -DSHARED_LIB=ON"
# create_lib "ssd222d"        "-DBUILD_SSD222D=ON -DSHARED_LIB=ON"

cd ..
if [ -d libimageproc ] ; then
    rm libimageproc -rf
fi

mkdir libimageproc
mkdir libimageproc/lib

cp bin/* libimageproc/lib -rf
cp include libimageproc/ -rf

