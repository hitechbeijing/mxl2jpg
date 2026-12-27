# ============================================================================
# mxl2jpg 语言动态库 —— 独立编译工程(不依赖 Qt / Verovio / 主程序)
#
# 用途: 单独编译某一种语言的语言库, 替换已安装程序旁的同名文件即可换语言,
#       不需要重编/重新打包主程序。
#
# 用法(任意平台, 只需 CMake + C++ 编译器):
#   cmake -S mxl2jpg/src/lang -B build-lang-en_US -DMXL2JPG_LANG=en_US
#   cmake --build build-lang-en_US --config Release
#   产物: build-lang-en_US/mxl2jpg_lang.dll          (Windows)
#         build-lang-en_US/libmxl2jpg_lang.dylib     (macOS)
#         build-lang-en_US/libmxl2jpg_lang.so        (Linux)
#
# macOS 交叉/离线工具链示例(与 macos-app/env.sh 一致):
#   cmake -S ... -B ... -DMXL2JPG_LANG=zh_TW \
#     -DCMAKE_C_COMPILER=<clang> -DCMAKE_CXX_COMPILER=<clang++> \
#     -DCMAKE_OSX_SYSROOT=<SDK> -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
#     -DCMAKE_OSX_ARCHITECTURES=arm64 -G Ninja
#
# 语言选项: -DMXL2JPG_LANG=zh_CN | zh_TW | en_US  (默认 zh_CN)
# ============================================================================
cmake_minimum_required(VERSION 3.21)
project(mxl2jpg_lang LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(MXL2JPG_LANG "zh_CN" CACHE STRING "Language to build: zh_CN, zh_TW or en_US")
set_property(CACHE MXL2JPG_LANG PROPERTY STRINGS zh_CN zh_TW en_US)
if(NOT MXL2JPG_LANG MATCHES "^(zh_CN|zh_TW|en_US)$")
    message(FATAL_ERROR "MXL2JPG_LANG 只能为 zh_CN / zh_TW / en_US (当前: ${MXL2JPG_LANG})")
endif()

# 源码为 UTF-8; 中文 Windows 默认代码页 GBK 会误读, 必须 /utf-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 本工程目录即 mxl2jpg/src/lang; 头文件根在上一级(src/)
get_filename_component(MXL_SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# 语言宏统一大写: zh_CN -> MXL_LANG_ZH_CN, zh_TW -> MXL_LANG_ZH_TW, en_US -> MXL_LANG_EN_US
string(TOUPPER "${MXL2JPG_LANG}" MXL_LANG_TAG)

add_library(mxl2jpg_lang SHARED lang_lib.cpp)
target_include_directories(mxl2jpg_lang PRIVATE "${MXL_SRC_ROOT}")
target_compile_definitions(mxl2jpg_lang PRIVATE MXL_LANG_${MXL_LANG_TAG})
set_target_properties(mxl2jpg_lang PROPERTIES OUTPUT_NAME "mxl2jpg_lang")

if(WIN32)
    # .def 导出纯 C 符号(名字无修饰), 与 exe 侧 QLibrary::resolve 对应
    set_target_properties(mxl2jpg_lang PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS OFF)
    target_sources(mxl2jpg_lang PRIVATE lang.def)
else()
    set_target_properties(mxl2jpg_lang PROPERTIES PREFIX "lib")
    target_compile_options(mxl2jpg_lang PRIVATE -fvisibility=hidden)
    if(APPLE)
        set_target_properties(mxl2jpg_lang PROPERTIES INSTALL_NAME_DIR "@rpath")
    endif()
endif()

message(STATUS "mxl2jpg language library: ${MXL2JPG_LANG}")
