cmake_minimum_required(VERSION 3.21)
project(mxl2jpg LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

# 源码为 UTF-8, 但中文 Windows 默认代码页是 GBK(936)。不指定 /utf-8 会误读源码。
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ---- 显示语言: 单个语言库含四种语言, 运行时按配置选择 ----
# 输出 mxl2jpg_lang.(dll|dylib|so), 部署到可执行文件旁 lang/ 下。程序按
# conf/mxl2jpg.conf(未建时用 conf/mxl2jpg.conf.default) 的 language 取对应文案表;
# 换语言 = 改配置文件(或环境变量 MXL2JPG_LANGUAGE), 无需替换文件/重编。
# 随包 .default 的 language 固定为 zh_CN(简体中文), 用户可改。

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Concurrent Xml Svg)

# ---- SVG 光栅化: QtSvg ----
#
# 历史: ImageMagick(Magick++ 壳 + 143 个编解码器模块, ~38 MB) ->
#       librsvg+cairo(18 个 CORE_RL_*.dll, ~11.5 MB) -> QtSvg。
# QtSvg 只有一个 Qt6Svg.dll(~0.6 MB), Qt6Core/Gui 本就在包里, 净省 ~10 MB。
# 兼容性由上游管线保证: Verovio svgTextAsPaths 把文字全转成字形路径,
# svgutil.cpp 把 CSS 描边/隐藏内联成属性并展平嵌套 <svg> ——
# QtSvg(Tiny 1.2) 与 rsvg 一样不支持 CSS3 选择器, 不能依赖 CSS。

# ---------------------------------------------------------------------------
# Verovio —— 按用途裁剪: 本工具只做 MusicXML/MXL -> SVG 排版渲染。
#   关闭 Humdrum(含 verovio_hum.dll 整个库) / ABC / GABC / 编辑器代码,
#   这些功能的源码均有 #ifndef 守卫, 定义宏后编译为空, 无链接残留。
#   PAE/DARMS/runtime 此前已关。MEI/MusicXML/MIDI 为内部核心路径, 保留。
#
#   拆两个 DLL(单向依赖), 规避 Windows 单 DLL 导出符号 65535 上限(LNK1189):
#     verovio      = 排版核心 src/ + 生成代码 libmei/ + 小型 IO 库(crc/midifile/pugixml)
#     verovio_deps = 重型文字/字体引擎(harfbuzz/woff2/brotli)
# ---------------------------------------------------------------------------
# 跨平台: 默认取项目上级目录的 verovio 源码; 其它机器用 -DVEROVIO_ROOT=<路径> 覆盖。
set(VEROVIO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../verovio-version-6.5.0" CACHE PATH "Verovio 源码目录")

# ---- Verovio 项目定制: configure 时自动幂等应用 patches/*.patch ----
# 纯 CMake 脚本实现, Windows/macOS/Linux 通用(不依赖 git/patch/python)。
# 按 mxl2jpg 自身的输出与展示需求定制 Verovio, 改动以补丁维护;
# 升级 Verovio 后若补丁冲突会在此报错。
option(MXL2JPG_APPLY_VEROVIO_PATCHES "Apply patches/*.patch to the Verovio source tree at configure time" ON)
if(MXL2JPG_APPLY_VEROVIO_PATCHES AND EXISTS "${VEROVIO_ROOT}/src")
    execute_process(
        COMMAND "${CMAKE_COMMAND}"
                "-DVEROVIO_ROOT=${VEROVIO_ROOT}"
                "-DPATCH_DIR=${CMAKE_CURRENT_SOURCE_DIR}/patches"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/apply-verovio-patches.cmake"
        RESULT_VARIABLE _mxl_patch_rv)
    if(NOT _mxl_patch_rv EQUAL 0)
        message(FATAL_ERROR "Verovio 补丁应用失败 (详见上方输出; 升级 Verovio 后可能需要 rebase mxl2jpg/patches)")
    endif()
endif()

# 让 CMake 自动生成 .def 并导出每个 DLL 的全部符号(用于跨 DLL 链接与 exe 链接)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# macOS/Linux: 可执行文件在自身目录找共享库(dylib/so 与 exe 同目录部署)
if(APPLE)
    list(APPEND CMAKE_BUILD_RPATH "@loader_path")
    list(APPEND CMAKE_INSTALL_RPATH "@loader_path")
elseif(UNIX)
    list(APPEND CMAKE_BUILD_RPATH "$ORIGIN")
    list(APPEND CMAKE_INSTALL_RPATH "$ORIGIN")
endif()

file(GLOB VRV_SRC        "${VEROVIO_ROOT}/src/*.cpp")
file(GLOB VRV_MEI_DIST   "${VEROVIO_ROOT}/libmei/dist/*.cpp")
file(GLOB VRV_MEI_ADDONS "${VEROVIO_ROOT}/libmei/addons/*.cpp")
file(GLOB VRV_CRC        "${VEROVIO_ROOT}/external/crc/*.cpp")
file(GLOB VRV_MIDI       "${VEROVIO_ROOT}/external/midifile/src/*.cpp")

set(VRV_INCLUDES
    "${VEROVIO_ROOT}/include"
    "${VEROVIO_ROOT}/include/hum"
    "${VEROVIO_ROOT}/include/vrv"
    "${VEROVIO_ROOT}/libmei/dist"
    "${VEROVIO_ROOT}/libmei/addons"
    "${VEROVIO_ROOT}/external/crc"
    "${VEROVIO_ROOT}/external/json"
    "${VEROVIO_ROOT}/external/midifile/include"
    "${VEROVIO_ROOT}/external/miniz-cpp"
    "${VEROVIO_ROOT}/external/pugixml/src"
    "${VEROVIO_ROOT}/external/tuning-library/include"
    "${VEROVIO_ROOT}/external/harfbuzz/src"
    "${VEROVIO_ROOT}/external/woff2/include"
    "${VEROVIO_ROOT}/external/woff2/src"
    "${VEROVIO_ROOT}/external/brotli/c/include"
)
if(WIN32)
    list(APPEND VRV_INCLUDES "${VEROVIO_ROOT}/include/win32")
endif()

set(VRV_COMMON_DEFS BROTLI_STATIC PUGIXML_CHARCONV_FLOAT NO_DARMS_SUPPORT NO_RUNTIME
    NO_HUMDRUM_SUPPORT NO_ABC_SUPPORT NO_GABC_SUPPORT NO_EDIT_SUPPORT)
if(MSVC)
    set(VRV_COMMON_OPTS /bigobj /W2 /wd4244 /std:c++20)
    list(APPEND VRV_COMMON_DEFS NO_PAE_SUPPORT USE_PAE_OLD_PARSER)
endif()

# ---- DLL 2: 重型依赖 (harfbuzz / woff2 / brotli / pugixml) ----
add_library(verovio_deps SHARED
    "${VEROVIO_ROOT}/external/harfbuzz/src/verovio-harfbuzz.cc"
    "${VEROVIO_ROOT}/external/woff2/src/verovio-woff2.cc"
    "${VEROVIO_ROOT}/external/brotli/c/verovio-brotli.c"
    "${VEROVIO_ROOT}/external/pugixml/src/pugixml.cpp"
)
target_include_directories(verovio_deps PRIVATE ${VRV_INCLUDES})
target_compile_definitions(verovio_deps PRIVATE ${VRV_COMMON_DEFS})
if(MSVC)
    target_compile_options(verovio_deps PRIVATE ${VRV_COMMON_OPTS})
endif()
set_source_files_properties("${VEROVIO_ROOT}/external/harfbuzz/src/verovio-harfbuzz.cc" PROPERTIES
    COMPILE_DEFINITIONS "HB_LEAN;HB_MINI;HB_OPTIMIZE_SIZE_MORE;HB_CONFIG_OVERRIDE_H=\"verovio-hb-config.h\""
)

# ---- DLL 1: 核心 ----
add_library(verovio SHARED
    ${VRV_SRC}
    ${VRV_MEI_DIST}
    ${VRV_MEI_ADDONS}
    ${VRV_CRC}
    ${VRV_MIDI}
)
target_include_directories(verovio PRIVATE ${VRV_INCLUDES})
target_compile_definitions(verovio PRIVATE ${VRV_COMMON_DEFS})
if(MSVC)
    target_compile_options(verovio PRIVATE ${VRV_COMMON_OPTS})
endif()
target_link_libraries(verovio PRIVATE verovio_deps)

# ---------------------------------------------------------------------------
# 语言动态库: 纯 C ABI(不依赖 Qt/Verovio), 四种语言编进同一个库。
# 产物 mxl2jpg_lang.(dll|dylib|so), 部署到可执行文件旁 lang/; 运行时按
# conf/mxl2jpg.conf 的 language 传 id 取表。也可单独编(独立工程, 不依赖 Qt/Verovio):
#   cmake -S src/lang -B build-lang
#   cmake --build build-lang --config Release
# ---------------------------------------------------------------------------
# 三个语言头是同名键的宏定义, 不能同编译单元包含: lang_lib.cpp 按语言各编一个
# OBJECT 库(表函数名按语言区分), lang_all.cpp 汇总统一导出 ABI 两符号。
set(MXL_LANG_IDS zh_CN zh_TW en_US en_UK)
set(MXL_LANG_OBJS "")
foreach(_id IN LISTS MXL_LANG_IDS)
    # 语言宏统一大写: zh_CN -> MXL_LANG_ZH_CN
    string(TOUPPER "${_id}" _tag)
    set(_obj "mxl2jpg_lang_obj_${_id}")
    add_library(${_obj} OBJECT src/lang/lang_lib.cpp)
    target_include_directories(${_obj} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_definitions(${_obj} PRIVATE MXL_LANG_${_tag})
    if(NOT WIN32)
        target_compile_options(${_obj} PRIVATE -fvisibility=hidden)
    endif()
    list(APPEND MXL_LANG_OBJS $<TARGET_OBJECTS:${_obj}>)
endforeach()
add_library(mxl2jpg_lang SHARED src/lang/lang_all.cpp ${MXL_LANG_OBJS})
target_include_directories(mxl2jpg_lang PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(WIN32)
    # .def 导出纯 C 符号(名字无修饰), 与 exe 侧 QLibrary::resolve 对应;
    # 只露两个 ABI 符号, 按语言的表函数不对外导出。
    set_target_properties(mxl2jpg_lang PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS OFF)
    target_sources(mxl2jpg_lang PRIVATE src/lang/lang.def)
else()
    # macOS/Linux 惯例保留 lib 前缀: libmxl2jpg_lang.dylib / .so
    set_target_properties(mxl2jpg_lang PROPERTIES PREFIX "lib")
    # 只导出两个 ABI 符号, 其余隐藏(避免符号污染)
    target_compile_options(mxl2jpg_lang PRIVATE -fvisibility=hidden)
    if(APPLE)
        # 安装后由 60-make-pkg.sh 统一改 install_name/rpath
        set_target_properties(mxl2jpg_lang PROPERTIES INSTALL_NAME_DIR "@rpath")
    endif()
endif()
set(MXL_LANG_TARGETS mxl2jpg_lang)

# 随包默认配置: 源文件 mxl2jpg.conf.default 直接复制到构建目录 conf/ (只读, 默认
# 语言 zh_CN)。程序找不到 conf/mxl2jpg.conf 时即以 .default 为准(见 src/appconf.cpp)。
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/mxl2jpg.conf.default"
               "${CMAKE_CURRENT_BINARY_DIR}/conf/mxl2jpg.conf.default" COPYONLY)

# ---------------------------------------------------------------------------
# 目标程序
# ---------------------------------------------------------------------------
# 全平台统一: 裸命令行可执行文件(不打 .app bundle), 资源/共享库与 exe 同目录。
# macOS 分发走 pkg 安装包(见 pack_macos.sh), 安装到 /usr/local/mxl2jpg。
set(MXL_RES_DIR "$<TARGET_FILE_DIR:mxl2jpg>")

add_executable(mxl2jpg
    src/main.cpp
    src/console.cpp
    src/appconf.cpp
    src/cli.cpp
    src/xmlprep.cpp
    src/mxlzip.cpp
    src/sourcelayout.cpp
    src/scoreprep.cpp
    src/reflow.cpp
    src/layout.cpp
    src/fonts.cpp
    src/svgutil.cpp
    src/simd.cpp
    src/simd_avx2.cpp
    src/simd_avx512.cpp
    src/svgraster.cpp
    src/render.cpp
    src/convert.cpp
    src/lang.cpp
)
target_include_directories(mxl2jpg PRIVATE ${VRV_INCLUDES} "${CMAKE_CURRENT_SOURCE_DIR}/src")

# ---- SIMD 可选加速档 (simd_avx2.cpp / simd_avx512.cpp) ----
# 仅这两个编译单元加 ISA 开关, 其余代码保持基线(SSE2), 老 CPU 可跑。
# 运行时由 CPUID+XGETBV 确认支持后才调用(见 src/simd.cpp), 不支持自动回退。
# 非 x86-64(如 Apple Silicon): 两个 TU 编为空, 不加开关。
if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64|X64")
    if(MSVC)
        set_source_files_properties(src/simd_avx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
        set_source_files_properties(src/simd_avx512.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX512")
    else()
        set_source_files_properties(src/simd_avx2.cpp PROPERTIES COMPILE_OPTIONS "-mavx2")
        set_source_files_properties(src/simd_avx512.cpp PROPERTIES
            COMPILE_OPTIONS "-mavx512f;-mavx512dq;-mavx512bw;-mavx512vl")
    endif()
endif()
# 与 verovio DLL 同宏编译: toolkit.h 的 Toolkit 布局受 NO_RUNTIME 等宏影响,
# exe 与 DLL 宏不一致会造成 sizeof/成员偏移不一致(ODR 违规), 必须同步。
target_compile_definitions(mxl2jpg PRIVATE ${VRV_COMMON_DEFS})
target_link_libraries(mxl2jpg PRIVATE verovio Qt6::Core Qt6::Gui Qt6::Concurrent Qt6::Xml Qt6::Svg)
# 语言库不在链接期依赖(运行时 QLibrary 加载), 但要保证先于 exe 部署步骤构建
add_dependencies(mxl2jpg ${MXL_LANG_TARGETS})

# 延迟加载 verovio.dll: 缺库时不弹错误框/不报错, 交由程序捕获异常后写日志静默退出
if(MSVC)
    target_link_options(mxl2jpg PRIVATE "/DELAYLOAD:verovio.dll")
    target_link_libraries(mxl2jpg PRIVATE delayimp)
endif()

# ---------------------------------------------------------------------------
# 部署: 两个 DLL + 字体资源目录 data/ 复制到 exe 旁
# ---------------------------------------------------------------------------
add_custom_command(TARGET mxl2jpg POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:verovio>" "$<TARGET_FILE_DIR:mxl2jpg>"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:verovio_deps>" "$<TARGET_FILE_DIR:mxl2jpg>"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${VEROVIO_ROOT}/data" "${MXL_RES_DIR}/data"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MXL_RES_DIR}/lang"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:mxl2jpg_lang>" "${MXL_RES_DIR}/lang"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MXL_RES_DIR}/conf"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_BINARY_DIR}/conf/mxl2jpg.conf.default" "${MXL_RES_DIR}/conf/mxl2jpg.conf.default"
    COMMENT "Deploying Verovio DLLs, resources, language library and conf/mxl2jpg.conf.default"
    VERBATIM
)

# ---------------------------------------------------------------------------
# VC++ 运行库(msvcp140 / vcruntime140) —— 仅 Windows:
#   取与当前编译器匹配的版本, 而不是 third_party 里那份(可能更旧)。
if(WIN32)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
    include(InstallRequiredSystemLibraries)

    if(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
        add_custom_command(TARGET mxl2jpg POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} "$<TARGET_FILE_DIR:mxl2jpg>"
            COMMENT "Deploying VC++ runtime libraries"
            VERBATIM
        )
    else()
        message(WARNING "未能定位 VC++ 运行库, 目标机器需自行安装 VC++ Redistributable")
    endif()
endif()

# ---------------------------------------------------------------------------
# Qt 运行时: 主 DLL + 必需插件
#
#   platforms/qwindows.dll  —— Windows 平台插件。缺它 QGuiApplication 无法创建,
#                              程序启动即弹框报错退出(在静默环境里表现为挂死)。
#   imageformats/qjpeg.dll  —— JPG 编码器。PNG 由 QtGui 内置, 不需插件。
#   Qt6Svg.dll              —— SVG 光栅化后端(QSvgRenderer)。
#
# 不部署这两类文件的话, 即使所有 Qt6*.dll 都在也跑不起来。
# ---------------------------------------------------------------------------
get_filename_component(QT_INSTALL_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
set(QT_PLUGIN_DIR "${QT_INSTALL_PREFIX}/plugins")

if(WIN32)
    add_custom_command(TARGET mxl2jpg POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:Qt6::Core>"
                "$<TARGET_FILE:Qt6::Gui>"
                "$<TARGET_FILE:Qt6::Concurrent>"
                "$<TARGET_FILE:Qt6::Xml>"
                "$<TARGET_FILE:Qt6::Svg>"
                "$<TARGET_FILE_DIR:mxl2jpg>"
        COMMENT "Deploying Qt runtime DLLs"
        VERBATIM
    )

    foreach(QT_PLUGIN "platforms/qwindows.dll" "imageformats/qjpeg.dll")
        if(EXISTS "${QT_PLUGIN_DIR}/${QT_PLUGIN}")
            add_custom_command(TARGET mxl2jpg POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "${QT_PLUGIN_DIR}/${QT_PLUGIN}"
                        "$<TARGET_FILE_DIR:mxl2jpg>/${QT_PLUGIN}"
                COMMENT "Deploying Qt plugin ${QT_PLUGIN}"
                VERBATIM
            )
        else()
            message(WARNING "Qt 插件未找到: ${QT_PLUGIN_DIR}/${QT_PLUGIN}")
        endif()
    endforeach()
elseif(APPLE)
    # macOS 裸可执行文件: Qt 库/插件由 pack_macos.sh 用 macdeployqt 部署到 exe 旁,
    # 再整体打进 pkg。此处只拷平台插件(offscreen 优先, 无窗口环境可用)。
    foreach(QT_PLUGIN "platforms/libqcocoa.dylib" "platforms/libqoffscreen.dylib" "imageformats/libqjpeg.dylib")
        if(EXISTS "${QT_PLUGIN_DIR}/${QT_PLUGIN}")
            add_custom_command(TARGET mxl2jpg POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "${QT_PLUGIN_DIR}/${QT_PLUGIN}"
                        "$<TARGET_FILE_DIR:mxl2jpg>/${QT_PLUGIN}"
                COMMENT "Deploying Qt plugin ${QT_PLUGIN}"
                VERBATIM
            )
        endif()
    endforeach()
endif()

# README 随包分发
add_custom_command(TARGET mxl2jpg POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/README.md" "${MXL_RES_DIR}/README.md"
    COMMENT "Deploying README"
    VERBATIM
)

# 默认随包 2 种字体: 文本字体 NotoSansCJKsc + 乐谱字体 Bravura, 源码固定放在
# fonts/ 目录, 编译时整目录复制到 exe 旁, 无需传参。用户后期可在 conf 里改字体
# (music-font / text-font), 只需把字体文件放进安装目录 fonts/ 并写文件名即可。
add_custom_command(TARGET mxl2jpg POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/fonts" "${MXL_RES_DIR}/fonts"
    COMMENT "Deploying bundled fonts (NotoSansCJKsc + Bravura)"
    VERBATIM
)

# ---------------------------------------------------------------------------
# make install: 平铺安装到 CMAKE_INSTALL_PREFIX(configure --prefix 指定)。
#   exe + 共享库 + 语言库 + data/ + fonts/ + README 全部同目录(与运行布局一致)。
#   Windows 额外装 Qt DLL/插件/VC 运行库, 装完即可运行;
#   macOS/Linux 的 Qt 依赖闭包由独立打包脚本负责(macos-app/60-make-pkg.sh),
#   make install 只装本工程产物(开发机自用; 分发请走打包脚本)。
# 打包安装包是独立步骤, 不依赖 install: 构建完成后直接跑对应平台打包脚本。
# ---------------------------------------------------------------------------
install(TARGETS mxl2jpg verovio verovio_deps
        RUNTIME DESTINATION .
        LIBRARY DESTINATION .)
install(TARGETS ${MXL_LANG_TARGETS}
        RUNTIME DESTINATION lang
        LIBRARY DESTINATION lang)
install(DIRECTORY "${VEROVIO_ROOT}/data" DESTINATION .)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/README.md" DESTINATION .)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/conf/mxl2jpg.conf.default" DESTINATION conf)
install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fonts" DESTINATION .)
if(WIN32)
    install(FILES
            "$<TARGET_FILE:Qt6::Core>" "$<TARGET_FILE:Qt6::Gui>"
            "$<TARGET_FILE:Qt6::Concurrent>" "$<TARGET_FILE:Qt6::Xml>"
            "$<TARGET_FILE:Qt6::Svg>"
            DESTINATION .)
    foreach(QT_PLUGIN "platforms/qwindows.dll" "imageformats/qjpeg.dll")
        if(EXISTS "${QT_PLUGIN_DIR}/${QT_PLUGIN}")
            get_filename_component(_plug_dir "${QT_PLUGIN}" DIRECTORY)
            install(FILES "${QT_PLUGIN_DIR}/${QT_PLUGIN}" DESTINATION "${_plug_dir}")
        endif()
    endforeach()
    if(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
        install(FILES ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} DESTINATION .)
    endif()
endif()