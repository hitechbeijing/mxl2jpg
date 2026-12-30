#pragma once

#include "config.h"

#include <QString>
#include <QStringList>
#include <string>
#include <vector>

// 命令行参数 (全部在解析期填充; 转换期只读)
// 默认值来源: 安装目录 conf/mxl2jpg.conf (appconf) > 编译期 CFG_* 兜底;
// 命令行显式选项优先于两者。下面的初始化值仅为 conf 缺失时的兜底。
struct Args {
    QStringList inputs;
    QString outputDir;          // 输出目录 (必填, 缺失时 parseCli 报错)
    int dpi = CFG_DEFAULT_DPI;            // 可选范围 CFG_DPI_MIN ~ CFG_DPI_MAX (config.h)
    int quality = CFG_DEFAULT_QUALITY;    // JPEG 质量
    int threshold = CFG_DEFAULT_THRESHOLD; // 二值化阈值
    int pageHeight = 0;         // 0 = 默认(源声明或 A4 2970, 单位 0.1mm)
    int pageWidth = 0;          // 0 = 默认(源声明或 A4 2100)
    QString paper;              // 版面规格: 空/auto=自适应(A6~A0); a6|a5|a4|a3|a2|a1|a0=固定规格, 放不下自动缩排版
    bool landscape = false;     // 纸张方向: false=竖向(默认) true=横向; 仅对 --paper 固定规格生效
    bool force = false;         // --force: 允许缩排低于提醒阈值; 警告必输出(不可关)。
                                // 阈值默认 50%, 可在 conf/mxl2jpg.conf 改; 缩放下限 10% 硬限制不可改
    int threads = 0;            // 并行光栅化线程数 (0 = 自动按 CPU 核数, 上限见 threads-cap 配置)
    QString simd = QStringLiteral(CFG_DEFAULT_SIMD); // SIMD 档: auto/scalar/avx2/avx512 (见 simd.h)
    QString breaks;             // 分页符策略: 空=自动检测; none|auto|line|smart|encoded
    bool reflow = true;         // 显式分页谱: 逐页等高行槽重排(有标题页留页眉, 无标题页从内容顶起排, 残页不拉伸)
    int pageNum = 0;            // 页码: 0=不加 1=页眉右上 2=页脚居中 3=两者
    QString pages;              // 页选择, 如 "3" / "1-4" / "1,3,5-7" (空=全部)
    bool outJpg = true;         // 输出格式开关 (默认 jpg+png)
    bool outPng = true;
    bool outPdf = false;
    bool outSvg = false;
    bool formatGiven = false;
    QString formatRaw;          // --format 原始值
    bool mono = true;           // 是否二值化(纯黑白)
    QString watermark;          // 水印 logo 图片路径 (空=无水印); 有水印时强制 RGB 输出
    int watermarkOpacity = CFG_DEFAULT_WATERMARK_OPACITY; // 水印不透明度 0-100
    int watermarkScale = CFG_DEFAULT_WATERMARK_SCALE;     // logo 宽度占页宽百分比 1-100
};

// parseCli 的返回语义
enum class CliStatus {
    Proceed,    // 解析成功, 继续转换
    ExitOk,     // 已处理(--help / --version), 调用方以 0 退出
    ExitError   // 参数错误, 调用方以 2 退出
};

void printUsage(const QString &argv0, bool toStderr = false);

// 解析页选择规格, 如 "3" / "1-4" / "1,3,5-7"; 结果升序去重并截断到 [1,maxPage]
bool parsePageSpec(const QString &specIn, int maxPage, std::vector<int> &out, std::string &badToken);

// 解析命令行(跳过 argv[0])。qargs 为统一编码后的参数表, progName 为程序名(供 --help 展示)。
// 参数不全/不合法(含缺输入文件、缺 -o)时打印错误原因与帮助并返回 ExitError。
CliStatus parseCli(Args &args, const QStringList &qargs, const QString &progName);