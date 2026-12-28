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

## 示例：配合大模型，一句话拿到打印级乐谱

mxl2jpg 的典型搭档是大模型：**大模型负责“写谱”（生成 MusicXML），mxl2jpg 负责“出图”
（出版级排版 + 打印级分辨率）**。你只需用自然语言描述需求，全程不需要打开任何打谱软件
（MuseScore / Sibelius 等），不需要懂 MusicXML，也不需要记任何命令——
工具怎么用由大模型自己阅读帮助输出学会。**你只需安装 mxl2jpg 这一个软件，
剩下的一切大模型都会帮你搞定**。

下面是一次真实用法——给钢琴 6 级学生定制一份手指机能练习谱。

**你对大模型说（自然语言即可）：**

> 帮我做一份钢琴 6 级学生的练习谱，重点训练手指机能，包含高低音区。
> 每一页不超过 5 行，请按照 A4 打印排版，保持干净、整洁和可读性；
> 任何说明性文字放在谱表下方，用 JPG 图片输出。
> mxl2jpg 这个工具可以将 MusicXML 转为图片。

**大模型自动完成三件事：**

1. 按需求编写生成脚本（如 `gen_finger6.mjs`），产出 48 小节的 MusicXML：
   每行 4 小节、每页 4 行、共 3 页，XML 内写入显式分页标记，练习说明全部置于谱表下方；
2. 自行学会工具用法：阅读 mxl2jpg 的帮助输出，按需组装参数执行转换
   （本例：300dpi JPG、尊重源文件分页、页脚页码），用户全程不介入；
3. 交付成品。大模型回复（节选）：

> 完成。三页 A4 练习谱已生成并交付（JPG，300dpi，2460×3481px，可直接打印）。
>
> **谱面结构**（48 小节，每行 4 小节、每页 4 行，共 3 页，页脚带页码）：
>
> - **第 1 页 · 基础机能**：① 五指位置（右手高音区 C5–C6 / 左手低音区 C3–C4，平行两八度）
>   ② 反向音阶（右手升到高音、左手沉到低音 C2 方向）③ 双手独立与高低音区呼应（长音对跑动）
>   ④ 两个八度音阶（左手低音区扫荡至 C2）
> - **第 2 页 · 琶音与半音**：⑤ 三和弦琶音 I–IV–V–I ⑥ 七和弦分解
>   ⑦ 半音阶（先反向后同向，含完整临时记号与指法）⑧ 大位分解和弦
> - **第 3 页 · 高级机能**：⑨ 同音换指（4-3-2-1 轮转）⑩ 颤音（3-4 指到 4-5 指）
>   ⑪ 八度练习（右手高八度、左手低八度）⑫ 综合扫荡（最低 C2 → 最高 C6，全音域收尾和弦）
>
> **排版要点**：所有说明性文字（12 条练习要点、速度建议）均置于每行大谱表下方；
> 关键位置标注指法（音阶穿跨指、半音阶、琶音、换指、八度 1/5 等）；
> 等高行距、行距均匀，标题副标题居首页页眉。
>
> **文件位置**：成品 JPG `D:\Documents\finger6out\finger6-p01~p03.jpg`；
> 乐谱源文件 `finger6.musicxml`；生成脚本 `gen_finger6.mjs`
> （改内容后重跑生成脚本再转换即可）。
>
> 如需调整（如改为 2 页精简版、换调性、加大字号或增删某项练习），告诉我即可重新生成。

**它怎样帮到你：**

- **零环境负担**：你只装 mxl2jpg 本身；过程中需要的其它运行环境（如上例生成脚本
  `.mjs` 所需的 Node.js，或某些任务的 Python）由大模型**征得你同意后自动安装**，
  无需你自己安装、配置任何工具；
- **需求直达成品**：说人话 → 拿到可直接打印的五线谱图片，中间不碰任何打谱软件；
- **排版质量有保证**：Bravura 专业乐谱字体、等高行距重排、A4 真实 300dpi、页码页眉，
  这些由 mxl2jpg 确定性完成，不依赖大模型“画”出来；
- **改稿零成本**：一句“改成 2 页”“换个调”，大模型改脚本重跑，秒级重新出图；
- **同样适用于**批量教材 / 作业谱、声乐谱、排练分谱，以及任何无人值守的自动化流水线。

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

## 运行环境

| 平台 | 最低版本 | 说明 |
|---|---|---|
| Windows | **Windows 10 x64 1809**（build 17763） | 含 Windows 11 / Windows Server 2019 及以上，x64 |
| macOS | **macOS 12 Monterey** | Apple Silicon（arm64）与 Intel（x86_64） |
| Linux | **RHEL 8 / 9** | Red Hat Enterprise Linux 8、9 及兼容发行版（Rocky / AlmaLinux / 麒麟等）；其它发行版建议直接用 Docker 镜像 |

- **无需桌面环境**：渲染走 Qt offscreen，服务器 / SSH / 容器内可直接运行；
- **零依赖安装**：Qt 运行库、乐谱字体（Bravura）与中文字体（Noto Sans CJK SC）全部随包，
  目标机器解压即用，不需要装任何运行库或字体；
- 更老的系统或其它 Linux 发行版：用 Docker 镜像即可绕开宿主库版本问题（见下文）。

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

## Docker 版使用：容器外调用容器内的 mxl2jpg

镜像就是“一条现成的 mxl2jpg 命令”：ENTRYPOINT 即 mxl2jpg（自动设置 offscreen 无头渲染，
无需 X server / 显示器），容器内工作目录为 `/data`。**你不需要进入容器**——把宿主机上
放着乐谱的目录挂载进去，一条 `docker run` 跑完即走，图片直接落在宿主机目录里。

镜像构建见下文“编译 → Linux → Docker”；已有镜像（或 `docker load` 导入的离线包）直接用：

### 一次性转换（推荐）

Linux / macOS（当前目录放着 `score.mxl`）：

```sh
docker run --rm -v "$PWD":/data mxl2jpg:1.0.0 score.mxl -o /data --format jpg --dpi 300
# 跑完容器自动删除，当前目录出现 score.jpg（多页则 score-p01.jpg…）
```

Windows PowerShell：

```powershell
docker run --rm -v "${PWD}:/data" mxl2jpg:1.0.0 score.mxl -o /data --format jpg --dpi 300
```

Windows cmd：

```bat
docker run --rm -v "%cd%:/data" mxl2jpg:1.0.0 score.mxl -o /data --format jpg --dpi 300
```

要点：

- `-v 宿主机目录:/data` 把宿主机目录挂载为容器内的 `/data`（镜像默认工作目录），
  所以输入可直接写相对文件名，`-o /data` 即输出回宿主机同一目录；
- **mxl2jpg 的全部参数原样跟在镜像名后面**，与本机用法完全一致：
  `--format jpg,pdf`、`--pages 1,3-5`、`--breaks encoded`、`--page-number footer`、`--dpi 600`…；
- `--rm` 用完即删容器，不留垃圾；镜像可反复使用。

### 输入 / 输出分目录（绝对路径挂载）

```sh
docker run --rm \
  -v /home/me/scores:/in:ro \
  -v /home/me/out:/out \
  mxl2jpg:1.0.0 /in/a.mxl /in/b.musicxml -o /out --format all
```

Windows 下宿主机路径照写本地格式：`-v D:\scores:/in:ro -v D:\out:/out`。
输入目录可加 `:ro` 只读保护源文件。

### 常驻容器 + docker exec（批量 / 频繁调用）

每次起停容器有秒级开销；批量转换时可让容器常驻，反复 exec 调用：

```sh
# 启动常驻容器（覆盖 ENTRYPOINT，让它挂着不退出）
docker run -d --name mxl2jpg --entrypoint /bin/sh \
  -v /home/me/scores:/data mxl2jpg:1.0.0 -c "sleep infinity"

# 反复调用，与本机命令行完全一致
docker exec mxl2jpg mxl2jpg a.mxl -o /data --format jpg
docker exec mxl2jpg mxl2jpg b.mxl -o /data --format pdf --dpi 600

docker rm -f mxl2jpg   # 用完删除
```

### 换界面语言 / 文件权限

- 镜像内已备好三种语言库（`/opt/mxl2jpg/lang/{zh_CN,zh_TW,en_US}/`）。
  常驻容器内直接用内置库覆盖即可换语言：

  ```sh
  docker exec mxl2jpg cp /opt/mxl2jpg/lang/en_US/libmxl2jpg_lang.so /opt/mxl2jpg/libmxl2jpg_lang.so
  ```

  一次性容器则从宿主机挂载语言库文件覆盖：
  `-v /path/to/libmxl2jpg_lang.so:/opt/mxl2jpg/libmxl2jpg_lang.so:ro`。
- Linux 宿主上输出文件默认属 root；想让产物归当前用户，加 `--user "$(id -u):$(id -g)"`。

## 编译（三平台）

统一流程：**configure → make → make install**（Windows 用 `configure.bat` + `cmake --build/--install`）。

### 准备：源码目录布局

本项目依赖 [Verovio](https://github.com/rism-digital/verovio) 排版引擎，使用其 **version-6.5.0** 版本。
Verovio 源码**不在本仓库内**，默认取本仓库上级目录的 `verovio-version-6.5.0/`
（可用 `--verovio=DIR` 指向任意位置）。下载该版本源码解压，与本仓库并排放置：

```
workdir/
├─ mxl2jpg/                  ← 本仓库 
└─ verovio-version-6.5.0/    ← Verovio 源码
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

macOS 构建比 Windows / Linux 复杂：要兼容**老系统（macOS 12 Monterey 起）**和
**双架构（Intel x86_64 / Apple Silicon arm64）**，且不能用系统自带 Apple Clang
（其 libc++ 缺完整 `std::format` / 浮点 `to_chars`，本项目是 C++20）。
路线：**装 SDK → 备 LLVM 工具链 → 同一工具链编 Qt → 编应用**。
Qt 与应用必须用同一编译器、同一份 libc++，否则同进程两份 libc++ 会 ABI 冲突。

**架构建议：有条件就各架构原生编译——Intel 机器编 x86_64 版、Apple Silicon 机器编
arm64 版**，流程相同、坑最少。在 Intel 机器上交叉编 arm64 也可行（见第 3 步末尾），
但坑明显更多，是没有 Apple Silicon 机器时的备选。

以下以 clang 23.1.1 + Qt 6.8.6、**面向 macOS 12（Monterey，Qt 6.8 支持下限）编译**
为例——目标系统越老坑越多，第 2 步的 minos 坑与第 3 步的可用性标注宏都是为兼容
老系统才需要的；**若只面向 macOS 14+，这两处直接跳过**，其余步骤不变。

**第 1 步：安装 SDK。** 安装 Xcode Command Line Tools（`xcode-select --install`）
取得 MacOSX SDK，**推荐 13.x–15.x 版本**：太高不行（Qt 6.8.6 上游只验证到 SDK 15.x），
太老也不行（Qt 6.8 对 SDK 有最低版本要求）。SDK 只提供头文件与系统框架 `.tbd` 链接桩，
架构无关，是全程唯一用到的 Apple 组件。

```sh
SDK=/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk
```

**第 2 步：准备 LLVM/Clang 23.1.1（含 libc++）。** 可直接用官方预编译包解压；
想要一份 Intel / Apple Silicon 都能跑的 universal 工具链，就从源码编双架构 clang
（用 Apple clang 引导即可，约 1–2 小时）：

```sh
tar xf llvm-project-23.1.1.src.tar.xz
cmake -S llvm-project-23.1.1.src/llvm -B llvm-build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/llvm23 \
  -DCMAKE_OSX_SYSROOT=$SDK -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" \
  -DLLVM_ENABLE_PROJECTS=clang -DLLVM_ENABLE_RUNTIMES=compiler-rt \
  -DLLVM_TARGETS_TO_BUILD="X86;AArch64" -DLLVM_ENABLE_ASSERTIONS=OFF \
  -DLLVM_INCLUDE_TESTS=OFF -DCOMPILER_RT_BUILD_SANITIZERS=OFF
cmake --build llvm-build --parallel 8
cmake --install llvm-build
LLVM=$PWD/llvm23
```

两个必须处理的坑：

- **libc++ 编不成双架构**：LLVM runtimes 子构建不继承 `CMAKE_OSX_ARCHITECTURES`，
  上面的配置只编 compiler-rt。libc++/libc++abi/libunwind 取 x86_64 与 arm64 两份
  **同版本 23.1.1**（各自源码编 / 官方包）的 `lib/*.dylib`，用
  `lipo -create x86.dylib arm.dylib -output libc++.1.0.dylib` 合成 fat 放进 `$LLVM/lib/`，
  建好 `libc++.dylib → libc++.1.dylib → libc++.1.0.dylib` 符号链接（abi/unwind 同理），
  并把 libc++ 头文件拷到 `$LLVM/include/`。
- **官方 arm64 包运行库 minos=14.0（仅面向 macOS 14 以下才踩）**：官方包是在
  macOS 14 上编的，按 12.0 目标链接时链接器不给符号（`symbol(s) not found for arm64`）。
  若部署目标就是 14+，此坑不存在，跳过即可；面向 12/13 则把 arm64 切片 minos
  降到部署目标再合回：

  ```sh
  # 以 libc++.1.0.dylib 为例，libc++abi / libunwind 同样处理
  lipo -thin arm64  $LLVM/lib/libc++.1.0.dylib -output arm.dylib
  vtool -set-build-version macos 12.0 12.0 arm.dylib -o arm12.dylib
  lipo -thin x86_64 $LLVM/lib/libc++.1.0.dylib -output x86.dylib
  lipo -create x86.dylib arm12.dylib -output $LLVM/lib/libc++.1.0.dylib
  ```

  只改版本门槛元数据、非重编；这些库无 macOS 14-only 调用，安全。

**第 3 步：用同一工具链从源码编 Qt 6.8.6（qtbase + qtsvg）。**

```sh
FLAGS="-isysroot $SDK -mmacosx-version-min=12.0 -D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS"
LDFLAGS="-L$LLVM/lib -Wl,-rpath,$LLVM/lib -lc++abi -lunwind"
tar xf qt-everywhere-opensource-src-6.8.6.tar.xz
mkdir qt-build && cd qt-build
../qt-everywhere-src-6.8.6/configure \
  -prefix $PWD/../qt-6.8.6 -release -shared -framework \
  -opensource -confirm-license -submodules qtbase,qtsvg \
  -nomake examples -nomake tests -cmake-generator Ninja -- \
  -DCMAKE_C_COMPILER=$LLVM/bin/clang -DCMAKE_CXX_COMPILER=$LLVM/bin/clang++ \
  -DCMAKE_OSX_SYSROOT=$SDK -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
  -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DCMAKE_EXE_LINKER_FLAGS="$LDFLAGS" -DCMAKE_SHARED_LINKER_FLAGS="$LDFLAGS" \
  -DCMAKE_MODULE_LINKER_FLAGS="$LDFLAGS" \
  -DQT_NO_APPLE_SDK_MIN_VERSION_CHECK=ON -DQT_NO_XCODE_MIN_VERSION_CHECK=ON
cmake --build . --parallel 8
cmake --install .
cd ..
```

参数说明：

- `-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS`：libc++ 把浮点 `to_chars` 标注为
  macOS 13.3+，此宏关闭可用性标注（符号实际由随包 libc++ 提供，安全）。
  仅面向 macOS 13.3 以下需要；部署目标 14+ 可不加；
- `-lc++abi -lunwind`：arm64 的 libc++.dylib 不 reexport 这两个库，须显式链接；
- 两个 `QT_NO_*_CHECK`：Qt 官方要求较新 SDK/Xcode，SDK 13.x 需关掉检查
  （SDK 14 专属代码被条件编译排除，实测正常）。
- **Intel 上交叉编 arm64（备选，坑较多；有条件还是用 Apple Silicon 机器原生编）**：
  先按上面编好 x86_64 Qt（moc/rcc 等宿主工具必须能在本机跑），
  再换个构建目录重跑 configure，追加
  `-DCMAKE_OSX_ARCHITECTURES=arm64 -DQT_HOST_PATH=<x86_64 Qt 前缀>`，
  且 C/CXX flags 追加 `-include arm_acle.h`（clang 23 的 `<arm_neon.h>` 不再传递
  引入它，Qt 调 `__yield()` 会报隐式声明错误）。

**第 4 步：编应用并打包。**

```sh
cd mxl2jpg
./configure --with-qt=$PWD/../qt-6.8.6 --bravura-dir=fonts \
  --cjk-font=fonts/NotoSansCJKsc-Regular.otf \
  --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
  --cmake-args="-DCMAKE_CXX_FLAGS='$FLAGS' -DCMAKE_EXE_LINKER_FLAGS='$LDFLAGS'" \
  --lang=zh_CN --osx-arch=arm64 --osx-min=12.0 --sdk=$SDK
make -j8
make package
```

裁剪版 Verovio 与补丁由 configure 自动处理。`make package` 产出自包含 pkg：
Qt / libc++ / 字体等依赖闭包全部收进包内，install_name / rpath 改写为 `@loader_path`
相对路径，ad-hoc 签名（无需开发者证书 / notarization），安装到 `/usr/local`
（命令入口 `mxl2jpg`，附卸载程序），干净的 macOS 12+ 机器装上即用。
两架构各编一遍（或按上述交叉编译），分别得到 x86_64 / arm64 两个 pkg。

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

更多宿主机侧调用方式（Windows 挂载写法、输入输出分目录、常驻容器批量 exec、换语言、
文件权限）见上文 **“Docker 版使用：容器外调用容器内的 mxl2jpg”**。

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