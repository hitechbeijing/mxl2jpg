# syntax=docker/dockerfile:1
# ============================================================================
# mxl2jpg —— Linux 多阶段构建
#
#   阶段 1 (builder): 基础镜像 + 系统源 Clang 17 + lld 工具链 (发行版官方适配, 免源码编译),
#                     从源码编译 Qt 6.8.6 (qtbase+qtsvg, 无头裁剪) 与
#                     Verovio 6.5.0 (裁剪) + mxl2jpg + 语言库;
#                     C++ 标准库用系统 GCC 的 libstdc++ (与运行阶段一致, 不混用 libc++),
#                     并把 Qt 运行库/插件/字体/资源部署成自包含目录 /opt/mxl2jpg
#   阶段 2 (runtime): 同一基础镜像的干净实例, 只装最少运行期依赖
#                     (fontconfig/freetype/libstdc++/libatomic), 拷入成品, 不带任何编译工具
#
# 构建 (在 mxl2jpg 目录, 上下文即 mxl2jpg, 字体用上层 fonts/):
#   docker build -f docker/Dockerfile -t mxl2jpg:1.0.0 .
#   可选: --build-arg JOBS=8
#         --build-arg QT_URL=<内网Qt源码镜像>  --build-arg VEROVIO_URL=<内网镜像>
#         --build-arg BASE_IMAGE=<自定义基础镜像>
#
# 运行:
#   docker run --rm -v "$PWD":/data mxl2jpg:1.0.0 /data/score.mxl -o /data
# ============================================================================

ARG BASE_IMAGE=cr.kylinos.cn/kylin/kylin-server-platform:v11-2503

# ============================ 阶段 1: 编译 ==================================
FROM ${BASE_IMAGE} AS builder

ARG QT_URL=https://qt.mirror.constant.com/archive/qt/6.8/6.8.6/single/qt-everywhere-opensource-src-6.8.6.tar.xz
# 工具链全部系统源安装, 版本守卫见下 (cmake >= 3.21 / GCC >= 11 / clang >= 14)。
# 应用侧(Verovio/主程序/语言库)激进优化: O3 + 本机 CPU 指令集 + 循环展开 + ThinLTO。
# 注意: -march=native 产物在更旧 CPU 上会非法指令, 跨机分发换保守档次, 如
#       --build-arg OPT_FLAGS="-O3 -march=x86-64-v2 -funroll-loops -flto=thin -fuse-ld=lld"
#       或去掉 -march。不用 -ffast-math (改变浮点语义)。
# Qt 不套用本参数 (保持 Release -O3)。
ARG OPT_FLAGS="-O3 -march=native -funroll-loops -flto=thin -fno-semantic-interposition -fuse-ld=lld"
ARG JOBS=""

# ---- 系统包: GCC(libstdc++ 头/运行库) + Clang/lld + CMake/Ninja + Qt 最小 devel ----
# gcc-c++ >= 11 (浮点 std::to_chars 需 libstdc++ 11+)。无头裁剪, 不需 X11 devel;
# 字体走系统 fontconfig/freetype, 其余第三方库用 Qt 自带。unzip 供 Verovio 解包。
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

# CC/CXX 供 Qt configure / CMake 首次 configure 自动识别; 下方另显式传参。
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
COPY mxl2jpg/CMakeLists.txt mxl2jpg/configure mxl2jpg/configure.cmake mxl2jpg/README.md mxl2jpg/mxl2jpg.conf.default /src/mxl2jpg/
COPY mxl2jpg/src     /src/mxl2jpg/src
COPY mxl2jpg/patches /src/mxl2jpg/patches
# tools/ 只送构建必需的补丁应用脚本 (CMakeLists configure 时调用), 其余测试脚本不进镜像
COPY mxl2jpg/tools/apply-verovio-patches.cmake /src/mxl2jpg/tools/apply-verovio-patches.cmake
COPY mxl2jpg/fonts   /src/fonts

# ---- 标准流程 configure -> make -> make install ----
# Verovio 补丁由 configure 幂等应用; OPT_FLAGS 经 CFLAGS/CXXFLAGS/LDFLAGS 透传,
# 只覆盖应用侧 (Qt 已先编完)。
RUN set -eux; \
    cd /src/mxl2jpg; \
    CFLAGS="${OPT_FLAGS}" CXXFLAGS="${OPT_FLAGS}" LDFLAGS="${OPT_FLAGS}" \
    sh ./configure \
        --with-qt=/opt/qt6 \
        --cc=/usr/bin/clang \
        --cxx=/usr/bin/clang++ \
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
    test -f /opt/mxl2jpg/conf/mxl2jpg.conf.default; \
    for L in zh_CN zh_TW en_US; do test -f "/opt/mxl2jpg/lang/libmxl2jpg_lang_$L.so"; done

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

# 语言库/配置模板已随 make install 装好。换语言/改默认参数:
# docker run -e MXL2JPG_LANGUAGE=en_US 等环境变量覆盖,
# 或挂载 -v /path/mxl2jpg.conf:/opt/mxl2jpg/conf/mxl2jpg.conf:ro。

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