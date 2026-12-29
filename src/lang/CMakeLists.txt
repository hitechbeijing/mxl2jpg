# ============================================================================
# mxl2jpg 语言动态库 —— 独立编译工程(不依赖 Qt / Verovio / 主程序)
#
# 默认一次编出全部三种语言库, 产物与主工程部署布局一致:
#   mxl2jpg_lang_zh_CN.* / mxl2jpg_lang_zh_TW.* / mxl2jpg_lang_en_US.*
# 复制到安装目录 lang/ 下即可; 换语言改 conf/mxl2jpg.conf 的 language, 无需替换文件。
#
# 用法(任意平台, 只需 CMake + C++ 编译器):
#   cmake -S mxl2jpg/src/lang -B build-lang
#   cmake --build build-lang --config Release
#   产物: build-lang/mxl2jpg_lang_<id>.dll          (Windows)
#         build-lang/libmxl2jpg_lang_<id>.dylib     (macOS)
#         build-lang/libmxl2jpg_lang_<id>.so        (Linux)
#
# 只编某一种: -DMXL2JPG_LANG=zh_CN | zh_TW | en_US  (默认 all = 三种全编)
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

set(MXL2JPG_LANG "all" CACHE STRING "Languages to build: all, zh_CN, zh_TW or en_US")
set_property(CACHE MXL2JPG_LANG PROPERTY STRINGS all zh_CN zh_TW en_US)
if(MXL2JPG_LANG STREQUAL "all")
    set(MXL_LANG_IDS zh_CN zh_TW en_US)
elseif(MXL2JPG_LANG MATCHES "^(zh_CN|zh_TW|en_US)$")
    set(MXL_LANG_IDS "${MXL2JPG_LANG}")
else()
    message(FATAL_ERROR "MXL2JPG_LANG 只能为 all / zh_CN / zh_TW / en_US (当前: ${MXL2JPG_LANG})")
endif()

# 源码为 UTF-8; 中文 Windows 默认代码页 GBK 会误读, 必须 /utf-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 本工程目录即 mxl2jpg/src/lang; 头文件根在上一级(src/)
get_filename_component(MXL_SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

foreach(_id IN LISTS MXL_LANG_IDS)
    # 语言宏统一大写: zh_CN -> MXL_LANG_ZH_CN
    string(TOUPPER "${_id}" _tag)
    set(_tgt "mxl2jpg_lang_${_id}")
    add_library(${_tgt} SHARED lang_lib.cpp)
    target_include_directories(${_tgt} PRIVATE "${MXL_SRC_ROOT}")
    target_compile_definitions(${_tgt} PRIVATE MXL_LANG_${_tag})
    set_target_properties(${_tgt} PROPERTIES OUTPUT_NAME "mxl2jpg_lang_${_id}")

    if(WIN32)
        # .def 导出纯 C 符号(名字无修饰), 与 exe 侧 QLibrary::resolve 对应;
        # LIBRARY 名须与输出文件名一致, 按语言生成。
        set(_def "${CMAKE_CURRENT_BINARY_DIR}/mxl2jpg_lang_${_id}.def")
        file(WRITE "${_def}" "LIBRARY mxl2jpg_lang_${_id}\nEXPORTS\n    mxlLangAbiVersion\n    mxlLangTable\n")
        set_target_properties(${_tgt} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS OFF)
        target_sources(${_tgt} PRIVATE "${_def}")
    else()
        set_target_properties(${_tgt} PROPERTIES PREFIX "lib")
        target_compile_options(${_tgt} PRIVATE -fvisibility=hidden)
        if(APPLE)
            set_target_properties(${_tgt} PROPERTIES INSTALL_NAME_DIR "@rpath")
        endif()
    endif()
endforeach()

message(STATUS "mxl2jpg language libraries: ${MXL_LANG_IDS}")