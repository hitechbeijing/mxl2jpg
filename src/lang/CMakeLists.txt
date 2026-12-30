# ============================================================================
# mxl2jpg 语言动态库 —— 独立编译工程(不依赖 Qt / Verovio / 主程序)
#
# 三种语言编进同一个库, 产物与主工程部署布局一致:
#   mxl2jpg_lang.dll / libmxl2jpg_lang.dylib / libmxl2jpg_lang.so
# 复制到安装目录 lang/ 下即可; 换语言改 conf/mxl2jpg.conf 的 language, 无需替换文件。
#
# 用法(任意平台, 只需 CMake + C++ 编译器):
#   cmake -S mxl2jpg/src/lang -B build-lang
#   cmake --build build-lang --config Release
#   产物: build-lang/mxl2jpg_lang.dll          (Windows)
#         build-lang/libmxl2jpg_lang.dylib     (macOS)
#         build-lang/libmxl2jpg_lang.so        (Linux)
#
# macOS 交叉/离线工具链示例(与 macos-app/env.sh 一致):
#   cmake -S ... -B ... \
#     -DCMAKE_C_COMPILER=<clang> -DCMAKE_CXX_COMPILER=<clang++> \
#     -DCMAKE_OSX_SYSROOT=<SDK> -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
#     -DCMAKE_OSX_ARCHITECTURES=arm64 -G Ninja
# ============================================================================
cmake_minimum_required(VERSION 3.21)
project(mxl2jpg_lang LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 源码为 UTF-8; 中文 Windows 默认代码页 GBK 会误读, 必须 /utf-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 本工程目录即 mxl2jpg/src/lang; 头文件根在上一级(src/)
get_filename_component(MXL_SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# 三个语言头是同名键的宏定义, 不能同编译单元包含: lang_lib.cpp 按语言各编一个
# OBJECT 库(表函数名按语言区分), lang_all.cpp 汇总统一导出 ABI 两符号。
set(MXL_LANG_IDS zh_CN zh_TW en_US en_UK)
set(MXL_LANG_OBJS "")
foreach(_id IN LISTS MXL_LANG_IDS)
    # 语言宏统一大写: zh_CN -> MXL_LANG_ZH_CN
    string(TOUPPER "${_id}" _tag)
    set(_obj "mxl2jpg_lang_obj_${_id}")
    add_library(${_obj} OBJECT lang_lib.cpp)
    target_include_directories(${_obj} PRIVATE "${MXL_SRC_ROOT}")
    target_compile_definitions(${_obj} PRIVATE MXL_LANG_${_tag})
    if(NOT WIN32)
        target_compile_options(${_obj} PRIVATE -fvisibility=hidden)
    endif()
    list(APPEND MXL_LANG_OBJS $<TARGET_OBJECTS:${_obj}>)
endforeach()

add_library(mxl2jpg_lang SHARED lang_all.cpp ${MXL_LANG_OBJS})
target_include_directories(mxl2jpg_lang PRIVATE "${MXL_SRC_ROOT}")

if(WIN32)
    # .def 导出纯 C 符号(名字无修饰), 与 exe 侧 QLibrary::resolve 对应;
    # 只露两个 ABI 符号, 按语言的表函数不对外导出。
    set_target_properties(mxl2jpg_lang PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS OFF)
    target_sources(mxl2jpg_lang PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lang.def")
else()
    set_target_properties(mxl2jpg_lang PROPERTIES PREFIX "lib")
    target_compile_options(mxl2jpg_lang PRIVATE -fvisibility=hidden)
    if(APPLE)
        set_target_properties(mxl2jpg_lang PROPERTIES INSTALL_NAME_DIR "@rpath")
    endif()
endif()

message(STATUS "mxl2jpg language library: single lib with zh_CN / zh_TW / en_US / en_UK")