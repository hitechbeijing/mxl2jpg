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

# ---- 显示语言: 运行时动态库, 编译期只决定"随包默认语言" ----
# 每种语言一个独立动态库, 输出文件名统一(mxl2jpg_lang.dll / libmxl2jpg_lang.dylib /
# libmxl2jpg_lang.so), 程序启动时从 exe 旁加载。换语言 = 替换这一个文件,
# 主程序无需重编/重新打包。三种语言全部构建, 落在 build/lang/<id>/ 下;
# MXL2JPG_LANG 只决定构建后把哪个复制到 exe 旁作为默认。
#   cmake -DMXL2JPG_LANG=zh_CN|zh_TW|en_US   (默认 zh_CN)
set(MXL2JPG_LANG "zh_CN" CACHE STRING "Default bundled display language: zh_CN, zh_TW or en_US")
set_property(CACHE MXL2JPG_LANG PROPERTY STRINGS zh_CN zh_TW en_US)
if(NOT MXL2JPG_LANG MATCHES "^(zh_CN|zh_TW|en_US)$")
    message(FATAL_ERROR "MXL2JPG_LANG 只能为 zh_CN / zh_TW / en_US (当前: ${MXL2JPG_LANG})")
endif()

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

# ---- Verovio 本地修复: configure 时自动幂等应用 patches/*.patch ----
# 纯 CMake 脚本实现, Windows/macOS/Linux 通用(不依赖 git/patch/python)。
# 源码树保持上游原版, 修复以补丁存放; 升级 Verovio 后若补丁冲突会在此报错。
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
# 语言动态库: 纯 C ABI(不依赖 Qt/Verovio), 输出文件名统一。
# 随包只编译 MXL2JPG_LANG 指定的一种语言, 构建后复制到 exe 旁作为默认。
# 换语言 = 用另一语言编出的同名文件替换 exe 旁那一个, 无需重编主程序。
# 其它语言可单独编译(独立工程, 不依赖 Qt/Verovio):
#   cmake -S src/lang -B build-lang-en_US -DMXL2JPG_LANG=en_US
#   cmake --build build-lang-en_US --config Release
# ---------------------------------------------------------------------------
# 语言宏统一大写: zh_CN -> MXL_LANG_ZH_CN, zh_TW -> MXL_LANG_ZH_TW, en_US -> MXL_LANG_EN_US
string(TOUPPER "${MXL2JPG_LANG}" MXL_LANG_TAG)

add_library(mxl2jpg_lang SHARED src/lang/lang_lib.cpp)
target_include_directories(mxl2jpg_lang PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(mxl2jpg_lang PRIVATE MXL_LANG_${MXL_LANG_TAG})
set_target_properties(mxl2jpg_lang PROPERTIES OUTPUT_NAME "mxl2jpg_lang")
if(WIN32)
    # .def 导出纯 C 符号(名字无修饰), 与 exe 侧 QLibrary::resolve 对应。
    # 本库只运行时加载、不参与链接, 不需要导入库。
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

# ---------------------------------------------------------------------------
# 目标程序
# ---------------------------------------------------------------------------
# 全平台统一: 裸命令行可执行文件(不打 .app bundle), 资源/共享库与 exe 同目录。
# macOS 分发走 pkg 安装包(见 pack_macos.sh), 安装到 /usr/local/mxl2jpg。
set(MXL_RES_DIR "$<TARGET_FILE_DIR:mxl2jpg>")

add_executable(mxl2jpg
    src/main.cpp
    src/console.cpp
    src/cli.cpp
    src/xmlprep.cpp
    src/mxlzip.cpp
    src/sourcelayout.cpp
    src/reflow.cpp
    src/fonts.cpp
    src/svgutil.cpp
    src/svgraster.cpp
    src/render.cpp
    src/convert.cpp
    src/lang.cpp
)
target_include_directories(mxl2jpg PRIVATE ${VRV_INCLUDES} "${CMAKE_CURRENT_SOURCE_DIR}/src")
# 与 verovio DLL 同宏编译: toolkit.h 的 Toolkit 布局受 NO_RUNTIME 等宏影响,
# exe 与 DLL 宏不一致会造成 sizeof/成员偏移不一致(ODR 违规), 必须同步。
target_compile_definitions(mxl2jpg PRIVATE ${VRV_COMMON_DEFS})
target_link_libraries(mxl2jpg PRIVATE verovio Qt6::Core Qt6::Gui Qt6::Concurrent Qt6::Xml Qt6::Svg)
# 语言库不在链接期依赖(运行时 QLibrary 加载), 但要保证先于 exe 部署步骤构建
add_dependencies(mxl2jpg mxl2jpg_lang)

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
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:mxl2jpg_lang>" "${MXL_RES_DIR}"
    COMMENT "Deploying Verovio DLLs, resources and language library (${MXL2JPG_LANG})"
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

# 中文字体(Noto Sans CJK SC)随包分发, 保证目标机器无该字体也能渲染中文。
# 默认取 Windows 用户字体目录; macOS/Linux 用 -DCJK_FONT_FILE=<路径> 指定。
set(CJK_FONT_FILE "$ENV{LOCALAPPDATA}/Microsoft/Windows/Fonts/NotoSansCJKsc-Regular.otf" CACHE FILEPATH "CJK font")
if(EXISTS "${CJK_FONT_FILE}")
    add_custom_command(TARGET mxl2jpg POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CJK_FONT_FILE}" "${MXL_RES_DIR}/fonts/NotoSansCJKsc-Regular.otf"
        COMMENT "Deploying CJK font"
        VERBATIM
    )
endif()

# Bravura 乐谱字体(项目上级目录 Bravura.otf + Bravura.json)随包分发
set(BRAVURA_FONT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." CACHE PATH "Directory containing Bravura.otf and Bravura.json")
if(EXISTS "${BRAVURA_FONT_DIR}/Bravura.otf" AND EXISTS "${BRAVURA_FONT_DIR}/Bravura.json")
    add_custom_command(TARGET mxl2jpg POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${BRAVURA_FONT_DIR}/Bravura.otf" "${MXL_RES_DIR}/fonts/Bravura.otf"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${BRAVURA_FONT_DIR}/Bravura.json" "${MXL_RES_DIR}/fonts/Bravura.json"
        COMMENT "Deploying Bravura music font"
        VERBATIM
    )
endif()

# ---------------------------------------------------------------------------
# make install: 平铺安装到 CMAKE_INSTALL_PREFIX(configure --prefix 指定)。
#   exe + 共享库 + 语言库 + data/ + fonts/ + README 全部同目录(与运行布局一致)。
#   Windows 额外装 Qt DLL/插件/VC 运行库, 装完即可运行;
#   macOS/Linux 的 Qt 依赖闭包由独立打包脚本负责(macos-app/60-make-pkg.sh),
#   make install 只装本工程产物(开发机自用; 分发请走打包脚本)。
# 打包安装包是独立步骤, 不依赖 install: 构建完成后直接跑对应平台打包脚本。
# ---------------------------------------------------------------------------
install(TARGETS mxl2jpg verovio verovio_deps mxl2jpg_lang
        RUNTIME DESTINATION .
        LIBRARY DESTINATION .)
install(DIRECTORY "${VEROVIO_ROOT}/data" DESTINATION .)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/README.md" DESTINATION .)
if(EXISTS "${BRAVURA_FONT_DIR}/Bravura.otf" AND EXISTS "${BRAVURA_FONT_DIR}/Bravura.json")
    install(FILES "${BRAVURA_FONT_DIR}/Bravura.otf" "${BRAVURA_FONT_DIR}/Bravura.json"
            DESTINATION fonts)
endif()
if(EXISTS "${CJK_FONT_FILE}")
    install(FILES "${CJK_FONT_FILE}" DESTINATION fonts)
endif()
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