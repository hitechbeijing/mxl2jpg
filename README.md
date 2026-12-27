# mxl2jpg

**[English](README.en.md)**

把 **MusicXML 乐谱**转换成**黑白 JPG / PNG**（另支持位图 PDF 与矢量 SVG）的纯命令行工具。
C++20 / Qt 6 / [Verovio 6.5.0](https://github.com/rism-digital/verovio) 排版引擎，
支持 **Windows / macOS / Linux**。

## 解决的问题

AI 时代，大模型已经可以按需求生成 **MusicXML 与 MIDI**，但那只是机器可读的数据——
**它无法直接生成供人类阅读的五线谱**。mxl2jpg 正是为补上这最后一公里：
给 AI 大模型（以及任何自动化流程）提供一个可靠的命令行工具，一条命令即可把
MusicXML 渲染成出版级排版、供人直接阅读演奏的五线谱图片 / PDF。

适用于各类音乐人士：

- **作曲** —— 快速预览 AI 辅助创作 / 自动生成的作品；
- **演奏** —— 随时拿到清晰可排练的器乐谱；
- **主唱** —— 获取带歌词的声乐谱；
- **音乐教师** —— 批量制作教材、讲义与作业谱。

## 功能特性

- **输入**：`.mxl`（压缩 MusicXML）与 `.xml` / `.musicxml`（未压缩），可一次处理多个文件；
  自动解包 `.mxl` 提取根文档，源版面 / 显式分页 / 页眉信息不丢失；UTF-8 BOM 自动识别。
- **输出**（`--format`，逗号分隔，默认 `jpg,png`）：
  - `jpg` —— 纯黑白两色灰度 JPEG（有损）
  - `png` —— 1bit 黑白 PNG（无损）
  - `pdf` —— 位图黑白 PDF（多页合一，内嵌位图与 JPG 逐像素一致，真实 DPI = `--dpi`）
  - `svg` —— 矢量 SVG（已展平嵌套 `<svg>`，浏览器与 QtSvg 等通用渲染器可直接打开）
  - `all` —— 四者全出
- **分辨率**：`--dpi` 100~1200，默认 300。
- **分页**：默认一切按 XML —— 源文件有显式分页标记（`<print new-page="yes">`）时尊重作者分页；
  无分页标记则强制单页（自动扩版面 / 缩排版收进一页）。`--breaks auto/line/smart` 可显式交给
  Verovio 自动分页；`--pages 1,3-5` 只转换指定页。
- **版面自适应**：未指定纸张时从源声明尺寸（无声明 A4）起步，内容放不下自动换更大标准规格
  （A4~A0 含横版）；仍放不下则缩小排版，跌破 50% 默认拒绝（`--force` 可强制，下限 10%）。
- **逐页等高行槽重排**：显式分页谱每页行距一致、铺满整页；有标题的页顶部留白，无标题的页从内容顶起排。
  `--no-reflow` 可关闭。
- **字体**：乐谱字体固定为自带 **Bravura**（SMuFL 标准）；文本 / 歌词默认
  **Noto Sans CJK SC**，`--text-font` 可更换。
- **界面语言**：简体中文 / 繁體中文 / English 三种，文案在独立语言动态库里，
  **替换一个文件即可换语言**，主程序无需重编（见下文）。
- **并行渲染**：排版串行、光栅化 / 编码并行（`--threads`），并按内存自动限流。
- 参数不全或不合法时报错并打印帮助，退出码 2，不会执行转换。

## 使用方法

```bat
mxl2jpg 乐谱.mxl -o D:\out                    :: 300dpi, 输出 乐谱.jpg + 乐谱.png
mxl2jpg 乐谱.mxl -o D:\out --dpi 600          :: 600dpi
mxl2jpg a.mxl b.musicxml -o D:\out            :: 多文件
mxl2jpg 乐谱.mxl -o D:\out --pages 2          :: 只转第 2 页
mxl2jpg 乐谱.mxl -o D:\out --pages 1,3-5      :: 只转第 1、3、4、5 页
mxl2jpg 乐谱.mxl -o D:\out --format pdf       :: 只出位图 PDF
mxl2jpg 乐谱.mxl -o D:\out --format jpg,pdf   :: JPEG + PDF
mxl2jpg 乐谱.mxl -o D:\out --format svg       :: 只出矢量 SVG
mxl2jpg 乐谱.mxl -o D:\out --format all       :: jpg + png + pdf + svg 全出
mxl2jpg 乐谱.mxl -o D:\out --no-mono          :: 保留灰度反锯齿(不二值化)
mxl2jpg 乐谱.mxl -o D:\out --threshold 100    :: 调整二值化阈值
```

（Windows 下为 `mxl2jpg.exe`；macOS / Linux 下为 `./mxl2jpg`。）

| 选项 | 默认 | 说明 |
|------|------|------|
| `--dpi <n>` | 300 | 输出分辨率，100~1200 |
| `-o, --output <目录>` | **必填** | 输出目录 |
| `--quality <n>` | 95 | JPEG 质量（0~100） |
| `--threshold <n>` | 128 | 二值化阈值（0~255，越小越“黑”） |
| `--paper <规格>` | auto | `auto`/`a4`/`a3`/`a2`/`a1`/`a0`；auto=按内容自动选能放下的最小标准规格（含横版，最大 A0）；指定后固定竖版，放不下自动缩排 |
| `--force` | 关 | 缩排跌破 50% 时不再拒绝（技术下限 10%）；“字体过小”警告必输出 |
| `--page-width/--page-height <n>` | 源声明或 A4 | 页面尺寸（0.1mm；100~12000），手动指定后固定不变 |
| `--text-font <文件>` | 自动查找 | 文本/歌词字体（默认 NotoSansCJKsc；旧名 `--cjk-font` 仍可用） |
| `--pages <选择>` | 全部 | 只转指定页：`3` / `1-4` / `1,3,5-7` |
| `--format <列表>` | jpg,png | `jpg` / `png` / `pdf` / `svg` / `all`，逗号分隔 |
| `--no-mono` | — | 关闭二值化，保留灰度反锯齿 |
| `--threads <n>` | 0（自动） | 并行光栅化线程数；0=按 CPU 核数（封顶 8），1=串行；按内存自动限流 |
| `--breaks <模式>` | 按 XML | `auto`/`encoded`/`line`/`none`/`smart`；默认有分页标记按其分页，无标记不换页 |
| `--no-reflow` | 关 | 不做等高行槽重排，保留 Verovio 原生行距 |
| `--page-number <模式>` | none | 页码：`none`/`header`/`footer`/`both`（页眉右上 / 页脚居中） |

**输出命名**：多页输出 `<名>-p01.jpg/.png`、`<名>-p02.jpg/.png`…（页号零填充）；
单页输出 `<名>.jpg/.png`。PDF 始终为单个 `<名>.pdf`（多页容器）；SVG 每页一个 `<名>-pNN.svg`。

## 编译（三平台）

统一流程：**configure → make → make install**（Windows 用 `configure.bat` + `cmake --build/--install`）。

### 准备：源码目录布局

Verovio 源码**不在本仓库内**，默认取本仓库上级目录的 `verovio-version-6.5.0/`
（可用 `--verovio=DIR` 指向任意位置）。先下载
[Verovio version-6.5.0 源码 zip](https://github.com/rism-digital/verovio/archive/refs/tags/version-6.5.0.zip)
解压，与本仓库并排放置：

```
workdir/
├─ mxl2jpg/                  ← 本仓库 (git clone https://github.com/hitechbeijing/mxl2jpg.git)
└─ verovio-version-6.5.0/    ← Verovio 源码 (上游 version-6.5.0 tag, 无需子模块)
```

字体已随仓库提供（`fonts/` 下 Bravura.otf/.json + NotoSansCJKsc-Regular.otf），
编译时传 `--bravura-dir=fonts --cjk-font=fonts/NotoSansCJKsc-Regular.otf` 即可。
对 Verovio 的 bug 修复以补丁存放在 `patches/`，configure 时**自动幂等应用**，源码树保持上游原版。

通用依赖：**CMake ≥ 3.21**、**LLVM/Clang（自带完整 C++20 标准库）**、
**Qt 6**（Core / Gui / Concurrent / Xml / Svg）、Ninja（推荐）。

> **macOS / Linux 必须用 LLVM/Clang 编译**：系统自带编译器不支持完整 C++20
> （Apple Clang 缺 `<format>` 等库特性；发行版 GCC 的 libstdc++ 同样可能过旧），
> 本工程用到 `<format>` 等 C++20 特性，请用 **LLVM 17+ 的 clang + libc++**。
> Windows 例外：MSVC（VS2022+）自带完整 C++20，直接用。

### Windows

依赖：Visual Studio 2022+（MSVC，已验证 VS2026）、Qt 6 官方安装包（msvc 版，已验证 6.8 / 6.12）、
CMake、Ninja。中文系统无需手动设代码页，工程已带 `/utf-8`。

```bat
cd mxl2jpg
configure.bat --with-qt=C:\Qt\6.8.6\msvc2022_64 --bravura-dir=fonts --cjk-font=fonts\NotoSansCJKsc-Regular.otf --lang=zh_CN
cmake --build build --parallel
cmake --install build --prefix C:\mxl2jpg
```

构建后 `build\` 目录即**自包含可运行**：Qt 运行库 / 插件、VC++ 运行库、Verovio 两个 DLL
（`verovio.dll` + `verovio_deps.dll`，裁剪后拆分以避开 Windows 65535 导出符号上限）、
`data\` 资源与 `fonts\` 字体均已自动部署到 exe 旁，目标机器无需安装任何依赖。
兼容 Windows 10 1809 及以上。

### macOS

依赖：**LLVM/Clang 17+（含 libc++）**、Qt 6、CMake、Ninja、Xcode SDK（Command Line Tools 提供）。
系统自带 Apple Clang **不支持完整 C++20（缺 `<format>` 等）**，不能用；Qt 也建议用同一套
LLVM 工具链从源码编译，保证全链 libc++ ABI 一致。

```sh
# 1. 获取 LLVM (Homebrew 或官方 release 预编译包)
brew install llvm ninja cmake        # 或解压 LLVM-*-macOS-ARM64.tar.xz 到任意目录
LLVM=/opt/homebrew/opt/llvm          # 官方包则指向解压目录

# 2. configure: 编译器与 libc++ 显式指定
cd mxl2jpg
./configure --with-qt=/path/to/qt --bravura-dir=fonts \
            --cjk-font=fonts/NotoSansCJKsc-Regular.otf \
            --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
            --cmake-args="-DCMAKE_EXE_LINKER_FLAGS='-L$LLVM/lib -lc++ -lc++abi'" \
            --lang=zh_CN --osx-arch=arm64 --osx-min=12.0
make -j8
make install        # 平铺安装到 --prefix (默认 /usr/local)
```

- `--osx-arch=arm64|x86_64`（可交叉）、`--osx-min=` 部署目标、`--sdk=` 指定 SDK。
- Qt 插件（offscreen / cocoa / qjpeg）构建时自动部署到可执行文件旁；
  Qt 框架本体用 `macdeployqt` 部署（或保证 Qt 库在运行机可见）。
- 若目标机系统 libc++ 过旧，随包带上 LLVM 的 `libc++.1.dylib` / `libc++abi.1.dylib`
  （放到可执行文件旁或 `lib/`）。

### Linux

依赖：**LLVM/Clang 17+（含 libc++）**、Qt 6、CMake、Ninja。
发行版自带的 GCC/libstdc++ 往往缺 `<format>` 等 C++20 库特性，**统一用 LLVM/Clang + libc++**，
Qt 建议用同一工具链从源码编译，保证全链 ABI 一致。

**方式一：Docker（推荐，工具链全自动）**。提供两个 Dockerfile：

| 文件 | 工具链 | 适用 |
|---|---|---|
| `docker/Dockerfile.multi` | 源码编译 LLVM 23（clang + libc++）+ Qt 6.8.6，多阶段可拆分镜像 | 全链 libc++，不依赖系统 libstdc++ 版本（推荐） |
| `docker/Dockerfile` | 系统源 Clang 17 + libstdc++，Qt 源码编译 | 构建快，要求系统 libstdc++ 够新（GCC 13+ 运行时） |

LLVM / Qt / Verovio 源码均在**构建期自动下载**（`--build-arg LLVM_URL/QT_URL/VEROVIO_URL`
可指向内网镜像；离线环境可解开 Dockerfile 内注释的 COPY 行改用本地包）。
构建上下文 = **本仓库的上级目录**（Dockerfile 内路径以 `mxl2jpg/` 开头）：

```sh
cd ..    # mxl2jpg 的上级目录
docker build -f mxl2jpg/docker/Dockerfile.multi -t mxl2jpg:1.0.0 .
# 或系统源工具链版:
# docker build -f mxl2jpg/docker/Dockerfile -t mxl2jpg:1.0.0 .

docker run --rm -v "$PWD":/data mxl2jpg:1.0.0 /data/score.mxl -o /data
```

常用构建参数：`--build-arg MXL2JPG_LANG=zh_CN|zh_TW|en_US`、`--build-arg JOBS=8`、
`--build-arg BASE_IMAGE=<其它基础镜像>`（可换任意 RPM 系镜像）。
成品镜像为干净基础镜像 + 自包含
`/opt/mxl2jpg`（Qt 运行库 / 插件 / libc++ / 字体全部随包），不含任何编译工具。

`Dockerfile.multi` 还支持把工具链单独打镜像复用（LLVM 全量编译约 1 小时，只做一次）：

```sh
docker build --target clang-builder -t mxl2jpg-clang:23.1.1 -f mxl2jpg/docker/Dockerfile.multi .
docker build --target qt-builder --build-arg CLANG_IMAGE=mxl2jpg-clang:23.1.1 \
    -t mxl2jpg-qt:6.8.6 -f mxl2jpg/docker/Dockerfile.multi .
docker build --build-arg CLANG_IMAGE=mxl2jpg-clang:23.1.1 --build-arg QT_IMAGE=mxl2jpg-qt:6.8.6 \
    -t mxl2jpg:1.0.0 -f mxl2jpg/docker/Dockerfile.multi .
```

**方式二：本机原生编译**（LLVM/Clang + libc++）：

```sh
# 1. 获取 LLVM: 发行版包 (如 apt install clang-17 libc++-17-dev libc++abi-17-dev)
#    或官方 release 预编译包 / 源码编译 (同 Dockerfile.multi 的 clang-builder 阶段)
LLVM=/usr/lib/llvm-17                # 按实际安装路径

# 2. configure: 显式指定 clang + libc++
cd mxl2jpg
./configure --with-qt=/path/to/qt --bravura-dir=fonts \
            --cjk-font=fonts/NotoSansCJKsc-Regular.otf \
            --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
            --cmake-args="-DCMAKE_CXX_FLAGS='-stdlib=libc++' -DCMAKE_EXE_LINKER_FLAGS='-stdlib=libc++ -lc++abi'" \
            --lang=zh_CN
make -j8
make install        # 平铺安装到 --prefix
make package        # 自包含 tar.gz (staging 安装 + 压缩)
```

运行需 Qt6 运行库与 libc++ 可见（随包部署到可执行文件旁，或系统安装）；
Qt 若是用 libstdc++ 编的（如发行版包），混用两种 C++ 标准库有 ABI 风险，建议用同一 LLVM 工具链源码编 Qt。

### configure 常用选项

`./configure --help` / `configure.bat --help` 查看全部：

| 选项 | 说明 |
|---|---|
| `--with-qt=DIR` | Qt 安装前缀（含 lib/cmake/Qt6） |
| `--prefix=DIR` | make install 的安装前缀 |
| `--cc=` / `--cxx=` | C / C++ 编译器 |
| `--ninja=EXE` / `--cmake=EXE` / `--generator=NAME` | 构建工具与生成器 |
| `--lang=zh_CN\|zh_TW\|en_US` | 随包语言（只编一种，默认 zh_CN） |
| `--verovio=DIR` | Verovio 源码目录（默认 ../verovio-version-6.5.0） |
| `--bravura-dir=DIR` / `--cjk-font=FILE` | 随包字体来源 |
| `--sdk=` / `--osx-arch=` / `--osx-min=` | macOS SDK / 架构 / 部署目标 |
| `--build-dir=DIR` / `--build-type=` / `--jobs=N` | 构建目录 / Release\|Debug / 默认并行度 |
| `--cmake-args="..."` | 透传原生 CMake 参数 |

环境变量 `CFLAGS` / `CXXFLAGS` / `LDFLAGS` 也会传入。本次 configure 参数记录在
`build/configure.args.txt` 便于复现。

## 界面语言（运行时替换，无需重编）

帮助 / 错误 / 警告 / 日志文案全部在**语言动态库**里，程序启动时从可执行文件旁加载：

| 平台 | 文件名 |
|---|---|
| Windows | `mxl2jpg_lang.dll` |
| macOS | `libmxl2jpg_lang.dylib` |
| Linux | `libmxl2jpg_lang.so` |

支持 `zh_CN`（简体中文）、`zh_TW`（繁體中文）、`en_US`（English）。
**换语言 = 用另一种语言编出的同名文件替换这一个文件**。语言库缺失 / 损坏时自动回退
内置简体中文兜底表，不会崩。Docker 镜像内三种语言库都已编好（`/opt/mxl2jpg/lang/<id>/`）。

单独编译其它语言（独立工程，不依赖 Qt / Verovio，只需 CMake + C++ 编译器）：

```sh
cmake -S src/lang -B build-lang-en_US -DMXL2JPG_LANG=en_US
cmake --build build-lang-en_US --config Release
# 产物复制替换安装目录里的同名语言库文件即可
```

文案键清单在 `src/lang/keys.h`，三语文件 `src/lang/{zh_CN,zh_TW,en_US}.h` 逐键对应；
增删文案后运行 `node tools/gen-lang-tables.mjs` 重新生成 `lang.def` 与内置兜底表。

## Verovio 本地补丁

对 Verovio 的 bug 修复不直接改源码，全部以补丁存放在 `patches/`，configure 时自动应用：

| 补丁 | 修复内容 |
|---|---|
| `0001-svg-empty-glyph-outline.patch` | 空格等无轮廓字形不再产生 `<path d=""/>`（QtSvg 报 Invalid path data） |
| `0002-musicxml-credit-title.patch` | credit-words 字号补 pt 后缀；缺 default-y 时按 valign 判定页眉/页脚（标题丢失）；首页页脚 func=first |

应用脚本 `tools/apply-verovio-patches.cmake` 纯 CMake 实现，三平台通用，不依赖 git/patch/python，
幂等（已应用则跳过）；`-DMXL2JPG_APPLY_VEROVIO_PATCHES=OFF` 可关。
手动运行有各平台薄包装：Windows `tools\apply-verovio-patches.ps1`、macOS/Linux `tools/apply-verovio-patches.sh`
（均支持指定 Verovio 目录与 `--reverse`/`-Reverse` 撤销）；或直接
`cmake -DVEROVIO_ROOT=<目录> -DREVERSE=ON -P tools/apply-verovio-patches.cmake` 撤销恢复上游原样。
升级 Verovio 时若补丁冲突，脚本会明确报错，对照补丁头部说明把修复重做到新版代码上即可。