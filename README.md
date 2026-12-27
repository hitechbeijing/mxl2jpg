# mxl2jpg

把 **MusicXML 乐谱**转成**黑白 JPG + PNG** 的纯命令行工具（C++ / Qt6 / Verovio 6.5.0）。

- 输入两种格式都支持：`.mxl`（压缩 MusicXML = zip）与 `.xml` / `.musicxml`（未压缩）。
- 输出格式由 `--format` 选择（逗号分隔，默认 `jpg,png`）：
  - `jpg` —— 灰度 JPEG（**有损压缩**，纯黑白两色，无彩色 RGB）
  - `png` —— 1bit 黑白 PNG（**无损**二值图）
  - `pdf` —— **位图**黑白 PDF（多页合为一个文件；内嵌位图与 JPG 逐像素一致，
    页面物理尺寸 = 像素数 / `--dpi`，即 PDF 里就是真实的 `--dpi`）
  - `svg` —— **矢量** SVG（已展平嵌套 svg，浏览器与 QtSvg 等通用渲染器均可直接打开）
  - `all` —— 四者全出
- 分辨率可选 **100 ~ 600 dpi**（`--dpi`，默认 300）。
- **分页**：多页乐谱自动逐页输出（`<名>-p01`、`<名>-p02`…零填充页号，排序正确）；
  可用 `--pages` 只转换指定页（如 `3` / `1-4` / `1,3,5-7`）。
- 乐谱字体：**固定为自带的 Steinberg Bravura**（SMuFL 标准字体，SIL OFL；随包 `fonts/Bravura.otf`，
  缺失时回退 Verovio data 内 Bravura.woff2，同一字型），不提供选择；
  文本/歌词字体默认 **Noto Sans CJK SC**，可用 `--text-font` 更换。
- 可一次处理多个文件。输出目录 `-o` 为**必填**；参数不全或不合法时报错并打印帮助，不会执行转换。

## 已构建产物（本机已编译验证）

```
mxl2jpg\build\
├─ mxl2jpg.exe
├─ verovio.dll  verovio_deps.dll                    (Verovio 裁剪后拆 2 个 DLL, 见下)
├─ data\            (Verovio 字体资源: Leipzig/Bravura-woff2/Tinos)
├─ fonts\           (Bravura.otf + Bravura.json + NotoSansCJKsc-Regular.otf)
├─ Qt6Core.dll Qt6Gui.dll Qt6Concurrent.dll Qt6Xml.dll Qt6Svg.dll       (Qt 运行库 + SVG 光栅化)
├─ vcruntime140.dll vcruntime140_1.dll msvcp140*.dll                     (MSVC 运行库, 免装 VC++)
├─ platforms\qwindows.dll  imageformats\qjpeg.dll
```

分发用仓库根目录 `make_installer.bat` 生成的**单文件安装程序** `mxl2jpg-1.0.0-win-x64-setup.exe`
（.NET Framework 4.8 编写，Win10/11 自带运行时；向导最后一步可勾选“加入系统环境变量 PATH”，
卸载自动移除；不打 zip 分发包）。安装时自动检测是否已安装：若已安装，向导首页提供
**修复/重新安装**（向原目录重新解包全部文件）与**卸载**两个选项；静默 `/S` 安装时若已安装
且未指定 `/D`，默认修复到原安装目录。**目标机器无需安装任何依赖**（Qt/VC 运行库/字体全部随包）。
兼容 **Windows 10 1809 及以上**（Qt 6.7 官方最低支持 Win10 1809；UCRT 在 Win10 内建，MSVC 运行库散装随包）。

## 界面语言（运行时替换，无需重新打包）

界面文案（帮助/错误/警告/日志）全部在**语言动态库**里，程序启动时从 exe 旁加载：

| 平台 | 文件名 |
|---|---|
| Windows | `mxl2jpg_lang.dll` |
| macOS | `libmxl2jpg_lang.dylib` |
| Linux | `libmxl2jpg_lang.so` |

支持三种语言（规范语言代码）：`zh_CN`（简体中文）、`zh_TW`（繁體中文・台灣）、`en_US`（English）。
**换语言 = 用另一种语言编出的同名文件替换这一个文件**，主程序无需重编/重新打包。
语言库缺失/损坏时自动回退 exe 内置的简体中文兜底表，不会崩。

- 随包默认语言在 configure 阶段指定：`./configure --lang=zh_CN|zh_TW|en_US`（默认 `zh_CN`），
  **只编指定的一种**（等价：`cmake -DMXL2JPG_LANG=...` 或 `build.ps1 -Lang zh_TW`）。
- 单独编译其它语言（独立工程，不依赖 Qt/Verovio，只需 CMake + C++ 编译器）：

```bat
cmake -S src\lang -B build-lang-zh_TW -DMXL2JPG_LANG=zh_TW
cmake --build build-lang-zh_TW --config Release
:: 产物 build-lang-zh_TW\mxl2jpg_lang.dll，复制替换安装目录里的同名文件即可
```

macOS 用 `macos-app/25-build-lang.sh zh_TW`（可交叉架构，产物自动 ad-hoc 签名）。

文案键清单在 `src/lang/keys.h`，三语文件 `src/lang/{zh_CN,zh_TW,en_US}.h` 逐键对应；
增删文案后运行 `node tools/gen-lang-tables.mjs` 重新生成 `lang.def` 与内置兜底表。

## 使用方法

```bat
mxl2jpg.exe 乐谱.mxl -o D:\out            :: 300dpi, 输出 乐谱.jpg + 乐谱.png
mxl2jpg.exe 乐谱.mxl -o D:\out --dpi 600  :: 600dpi
mxl2jpg.exe a.mxl b.musicxml -o D:\out   :: 多文件 + 指定输出目录
mxl2jpg.exe 乐谱.mxl -o D:\out --no-mono            :: 保留灰度反锯齿(不二值化)
mxl2jpg.exe 乐谱.mxl -o D:\out --threshold 100      :: 调整二值化阈值
mxl2jpg.exe 乐谱.mxl -o D:\out --pages 2            :: 只转第 2 页
mxl2jpg.exe 乐谱.mxl -o D:\out --pages 1,3-5        :: 只转第 1、3、4、5 页
mxl2jpg.exe 乐谱.mxl -o D:\out --format pdf         :: 只出位图 PDF(按 --dpi)
mxl2jpg.exe 乐谱.mxl -o D:\out --format jpg,pdf     :: 出 JPEG + PDF
mxl2jpg.exe 乐谱.mxl -o D:\out --format svg         :: 只出矢量 SVG
mxl2jpg.exe 乐谱.mxl -o D:\out --format all         :: jpg + png + pdf + svg 全出
```

| 选项 | 默认 | 说明 |
|------|------|------|
| `--dpi <n>` | 300 | 输出分辨率，范围 100~1200（超出报错并打印帮助） |
| `-o, --output <目录>` | **必填** | 输出目录（缺失时报错并打印帮助，不执行） |
| `--quality <n>` | 95 | JPEG 质量（0~100） |
| `--threshold <n>` | 128 | 二值化阈值（0~255，越小越“黑”） |
| `--paper <规格>` | auto | 版面规格：`auto`/`a4`/`a3`/`a2`/`a1`/`a0`。auto=按内容自动选能放下的最小标准规格（含横版，最大 A0）；指定后固定该规格竖版，内容放不下时自动缩小排版（跌破 50% 默认拒绝，见 `--force`） |
| `--force` | 关 | 强制转换：自动缩排需跌破 50% 时不再拒绝，允许继续往下缩（技术下限 10%）；**“字体过小”警告必输出、不可关闭，阈值固定 50% 不可修改** |
| `--page-width/--page-height <n>` | 源声明或 A4 | 页面尺寸（0.1mm；范围 100~12000）。默认取源文件声明，无声明从 A4 起步；auto 模式下内容放不下时自动换更大标准规格（最大 A0）。手动指定后固定不变 |
| `--text-font <文件>` | 自动查找 | 文本/歌词字体（默认 NotoSansCJKsc；旧名 `--cjk-font` 仍可用） |
| `--pages <选择>` | 全部 | 只转换指定页：`3` / `1-4` / `1,3,5-7`；越界页自动忽略并报错提示 |
| `--format <列表>` | jpg,png | 输出格式：`jpg` / `png` / `pdf` / `svg` / `all`，逗号分隔 |
| `--no-mono` | — | 关闭二值化，保留灰度反锯齿 |
| `--threads <n>` | 0（自动） | 并行光栅化线程数；0=按 CPU 核数（封顶 8），1=串行。另会按内存自动限流：QtSvg 中间位图需整页常驻内存（A4@600dpi 单页约 200MB），超出 2GB 预算时自动降并发 |
| `--breaks <模式>` | 按 XML | 分页符策略：`auto`/`encoded`/`line`/`none`/`smart`。**默认一切按 XML：有分页标记按其分页；无分页标记则不换页（单页）** |
| `--no-reflow` | 关 | 显式分页谱不做等高行槽重排，保留 Verovio 原生行距 |
| `--page-number <模式>` | none | 页码：`none`/`header`/`footer`/`both`；header=页眉右上角，footer=页脚底部居中（同 Word 默认版式） |

无参数运行、缺输入文件、缺 `-o`、选项值缺失/非整数/超范围、未知选项等，均打印错误原因与帮助并以退出码 2 结束，不会执行转换。

多页乐谱输出 `<名>-p01.jpg/.png`、`<名>-p02.jpg/.png` …（页号零填充，宽度随总页数自适应）。
单页乐谱输出 `<名>.jpg/.png`（无页号后缀）。
PDF 始终为单个 `<名>.pdf`（多页容器，包含所选页）。
SVG 每页一个 `<名>-pNN.svg`（单页为 `<名>.svg`），内容为展平后的矢量图（无嵌套 `<svg>`）。

## 分页说明

- 默认按 XML 分页（见下）；仅显式 `--breaks auto/line/smart` 时才由 Verovio 按页面尺寸自动断行分页。
- **版面自适应（标准规格 A4~A0）**：未手动指定 `--paper`/`--page-width`/`--page-height` 时，
  从源文件声明尺寸（无声明则 A4）起步，低分辨率探测每页墨迹范围：
  内容贴到页缘（被裁切）、超出下/右边距、或显式分页谱被 Verovio 进一步拆页（页数超过源结构）
  时，自动跳到能容纳的最小标准规格（A4/A3/A2/A1/A0 含横版，按面积升序）重新排版，
  最大 A0。版面固定（`--paper a4` 等）或已到 A0 仍放不下时，自动缩小排版 scale；
  **缩排跌破 50% 时字体过小无法看清，默认拒绝转换并提示改用更大版面或 `--force`**；
  `--force` 允许继续往下缩，**下限 10%（不可再低）**，但警告必输出、不可关闭，阈值固定 50% 不可修改。
  **缩到下限仍放不下（会裁切）时，会向用户输出“输出可能被裁切”警告**。
  图片/PDF/SVG 尺寸随页面同步，控制台会打印最终页面尺寸（mm 与像素）。
  手动指定的尺寸始终优先（固定不放大，超出时仅记日志提醒）。
- 转换时先报告总页数，再逐页渲染；`--pages` 可在分页后选择子集，避免重复渲染整本。
- **分页一切按 XML**：源文件含显式分页标记（MusicXML `<print new-page="yes">`）时，尊重作者分页（页数=源结构）；
  **源文件无分页标记时，不允许自动换页——强制单页**：自适应通过扩版面/缩排版把全部内容收进一页；
  缩到下限 10% 仍放不下时，auto 版面把页高扩到能容纳全部内容（单页承接、不丢内容，并警告超出 A0）；
  固定版面（`--paper`/`--page-*`）无法扩页则仍单页、超出部分裁切并警告。可用 `--breaks` 显式覆盖默认。
- 显式分页谱默认做**逐页等高行槽重排**：每页内行距一致并按等槽铺满整页。
  **有标题的页**（页眉含标题/副标题/署名）乐谱区从页眉底缘 + 8mm 开始，顶部多留白；
  **无标题的页**直接从内容顶（页眉下方）起排——标题区也让给乐谱，行槽相应拉伸填满页高。
  行数不足的残页（如末页）沿用无标题满页的槽高、不拉伸填满。
  各页保留页脚区（下边距，供注释/页码使用），乐谱不侵占。
  页码默认不加；`--page-number header/footer/both` 可在页眉右上/页脚居中加页码（jpg/png/pdf/svg 均支持）。
  行带与源结构对不上时自动回退 Verovio 原生行距（并提示）。`--no-reflow` 可关闭。
- 首页 credit（页眉署名）预处理：去除文本首尾空白（Verovio 会把尾部换行渲染成缺字形豆腐块）；
  同一 credit 内多行署名（如作词/作曲两个 credit-words）拆为独立行并合成行位
  （Verovio 会把缺 default-y 的行误判入页脚而丢失）；按源 default-y 降序还原视觉顺序
  （Verovio 的 pgHead 按文档顺序堆叠、忽略 default-y）。
- 首行左侧音轨名/缩进（通用所有 MusicXML）：Verovio 按标签宽度原生决定首行缩进，
  但会跳过 `print-object="no"` 的 part-name。工具规则：源文件有音轨名（part-name 非空）时
  去掉该隐藏属性，让首行左侧显示音轨名（如"钢琴"）并产生缩进；源文件无音轨名时
  写入两个全角空格作隐形标签，产生约 2 字符的首行缩进。标签仅出现在全谱首行（Verovio 原生行为）。
- 源文件声明的页面尺寸/边距（`<page-layout>`）会被尊重（Verovio 本身不导入，默认 A4+5mm 边距）；
  `--page-width/--page-height` 手动值优先。**`.mxl` 压缩包与未压缩 XML 同样处理**：
  工具自行解包提取根文档（优先 `META-INF/container.xml` 声明的根文件），
  因此压缩谱的源版面/显式分页/页眉预处理不再丢失；解包失败时回退 Verovio 内置解包。
  多声部谱的分页结构只统计第一声部的 `<print>` 标记（各声部同步出现，全文计数会乘以声部数）。
- 输入文件带 UTF-8 BOM 也能正确识别为 MusicXML（工具会自动去 BOM；否则 Verovio 会误判为 MEI）。

## 构建：configure → make → make install（打包独立）

所有编译配置（编译器、Qt 路径、ninja 路径、语言、安装前缀等）在 **configure 阶段**指定；
之后 `make` 编译、`make install` 安装；**打安装包是独立步骤**，make 完成即可做，不依赖 install。

```sh
# macOS / Linux
./configure --with-qt=/path/to/qt --prefix=/usr/local/mxl2jpg \
            --cxx=clang++ --ninja=/path/to/ninja --lang=zh_CN
make -j8            # 或 make（configure --jobs=N 可设默认并行度）
make install        # 平铺安装到 --prefix
make package        # 独立打包: macOS pkg / Linux tar.gz
```

```bat
:: Windows（configure.bat 与 ./configure 同一核心 configure.cmake）
configure.bat --with-qt=D:\Documents\mxltool\qt-install-6.12 --lang=zh_CN
cmake --build build --parallel      & :: 有 make/nmake 时也可: make
cmake --install build               & :: 或: make install
..\win-app\60-make-setup.bat        & :: 或: make package（独立打包 setup.exe）
```

常用 configure 选项（`./configure --help` / `configure.bat --help` 查看全部）：

| 选项 | 说明 |
|---|---|
| `--with-qt=DIR` | Qt 安装前缀（含 lib/cmake/Qt6） |
| `--prefix=DIR` | make install 的安装前缀 |
| `--cc=` / `--cxx=` | C / C++ 编译器 |
| `--ninja=EXE` | ninja 路径（找到则默认用 Ninja 生成器） |
| `--cmake=EXE` | cmake 可执行文件 |
| `--generator=NAME` | 显式指定 CMake 生成器 |
| `--lang=zh_CN\|zh_TW\|en_US` | 随包语言（只编一种，默认 zh_CN） |
| `--build-dir=DIR` / `--build-type=` | 构建目录（默认 build）/ Release\|Debug |
| `--verovio=DIR` | Verovio 源码目录（默认 ../verovio-version-6.5.0） |
| `--sdk=` / `--osx-arch=` / `--osx-min=` | macOS SDK / 架构 / 部署目标 |
| `--cjk-font=` / `--bravura-dir=` | 随包字体来源 |
| `--jobs=N` / `--cmake-args="..."` | 默认并行度 / 透传原生 CMake 参数 |

环境变量 `CFLAGS` / `CXXFLAGS` / `LDFLAGS` 也会传入。configure 会生成顶层 `Makefile`
（转发到 cmake）并把本次参数记在 `build/configure.args.txt` 便于复现。

### 本机已验证的工具链（Windows）

- Visual Studio 2026 (MSVC 19.52) + 自带 CMake + Ninja
- Qt 6.12.1：由 `D:\Documents\mxltool\qt-everywhere-src-6.12.1` 源码编译（qtbase+qtsvg 等），安装到 `..\qt-install-6.12`
- Verovio 6.5.0：上级目录 `verovio-version-6.5.0` 源码，裁剪后编译为 2 个 DLL

旧的一键脚本仍可用：`build.ps1 -QtPrefix ... [-Lang zh_TW]`（内部同样走 CMake），
仓库根目录 `qt_configure.bat / qt_build.bat / build_app.bat / deploy_app.bat` 为历史分步脚本。

### Verovio 本地补丁（源码树保持上游原版）

对 Verovio 的 bug 修复**不直接改源码**，全部以补丁存放在 `patches/`，构建前自动应用：

| 补丁 | 修复内容 |
|---|---|
| `0001-svg-empty-glyph-outline.patch` | 空格等无轮廓字形不再产生 `<path d=""/>`（QtSvg 报 Invalid path data / undefined link）。涉及 `fontstore.cpp` + `svgdevicecontext.cpp` |
| `0002-musicxml-credit-title.patch` | credit-words 字号补 pt 后缀（标题层次）；缺 default-y 时按 valign 判定页眉/页脚（标题丢失）；首页页脚设 func=first。涉及 `iomusxmlinput.cpp` |

- 应用脚本：`tools/apply-verovio-patches.cmake`（纯 CMake 脚本，**Windows/macOS/Linux 通用**，
  不依赖 git/patch/python；幂等：已应用则跳过）。CMake configure 时自动执行
  （开关 `-DMXL2JPG_APPLY_VEROVIO_PATCHES=OFF` 可关），也可手动：
  `cmake -DVEROVIO_ROOT=<源码目录> [-DREVERSE=ON] -P tools/apply-verovio-patches.cmake`
  （`REVERSE=ON` 撤销补丁恢复上游原样）。Windows 另有薄包装 `tools/apply-verovio-patches.ps1`。
- **升级 Verovio**：用新版源码替换 `verovio-version-6.5.0` 目录（或 `-DVEROVIO_ROOT` 指向新目录）
  → 重新构建。若补丁与新代码冲突，脚本会明确报错；此时对照补丁文件头部的修复说明，
  把修复重做到新版代码上并更新补丁（可用 `git diff --no-index 原版目录 新目录` 重新生成，
  生成补丁需要 git，但应用补丁不需要）。

### 关键工程决策（踩过的坑）

1. **`/utf-8` 编译开关**：Verovio 源码是 UTF-8，中文 Windows 代码页 GBK 会把 `♯` 等字符误读成语法错误（C2001/C2065）。
2. **Verovio 裁剪 + 拆 2 个 DLL**：Windows 单个 DLL 导出符号上限 65535（LNK1189）。先按用途裁剪：
   定义 `NO_HUMDRUM_SUPPORT/NO_ABC_SUPPORT/NO_GABC_SUPPORT/NO_EDIT_SUPPORT`（PAE/DARMS/runtime 早已关），
   Humdrum/ABC/GABC/编辑器源码编译为空；再拆为 `verovio`(核心+libmei) / `verovio_deps`(harfbuzz+woff2+brotli+pugixml)。
   exe 与 DLL 必须同宏编译（`Toolkit` 布局受 `NO_RUNTIME` 等宏影响，不一致即 ODR 违规）。
   Verovio 自带 cmake 的 `add_definitions(-DCMAKE_WINDOWS_EXPORT_ALL_SYMBOLS)` 是无效写法，需在自己工程里
   `set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)`。
3. **展平嵌套 `<svg>`**：Verovio 把整页包在 `<svg class="definition-scale">` 里。QtSvg(SVG Tiny 1.2)
   会直接跳过嵌套 `<svg>` 得到空白图；librsvg 虽能正确处理，但为让输出的 `.svg` 也能被 QtSvg 等
   通用渲染器打开，仍用 `svgutil.cpp` 的 `flattenNestedSvg()` 把嵌套 `<svg viewBox>` 等价替换为
   `<g transform="scale(sx,sy)">`。
4. **字体注册顺序**：`FontStore` 不允许同族同字重注册两个不同来源的面。要用根目录 `Bravura.otf` 就
   不走 `InitFonts`（它会先占住 Bravura 槽位），改为手动注册 Leipzig + Bravura.otf + Tinos×4 + Noto；
   找不到 otf 时回退 `SetResourcePath`（data 内 Bravura.woff2，同一字型）。
5. **DPI 换算**：`svgViewBox` 下 viewBox 单位 = 0.1mm = 1/254 英寸，`像素 = 单位 × dpi / 254`。
   A4@300dpi = 2480×3508；@600dpi = 4961×7016。
6. **PDF 走位图路径**：每页与 jpg/png 走**同一条**光栅化+页码+水印流程（`render.cpp` 的
   `composePageImage`），再用 `QPdfWriter` 把位图 1:1 内嵌（`setResolution(dpi)` + 页面尺寸
   = 像素数/dpi，不做任何缩放），因此 PDF 里的实际 DPI 恰好等于 `--dpi`，画面与 JPG 逐像素一致。
   逐页 compose→drawImage→释放，不同时持有全部页位图，控制内存峰值。
7. **SVG 输出即展平结果**：复用渲染管线的 `flattenNestedSvg()` 产物，带 XML 声明直接写盘；
   因无嵌套 `<svg>`，浏览器与 QtSvg(Tiny 1.2) 均可直接渲染。
8. **多页并行光栅化**：Verovio `Toolkit` 是单实例状态机，排版（`RenderToSVG`）必须串行；
   但之后的光栅化（QtSvg→`QImage`）、二值化与 JPG/PNG 编码毫无共享状态。
   故改为两阶段：先串行排版收集每页 SVG，再用 `QtConcurrent` 线程池并行光栅化输出 jpg/png/svg。
   由此新增 `Qt6Concurrent` 依赖；`--threads` 可调并行度（`1` 退化为原串行行为）。
   PDF 也走同一光栅化路径（串行逐页），与并行无关。
9. **光栅化后端演进：ImageMagick → librsvg → QtSvg**：Magick++ 只是 librsvg 的一层壳，却要拖进整套
   MagickCore/MagickWand/Magick++ + 143 个编解码器模块（~38MB）；换 librsvg 后仍需 18 个
   CORE_RL_*.dll 依赖闭包（~11MB，cairo/pango/glib/freetype…）。现改用 QtSvg（`src/svgraster.cpp` 的
   `QSvgRenderer`）：只多一个 Qt6Svg.dll（~0.6MB），Qt6Core/Gui 本就在包里，净省 ~10MB。
   可行前提：Verovio `svgTextAsPaths` 把所有文字转成字形路径（无 `<text>`，不依赖渲染器字体），
   且 `svgutil.cpp` 已把 CSS 描边/隐藏内联成属性、展平嵌套 `<svg>` —— QtSvg(Tiny 1.2) 与
   rsvg 一样不支持 CSS3 选择器，不能依赖 CSS。主线程先 `svgPrepare()` 预热再进并行。
   旧 librsvg 后端存档在 `legacy/rsvg.*`。
10. **描边符号丢失（五线谱/符干/连音线等不显示）**：Verovio 用全局 CSS 给描边图形上色
   （`<style>#docId path {stroke:currentColor}</style>`），每个图形只写 `stroke-width`、省略
   `stroke` 属性。但轻量渲染器的 CSS 引擎都靠不住：librsvg 2.40 **不支持「ID 在根 `<svg>` 上的 `#id 后代` 选择器」**
   （实测 `#pg1 path{stroke:black}` 完全不生效，而去掉 ID 前缀的 `path{…}` 或内联 `stroke` 正常），
   QtSvg(Tiny 1.2) 的 CSS 选择器支持同样极弱，两者都不支持 CSS3。
   于是所有靠描边的符号（五线谱、符干、小节线、加线、连音线/延音线、8va 虚线、tuplet 括线）全部不画，
   只剩填充类（符头/文字/符杠多边形）。`svgutil.cpp` 的 `inlineStroke()` 不依赖 CSS，直接给
   「有 `stroke-width`/`stroke-dasharray` 但没有 `stroke`」的图形补 `stroke="black"`，
   纯填充字形路径（无 stroke-width）不受影响；`hidePlaceholders()` 同理内联 `visibility`。
   诊断见 `tools/test_rsvg_css.cpp`（`tools/run_css_test.bat` 编译运行）。

## 命令行编码兼容（GBK / UTF-8）

- **参数**：Windows 下用 `wmain` 接收 Unicode 参数，中文路径在 GBK(936) 或 UTF-8(65001)
  控制台下都能正确传入；传给 Verovio 的窄字符串路径按本地代码页(GBK)编码。
- **输出**：控制台文本按当前控制台代码页自动编码（`GetConsoleOutputCP()`：
  936→GBK、65001→UTF-8），两种控制台均不乱码。
- 已在 936 与 65001 两种代码页下实测：中文目录/文件名输入输出、中文提示均正确。

## 许可

Verovio: LGPL-3.0；Qt: LGPL-3.0（动态链接随包分发 DLL 合规）；Bravura: SIL OFL；Noto Sans CJK: SIL OFL。