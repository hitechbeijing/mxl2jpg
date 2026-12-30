// mxl2jpg 语言文件: 简体中文
//
// 由语言动态库编译时选入 (zh_CN.h / zh_TW.h / en_US.h / en_UK.h 之一)。
// 所有用户可见文案(帮助/错误/警告/日志)都定义在这里; 代码注释保持中文。
// 占位符 %1/%2... 与 zh_TW.h / en.h(en_US/en_UK) 必须一一对应。
// 注意: USAGE_TEXT 中的默认值/范围描述需与 config.h 的 CFG_* 保持同步。
#pragma once

// ---- 通用前缀 ----
#define ERR_PREFIX "[错误] %1"
#define WARN_PREFIX "[警告] %1"

// ---- 帮助 (--help) ----
#define USAGE_TEXT \
    "mxl2jpg - MusicXML 乐谱 -> 黑白图片/矢量文件 转换工具\n" \
    "\n" \
    "用法:\n" \
    "  %1 <乐谱文件...> [选项]\n" \
    "\n" \
    "支持输入: .mxl (压缩 MusicXML, 即 ZIP)  以及  .xml / .musicxml (未压缩 MusicXML)\n" \
    "可一次传入多个文件。\n" \
    "\n" \
    "选项:\n" \
    "  -o, --output <目录>       输出目录 (必填)\n" \
    "      --dpi <n>             输出分辨率 DPI (默认 300, 范围 100~1200)\n" \
    "      --format <列表>       输出格式, 逗号分隔: jpg / png / pdf / svg / all (默认 jpg,png)\n" \
    "                            jpg=灰度JPEG(压缩) png=1bit黑白(无损)\n" \
    "                            pdf=黑白多页文档  svg=矢量SVG\n" \
    "      --pages <选择>        只转换指定页, 如 3 / 1-4 / 1,3,5-7 (默认全部)\n" \
    "      --quality <n>         JPEG 质量 0-100 (默认 95)\n" \
    "      --threshold <n>       二值化阈值 0-255 (默认 128)\n" \
    "      --paper <规格>        版面规格: auto / a6 / a5 / a4 / a3 / a2 / a1 / a0 (默认 auto)\n" \
    "                            auto=按内容自动选 A6~A0(含横版), 最大 A0;\n" \
    "                            指定后固定该规格(默认竖向), 内容放不下时自动缩小排版\n" \
    "                            排版缩放下限 10%(不可再低); 仍放不下会裁切并警告\n" \
    "      --orientation <方向>  纸张方向: portrait|landscape (或 p|l, 默认 portrait 竖向)\n" \
    "                            仅对 --paper 固定规格生效; auto 模式自动选择方向\n" \
    "      --force               强制转换: 自动缩排需跌破提醒阈值(默认 50%)时不再拒绝\n" \
    "                            警告必输出且不可关闭; 阈值可在 conf/mxl2jpg.conf 的\n" \
    "                            scale-warn-threshold 修改(10~100), 缩放下限 10% 固定\n" \
    "      --page-width <n>      页宽, 单位 0.1mm (默认: 源文件声明或 A4 2100; auto 模式\n" \
    "                            放不下时自动放大到标准规格, 最大 A0; 指定后固定不变,\n" \
    "                            范围 100~12000)\n" \
    "      --page-height <n>     页高, 单位 0.1mm (默认: 源文件声明或 A4 2970; 同上)\n" \
    "      --no-mono             保留灰度反锯齿, 不做二值化\n" \
    "      --watermark <file>     叠加平铺 logo 水印; 强制 RGB 输出并关闭二值化\n" \
    "      --watermark-opacity <n> 水印不透明度 0-100 (默认 20)\n" \
    "      --watermark-scale <n>   logo 宽度占页宽百分比 1-100 (默认 15)\n" \
    "      --threads <n>         并行光栅化线程数 (默认 0 = 自动按核数; 1 = 串行; 范围 0~256)\n" \
"      --simd <mode>         SIMD 加速档: auto/scalar/avx2/avx512 (默认 auto = 按 CPU\n" \
"                            自动选最高; 本机不支持时警告并自动回退)\n" \
    "      --breaks <模式>       分页方式: auto|encoded|line|none|smart (默认按 XML)\n" \
    "                            默认: XML 有分页标记按其分页; 无分页标记则不换页(单页)\n" \
    "                            none=不分页不换行, 单行连续输出, 幅面按内容(页面规格不生效)\n" \
    "      --no-reflow           不做行距重排, 保留原始行距\n" \
    "      --page-number <模式>  页码: none|header|footer|both (默认 none)\n" \
    "                            header=页眉右上角; footer=页脚底部居中 (同 Word 默认版式)\n" \
    "  -h, --help                显示帮助\n" \
    "  -v, --version             显示版本\n" \
    "\n" \
    "输出命名: 单页 -> <名>.jpg/.png/.svg ; 多页 -> <名>-p01, <名>-p02 ... (pdf 始终单文件)\n" \
    "\n" \
    "配置文件: 安装目录 conf/ 下随包模板 mxl2jpg.conf.default; 要改配置先复制\n" \
    "一份为 conf/mxl2jpg.conf 再改(可改界面语言/字体/上述默认参数/版面默认值/\n" \
    "资源限额/缩放提醒阈值)。字体(乐谱 music-font / 文本 text-font)需放入\n" \
    "安装目录 fonts/, 配置里只写文件名。环境变量 MXL2JPG_<键大写>\n" \
    "(如 MXL2JPG_LANGUAGE / MXL2JPG_DPI)可覆盖配置(Docker 友好)。\n" \
    "优先级: 命令行 > 环境变量 > 配置文件 > 内置默认。详见 README。\n"

// ---- 命令行解析 (cli.cpp) ----
#define ERR_MISSING_VALUE "%1 缺少参数值"
#define ERR_NEED_INT "%1 需要整数, 收到: %2"
#define ERR_OUT_OF_RANGE "%1 超出范围(%2~%3): %4"
#define ERR_BAD_PAPER "--paper 取值无效: %1 (支持 auto/a6/a5/a4/a3/a2/a1/a0)"
#define ERR_BAD_ORIENT "--orientation 取值无效: %1 (可选 portrait|landscape 或 p|l)"
#define ERR_BAD_BREAKS "--breaks 取值无效: %1 (支持 none/auto/line/smart/encoded)"
#define ERR_BAD_SIMD "--simd 取值无效: %1 (支持 auto/scalar/avx2/avx512)"
#define WARN_SIMD_FALLBACK "[警告] 本机 CPU/系统不支持 SIMD 指令集 %1, 已回退 %2"
#define LOG_SIMD_LEVEL "SIMD 像素核: %1 (请求 %2)"
#define ERR_BAD_PAGENUM "--page-number 取值无效: %1 (可选 none|header|footer|both)"
#define ERR_UNKNOWN_OPT "未知选项: %1"
#define ERR_BAD_FORMAT "不支持的输出格式: %1 (可选 jpg / png / pdf / svg / all)"
#define ERR_EMPTY_FORMAT "--format 未指定任何有效格式"
#define ERR_NO_INPUT "未指定输入乐谱文件 (.mxl / .xml / .musicxml)"
#define ERR_NO_OUTPUT "缺少 -o/--output 输出目录"
#define ERR_ORIENT_NEEDS_PAPER "--orientation 仅在 --paper 指定固定规格时生效 (auto 模式自动选择方向)"
#define PROMPT_OVERWRITE "以下输入文件输出文件名(baseName)相同, 会相互覆盖:\n%1\n是否继续并覆盖? (y/N): "

// ---- 配置文件 (appconf / cli.cpp) ----
#define WARN_CONF_BAD_VALUE "[警告] 配置文件 %1: 项 %2 的值无效\"%3\", 已用默认值"
#define WARN_CONF_UNKNOWN_KEY "[警告] 配置文件 %1: 未知项 %2 (已忽略)"
#define WARN_CONF_ORIENT_IGNORED "[警告] 配置文件 %1: orientation=landscape 需配合固定纸张规格(paper 当前为 auto), 已忽略"
#define WARN_ENV_BAD_VALUE "[警告] 环境变量 %1 的值无效\"%2\", 已忽略(取值要求见 conf/mxl2jpg.conf.default; 字体项只允许安装目录 fonts/ 内的文件名)"
#define WARN_CONF_MISSING "[警告] 环境变量 MXL2JPG_CONF 指定的配置文件 %1 不存在或无法打开, 已回退使用内置默认值"
#define ERR_FONT_PATH_ILLEGAL "[错误] 字体配置只接受文件名(不带路径): 项 %1 的值 \"%2\" 含路径; 字体文件必须放在程序安装目录 fonts/ 下, 请只写文件名(如 Bravura.otf、NotoSansCJKsc-Regular.otf)"

// ---- 入口 (main.cpp) ----
#define ERR_RASTER_UNAVAILABLE "[错误] 图片生成组件不可用, 请确认程序文件完整 (详见日志)"
#define LOG_QTSVG_INIT_FAIL "QtSvg 初始化失败: %1"
#define LOG_CPP_EXCEPTION "C++ 异常: %1"
#define LOG_CPP_EXCEPTION_UNKNOWN "未处理的 C++ 异常"
#define LOG_DLL_MISSING "找不到动态库(DLL), 已静默返回"
#define LOG_SEH_EXCEPTION "未处理异常 (0x%1)"

// ---- 转换主流程 (convert.cpp) ----
#define ERR_FILE_NOT_FOUND "[错误] 文件不存在: %1"
#define LOG_NO_DATA_DIR "找不到 Verovio 资源目录(data/fonts)。请放置 data 目录或设置 VEROVIO_DATA。"
#define LOG_BRAVURA_REG_FAIL "Bravura.otf/Leipzig 注册失败, 回退到 data 内字体。"
#define LOG_RESOURCE_PATH_FAIL "SetResourcePath 返回 false (资源路径: %1)"
#define LOG_MUSIC_FONT_MISSING "乐谱字体缺失: data 目录无 Bravura.woff2。"
#define LOG_MUSIC_FONT_CORRUPT "乐谱字体损坏: data/fonts/Bravura.woff2 存在但无法解析(文件损坏或不完整)。"
#define LOG_MUSIC_FONT_UNAVAILABLE "乐谱字体不可用(Bravura.otf 与 data 内 Bravura.woff2 缺失或损坏), 无法绘制乐谱符号, 已报错返回。"
#define ERR_MUSIC_FONT_UNAVAILABLE "[错误] 乐谱字体不可用(Bravura.otf 与 data 内 Bravura.woff2 缺失或损坏), 无法绘制乐谱符号"
#define WARN_CONF_MUSIC_FONT_BAD "[警告] 配置的乐谱字体 %1 不是有效的字体文件(无法解析), 已回退默认乐谱字体"
#define LOG_CJK_REG_FAIL "中文字体注册失败: %1"
#define WARN_CONF_TEXT_FONT_BAD "[警告] 配置的文本字体 %1 不是有效的字体文件(无法解析), 已忽略该字体"
#define WARN_TEXT_FONT_MISSING "[警告] 文本字体不可用(未找到随包 Noto Sans CJK SC), 乐谱中的歌词/标题/文字标注等无法正确打印到图片"
#define PROMPT_NO_TEXT_FONT "文字无法正确输出到图片, 是否继续? (y/N): "
#define LOG_TEXT_FONT_UNAVAILABLE "文本字体不可用(未找到随包 Noto Sans CJK SC, 且 conf text-font/环境变量未指定有效字体)。"
#define WARN_XML_TRUNCATED "[警告] 输入乐谱 XML 疑似被截断(解析提前结束: %1), 可能只渲染已读到的前半部分, 结果不完整。"
#define LOG_OPTIONS_FAIL "应用 Verovio 选项失败, 使用默认值继续。"
#define LOG_MXL_EXTRACT_FAIL ".mxl 根文档提取失败, 回退 Verovio 内置解包(源版面/分页标记不可用)。"
#define ERR_LOAD_FAIL "[错误] 无法读取乐谱: %1 (详见日志)"
#define LOG_LOAD_FAIL "加载乐谱失败: %1\nVerovio 日志: %2"
#define LOG_ENCODED_BREAKS "检测到源文件显式分页标记, 按源文件分页排版"
#define PAPER_LANDSCAPE_SUFFIX "横"
#define LOG_PAPER_FIXED "版面固定: %1 (%2×%3 mm)"
#define LOG_PAPER_AUTO_INIT "版面自适应: 初始规格 %1 (%2×%3 mm)"
#define LOG_NONE_BREAKS_GEOM "breaks=none: 单行连续输出, 幅面按内容 %1×%2 mm (--paper/--page-* 不生效)"
#define LOG_AUTO_GROW "版面自适应 第%1轮: 放大到 %2 (%3×%4 mm)"
#define LOG_SCALE_FLOOR "版面自适应: 排版缩放已达下限 10% (不能再低), 内容仍可能放不下, 保持现状"
#define ERR_TOO_SMALL "[错误] 内容超出%1, 需将排版缩小到 %2% (低于提醒阈值 %3%, 谱面字体过小无法看清), 已拒绝转换。请改用更大版面(如 --paper a3/a2/a1/a0 或 auto, 或 --orientation landscape 横版); 或加 --force 允许继续缩放(警告不可关闭; 阈值可在安装目录 conf/mxl2jpg.conf 的 scale-warn-threshold 修改, 缩放下限 10% 固定)。"
#define PAPER_CHOSEN "所选版面"
#define PAPER_MAX_A0 "最大规格(A0)"
#define LOG_FORCE_SCALE_WARN "[警告] 排版已缩小到 %1% (低于提醒阈值 %2%), 字体过小可能无法看清 (--force 已放行; 警告不可关闭)"
#define LOG_AUTO_SHRINK "版面自适应 第%1轮: %2 放不下, 排版缩小到 %3%"
#define WARN_SINGLE_PAGE_EXTEND "[警告] 内容过大: 已按最小缩放 %1% 将页面扩高到 %2 mm 以单页承接全部内容(XML 无分页标记, 不换页; 超出标准规格 A0)。"
#define WARN_CLIPPED "[警告] 内容超出所选页面, 输出可能被裁切 (缩放已达下限 10% 或版面被固定)。"
#define LOG_GEOM_DIAG "版面诊断: 页面 %1×%2 (0.1mm), scale %3%, 首页 viewBox [%4]"
#define ERR_NO_PAGES "[错误] 乐谱没有可渲染的页面。"
#define OUT_CONVERTING "正在转换: %1 (共 %2 页)"
#define OUT_NONE_BREAKS "  breaks=none: 单行连续输出, 幅面按内容 (页面规格设置不生效)"
#define OUT_PAPER_GREW "  版面自适应: %1×%2 mm → %3×%4 mm (乐谱较大, 原页面放不下)"
#define OUT_SCALE_REDUCED "  排版自动缩放: 100% → %1% (内容超出所选版面, 已缩小排版%2)"
#define OUT_SCALE_FORCE_WARN "; [警告] 低于提醒阈值 %1%, 字体过小可能无法看清 (--force 已放行, 警告不可关闭)"
#define OUT_PAGE_SIZE "  页面尺寸: %1 × %2 mm (图片 %3×%4 px @%5dpi, PDF 同尺寸)"
#define LOG_PARAMS "转换参数: DPI %1, 格式 %2, 乐谱字体 %3%4"
#define LOG_TEXT_FONT_PART ", 文本字体: %1"
#define LOG_PAGENUM_POS "页码位置: %1"
#define PAGENUM_BOTH "页眉右上 + 页脚居中"
#define PAGENUM_HEADER "页眉右上"
#define PAGENUM_FOOTER "页脚居中"
#define ERR_PAGES_ALL_OUT "[错误] --pages 选择的页全部超出范围 (有效范围 1-%1)"
#define ERR_PAGES_BAD "[错误] --pages 参数无效: %1 (有效范围 1-%2)"
#define OUT_ONLY_PAGES "  仅转换第 %1 页 (共 %2 页)"
#define LOG_REFLOW_DIAG "  [重排诊断] 第 %1 页: 探测行带 %2 条, 源结构 %3 行"
#define LOG_REFLOW_ACTIVE "行距重排: 逐页行槽铺页 (有标题页留页眉, 无标题页从内容顶起排, 残页不拉伸)"
#define LOG_REFLOW_SKIP "行距重排: 行带探测与源结构不一致, 保留原始行距"
#define LOG_EMPTY_SVG "第 %1 页 SVG 为空。"
#define LOG_PDF_PAGE_WRITTEN "PDF 第 %1 页已写入 (%2/%3)"
#define OUT_PDF_DONE "  已生成 %1 (%2 页, %3 KB)"
#define WARN_PDF_PARTIAL "  [警告] PDF 部分页面生成失败 (详见日志)"
#define LOG_PDF_PARTIAL "PDF 部分页失败: %1"
#define ERR_PDF_FAIL "  [错误] PDF 生成失败 (详见日志)"
#define LOG_PDF_FAIL "PDF 生成失败: %1"
#define LOG_MEM_THROTTLE "内存限流: 单页光栅化约需 %1 MB, 并发降到 %2 线程"
#define LOG_PARALLEL "并行光栅化: %1 页, %2 线程"
#define ERR_PAGE_FAIL "  [错误] 第 %1 页生成失败 (详见日志)"
#define LOG_PAGE_FAIL "第 %1 页渲染失败: %2"
#define OUT_GENERATED "  已生成"
#define OUT_DONE "完成: %1"

// ---- 渲染/光栅化 (render.cpp, svgraster.cpp) ----
#define ERR_SVG_WRITE "svg 写入失败"
#define ERR_JPG_WRITE "jpg 写入失败"
#define ERR_PNG_WRITE "png 写入失败"
#define ERR_NO_VALID_PAGES "无有效页面"
#define ERR_PDF_PAGE "第 %1 页: %2"
#define ERR_PDF_CANNOT_WRITE "无法写入 "
#define ERR_PDF_NEWPAGE "第 %1 页: newPage 失败"
#define ERR_SVG_EMPTY "SVG 内容为空"
#define ERR_SVG_PARSE "SVG 解析失败(QtSvg)"
#define ERR_SVG_NO_SIZE "无法确定 SVG 尺寸(既无 viewBox 也无 width/height)"
#define ERR_BITMAP_ALLOC "无法分配 %1x%2 光栅位图(约 %3 MB), 请降低 --dpi 或 --threads"
#define ERR_PAINTER_INIT "QPainter 初始化失败"
#define ERR_GRAY_ALLOC "无法分配 %1x%2 灰度图"
#define ERR_SELFTEST "QtSvg 自检渲染失败: "
#define ERR_WATERMARK_LOAD "[错误] 无法加载水印图片: %1"
#define LOG_WATERMARK "水印: %1 (不透明度 %2%, 宽度占页宽 %3%)"
