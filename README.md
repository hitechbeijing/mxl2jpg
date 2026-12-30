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
  （A4~A0 含横版）；仍放不下则缩小排版，跌破提醒阈值（默认 50%，配置文件可改）
  默认拒绝（`--force` 可强制；缩放下限 10% 为硬限制，不可配置）。
- **逐页等高行槽重排**：显式分页谱每页行距一致、铺满整页；有标题的页顶部留白，无标题的页从内容顶起排。
  `--no-reflow` 可关闭。
- **字体**：乐谱字体固定为自带 **Bravura**（SMuFL 标准）；文本 / 歌词默认
  **Noto Sans CJK SC**，可在 conf/mxl2jpg.conf 的 text-font 更换。
- **界面语言**：简体中文 / 繁體中文 / English 三种；**改 conf/mxl2jpg.conf 的 language 即换**。
- **运行时配置**：复制安装目录 `conf/` 下的 `mxl2jpg.conf.default` 为 `mxl2jpg.conf`
  即可改语言/字体/默认参数/版面默认值等；Docker 可用环境变量覆盖。
- **并行渲染**：排版串行、光栅化 / 编码并行（`--threads`），并按内存自动限流。
- 参数不全或不合法时报错并打印帮助，退出码 2，不会执行转换。

## 性能基准（Benchmark）

以下数据供选参参考，在 **AMD Ryzen 9 5950X（16 核 32 线程，AVX2）· 64GB RAM · Windows**
上测得：输入一段 2 页声乐谱（Dichterliebe，`--format jpg`），每组配置跑 3 次取中位数（毫秒）。

> **结论先行**：常规 A4/A3 输出由「固定开销（启动 + 排版，约 620ms）」主导，100~300 dpi 耗时
> 几乎不变；只有纸面大（A2/A1）或 dpi 高（≥600）时光栅化才占大头。多线程对 2 页小文件收益有限
> （2 线程即饱和），SIMD 档位差异 <6%。日常默认 300 dpi + auto 足够，只有批量输出 A1/A2 大版面
> 时才需关注 dpi 与线程数。

### DPI × 纸面

![DPI 对耗时的影响](docs/benchmark/dpi.png)

| dpi | A4 | A3 | A2 | A1 |
|---|---|---|---|---|
| 100 | 639 | 663 | 722 | 852 |
| 150 | 709 | 672 | 752 | 882 |
| 300 | 708 | 766 | 909 | 1181 |
| 600 | 875 | 1088 | 1488 | 2290 |
| 1200 | 1446 | 2222 | 3826 | 6755 |

同 dpi 下耗时 ≈ 纸面面积比（A4 : A3 : A2 : A1 = 1 : 2 : 4 : 8）。

### 线程数 × 纸面（--dpi 600）

![线程数对耗时的影响](docs/benchmark/threads.png)

| threads | A4 | A3 | A2 | A1 |
|---|---|---|---|---|
| 1 | 1020 | 1408 | 2100 | 3529 |
| 2 | 832 | 1064 | 1478 | 2322 |
| 4 | 852 | 1047 | 1492 | 2310 |
| 8 | 826 | 1040 | 1511 | 2346 |
| 16 | 836 | 1107 | 1499 | 2401 |
| 32 | 845 | 1065 | 1501 | 2303 |
| auto | 853 | 1047 | 1508 | 2340 |

2 页任务只有 2 页可并行，因此 **2 线程即饱和**；但纸面越大，单线程 → 2 线程的加速越明显
（A4 省 19%，A1 省 34%）。

### SIMD 档位 × 纸面（--dpi 600）

![SIMD 对耗时的影响](docs/benchmark/simd.png)

| simd | A4 | A3 | A2 | A1 |
|---|---|---|---|---|
| scalar | 872 | 1124 | 1576 | 2471 |
| AVX2 | 875 | 1074 | 1536 | 2322 |
| AVX-512 | 901 | 1081 | 1529 | 2297 |
| auto | 858 | 1067 | 1498 | 2324 |

> AVX-512 在测试机不支持，选择后自动回退到 AVX2。scalar / AVX2 / auto 差异 <6%，小文件下
> 几乎无感；更多页、更大版面的批量场景中 SIMD 收益才更明显。

## 运行环境

| 平台 | 最低版本 | 说明 |
|---|---|---|
| Windows | **Windows 10 x64 1809**（build 17763） | 含 Windows 11 / Windows Server 2019 及以上，x64 |
| macOS | **macOS 12 Monterey** 及以上 | 64 位 Mac |
| Linux | **RHEL 8 / 9** | Red Hat Enterprise Linux 8、9 及兼容发行版（Rocky / AlmaLinux 等）；其它发行版建议直接用 Docker 镜像 |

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
| `--force` | 关 | 缩排跌破提醒阈值（默认 50%，conf 可改）时不再拒绝（硬下限 10%）；“字体过小”警告必输出 |
| `--page-width/--page-height <n>` | 源声明或 A4 | 页面尺寸（0.1mm；100~12000），手动指定后固定不变 |
| `--pages <选择>` | 全部 | 只转指定页：`3` / `1-4` / `1,3,5-7` |
| `--format <列表>` | jpg,png | `jpg` / `png` / `pdf` / `svg` / `all`，逗号分隔 |
| `--no-mono` | — | 关闭二值化，保留灰度反锯齿 |
| `--threads <n>` | 0（自动） | 并行光栅化线程数；0=按 CPU 核数（自适应，上限 256），1=串行；按内存自动限流（预算默认约 60% 物理内存） |
| `--simd <mode>` | auto | SIMD 像素核加速档：`auto`/`scalar`/`avx2`/`avx512`；auto=运行时按 CPU 自动选最高，显式指定而本机不支持时警告并自动回退（同一二进制可跨新老机器部署；高性能服务器可显式 `avx512`）。也可在配置文件 `simd` 或环境变量 `MXL2JPG_SIMD` 设置。大页（输出 ≥16MB）自动改用非临时写直写 DRAM（跳过缓存读改写，DDR5 服务器友好），小页输出留在缓存供编码器命中 |
| `--breaks <模式>` | 按 XML | `auto`/`encoded`/`line`/`none`/`smart`；默认有分页标记按其分页，无标记不换页 |
| `--no-reflow` | 关 | 不做等高行槽重排，保留 Verovio 原生行距 |
| `--page-number <模式>` | none | 页码：`none`/`header`/`footer`/`both`（页眉右上 / 页脚居中） |

**输出命名**：多页输出 `<名>-p01.jpg/.png`、`<名>-p02.jpg/.png`…（页号零填充）；
单页输出 `<名>.jpg/.png`。PDF 始终为单个 `<名>.pdf`（多页容器）；SVG 每页一个 `<名>-pNN.svg`。

## Docker 版使用

```sh
docker compose run --rm mxl2jpg score.mxl -o /data --format jpg --dpi 300
```

服务名后面就是 mxl2jpg 的参数，与本机用法完全一致，随意替换。

## 高并发部署建议（服务器 / Kubernetes）

单进程内部已是**页级并行**（线程=核数、内存预算自动限流），适合"一个大谱尽快出完"。
批量任务追求**总吞吐**时，建议横向扩展：**K8s 多 Pod + 消息队列**，性能最大化。

```
生产者(API/批处理) → 消息队列(RabbitMQ/Kafka/Redis Stream/SQS)
                   → N 个 worker Pod(本镜像, 每 Pod 一次跑一个 mxl2jpg 任务)
                   → 对象存储/共享卷(产物)
```

- **一 Pod 一任务**：任务无状态、输出同名幂等，消费失败直接重回队列重试，天然适合队列驱动；
  用 KEDA/HPA 按**队列深度**扩缩 Pod 数，空闲缩到 0。
- **容器内务必显式设线程与内存限额**：自动档探测的是**宿主机**核数/内存
  （`/proc/meminfo` 不感知 cgroup 限额），Pod 设了 CPU/内存 limit 时必须用环境变量对齐，
  否则会超订抢核、甚至 OOMKill：

  ```yaml
  env:
    - { name: MXL2JPG_THREADS_CAP,          value: "4" }    # = Pod CPU limit
    - { name: MXL2JPG_RASTER_MEM_BUDGET_MB, value: "3072" } # ≈ Pod 内存 limit 的 60%
    - { name: MXL2JPG_SIMD,                 value: "auto" } # AVX512 节点池可显式 avx512
  ```

- **内存 sizing**：每页中间位图 ≈ 宽px × 高px × 4B（A4@600dpi ≈ 139MB，A0@1200dpi ≈ 8.9GB），
  内存预算至少容纳一页，Pod limit 再留编码/排版余量；高 dpi 大版面任务单独一个节点池。
- **异构节点安全**：`simd=auto` 运行时按 CPUID 自动选档（avx512 > avx2 > scalar），
  显式 `avx512` 落到不支持的节点也只警告回退不崩溃；配合 NFD 标签 + nodeSelector
  可把任务定向到 AVX512 + DDR5 的高性能节点池。
- **配置全走环境变量**（`MXL2JPG_*`），无需挂载 conf；镜像解压即用，无宿主依赖。

## 编译（三平台）

三平台同一套标准动作，统一走 CMake 命令：**configure → cmake --build → cmake --install**。

`configure`（Windows 为 `configure.bat`）背后是跨平台同一份 `configure.cmake`，负责 CMake
配置（生成 `build/` 与缓存）；之后的构建 / 安装 / 清理全部用原生 cmake 命令，三平台一致：

| 标准动作 | 命令 | 说明 |
|---|---|---|
| 配置 | `./configure ...`（Windows：`configure.bat ...`） | 生成构建目录与 CMake 缓存 |
| 构建 | `cmake --build build --parallel` | 增量编译，不清目录 |
| 安装 | `cmake --install build` | 平铺安装到 `--prefix` |
| 清理 | `cmake -E rm -rf build` | 整个构建目录删除（含 CMake 缓存）；换 Qt / 工具链后全新重建用 |
| 打包 | 见各平台小节 | Windows setup.exe / macOS pkg / Linux tar.gz；独立步骤，不依赖安装 |

另外 configure 会在仓库根目录生成一个转发到 cmake 的顶层 Makefile：**机器上有 make 时**
（nmake / mingw32-make 亦可），`make` / `make install` / `make clean` / `make package`
就是上表的等价快捷方式，并行度用 configure 的 `--jobs=N` 指定（默认全核）。
改配置请重跑 configure，勿手改生成的 Makefile。

### 准备：源码目录布局

本项目依赖 [Verovio](https://github.com/rism-digital/verovio) 排版引擎，使用其 **version-6.5.0** 版本。
Verovio 源码**不在本仓库内**，默认取本仓库上级目录的 `verovio-version-6.5.0/`
（可用 `--verovio=DIR` 指向任意位置）。下载该版本源码解压，与本仓库并排放置：

```
workdir/
├─ mxl2jpg/                  ← 本仓库 
└─ verovio-version-6.5.0/    ← Verovio 源码
```

字体随仓库提供（`fonts/` 下 NotoSansCJKsc-Regular.otf + Bravura.otf/.json），
编译时**自动随包**（默认这 2 种字体），无需传参；用户后期可在 conf 里自行更换。
mxl2jpg 根据自身的 SVG 输出、MusicXML 导入和版面展示需求，对 Verovio 做本地适配；这些定制改动以补丁存放在 `patches/`，configure 时**自动幂等应用**，便于跟随 Verovio 版本维护。

通用依赖：**CMake ≥ 3.21**、**LLVM/Clang（自带完整 C++20 标准库）**、
**Qt 6**（Core / Gui / Concurrent / Xml / Svg）、Ninja（推荐）。

> macOS / Linux 用 **LLVM 17+ clang + libc++**（需完整 C++20，如 `<format>`）；
> Windows 用 MSVC（VS2022+）。

### Windows

依赖：Visual Studio 2022+（MSVC，已验证 VS2026）、Qt 6 官方安装包（msvc 版，已验证 6.8 / 6.12）、
CMake、Ninja。中文系统无需手动设代码页，工程已带 `/utf-8`。

```bat
cd mxl2jpg
configure.bat --with-qt=C:\Qt\6.8.6\msvc2022_64
cmake --build build --parallel
cmake --install build --prefix C:\mxl2jpg
```

装了 make（nmake / mingw32-make 亦可）时可用 `make` / `make install` / `make clean` /
`make package` 等价快捷方式；无 make 时打包直接调 `..\win-app\60-make-setup.bat`
（先把环境变量 `APP_BUILD` 指向构建目录），产出单文件 setup.exe 安装器。

构建后 `build\` 目录即**自包含可运行**：Qt 运行库 / 插件、VC++ 运行库、Verovio 两个 DLL
（`verovio.dll` + `verovio_deps.dll`，裁剪后拆分以避开 Windows 65535 导出符号上限）、
`data\` 资源与 `fonts\` 字体均已自动部署到 exe 旁，目标机器无需安装任何依赖。
兼容 Windows 10 1809 及以上。

### macOS

先安装 Xcode Command Line Tools、CMake、Ninja，以及满足上方 C++20 要求的
LLVM/Clang 和 Qt 6。Qt 与应用应使用相互兼容、最好完全一致的工具链构建，
避免混用不同的运行库。

```sh
cd mxl2jpg
./configure --with-qt=/path/to/qt \
            --cc=/path/to/clang --cxx=/path/to/clang++
cmake --build build --parallel
cmake --install build --prefix /usr/local
```

裁剪版 Verovio 与项目定制补丁由 configure 自动处理。分发时使用 `macdeployqt`
部署 Qt 框架和插件，或确保目标机能找到这些 Qt 依赖；同时按实际构建方式处理
libc++ 等编译器运行库。

### Linux

依赖：**LLVM/Clang 17+（含 libc++）**、Qt 6、CMake、Ninja。
统一用 LLVM/Clang + libc++；Qt 建议用同一工具链从源码编译（ABI 一致）。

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

用法见上文 **“Docker 版使用”**。

常用构建参数：`--build-arg JOBS=8`、
`--build-arg BASE_IMAGE=<基础镜像>。
成品镜像为干净基础镜像 + 自包含
`/opt/mxl2jpg`（Qt 运行库 / 插件 / libc++ / 字体全部随包），不含任何编译工具。

`Dockerfile.multi` 还支持把工具链单独打镜像复用：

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
./configure --with-qt=/path/to/qt \
            --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
            --cmake-args="-DCMAKE_CXX_FLAGS='-stdlib=libc++' -DCMAKE_EXE_LINKER_FLAGS='-stdlib=libc++ -lc++abi'"
cmake --build build --parallel
cmake --install build                       # 平铺安装到 --prefix
# 打包自包含 tar.gz (等价 make package, 无需 make):
cmake --install build --prefix build/staging/mxl2jpg
cmake -E tar czf build/mxl2jpg-linux.tar.gz -- build/staging/mxl2jpg
```

运行需 Qt6 与 libc++ 可见（随包或系统安装）；勿与 libstdc++ 编的 Qt 混用（ABI 风险）。

### configure 常用选项

`./configure --help` / `configure.bat --help` 查看全部：

| 选项 | 说明 |
|---|---|
| `--with-qt=DIR` | Qt 安装前缀（含 lib/cmake/Qt6） |
| `--prefix=DIR` | make install 的安装前缀 |
| `--cc=` / `--cxx=` | C / C++ 编译器 |
| `--ninja=EXE` / `--cmake=EXE` / `--generator=NAME` | 构建工具与生成器 |
| `--verovio=DIR` | Verovio 源码目录（默认 ../verovio-version-6.5.0） |
| `--build-dir=DIR` / `--build-type=` / `--jobs=N` | 构建目录 / Release\|Debug / make 快捷方式的并行度（写入生成的 Makefile，默认全核） |
| `--cmake-args="..."` | 透传原生 CMake 参数 |

环境变量 `CFLAGS` / `CXXFLAGS` / `LDFLAGS` 也会传入。本次 configure 参数记录在
`build/configure.args.txt` 便于复现。

## 配置文件（conf/mxl2jpg.conf）

程序安装目录 `conf/` 下随包带一份默认配置 `mxl2jpg.conf.default`（只读勿改，默认语言
简体中文）。**要改配置：把它复制一份为同目录的 `mxl2jpg.conf` 再改**：

| 平台 | 用户配置路径 |
|---|---|
| Windows | `<安装目录>\conf\mxl2jpg.conf` |
| macOS | `/usr/local/lib/mxl2jpg/conf/mxl2jpg.conf` |
| Linux | `<安装目录>/conf/mxl2jpg.conf` |

```sh
# macOS / Linux
cp conf/mxl2jpg.conf.default conf/mxl2jpg.conf
# Windows
copy conf\mxl2jpg.conf.default conf\mxl2jpg.conf
```

里面可改**语言 / 字体 / 默认参数 / 版面默认值 / 资源限额 / 缩放提醒阈值**，键名与
含义都在文件内注释里写清。优先级：命令行显式选项 > 环境变量 > `mxl2jpg.conf` >
`mxl2jpg.conf.default` > 内置默认值。升级 / 重装只覆盖 `.default`，不动用户配置。
Docker 可用环境变量覆盖（每个键对应 `MXL2JPG_<键大写,'-'换'_'>`）。

## 界面语言

简体中文 / 繁體中文 / English 三种语言随包一次编好，**改 `conf/mxl2jpg.conf` 的
`language` 一行即可切换**（或环境变量 `MXL2JPG_LANGUAGE`），无需重编或替换文件。

## Verovio 本地补丁

以下补丁是 mxl2jpg 为满足自身渲染与谱面信息展示需求而做的 Verovio 本地定制。定制改动不直接散落在源码树中，全部以补丁存放在 `patches/`，configure 时自动应用：

| 补丁 | 本项目的适配需求与调整 |
|---|---|
| `0001-svg-empty-glyph-outline.patch` | 适配本项目的 QtSvg 解析与干净 SVG 输出：空格等无轮廓字形不生成空的 `<path d=""/>` 及无效引用，光标推进保持不变 |
| `0002-musicxml-credit-title.patch` | 按本项目的标题层级和首页谱面展示需要处理 credit-words：纯数字字号补 pt 后缀；缺 default-y 时结合 valign 选择页眉/页脚；首页页脚设置 func=first |

应用脚本 `tools/apply-verovio-patches.cmake` 纯 CMake 实现，三平台通用，不依赖 git/patch/python，
幂等（已应用则跳过）；`-DMXL2JPG_APPLY_VEROVIO_PATCHES=OFF` 可关。
手动运行有各平台薄包装：Windows `tools\apply-verovio-patches.ps1`、macOS/Linux `tools/apply-verovio-patches.sh`
（均支持指定 Verovio 目录与 `--reverse`/`-Reverse` 撤销）；或直接
`cmake -DVEROVIO_ROOT=<目录> -DREVERSE=ON -P tools/apply-verovio-patches.cmake` 撤销恢复上游原样。
升级 Verovio 时若补丁冲突，脚本会明确报错，对照补丁头部说明把这些项目定制改动重新应用到新版代码上即可。

## 许可证

mxl2jpg 本体以 **Apache License 2.0** 开源（见根目录 `LICENSE`），同时保留以闭源 / 商业许可
（代码可不同于开源版）向第三方分发及提供服务的权利。

本仓库分发时包含以下第三方组件，版权归各自权利人所有，详见 `THIRD_PARTY_NOTICES.md`：

- **Verovio 6.5.0**（排版引擎，含本地补丁）—— [LGPL-3.0](licenses/verovio/LGPL-3.0.txt)，
  许可证全文见 `licenses/verovio/`（LGPL-3.0 补充条款及所并入的 GPL-3.0 文本），上游源码与
  本地补丁位于 `patches/`；
- **Qt 6**（Core / Gui / Concurrent / Xml / Svg，动态链接）—— LGPL-3.0（Qt 公司另提供
  GPL-3.0 / 商业许可选项）；
- **Bravura**、**Noto Sans CJK SC** 字体 —— SIL Open Font License 1.1。

> 说明：Verovio 与 Qt 均为 LGPL-3.0，动态链接对 mxl2jpg 自身不构成 copyleft 传染，闭源商用
> 不受影响；但对 Verovio 的本地补丁修改版须仍按 LGPL-3.0 开源（已随本仓库公开）。