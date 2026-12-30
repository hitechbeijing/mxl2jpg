#pragma once

// ============================================================================
// mxl2jpg 总编译配置 (master compile-time configuration)
//
// 本文件是唯一的编译期配置入口, 集中管理:
//   1. 默认参数与资源限额等编译期常量 (CFG_*)
//
// 运行时配置: 安装目录 conf/mxl2jpg.conf (见 appconf.h; 未建用户配置时用随包
// 默认配置 conf/mxl2jpg.conf.default, 默认语言 zh_CN) 可改语言/字体/默认参数/版面默认值/
// 资源限额/缩放提醒阈值; 命令行显式选项优先。本文件的 CFG_* 是
// 配置文件缺失/条目非法时的兜底默认值。
//
// 显示语言是**运行时**决定的: 四种语言库一次全部编出, 随包放在 exe 旁 lang/ 下
//   Windows: lang/mxl2jpg_lang_<id>.dll  macOS: lang/libmxl2jpg_lang_<id>.dylib
//   Linux: lang/libmxl2jpg_lang_<id>.so   (<id> = zh_CN / zh_TW / en_US / en_UK)
// 程序按 conf/mxl2jpg.conf 的 language 选择加载哪个; 换语言 = 改配置文件, 无需替换文件。
// 语言库缺失/损坏时逐键回退 exe 内置的 zh_CN 兜底表(src/lang_builtin.h)。
//
// 文案规则: 所有用户可见文案(帮助/错误/警告/日志)一律经 TR() 取自
//   src/lang/zh_CN.h / zh_TW.h / en.h + en_US.h + en_UK.h (键清单见 src/lang/keys.h);
//   新增文案时在 keys.h 加一行 X(KEY), 各语言文件各加同名宏
//   (占位符 %1/%2... 保持一致), 再跑 node tools/gen-lang-tables.mjs
//   重新生成 lang.def 与内置兜底表。代码注释保持中文, 不进二进制。
//
// 注意: 修改 CFG_DEFAULT_* / CFG_DPI_* 后, 需同步更新 lang/*.h 中
//   USAGE_TEXT 帮助文本里引用的默认值/范围描述, 以及默认配置源 mxl2jpg.conf.default。
// ============================================================================

#include <QString>

#include "lang.h"   // TR() 与运行时语言加载

// ---------------------------------------------------------------------------
// 1. 程序标识
// ---------------------------------------------------------------------------
#define CFG_APP_NAME "mxl2jpg"
// 版本号唯一来源: 编译期直接读本宏 (--version 输出等)。改版本只改这一处。
#define CFG_APP_VERSION "1.0-RC3"

// ---------------------------------------------------------------------------
// 2. 默认参数 (命令行未显式指定时生效; 帮助文本中的默认值描述需同步)
// ---------------------------------------------------------------------------
inline constexpr int CFG_DEFAULT_DPI = 300;        // 输出分辨率
inline constexpr int CFG_DPI_MIN = 100;            // --dpi 下限
inline constexpr int CFG_DPI_MAX = 1200;           // --dpi 上限
inline constexpr int CFG_DEFAULT_QUALITY = 95;     // JPEG 质量 0-100
inline constexpr int CFG_DEFAULT_THRESHOLD = 128;  // 二值化阈值 0-255
inline constexpr int CFG_DEFAULT_WATERMARK_OPACITY = 20; // 水印不透明度 0-100
inline constexpr int CFG_DEFAULT_WATERMARK_SCALE = 15;   // logo 宽度占页宽百分比 1-100

// ---------------------------------------------------------------------------
// 3. 版面默认值 (单位 0.1mm; 源文件声明优先于这里的兜底值)
// ---------------------------------------------------------------------------
inline constexpr int CFG_DEFAULT_PAGE_W = 2100;    // A4 宽 210mm
inline constexpr int CFG_DEFAULT_PAGE_H = 2970;    // A4 高 297mm
inline constexpr int CFG_DEFAULT_MARGIN = 50;      // 四边默认边距 5mm

// ---------------------------------------------------------------------------
// 4. 资源限额 (并行光栅化)
// ---------------------------------------------------------------------------
// 两个限额默认 0 = 自动, 按本机资源自适应(见 appconf.cpp 的 resolveAutoLimits):
//   threads-cap          0=自动 -> 逻辑核数(QThread::idealThreadCount), 仍受 1..256 夹取
//                        (256 覆盖 128 核/256 线程级工作站)
//   raster-mem-budget-mb 0=自动 -> 物理内存约 60% (下限 2048MB, 上限 262144MB=256GB);
//                                 探测失败回退 2048MB。显式 >0 则固定不变。
// 现代机器普遍 16GB+ 甚至 64GB 内存、多核, 旧写死的 8 线程 / 2GB 预算严重吃不饱,
// 故默认改为自适应, 让并行光栅化吃满本机内存与核数; 内存仍是软上限(超限只降并发,
// 不会 OOM)。需要固定行为时用配置文件/环境变量显式设这两个键。
inline constexpr int CFG_AUTO_THREADS_CAP = 0;
inline constexpr int CFG_RASTER_MEM_BUDGET_MB = 0;

// ---------------------------------------------------------------------------
// 5. 排版缩放提醒阈值 (%)
// ---------------------------------------------------------------------------
// 自动缩排跌破该值: 默认拒绝转换, --force 放行(警告必输出, 不可关)。
// 用户可在 conf/mxl2jpg.conf 的 scale-warn-threshold 修改(有效范围 10~100)。
inline constexpr int CFG_DEFAULT_SCALE_WARN = 50;

// 说明: 排版缩放下限 10% 是产品硬限制(不可配置), 保留在 convert.cpp 内硬编码。

// ---------------------------------------------------------------------------
// 6. SIMD 像素核 (灰度/二值化转换, 可选加速档)
// ---------------------------------------------------------------------------
// auto = 运行时按 CPUID+XGETBV 选本机支持的最高档 (avx512 > avx2 > scalar);
// 显式指定而本机不支持时警告并自动回退。见 src/simd*.cpp;
// conf 的 simd / --simd / 环境变量 MXL2JPG_SIMD 可覆盖。
#define CFG_DEFAULT_SIMD "auto"
