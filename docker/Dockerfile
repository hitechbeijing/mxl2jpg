# syntax=docker/dockerfile:1
# ============================================================================
# mxl2jpg —— 银河麒麟 Kylin Server V11 (2503) 多阶段构建
#
#   阶段 1 (builder): 基础镜像 + 系统源 Clang 17 + lld 工具链 (麒麟官方适配, 免源码编译),
#                     从源码编译 Qt 6.8.6 (qtbase+qtsvg, 无头裁剪) 与
#                     Verovio 6.5.0 (裁剪) + mxl2jpg + 语言库;
#                     C++ 标准库用系统 GCC 的 libstdc++ (与运行阶段一致, 不混用 libc++),
#                     并把 Qt 运行库/插件/字体/资源部署成自包含目录 /opt/mxl2jpg
#   阶段 2 (runtime): 同一基础镜像的干净实例, 只装最少运行期依赖
#                     (fontconfig/freetype/libstdc++/libatomic), 拷入成品, 不带任何编译工具
#
# 构建 (在 mxl2jpg 目录, 上下文即 mxl2jpg, 字体用上层 fonts/):
#   docker build -f docker/Dockerfile -t mxl2jpg:1.0.0-kylin11 .
#   可选: --build-arg MXL2JPG_LANG=zh_TW  --build-arg JOBS=8
#         --build-arg QT_URL=<内网Qt源码镜像>  --build-arg VEROVIO_URL=<内网镜像>
#         --build-arg BASE_IMAGE=<其它麒麟基础镜像>
#
# 运行:
#   docker run --rm -v "$PWD":/data mxl2jpg:1.0.0-kylin11 /data/score.mxl -o /data
# ============================================================================

ARG BASE_IMAGE=cr.kylinos.cn/kylin/kylin-server-platform:v11-2503

# ============================ 阶段 1: 编译 ==================================
FROM ${BASE_IMAGE} AS builder

ARG QT_URL=https://qt.mirror.constant.com/archive/qt/6.8/6.8.6/single/qt-everywhere-opensource-src-6.8.6.tar.xz
# CMake / Ninja / Clang / lld 直接用系统源安装 (预编译包同样有 glibc 门槛, 系统源天然兼容);
# 应用 CMakeLists 要求 cmake >= 3.21, dnf 层有版本守卫。
# Clang: 麒麟 V11 官方源提供 clang 17.0.6 + lld 17.0.6, 已适配麒麟 GCC 布局
# (triple x86_64-kylin-linux), 开箱即找到 libstdc++; 上游 LLVM 源码自编反而探测失败
# ('charconv' file not found), 故不再源码编译 LLVM。
ARG MXL2JPG_LANG=zh_CN
# 应用侧(Verovio/主程序/语言库)激进优化: O3 + 本机 CPU 指令集 + 循环展开 +
# ThinLTO(用系统源 lld, 与 clang 同版本) + 共享库内去插位(利于跨 TU 内联)。
# 注意: -march=native 把产物绑到构建机 CPU 档次, 部署到更旧 CPU 会非法指令;
#       跨机分发时改用保守档次, 如 --build-arg OPT_FLAGS="-O3 -march=x86-64-v2 -funroll-loops -flto=thin -fuse-ld=lld"
#       或去掉 -march。不用 -ffast-math: 会改变浮点语义, 影响排版坐标一致性。
# Qt 不套用本参数(保持 Release -O3): Qt 非渲染热点, LTO 链接内存代价巨大。
ARG OPT_FLAGS="-O3 -march=native -funroll-loops -flto=thin -fno-semantic-interposition -fuse-ld=lld"
ARG JOBS=""

# ---- 系统包: GCC(供 libstdc++ 头/运行库与 binutils 链接器) + Clang/lld(系统源)
#      + CMake/Ninja(系统源) + Qt 编译所需最小 devel ----
# 应用/Qt/Verovio 编译用系统源 Clang 17 (麒麟官方适配, 自动探测麒麟 GCC 的
# libstdc++); gcc-c++ 必须保留且 >= 11 (浮点 std::to_chars 需要 libstdc++ 11+)。
# 无头裁剪(关 xcb/xlib/widgets/opengl/dbus/glib/icu), 不需要任何 X11 devel 包;
# 字体走系统 fontconfig/freetype, 其余 zlib/libpng/libjpeg/pcre/harfbuzz 用 Qt 自带。
# unzip 供 Verovio zip 解压 (基础镜像不带)。
RUN set -eux; \
    if command -v dnf >/dev/null 2>&1; then PM=dnf; else PM=yum; fi; \
    $PM -y install gcc gcc-c++ clang lld make cmake ninja-build perl python3 \
        curl tar xz unzip pkgconf-pkg-config fontconfig-devel freetype-devel; \
    gcc --version | head -1; \
    GCC_MAJOR="$(gcc -dumpfullversion -dumpversion | cut -d. -f1)"; \
    if [ "$GCC_MAJOR" -lt 11 ]; then \
        echo "[FAIL] 需要系统 GCC >= 11 (clang 用其 libstdc++: C++20 / 浮点 std::to_chars), 当前 $GCC_MAJOR"; exit 1; \
    fi; \
    clang --version | head -1; ld.lld --version | head -1; \
    CLANG_MAJOR="$(clang -dumpversion | cut -d. -f1)"; \
    if [ "$CLANG_MAJOR" -lt 14 ]; then \
        echo "[FAIL] 需要 clang >= 14 (C++20 / Qt 6.8), 系统源版本 $(clang -dumpversion)"; exit 1; \
    fi; \
    command -v ninja >/dev/null 2>&1 || ln -sf "$(command -v ninja-build)" /usr/local/bin/ninja; \
    cmake --version | head -1; ninja --version; \
    CMAKE_VER="$(cmake --version | head -1 | awk '{print $3}')"; \
    CMAKE_MAJOR="$(echo "$CMAKE_VER" | cut -d. -f1)"; \
    CMAKE_MINOR="$(echo "$CMAKE_VER" | cut -d. -f2)"; \
    if [ "$CMAKE_MAJOR" -lt 3 ] || { [ "$CMAKE_MAJOR" -eq 3 ] && [ "$CMAKE_MINOR" -lt 21 ]; }; then \
        echo "[FAIL] 需要 cmake >= 3.21 (应用 CMakeLists 要求), 系统源版本 $CMAKE_VER"; exit 1; \
    fi

# 全阶段统一用系统源 clang: CC/CXX 环境变量被 Qt configure / CMake(首次 configure) 自动识别;
# 下方 ./configure 与语言库循环另外显式传参, 三重保险。
ENV CC=/usr/bin/clang \
    CXX=/usr/bin/clang++

# ---- Qt 6.8.6 源码 (单独一层, 改应用代码不会重新下载/重编 Qt) ----
RUN set -eux; \
    mkdir -p /src /build/qt; \
    curl -fL --retry 3 --retry-delay 5 -o /tmp/qt.tar.xz "$QT_URL"; \
    tar -xJf /tmp/qt.tar.xz -C /src; \
    test -f /src/qt-everywhere-src-6.8.6/configure

# ---- 编译并安装 Qt (qtbase + qtsvg, 安装到 /opt/qt6) ----
RUN set -eux; \
    cd /build/qt; \
    /src/qt-everywhere-src-6.8.6/configure \
        -prefix /opt/qt6 \
        -release -shared -opensource -confirm-license \
        -submodules qtbase,qtsvg \
        -nomake examples -nomake tests \
        -cmake-generator Ninja \
        -no-widgets -no-opengl -no-dbus -no-glib -no-icu -no-feature-sql \
        -no-feature-xcb -no-feature-xlib -no-feature-xkbcommon \
        -no-feature-vnc -no-feature-linuxfb -no-feature-kms -no-feature-vulkan \
        -fontconfig -system-freetype \
        -qt-zlib -qt-libpng -qt-libjpeg -qt-pcre -qt-harfbuzz \
        -- -DCMAKE_BUILD_TYPE=Release \
           -DCMAKE_C_COMPILER=/usr/bin/clang \
           -DCMAKE_CXX_COMPILER=/usr/bin/clang++; \
    cmake --build . --parallel ${JOBS:-$(nproc)}; \
    cmake --install .; \
    test -f /opt/qt6/plugins/platforms/libqoffscreen.so; \
    test -f /opt/qt6/plugins/imageformats/libqjpeg.so

# ---- Verovio 6.5.0 源码: 构建期从上游下载 tag zip (可 --build-arg VEROVIO_URL=<内网镜像>) ----
# 依赖全部在 external/ 树内, 无子模块。
ARG VEROVIO_URL=https://codeload.github.com/rism-digital/verovio/zip/refs/tags/version-6.5.0
RUN set -eux; \
    curl -fL --retry 3 --retry-delay 5 -o /tmp/verovio.zip "$VEROVIO_URL"; \
    unzip -q /tmp/verovio.zip -d /src; \
    test -d /src/verovio-version-6.5.0/src
# ---- 备选: 离线模式, 普通 COPY 构建上下文内的 verovio-version-6.5.0 目录 ----
# (verovio 目录与 mxl2jpg 同级; 解开下两行注释并注掉上面下载)
# COPY verovio-version-6.5.0 /src/verovio-version-6.5.0
# RUN test -d /src/verovio-version-6.5.0/src

# ---- 应用源码 (放在 Qt 之后 COPY, 最大化构建缓存) ----
# 字体直接用上层 fonts/ (Bravura.otf/.json + NotoSansCJKsc-Regular.otf,
# 与 Windows/macOS 构建共用同一份, 不另建目录)。
COPY mxl2jpg/CMakeLists.txt mxl2jpg/configure mxl2jpg/configure.cmake mxl2jpg/README.md /src/mxl2jpg/
COPY mxl2jpg/src     /src/mxl2jpg/src
COPY mxl2jpg/patches /src/mxl2jpg/patches
# tools/ 只送构建必需的补丁应用脚本 (CMakeLists configure 时调用), 其余测试脚本不进镜像
COPY mxl2jpg/tools/apply-verovio-patches.cmake /src/mxl2jpg/tools/apply-verovio-patches.cmake
COPY mxl2jpg/fonts   /src/fonts

# ---- 标准流程 configure -> make -> make install (与 win/mac 同一套) ----
# Verovio 补丁由 configure.cmake 调 tools/apply-verovio-patches.cmake 幂等应用。
# 激进优化参数经 CFLAGS/CXXFLAGS/LDFLAGS 透传 (configure -> CMAKE_*_FLAGS),
# 覆盖 Verovio 两库/主程序/默认语言库; Qt 不受影响(已先编完)。
RUN set -eux; \
    cd /src/mxl2jpg; \
    CFLAGS="${OPT_FLAGS}" CXXFLAGS="${OPT_FLAGS}" LDFLAGS="${OPT_FLAGS}" \
    sh ./configure \
        --with-qt=/opt/qt6 \
        --cc=/usr/bin/clang \
        --cxx=/usr/bin/clang++ \
        --lang="${MXL2JPG_LANG}" \
        --verovio=/src/verovio-version-6.5.0 \
        --bravura-dir=/src/fonts \
        --cjk-font=/src/fonts/NotoSansCJKsc-Regular.otf \
        --prefix=/opt/mxl2jpg \
        --jobs="${JOBS:-$(nproc)}"; \
    make; \
    make install; \
    test -f /opt/mxl2jpg/mxl2jpg; \
    test -f /opt/mxl2jpg/libverovio.so; \
    test -f /opt/mxl2jpg/libverovio_deps.so; \
    test -f /opt/mxl2jpg/libmxl2jpg_lang.so

# ---- Qt 运行库 + 必需插件部署到 exe 旁 (对应 win 的 windeployqt / mac 的 macdeployqt) ----
# offscreen 平台插件: 无 X11/Wayland 的容器里渲染; qjpeg: JPG 编码 (PNG 内置)。
RUN set -eux; \
    cd /opt/mxl2jpg; \
    for L in Core Gui Concurrent Xml Svg; do \
        cp -L "/opt/qt6/lib/libQt6${L}.so.6" .; \
    done; \
    mkdir -p platforms imageformats; \
    cp -L /opt/qt6/plugins/platforms/libqoffscreen.so   platforms/; \
    cp -L /opt/qt6/plugins/imageformats/libqjpeg.so     imageformats/

# ---- 三种语言库全部单独编出 (纯 C ABI, 不依赖 Qt/Verovio, 秒级) ----
# 默认语言已在 exe 旁; 换语言 = 用 lang/<id>/libmxl2jpg_lang.so 覆盖 exe 旁那一个。
RUN set -eux; \
    cd /src/mxl2jpg; \
    for L in zh_CN zh_TW en_US; do \
        cmake -S src/lang -B "/build/lang-$L" -G Ninja \
            -DCMAKE_BUILD_TYPE=Release "-DMXL2JPG_LANG=$L" \
            -DCMAKE_C_COMPILER=/usr/bin/clang \
            -DCMAKE_CXX_COMPILER=/usr/bin/clang++ \
            "-DCMAKE_C_FLAGS=${OPT_FLAGS}" \
            "-DCMAKE_CXX_FLAGS=${OPT_FLAGS}" \
            "-DCMAKE_SHARED_LINKER_FLAGS=${OPT_FLAGS}"; \
        cmake --build "/build/lang-$L" --parallel ${JOBS:-$(nproc)}; \
        mkdir -p "/opt/mxl2jpg/lang/$L"; \
        cp "/build/lang-$L/libmxl2jpg_lang.so" "/opt/mxl2jpg/lang/$L/"; \
    done

# ============================ 阶段 2: 成品 ==================================
# 干净的基础镜像, 只带运行期依赖, 不含编译器/源码/Qt 安装树。
FROM ${BASE_IMAGE}

LABEL org.opencontainers.image.title="mxl2jpg" \
      org.opencontainers.image.description="MusicXML -> B/W JPG/PNG + vector PDF/SVG (Verovio 6.5.0 + Qt 6.8.6, headless)" \
      org.opencontainers.image.version="1.0.0"

RUN set -eux; \
    if command -v dnf >/dev/null 2>&1; then PM=dnf; else PM=yum; fi; \
    $PM -y --setopt=install_weak_deps=False install fontconfig freetype libstdc++ libatomic; \
    $PM clean all

COPY --from=builder /opt/mxl2jpg /opt/mxl2jpg
COPY mxl2jpg/docker/entrypoint.sh /usr/local/bin/mxl2jpg

ENV QT_QPA_PLATFORM=offscreen \
    LD_LIBRARY_PATH=/opt/mxl2jpg

RUN chmod +x /usr/local/bin/mxl2jpg

WORKDIR /data
ENTRYPOINT ["/usr/local/bin/mxl2jpg"]
CMD ["--help"]