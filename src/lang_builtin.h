// 由 tools/gen-lang-tables.mjs 生成, 勿手改。
// exe 内置兜底文案(简体中文): 语言动态库缺失/ABI 不符/缺键时逐键回退到这里。
// 键顺序与 lang/keys.h 一致; 表以 {nullptr,nullptr} 结尾。
#pragma once

#include "lang/lang_abi.h"

static const MxlLangEntry s_builtinLangTable[] = {
    { "ERR_PREFIX", R"BUILTIN([错误] %1)BUILTIN" },
    { "WARN_PREFIX", R"BUILTIN([警告] %1)BUILTIN" },
    { "USAGE_TEXT", R"BUILTIN(mxl2jpg - MusicXML 乐谱 -> 黑白图片/矢量文件 转换工具

用法:
  %1 <乐谱文件...> [选项]

支持输入: .mxl (压缩 MusicXML, 即 ZIP)  以及  .xml / .musicxml (未压缩 MusicXML)
可一次传入多个文件。

选项:
  -o, --output <目录>       输出目录 (必填)
      --dpi <n>             输出分辨率 DPI (默认 300, 范围 100~1200)
      --format <列表>       输出格式, 逗号分隔: jpg / png / pdf / svg / all (默认 jpg,png)
                            jpg=灰度JPEG(压缩) png=1bit黑白(无损)
                            pdf=黑白多页文档  svg=矢量SVG
      --pages <选择>        只转换指定页, 如 3 / 1-4 / 1,3,5-7 (默认全部)
      --quality <n>         JPEG 质量 0-100 (默认 95)
      --threshold <n>       二值化阈值 0-255 (默认 128)
      --paper <规格>        版面规格: auto / a6 / a5 / a4 / a3 / a2 / a1 / a0 (默认 auto)
                            auto=按内容自动选 A6~A0(含横版), 最大 A0;
                            指定后固定该规格(默认竖向), 内容放不下时自动缩小排版
                            排版缩放下限 10%(不可再低); 仍放不下会裁切并警告
      --orientation <方向>  纸张方向: portrait|landscape (或 p|l, 默认 portrait 竖向)
                            仅对 --paper 固定规格生效; auto 模式自动选择方向
      --force               强制转换: 自动缩排需跌破提醒阈值(默认 50%)时不再拒绝
                            警告必输出且不可关闭; 阈值可在 conf/mxl2jpg.conf 的
                            scale-warn-threshold 修改(10~100), 缩放下限 10% 固定
      --page-width <n>      页宽, 单位 0.1mm (默认: 源文件声明或 A4 2100; auto 模式
                            放不下时自动放大到标准规格, 最大 A0; 指定后固定不变,
                            范围 100~12000)
      --page-height <n>     页高, 单位 0.1mm (默认: 源文件声明或 A4 2970; 同上)
      --no-mono             保留灰度反锯齿, 不做二值化
      --watermark <file>     叠加平铺 logo 水印; 强制 RGB 输出并关闭二值化
      --watermark-opacity <n> 水印不透明度 0-100 (默认 20)
      --watermark-scale <n>   logo 宽度占页宽百分比 1-100 (默认 15)
      --threads <n>         并行光栅化线程数 (默认 0 = 自动按核数; 1 = 串行; 范围 0~256)
      --simd <mode>         SIMD 加速档: auto/scalar/avx2/avx512 (默认 auto = 按 CPU
                            自动选最高; 本机不支持时警告并自动回退)
      --breaks <模式>       分页方式: auto|encoded|line|none|smart (默认按 XML)
                            默认: XML 有分页标记按其分页; 无分页标记则不换页(单页)
                            none=不分页不换行, 单行连续输出, 幅面按内容(页面规格不生效)
      --no-reflow           不做行距重排, 保留原始行距
      --page-number <模式>  页码: none|header|footer|both (默认 none)
                            header=页眉右上角; footer=页脚底部居中 (同 Word 默认版式)
  -h, --help                显示帮助
  -v, --version             显示版本

输出命名: 单页 -> <名>.jpg/.png/.svg ; 多页 -> <名>-p01, <名>-p02 ... (pdf 始终单文件)

配置文件: 安装目录 conf/ 下随包模板 mxl2jpg.conf.default; 要改配置先复制
一份为 conf/mxl2jpg.conf 再改(可改界面语言/字体/上述默认参数/版面默认值/
资源限额/缩放提醒阈值)。字体(乐谱 music-font / 文本 text-font)需放入
安装目录 fonts/, 配置里只写文件名。环境变量 MXL2JPG_<键大写>
(如 MXL2JPG_LANGUAGE / MXL2JPG_DPI)可覆盖配置(Docker 友好)。
优先级: 命令行 > 环境变量 > 配置文件 > 内置默认。详见 README。
)BUILTIN" },
    { "ERR_MISSING_VALUE", R"BUILTIN(%1 缺少参数值)BUILTIN" },
    { "ERR_NEED_INT", R"BUILTIN(%1 需要整数, 收到: %2)BUILTIN" },
    { "ERR_OUT_OF_RANGE", R"BUILTIN(%1 超出范围(%2~%3): %4)BUILTIN" },
    { "ERR_BAD_PAPER", R"BUILTIN(--paper 取值无效: %1 (支持 auto/a6/a5/a4/a3/a2/a1/a0))BUILTIN" },
    { "ERR_BAD_ORIENT", R"BUILTIN(--orientation 取值无效: %1 (可选 portrait|landscape 或 p|l))BUILTIN" },
    { "ERR_BAD_BREAKS", R"BUILTIN(--breaks 取值无效: %1 (支持 none/auto/line/smart/encoded))BUILTIN" },
    { "ERR_BAD_SIMD", R"BUILTIN(--simd 取值无效: %1 (支持 auto/scalar/avx2/avx512))BUILTIN" },
    { "WARN_SIMD_FALLBACK", R"BUILTIN([警告] 本机 CPU/系统不支持 SIMD 指令集 %1, 已回退 %2)BUILTIN" },
    { "LOG_SIMD_LEVEL", R"BUILTIN(SIMD 像素核: %1 (请求 %2))BUILTIN" },
    { "ERR_BAD_PAGENUM", R"BUILTIN(--page-number 取值无效: %1 (可选 none|header|footer|both))BUILTIN" },
    { "ERR_UNKNOWN_OPT", R"BUILTIN(未知选项: %1)BUILTIN" },
    { "ERR_BAD_FORMAT", R"BUILTIN(不支持的输出格式: %1 (可选 jpg / png / pdf / svg / all))BUILTIN" },
    { "ERR_EMPTY_FORMAT", R"BUILTIN(--format 未指定任何有效格式)BUILTIN" },
    { "ERR_NO_INPUT", R"BUILTIN(未指定输入乐谱文件 (.mxl / .xml / .musicxml))BUILTIN" },
    { "ERR_NO_OUTPUT", R"BUILTIN(缺少 -o/--output 输出目录)BUILTIN" },
    { "ERR_ORIENT_NEEDS_PAPER", R"BUILTIN(--orientation 仅在 --paper 指定固定规格时生效 (auto 模式自动选择方向))BUILTIN" },
    { "WARN_CONF_BAD_VALUE", R"BUILTIN([警告] 配置文件 %1: 项 %2 的值无效"%3", 已用默认值)BUILTIN" },
    { "WARN_CONF_UNKNOWN_KEY", R"BUILTIN([警告] 配置文件 %1: 未知项 %2 (已忽略))BUILTIN" },
    { "WARN_CONF_ORIENT_IGNORED", R"BUILTIN([警告] 配置文件 %1: orientation=landscape 需配合固定纸张规格(paper 当前为 auto), 已忽略)BUILTIN" },
    { "WARN_ENV_BAD_VALUE", R"BUILTIN([警告] 环境变量 %1 的值无效"%2", 已忽略(取值要求见 conf/mxl2jpg.conf.default; 字体项只允许安装目录 fonts/ 内的文件名))BUILTIN" },
    { "WARN_CONF_MISSING", R"BUILTIN([警告] 环境变量 MXL2JPG_CONF 指定的配置文件 %1 不存在或无法打开, 已回退使用内置默认值)BUILTIN" },
    { "ERR_FONT_PATH_ILLEGAL", R"BUILTIN([错误] 字体配置只接受文件名(不带路径): 项 %1 的值 "%2" 含路径; 字体文件必须放在程序安装目录 fonts/ 下, 请只写文件名(如 Bravura.otf、NotoSansCJKsc-Regular.otf))BUILTIN" },
    { "PROMPT_OVERWRITE", R"BUILTIN(以下输入文件输出文件名(baseName)相同, 会相互覆盖:
%1
是否继续并覆盖? (y/N): )BUILTIN" },
    { "WARN_XML_TRUNCATED", R"BUILTIN([警告] 输入乐谱 XML 疑似被截断(解析提前结束: %1), 可能只渲染已读到的前半部分, 结果不完整。)BUILTIN" },
    { "ERR_RASTER_UNAVAILABLE", R"BUILTIN([错误] 图片生成组件不可用, 请确认程序文件完整 (详见日志))BUILTIN" },
    { "LOG_QTSVG_INIT_FAIL", R"BUILTIN(QtSvg 初始化失败: %1)BUILTIN" },
    { "LOG_CPP_EXCEPTION", R"BUILTIN(C++ 异常: %1)BUILTIN" },
    { "LOG_CPP_EXCEPTION_UNKNOWN", R"BUILTIN(未处理的 C++ 异常)BUILTIN" },
    { "LOG_DLL_MISSING", R"BUILTIN(找不到动态库(DLL), 已静默返回)BUILTIN" },
    { "LOG_SEH_EXCEPTION", R"BUILTIN(未处理异常 (0x%1))BUILTIN" },
    { "ERR_FILE_NOT_FOUND", R"BUILTIN([错误] 文件不存在: %1)BUILTIN" },
    { "LOG_NO_DATA_DIR", R"BUILTIN(找不到 Verovio 资源目录(data/fonts)。请放置 data 目录或设置 VEROVIO_DATA。)BUILTIN" },
    { "LOG_BRAVURA_REG_FAIL", R"BUILTIN(Bravura.otf/Leipzig 注册失败, 回退到 data 内字体。)BUILTIN" },
    { "LOG_RESOURCE_PATH_FAIL", R"BUILTIN(SetResourcePath 返回 false (资源路径: %1))BUILTIN" },
    { "LOG_MUSIC_FONT_MISSING", R"BUILTIN(乐谱字体缺失: data 目录无 Bravura.woff2。)BUILTIN" },
    { "LOG_MUSIC_FONT_CORRUPT", R"BUILTIN(乐谱字体损坏: data/fonts/Bravura.woff2 存在但无法解析(文件损坏或不完整)。)BUILTIN" },
    { "LOG_MUSIC_FONT_UNAVAILABLE", R"BUILTIN(乐谱字体不可用(Bravura.otf 与 data 内 Bravura.woff2 缺失或损坏), 无法绘制乐谱符号, 已报错返回。)BUILTIN" },
    { "ERR_MUSIC_FONT_UNAVAILABLE", R"BUILTIN([错误] 乐谱字体不可用(Bravura.otf 与 data 内 Bravura.woff2 缺失或损坏), 无法绘制乐谱符号)BUILTIN" },
    { "WARN_CONF_MUSIC_FONT_BAD", R"BUILTIN([警告] 配置的乐谱字体 %1 不是有效的字体文件(无法解析), 已回退默认乐谱字体)BUILTIN" },
    { "LOG_CJK_REG_FAIL", R"BUILTIN(中文字体注册失败: %1)BUILTIN" },
    { "WARN_CONF_TEXT_FONT_BAD", R"BUILTIN([警告] 配置的文本字体 %1 不是有效的字体文件(无法解析), 已忽略该字体)BUILTIN" },
    { "WARN_TEXT_FONT_MISSING", R"BUILTIN([警告] 文本字体不可用(未找到随包 Noto Sans CJK SC), 乐谱中的歌词/标题/文字标注等无法正确打印到图片)BUILTIN" },
    { "PROMPT_NO_TEXT_FONT", R"BUILTIN(文字无法正确输出到图片, 是否继续? (y/N): )BUILTIN" },
    { "LOG_TEXT_FONT_UNAVAILABLE", R"BUILTIN(文本字体不可用(未找到随包 Noto Sans CJK SC, 且 conf text-font/环境变量未指定有效字体)。)BUILTIN" },
    { "LOG_OPTIONS_FAIL", R"BUILTIN(应用 Verovio 选项失败, 使用默认值继续。)BUILTIN" },
    { "LOG_MXL_EXTRACT_FAIL", R"BUILTIN(.mxl 根文档提取失败, 回退 Verovio 内置解包(源版面/分页标记不可用)。)BUILTIN" },
    { "ERR_LOAD_FAIL", R"BUILTIN([错误] 无法读取乐谱: %1 (详见日志))BUILTIN" },
    { "LOG_LOAD_FAIL", R"BUILTIN(加载乐谱失败: %1
Verovio 日志: %2)BUILTIN" },
    { "LOG_ENCODED_BREAKS", R"BUILTIN(检测到源文件显式分页标记, 按源文件分页排版)BUILTIN" },
    { "PAPER_LANDSCAPE_SUFFIX", R"BUILTIN(横)BUILTIN" },
    { "LOG_PAPER_FIXED", R"BUILTIN(版面固定: %1 (%2×%3 mm))BUILTIN" },
    { "LOG_PAPER_AUTO_INIT", R"BUILTIN(版面自适应: 初始规格 %1 (%2×%3 mm))BUILTIN" },
    { "LOG_NONE_BREAKS_GEOM", R"BUILTIN(breaks=none: 单行连续输出, 幅面按内容 %1×%2 mm (--paper/--page-* 不生效))BUILTIN" },
    { "LOG_AUTO_GROW", R"BUILTIN(版面自适应 第%1轮: 放大到 %2 (%3×%4 mm))BUILTIN" },
    { "LOG_SCALE_FLOOR", R"BUILTIN(版面自适应: 排版缩放已达下限 10% (不能再低), 内容仍可能放不下, 保持现状)BUILTIN" },
    { "ERR_TOO_SMALL", R"BUILTIN([错误] 内容超出%1, 需将排版缩小到 %2% (低于提醒阈值 %3%, 谱面字体过小无法看清), 已拒绝转换。请改用更大版面(如 --paper a3/a2/a1/a0 或 auto, 或 --orientation landscape 横版); 或加 --force 允许继续缩放(警告不可关闭; 阈值可在安装目录 conf/mxl2jpg.conf 的 scale-warn-threshold 修改, 缩放下限 10% 固定)。)BUILTIN" },
    { "PAPER_CHOSEN", R"BUILTIN(所选版面)BUILTIN" },
    { "PAPER_MAX_A0", R"BUILTIN(最大规格(A0))BUILTIN" },
    { "LOG_FORCE_SCALE_WARN", R"BUILTIN([警告] 排版已缩小到 %1% (低于提醒阈值 %2%), 字体过小可能无法看清 (--force 已放行; 警告不可关闭))BUILTIN" },
    { "LOG_AUTO_SHRINK", R"BUILTIN(版面自适应 第%1轮: %2 放不下, 排版缩小到 %3%)BUILTIN" },
    { "WARN_SINGLE_PAGE_EXTEND", R"BUILTIN([警告] 内容过大: 已按最小缩放 %1% 将页面扩高到 %2 mm 以单页承接全部内容(XML 无分页标记, 不换页; 超出标准规格 A0)。)BUILTIN" },
    { "WARN_CLIPPED", R"BUILTIN([警告] 内容超出所选页面, 输出可能被裁切 (缩放已达下限 10% 或版面被固定)。)BUILTIN" },
    { "LOG_GEOM_DIAG", R"BUILTIN(版面诊断: 页面 %1×%2 (0.1mm), scale %3%, 首页 viewBox [%4])BUILTIN" },
    { "ERR_NO_PAGES", R"BUILTIN([错误] 乐谱没有可渲染的页面。)BUILTIN" },
    { "OUT_CONVERTING", R"BUILTIN(正在转换: %1 (共 %2 页))BUILTIN" },
    { "OUT_NONE_BREAKS", R"BUILTIN(  breaks=none: 单行连续输出, 幅面按内容 (页面规格设置不生效))BUILTIN" },
    { "OUT_PAPER_GREW", R"BUILTIN(  版面自适应: %1×%2 mm → %3×%4 mm (乐谱较大, 原页面放不下))BUILTIN" },
    { "OUT_SCALE_REDUCED", R"BUILTIN(  排版自动缩放: 100% → %1% (内容超出所选版面, 已缩小排版%2))BUILTIN" },
    { "OUT_SCALE_FORCE_WARN", R"BUILTIN(; [警告] 低于提醒阈值 %1%, 字体过小可能无法看清 (--force 已放行, 警告不可关闭))BUILTIN" },
    { "OUT_PAGE_SIZE", R"BUILTIN(  页面尺寸: %1 × %2 mm (图片 %3×%4 px @%5dpi, PDF 同尺寸))BUILTIN" },
    { "LOG_PARAMS", R"BUILTIN(转换参数: DPI %1, 格式 %2, 乐谱字体 %3%4)BUILTIN" },
    { "LOG_TEXT_FONT_PART", R"BUILTIN(, 文本字体: %1)BUILTIN" },
    { "LOG_PAGENUM_POS", R"BUILTIN(页码位置: %1)BUILTIN" },
    { "PAGENUM_BOTH", R"BUILTIN(页眉右上 + 页脚居中)BUILTIN" },
    { "PAGENUM_HEADER", R"BUILTIN(页眉右上)BUILTIN" },
    { "PAGENUM_FOOTER", R"BUILTIN(页脚居中)BUILTIN" },
    { "ERR_PAGES_ALL_OUT", R"BUILTIN([错误] --pages 选择的页全部超出范围 (有效范围 1-%1))BUILTIN" },
    { "ERR_PAGES_BAD", R"BUILTIN([错误] --pages 参数无效: %1 (有效范围 1-%2))BUILTIN" },
    { "OUT_ONLY_PAGES", R"BUILTIN(  仅转换第 %1 页 (共 %2 页))BUILTIN" },
    { "LOG_REFLOW_DIAG", R"BUILTIN(  [重排诊断] 第 %1 页: 探测行带 %2 条, 源结构 %3 行)BUILTIN" },
    { "LOG_REFLOW_ACTIVE", R"BUILTIN(行距重排: 逐页行槽铺页 (有标题页留页眉, 无标题页从内容顶起排, 残页不拉伸))BUILTIN" },
    { "LOG_REFLOW_SKIP", R"BUILTIN(行距重排: 行带探测与源结构不一致, 保留原始行距)BUILTIN" },
    { "LOG_EMPTY_SVG", R"BUILTIN(第 %1 页 SVG 为空。)BUILTIN" },
    { "LOG_PDF_PAGE_WRITTEN", R"BUILTIN(PDF 第 %1 页已写入 (%2/%3))BUILTIN" },
    { "OUT_PDF_DONE", R"BUILTIN(  已生成 %1 (%2 页, %3 KB))BUILTIN" },
    { "WARN_PDF_PARTIAL", R"BUILTIN(  [警告] PDF 部分页面生成失败 (详见日志))BUILTIN" },
    { "LOG_PDF_PARTIAL", R"BUILTIN(PDF 部分页失败: %1)BUILTIN" },
    { "ERR_PDF_FAIL", R"BUILTIN(  [错误] PDF 生成失败 (详见日志))BUILTIN" },
    { "LOG_PDF_FAIL", R"BUILTIN(PDF 生成失败: %1)BUILTIN" },
    { "LOG_MEM_THROTTLE", R"BUILTIN(内存限流: 单页光栅化约需 %1 MB, 并发降到 %2 线程)BUILTIN" },
    { "LOG_PARALLEL", R"BUILTIN(并行光栅化: %1 页, %2 线程)BUILTIN" },
    { "ERR_PAGE_FAIL", R"BUILTIN(  [错误] 第 %1 页生成失败 (详见日志))BUILTIN" },
    { "LOG_PAGE_FAIL", R"BUILTIN(第 %1 页渲染失败: %2)BUILTIN" },
    { "OUT_GENERATED", R"BUILTIN(  已生成)BUILTIN" },
    { "OUT_DONE", R"BUILTIN(完成: %1)BUILTIN" },
    { "ERR_SVG_WRITE", R"BUILTIN(svg 写入失败)BUILTIN" },
    { "ERR_JPG_WRITE", R"BUILTIN(jpg 写入失败)BUILTIN" },
    { "ERR_PNG_WRITE", R"BUILTIN(png 写入失败)BUILTIN" },
    { "ERR_NO_VALID_PAGES", R"BUILTIN(无有效页面)BUILTIN" },
    { "ERR_PDF_PAGE", R"BUILTIN(第 %1 页: %2)BUILTIN" },
    { "ERR_PDF_CANNOT_WRITE", R"BUILTIN(无法写入 )BUILTIN" },
    { "ERR_PDF_NEWPAGE", R"BUILTIN(第 %1 页: newPage 失败)BUILTIN" },
    { "ERR_SVG_EMPTY", R"BUILTIN(SVG 内容为空)BUILTIN" },
    { "ERR_SVG_PARSE", R"BUILTIN(SVG 解析失败(QtSvg))BUILTIN" },
    { "ERR_SVG_NO_SIZE", R"BUILTIN(无法确定 SVG 尺寸(既无 viewBox 也无 width/height))BUILTIN" },
    { "ERR_BITMAP_ALLOC", R"BUILTIN(无法分配 %1x%2 光栅位图(约 %3 MB), 请降低 --dpi 或 --threads)BUILTIN" },
    { "ERR_PAINTER_INIT", R"BUILTIN(QPainter 初始化失败)BUILTIN" },
    { "ERR_GRAY_ALLOC", R"BUILTIN(无法分配 %1x%2 灰度图)BUILTIN" },
    { "ERR_SELFTEST", R"BUILTIN(QtSvg 自检渲染失败: )BUILTIN" },
    { "ERR_WATERMARK_LOAD", R"BUILTIN([错误] 无法加载水印图片: %1)BUILTIN" },
    { "LOG_WATERMARK", R"BUILTIN(水印: %1 (不透明度 %2%, 宽度占页宽 %3%))BUILTIN" },
    { nullptr, nullptr }
};

// 键顺序清单(与上表一致), 供运行时校验外部语言库的表序/键数
static const char *const s_builtinLangKeys[] = {
    "ERR_PREFIX",
    "WARN_PREFIX",
    "USAGE_TEXT",
    "ERR_MISSING_VALUE",
    "ERR_NEED_INT",
    "ERR_OUT_OF_RANGE",
    "ERR_BAD_PAPER",
    "ERR_BAD_ORIENT",
    "ERR_BAD_BREAKS",
    "ERR_BAD_SIMD",
    "WARN_SIMD_FALLBACK",
    "LOG_SIMD_LEVEL",
    "ERR_BAD_PAGENUM",
    "ERR_UNKNOWN_OPT",
    "ERR_BAD_FORMAT",
    "ERR_EMPTY_FORMAT",
    "ERR_NO_INPUT",
    "ERR_NO_OUTPUT",
    "ERR_ORIENT_NEEDS_PAPER",
    "WARN_CONF_BAD_VALUE",
    "WARN_CONF_UNKNOWN_KEY",
    "WARN_CONF_ORIENT_IGNORED",
    "WARN_ENV_BAD_VALUE",
    "WARN_CONF_MISSING",
    "ERR_FONT_PATH_ILLEGAL",
    "PROMPT_OVERWRITE",
    "WARN_XML_TRUNCATED",
    "ERR_RASTER_UNAVAILABLE",
    "LOG_QTSVG_INIT_FAIL",
    "LOG_CPP_EXCEPTION",
    "LOG_CPP_EXCEPTION_UNKNOWN",
    "LOG_DLL_MISSING",
    "LOG_SEH_EXCEPTION",
    "ERR_FILE_NOT_FOUND",
    "LOG_NO_DATA_DIR",
    "LOG_BRAVURA_REG_FAIL",
    "LOG_RESOURCE_PATH_FAIL",
    "LOG_MUSIC_FONT_MISSING",
    "LOG_MUSIC_FONT_CORRUPT",
    "LOG_MUSIC_FONT_UNAVAILABLE",
    "ERR_MUSIC_FONT_UNAVAILABLE",
    "WARN_CONF_MUSIC_FONT_BAD",
    "LOG_CJK_REG_FAIL",
    "WARN_CONF_TEXT_FONT_BAD",
    "WARN_TEXT_FONT_MISSING",
    "PROMPT_NO_TEXT_FONT",
    "LOG_TEXT_FONT_UNAVAILABLE",
    "LOG_OPTIONS_FAIL",
    "LOG_MXL_EXTRACT_FAIL",
    "ERR_LOAD_FAIL",
    "LOG_LOAD_FAIL",
    "LOG_ENCODED_BREAKS",
    "PAPER_LANDSCAPE_SUFFIX",
    "LOG_PAPER_FIXED",
    "LOG_PAPER_AUTO_INIT",
    "LOG_NONE_BREAKS_GEOM",
    "LOG_AUTO_GROW",
    "LOG_SCALE_FLOOR",
    "ERR_TOO_SMALL",
    "PAPER_CHOSEN",
    "PAPER_MAX_A0",
    "LOG_FORCE_SCALE_WARN",
    "LOG_AUTO_SHRINK",
    "WARN_SINGLE_PAGE_EXTEND",
    "WARN_CLIPPED",
    "LOG_GEOM_DIAG",
    "ERR_NO_PAGES",
    "OUT_CONVERTING",
    "OUT_NONE_BREAKS",
    "OUT_PAPER_GREW",
    "OUT_SCALE_REDUCED",
    "OUT_SCALE_FORCE_WARN",
    "OUT_PAGE_SIZE",
    "LOG_PARAMS",
    "LOG_TEXT_FONT_PART",
    "LOG_PAGENUM_POS",
    "PAGENUM_BOTH",
    "PAGENUM_HEADER",
    "PAGENUM_FOOTER",
    "ERR_PAGES_ALL_OUT",
    "ERR_PAGES_BAD",
    "OUT_ONLY_PAGES",
    "LOG_REFLOW_DIAG",
    "LOG_REFLOW_ACTIVE",
    "LOG_REFLOW_SKIP",
    "LOG_EMPTY_SVG",
    "LOG_PDF_PAGE_WRITTEN",
    "OUT_PDF_DONE",
    "WARN_PDF_PARTIAL",
    "LOG_PDF_PARTIAL",
    "ERR_PDF_FAIL",
    "LOG_PDF_FAIL",
    "LOG_MEM_THROTTLE",
    "LOG_PARALLEL",
    "ERR_PAGE_FAIL",
    "LOG_PAGE_FAIL",
    "OUT_GENERATED",
    "OUT_DONE",
    "ERR_SVG_WRITE",
    "ERR_JPG_WRITE",
    "ERR_PNG_WRITE",
    "ERR_NO_VALID_PAGES",
    "ERR_PDF_PAGE",
    "ERR_PDF_CANNOT_WRITE",
    "ERR_PDF_NEWPAGE",
    "ERR_SVG_EMPTY",
    "ERR_SVG_PARSE",
    "ERR_SVG_NO_SIZE",
    "ERR_BITMAP_ALLOC",
    "ERR_PAINTER_INIT",
    "ERR_GRAY_ALLOC",
    "ERR_SELFTEST",
    "ERR_WATERMARK_LOAD",
    "LOG_WATERMARK",
};
