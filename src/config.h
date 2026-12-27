#pragma once

// ============================================================================
// mxl2jpg 总编译配置 (master compile-time configuration)
//
// 本文件是唯一的编译期配置入口, 集中管理:
//   1. 默认参数与资源限额等编译期常量 (CFG_*)
//   2. 随包默认语言 (MXL2JPG_LANG, 只决定构建时把哪个语言库放到 exe 旁)
//
// 显示语言是**运行时**决定的: 程序启动时从 exe 旁动态加载语言库
//   Windows: mxl2jpg_lang.dll  macOS: libmxl2jpg_lang.dylib  Linux: libmxl2jpg_lang.so
// 换语言 = 用另一种语言编出的同名文件替换这一个文件, 主程序不需要重编/重新打包。
// 语言库缺失/损坏时逐键回退 exe 内置的 zh_CN 兜底表(src/lang_builtin.h)。
//
// 文案规则: 所有用户可见文案(帮助/错误/警告/日志)一律经 TR() 取自
//   src/lang/zh_CN.h / zh_TW.h / en_US.h (键清单见 src/lang/keys.h);
//   新增文案时在 keys.h 加一行 X(KEY), 三个语言文件各加同名宏
//   (占位符 %1/%2... 保持一致), 再跑 node tools/gen-lang-tables.mjs
//   重新生成 lang.def 与内置兜底表。代码注释保持中文, 不进二进制。
//
// 注意: 修改 CFG_DEFAULT_* / CFG_DPI_* 后, 需同步更新 lang/*.h 中
//   USAGE_TEXT 帮助文本里引用的默认值/范围描述。
// ============================================================================

#include <QString>

#include "lang.h"   // TR() 与运行时语言加载

// ---------------------------------------------------------------------------
// 1. 程序标识
// ---------------------------------------------------------------------------
#define CFG_APP_NAME "mxl2jpg"
// 版本号唯一来源: 编译期直接读本宏 (--version 输出等)。改版本只改这一处。
#define CFG_APP_VERSION "1.0-RC1"

// ---------------------------------------------------------------------------
// 2. 默认参数 (命令行未显式指定时生效; 帮助文本中的默认值描述需同步)
// ---------------------------------------------------------------------------
inline constexpr int CFG_DEFAULT_DPI = 300;        // 输出分辨率
inline constexpr int CFG_DPI_MIN = 100;            // --dpi 下限
inline constexpr int CFG_DPI_MAX = 1200;           // --dpi 上限
inline constexpr int CFG_DEFAULT_QUALITY = 95;     // JPEG 质量 0-100
inline constexpr int CFG_DEFAULT_THRESHOLD = 128;  // 二值化阈值 0-255

// ---------------------------------------------------------------------------
// 3. 版面默认值 (单位 0.1mm; 源文件声明优先于这里的兜底值)
// ---------------------------------------------------------------------------
inline constexpr int CFG_DEFAULT_PAGE_W = 2100;    // A4 宽 210mm
inline constexpr int CFG_DEFAULT_PAGE_H = 2970;    // A4 高 297mm
inline constexpr int CFG_DEFAULT_MARGIN = 50;      // 四边默认边距 5mm

// ---------------------------------------------------------------------------
// 4. 资源限额 (并行光栅化)
// ---------------------------------------------------------------------------
inline constexpr int CFG_AUTO_THREADS_CAP = 8;         // --threads 0(自动)时的线程数上限
inline constexpr int CFG_RASTER_MEM_BUDGET_MB = 2048;  // 光栅化内存预算, 超限自动降并发

// 说明: 排版缩放下限 10% 与 --force 阈值 50% 是产品约定(固定不可配置),
//       故保留在 convert.cpp 内硬编码, 不放入本配置。
