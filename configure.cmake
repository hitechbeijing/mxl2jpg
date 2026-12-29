# ============================================================================
# configure.cmake —— configure 阶段核心(跨平台, 由 ./configure 或 configure.bat 调用)
#
# 职责: 把 configure 选项转成 CMake 缓存参数, 生成 build 目录与顶层 Makefile。
# 之后(标准 cmake 命令; 顶层 Makefile 提供等价 make 快捷方式):
#   cmake --build build --parallel  -> 增量编译(不清目录)
#   cmake --install build           -> 平铺安装到 --prefix
#   cmake -E rm -rf build           -> 清理构建目录(全新重建)
#   make package / 平台打包脚本     -> Windows setup.exe / macOS pkg / Linux tar.gz
#
# 一般不直接调用本文件; 用 ./configure --help 查看选项。
# 直接调用示例:
#   cmake -DSRC_DIR=<mxl2jpg目录> -DQT_PREFIX=<Qt前缀> -P configure.cmake
# ============================================================================

if(NOT DEFINED SRC_DIR)
    set(SRC_DIR "${CMAKE_CURRENT_LIST_DIR}")
endif()
get_filename_component(SRC_DIR "${SRC_DIR}" ABSOLUTE)

# ---- Windows: configure.bat 原样转发命令行(cmd 会按 '=' 拆分 argv, 故在此解析) ----
# CONFIGURE_ARGS 为原始参数字符串; 支持 --key=value 与带引号的值。
if(DEFINED CONFIGURE_ARGS AND NOT CONFIGURE_ARGS STREQUAL "")
    if(CONFIGURE_ARGS MATCHES "(^| )--help( |$)" OR CONFIGURE_ARGS MATCHES "(^| )-h( |$)")
        message(STATUS "用法: configure.bat --with-qt=DIR [--prefix=DIR]")
        message(STATUS "      [--cc=EXE] [--cxx=EXE] [--ninja=EXE] [--generator=NAME]")
        message(STATUS "      [--build-dir=DIR] [--build-type=Release|Debug] [--verovio=DIR]")
        message(STATUS "      [--sdk=DIR] [--osx-arch=ARCH] [--osx-min=VER]")
        message(STATUS "      [--jobs=N] [--cmake-args=\"...\"]")
        message(STATUS "之后: cmake --build build --parallel / cmake --install build / cmake -E rm -rf build(清理)")
        message(STATUS "      打包: make package 或平台打包脚本(独立步骤); 有 make 时 make/make install/make clean 为等价快捷")
        return()
    endif()
    # 词法切分: 双引号整体 或 非空白串
    string(REGEX MATCHALL "\"[^\"]*\"|[^ \t]+" _cfg_toks "${CONFIGURE_ARGS}")
    foreach(_t IN LISTS _cfg_toks)
        string(REGEX REPLACE "^\"(.*)\"$" "\\1" _t "${_t}")
        if(NOT _t MATCHES "^--([a-z][a-z-]*)=(.*)$")
            message(FATAL_ERROR "configure: 无法解析选项: ${_t} (应为 --key=value)")
        endif()
        set(_k "${CMAKE_MATCH_1}")
        set(_v "${CMAKE_MATCH_2}")
        if(_k STREQUAL "prefix")            # 安装前缀
            set(PREFIX "${_v}")
        elseif(_k STREQUAL "with-qt")
            set(QT_PREFIX "${_v}")
        elseif(_k STREQUAL "cc")
            set(CC "${_v}")
        elseif(_k STREQUAL "cxx")
            set(CXX "${_v}")
        elseif(_k STREQUAL "ninja")
            set(NINJA "${_v}")
        elseif(_k STREQUAL "generator")
            set(GENERATOR "${_v}")
        elseif(_k STREQUAL "build-dir")
            set(BUILD_DIR "${_v}")
        elseif(_k STREQUAL "build-type")
            set(BUILD_TYPE "${_v}")
        elseif(_k STREQUAL "verovio")
            set(VEROVIO "${_v}")
        elseif(_k STREQUAL "sdk")
            set(SDK "${_v}")
        elseif(_k STREQUAL "osx-arch")
            set(OSX_ARCH "${_v}")
        elseif(_k STREQUAL "osx-min")
            set(OSX_MIN "${_v}")
        elseif(_k STREQUAL "jobs")
            set(JOBS "${_v}")
        elseif(_k STREQUAL "cmake-args")
            set(EXTRA_ARGS "${_v}")
        elseif(_k STREQUAL "cmake")
            message(STATUS "configure: --cmake 在 Windows 上请用 CMAKE 环境变量指定 (已忽略)")
        else()
            message(FATAL_ERROR "configure: 未知选项 --${_k}")
        endif()
    endforeach()
endif()

# ---- 选项默认值 ----
if(NOT DEFINED BUILD_DIR)   # set(BUILD_DIR "build")
    set(BUILD_DIR "build")
endif()
if(NOT DEFINED BUILD_TYPE)  # set(BUILD_TYPE "Release")
    set(BUILD_TYPE "Release")
endif()
if(NOT DEFINED JOBS)
    set(JOBS "")
endif()

# build 目录转绝对(相对则相对源码目录)
if(IS_ABSOLUTE "${BUILD_DIR}")
    set(BUILD_ABS "${BUILD_DIR}")
else()
    set(BUILD_ABS "${SRC_DIR}/${BUILD_DIR}")
endif()
get_filename_component(BUILD_ABS "${BUILD_ABS}" ABSOLUTE)

# ---- 组装 CMake 参数 ----
set(_args -S "${SRC_DIR}" -B "${BUILD_ABS}" "-DCMAKE_BUILD_TYPE=${BUILD_TYPE}")

if(DEFINED PREFIX AND NOT PREFIX STREQUAL "")
    list(APPEND _args "-DCMAKE_INSTALL_PREFIX=${PREFIX}")
endif()
if(DEFINED QT_PREFIX AND NOT QT_PREFIX STREQUAL "")
    list(APPEND _args "-DCMAKE_PREFIX_PATH=${QT_PREFIX}")
endif()
if(DEFINED CC AND NOT CC STREQUAL "")
    list(APPEND _args "-DCMAKE_C_COMPILER=${CC}")
endif()
if(DEFINED CXX AND NOT CXX STREQUAL "")
    list(APPEND _args "-DCMAKE_CXX_COMPILER=${CXX}")
endif()
if(DEFINED VEROVIO AND NOT VEROVIO STREQUAL "")
    list(APPEND _args "-DVEROVIO_ROOT=${VEROVIO}")
endif()
if(DEFINED SDK AND NOT SDK STREQUAL "")
    list(APPEND _args "-DCMAKE_OSX_SYSROOT=${SDK}")
endif()
if(DEFINED OSX_ARCH AND NOT OSX_ARCH STREQUAL "")
    list(APPEND _args "-DCMAKE_OSX_ARCHITECTURES=${OSX_ARCH}")
endif()
if(DEFINED OSX_MIN AND NOT OSX_MIN STREQUAL "")
    list(APPEND _args "-DCMAKE_OSX_DEPLOYMENT_TARGET=${OSX_MIN}")
endif()
if(DEFINED CFLAGS AND NOT CFLAGS STREQUAL "")
    list(APPEND _args "-DCMAKE_C_FLAGS=${CFLAGS}")
endif()
if(DEFINED CXXFLAGS AND NOT CXXFLAGS STREQUAL "")
    list(APPEND _args "-DCMAKE_CXX_FLAGS=${CXXFLAGS}")
endif()
if(DEFINED LDFLAGS AND NOT LDFLAGS STREQUAL "")
    list(APPEND _args "-DCMAKE_EXE_LINKER_FLAGS=${LDFLAGS}" "-DCMAKE_SHARED_LINKER_FLAGS=${LDFLAGS}")
endif()

# ---- 生成器: 显式指定 > ninja(指定路径或 PATH 里找得到) > 平台默认 ----
if(DEFINED GENERATOR AND NOT GENERATOR STREQUAL "")
    list(APPEND _args -G "${GENERATOR}")
    if(DEFINED NINJA AND NOT NINJA STREQUAL "")
        list(APPEND _args "-DCMAKE_MAKE_PROGRAM=${NINJA}")
    endif()
else()
    set(_ninja "")
    if(DEFINED NINJA AND NOT NINJA STREQUAL "")
        set(_ninja "${NINJA}")
    else()
        find_program(_ninja_found ninja)
        if(_ninja_found)
            set(_ninja "${_ninja_found}")
        endif()
    endif()
    if(NOT _ninja STREQUAL "")
        list(APPEND _args -G Ninja "-DCMAKE_MAKE_PROGRAM=${_ninja}")
    endif()
endif()

# 额外的原生 cmake 参数(空格分隔字符串)
if(DEFINED EXTRA_ARGS AND NOT EXTRA_ARGS STREQUAL "")
    separate_arguments(_extra NATIVE_COMMAND "${EXTRA_ARGS}")
    list(APPEND _args ${_extra})
endif()

# ---- 执行 configure ----
message(STATUS "configure: ${CMAKE_COMMAND} ${_args}")
execute_process(COMMAND "${CMAKE_COMMAND}" ${_args} RESULT_VARIABLE _rv)
if(NOT _rv EQUAL 0)
    message(FATAL_ERROR "configure 失败 (CMake 返回 ${_rv})")
endif()

# ---- 生成顶层 Makefile(转发到 cmake; 打包独立于 install) ----
set(_par "--parallel")
if(NOT JOBS STREQUAL "")
    set(_par "--parallel ${JOBS}")
endif()

if(CMAKE_HOST_WIN32)
    # Windows: nmake/mingw32-make 可用则 make; 否则直接 cmake --build
    set(_pkg "\tcmd /c \"set \"APP_BUILD=${BUILD_ABS}\" && call \"${SRC_DIR}\\..\\win-app\\60-make-setup.bat\"\"")
elseif(CMAKE_HOST_APPLE)
    set(_pkg "\tAPP_BUILD='${BUILD_ABS}' bash '${SRC_DIR}/../macos-app/60-make-pkg.sh'")
else()
    # Linux: 无安装器形态, 打自包含 tar.gz(staging 安装 + 压缩)
    set(_pkg "\t\"${CMAKE_COMMAND}\" --install \"${BUILD_ABS}\" --prefix \"${BUILD_ABS}/staging/mxl2jpg\"\n\t\"${CMAKE_COMMAND}\" -E tar czf \"${BUILD_ABS}/mxl2jpg-linux.tar.gz\" -- \"${BUILD_ABS}/staging/mxl2jpg\"")
endif()

file(WRITE "${SRC_DIR}/Makefile"
"# 由 configure 生成, 勿手改; 改配置请重跑 ./configure (Windows: configure.bat)
# make 增量编译(不清目录); make clean 清空构建目录。
CMAKE     = ${CMAKE_COMMAND}
BUILD_DIR = ${BUILD_ABS}

all:
\t\"$(CMAKE)\" --build \"$(BUILD_DIR)\" ${_par}

install: all
\t\"$(CMAKE)\" --install \"$(BUILD_DIR)\"

package: all
${_pkg}

clean:
\t\"$(CMAKE)\" -E rm -rf \"$(BUILD_DIR)\"

.PHONY: all install package clean
")

# ---- 记录本次 configure 便于复现 ----
file(WRITE "${BUILD_ABS}/configure.args.txt" "${_args}\n")

message(STATUS "")
message(STATUS "================ configure 完成 ================")
message(STATUS "  源码目录   : ${SRC_DIR}")
message(STATUS "  构建目录   : ${BUILD_ABS}")
message(STATUS "  构建类型   : ${BUILD_TYPE}")
if(DEFINED PREFIX AND NOT PREFIX STREQUAL "")
    message(STATUS "  安装前缀   : ${PREFIX}")
endif()
if(DEFINED QT_PREFIX AND NOT QT_PREFIX STREQUAL "")
    message(STATUS "  Qt 前缀    : ${QT_PREFIX}")
endif()
message(STATUS "")
message(STATUS "下一步(标准 cmake 命令):")
message(STATUS "  cmake --build \"${BUILD_ABS}\" --parallel   编译(增量)")
message(STATUS "  cmake --install \"${BUILD_ABS}\"             安装到前缀")
message(STATUS "  cmake -E rm -rf \"${BUILD_ABS}\"             清理构建目录(全新重建)")
message(STATUS "  打包: make package 或平台打包脚本(独立步骤, 不依赖安装)")
message(STATUS "  (有 make 时: make / make install / make clean / make package 为等价快捷方式)")
message(STATUS "================================================")
