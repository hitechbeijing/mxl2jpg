#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

#include "config.h"

// ============================================================================
// 运行时配置文件 (安装目录 conf/ 子目录, 三平台同一布局)
//
// 配置查找顺序: conf/mxl2jpg.conf(用户自建) > conf/mxl2jpg.conf.default(随包默认
// 配置, 只读勿改); 用户未建 mxl2jpg.conf 时即以 .default 为准(默认语言 zh_CN)。
// 两者都缺失时才回退内置默认值(language=auto 按系统区域)。
//
// 用户可改: 界面语言 / 字体 / 默认参数 / 版面默认值 / 资源限额 / 缩放提醒阈值。
// 优先级: 命令行显式选项 > 环境变量 > 配置文件 > 编译期默认值(config.h 的 CFG_*)。
// 非法值回退并记录警告(由 cli 在语言库就绪后统一打印)。
//
// 硬限制不可配置: 排版缩放下限 10% (convert.cpp 内硬编码)。
//
// 字体自定义: 乐谱字体(music-font)与文本字体(text-font)都可换, 但字体文件必须
// 放在程序安装目录的 fonts/ 下, 配置里**只允许写文件名**(不带路径)。
// 乐谱字体需同目录配套 SMuFL 元数据(Bravura.json 或 <同名>.json)。
//
// 环境变量配置(Docker 友好): 每个键对应 MXL2JPG_<大写键, '-'→'_'>,
// 如 MXL2JPG_LANGUAGE / MXL2JPG_DPI / MXL2JPG_SCALE_WARN_THRESHOLD;
// docker run -e 即可覆盖, 无需挂载配置文件。
//
// 格式: UTF-8 文本, 每行 key = value; '#' 或 ';' 开头为整行注释; 不支持行尾注释。
// 环境变量 MXL2JPG_CONF 可指定其它配置文件(开发/测试用)。
//
// 本模块不依赖语言库(不调 TR): 语言库加载本身要先读本模块的 language 配置。
// 加载一次后只读(线程安全); 构造 QCoreApplication 之前可用(--help 路径)。
// ============================================================================

namespace appconf {

// 非法配置值记录 (key + 原始值), 由 cli 用 TR(WARN_CONF_BAD_VALUE) 打印
struct BadValue {
    QString key;
    QString value;
};

struct Conf {
    // ---- 语言与字体 ----
    QString language = QStringLiteral("auto"); // 已解析: zh_CN / zh_TW / en_US / en_UK (auto 按系统区域)
    QString textFont;                 // 文本/歌词字体 (空=随包 Noto; 已解析为安装目录 fonts/ 内绝对路径)
    QString musicFont;                // 乐谱字体 otf (空=随包 Bravura; 同上, 需同目录 .json 元数据)

    // ---- 默认参数 (命令行未显式指定时生效) ----
    int dpi = CFG_DEFAULT_DPI;
    int quality = CFG_DEFAULT_QUALITY;
    int threshold = CFG_DEFAULT_THRESHOLD;
    QString format = QStringLiteral("jpg,png"); // 原始格式列表, cli 解析
    int threads = 0;                  // 0 = 自动按核数
    QString breaks;                   // 空 = 按 XML 自动检测
    bool reflow = true;
    bool mono = true;
    int pageNum = 0;                  // 0=none 1=header 2=footer 3=both
    QString paper;                    // 空/auto = 自适应
    bool landscape = false;           // 仅 paper 固定规格时生效

    // ---- 版面默认值 (0.1mm) ----
    // page-width/page-height 显式设置时与 CLI --page-width/--page-height 同语义(固定版面);
    // 未设置则保持“auto”: 按源声明或 A4 自适应(源文件声明优先)。
    int pageWidth = CFG_DEFAULT_PAGE_W;
    int pageHeight = CFG_DEFAULT_PAGE_H;
    int margin = CFG_DEFAULT_MARGIN;
    bool pageWidthSet = false;        // 已在配置/环境变量中显式设置(用于固定版面语义)
    bool pageHeightSet = false;

    // ---- 资源限额 ----
    // 0 = 自动(自适应本机): threads-cap -> 逻辑核数; raster-mem-budget-mb -> 物理内存约 60%
    // (见 appconf.cpp resolveAutoLimits)。显式 >0 则固定。
    int threadsCap = CFG_AUTO_THREADS_CAP;       // --threads 0 自动模式的线程数上限
    int rasterMemBudgetMb = CFG_RASTER_MEM_BUDGET_MB; // 光栅化内存预算 MB(软上限)

    // ---- SIMD 像素核 (可选加速档) ----
    // auto/scalar/avx2/avx512; auto=按 CPU 自动选最高, 不支持自动回退(见 simd.h)
    QString simd = QStringLiteral(CFG_DEFAULT_SIMD);

    // ---- 排版缩放提醒阈值 (%) ----
    // 自动缩排跌破该值: 默认拒绝, --force 放行(警告必输出)。
    // 有效范围 10~100; 缩放下限 10% 为硬限制, 不在此配置。
    int scaleWarnThreshold = CFG_DEFAULT_SCALE_WARN;

    // ---- 加载诊断 ----
    QString filePath;                 // 实际读取的配置文件路径 (不存在时为空)
    QString missingConfPath;          // MXL2JPG_CONF 指定但不存在/无法打开的路径(非空=需提醒)
    QVector<BadValue> badValues;      // 配置文件非法值(已回退)
    QVector<BadValue> badEnvValues;   // 环境变量非法值(key=变量名; 已回退)
    QVector<BadValue> fontPathErrors; // 字体项写了完整路径(应只写文件名) —— 硬错误, 不静默回退
    QStringList unknownKeys;          // 未知条目(已忽略)
    bool orientIgnored = false;       // orientation=landscape 但 paper=auto, 已忽略
};

// 读取并解析配置文件(进程内只执行一次, 线程安全)。文件缺失时返回全默认值。
const Conf &get();

// exe 真实所在目录 (经 symlink 调用也能定位; 构造 QCoreApplication 之前可用)。
// lang.cpp 的语言库定位同样使用此函数。
QString appDir();

} // namespace appconf