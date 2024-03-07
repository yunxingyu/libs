#### 文件树

```
image_processing_library
├─ CMakeLists.txt
├─ CMakeSettings.json
├─ create_all_lib.sh
├─ Doxyfile_config
├─ gtest
│  ├─ CMakeLists.txt
│  ├─ gtest_image_process.cpp
│  └─ test.bmp
├─ include
│  ├─ approx_poly.h
│  ├─ astar
│  │  ├─ astar.h
│  │  ├─ astar_data_structure.h
│  │  ├─ cheap.h
│  │  └─ close_map.h
│  ├─ common_alg.h
│  ├─ contour_finder.h
│  ├─ erode_dilate.h
│  ├─ file_stream.h
│  ├─ fit_line.h
│  ├─ graphic.h
│  ├─ kernels_imgproc.h
│  ├─ ldcv.h
│  ├─ Mat.h
│  ├─ struct_def.h
│  ├─ thin_image.h
│  └─ type_def.h
├─ README.md
├─ samples
│  ├─ CMakeLists.txt
│  ├─ samples_image_process.cpp
│  └─ test.bmp
├─ src
│  ├─ CMakeLists.txt
│  └─ image_processing_library
│     ├─ approx_poly.cpp
│     ├─ astar
│     │  ├─ astar.cpp
│     │  ├─ cheap.cpp
│     │  └─ close_map.cpp
│     ├─ bmp
│     │  └─ simple_bmp.h
│     ├─ common_alg.cpp
│     ├─ contours.cpp
│     ├─ contours.h
│     ├─ contour_finder.cpp
│     ├─ erode_dilate.cpp
│     ├─ file_stream.cpp
│     ├─ fit_line.cpp
│     ├─ graphic.cpp
│     ├─ kernels_imgproc.cpp
│     ├─ mat.cpp
│     ├─ struct_def.cpp
│     └─ thin_image.cpp
└─ windows_build.bat

```