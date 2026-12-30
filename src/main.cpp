// mxl2jpg — 将 MusicXML(压缩 .mxl / 未压缩 .xml、.musicxml) 转成黑白 JPG(可选 100~600 dpi)
// 纯命令行工具。
//
// 原理:
//   1. 用 Verovio 把乐谱排版并输出为 SVG(纯矢量, 文字也转成路径 svgTextAsPaths)。
//   2. 用 QtSvg 把该 SVG 按目标 DPI 光栅化为灰度位图。
//   3. 二值化(黑白两色)后保存为灰度 JPEG; PDF 则把同一张位图按 dpi 内嵌。
//
// 依赖: Qt6 (Core/Gui/Concurrent/Xml/Svg) + Verovio。
//       运行时均随包分发(exe 同目录), 目标机器无需安装任何库。
//
// 本文件只保留程序入口与异常兜底; 各功能分散在:
//   console.*  控制台输出与日志
//   cli.*      命令行解析
//   xmlprep.*  MusicXML 预处理(credit / part-label)
//   sourcelayout.* 源分页/页面几何解析
//   reflow.*   等高行槽重排
//   fonts.*    字体/资源定位
//   svgutil.*  SVG 展平
//   svgraster.* QtSvg 光栅化后端
//   render.*   光栅化/页码/单页输出
//   convert.*  单文件转换主流程

#include <QGuiApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QString>
#include <QStringList>

#include <cctype>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "cli.h"
#include "console.h"
#include "convert.h"
#include "config.h"
#include "simd.h"
#include "svgraster.h"

// baseName 相同的多个输入会写到同一输出目录并相互覆盖: 列出冲突并交互询问是否继续。
// 返回 true = 继续转换; false = 用户拒绝覆盖(应退出且不转换)。
static bool basenameOverwriteConfirmed(const Args &args)
{
    // 按 (输出目录, baseName) 分组
    QHash<QString, QStringList> byKey;
    for (const QString &in : args.inputs) {
        const QFileInfo fi(in);
        const QString outDir = args.outputDir.isEmpty() ? fi.absolutePath() : args.outputDir;
        const QString key = outDir + QLatin1Char('\n') + fi.completeBaseName();
        byKey[key].append(in);
    }

    QStringList colliding;
    for (auto it = byKey.cbegin(); it != byKey.cend(); ++it)
        if (it.value().size() >= 2) colliding += it.value();
    if (colliding.isEmpty()) return true;

    QString list;
    for (int i = 0; i < colliding.size(); ++i) {
        if (i) list += QLatin1Char('\n');
        list += QStringLiteral("  ") + colliding.at(i);
    }
    QTextStream &out = makeOut();
    out << TR(PROMPT_OVERWRITE).arg(list);
    out.flush();
    std::fflush(stdout);

    std::string line;
    int c;
    while ((c = std::fgetc(stdin)) != EOF && c != '\n' && c != '\r')
        line += static_cast<char>(c);
    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back())))
        line.pop_back();
    for (char &ch : line)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return line == "y" || line == "yes";
}

static int runAppImpl(int argc, char **argv, const QStringList &qargs)
{
    Args args;
    const QString progName = qargs.value(0);

    // 先解析命令行（含 -h/--help/-v/--version），**不先建 QGuiApplication**：
    // QGuiApplication 首次构造会加载平台插件(macOS QCocoa 还要扫描系统字库,
    // 冷启动要数秒)，连 --help 也被拖慢；命令行解析只碰 QtCore（无界面），
    // 可先廉价地做掉并秒回。Windows 上同样受益。
    const CliStatus st = parseCli(args, qargs, progName);
    if (st == CliStatus::ExitOk) return 0;
    if (st == CliStatus::ExitError) return 2;

    // 同名 baseName 的多个输入会写到同一目录并相互覆盖: 先提示, 用户拒绝则退出。
    if (!basenameOverwriteConfirmed(args)) return 0;

    // 到这里才真正需要渲染，再建 QGuiApplication。
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName("mxl2jpg");

    // SIMD 像素核选择: 必须在任何光栅化(含 svgPrepare 预热)之前, 主线程定一次。
    // 显式指定而本机不支持: 警告并自动回退到本机最高档(同一二进制可跨新老机器部署)。
    mxl::simd::init(args.simd);
    if (mxl::simd::fellBack())
        errLine(TR(WARN_SIMD_FALLBACK)
                    .arg(mxl::simd::requested(),
                         QString::fromLatin1(mxl::simd::levelName(mxl::simd::active()))));
    appendLog(TR(LOG_SIMD_LEVEL)
                  .arg(QString::fromLatin1(mxl::simd::levelName(mxl::simd::active())),
                       mxl::simd::requested()));

    // 提前初始化光栅化后端, 两个目的:
    //   1) 缺 DLL 时给出一条人读得懂的错误, 而不是等到转换中途报一堆
    //      光栅失败(或启动就弹 0xC0000135 系统对话框)。
    //   2) 先在主线程跑一遍完整链路, 把光栅 paint engine 的全局初始化
    //      做完, 之后 QtConcurrent 多线程光栅化才稳妥。
    std::string rerr;
    if (!mxl::svgPrepare(&rerr)) {
        errLine(TR(ERR_RASTER_UNAVAILABLE));
        appendLog(TR(LOG_QTSVG_INIT_FAIL).arg(QString::fromStdString(rerr)));
        return 1;
    }

    int rc = 0;
    for (const QString &input : args.inputs) {
        if (convertOne(input, args) != 0) rc = 1;
    }
    return rc;
}

// 顶层异常兜底: 捕获 C++ 异常, 静默退出 + 写日志
static int runApp(int argc, char **argv, const QStringList &qargs)
{
    try {
        return runAppImpl(argc, argv, qargs);
    }
    catch (const std::exception &e) {
        appendLog(TR(LOG_CPP_EXCEPTION).arg(QString::fromUtf8(e.what())));
        return 1;
    }
    catch (...) {
        appendLog(TR(LOG_CPP_EXCEPTION_UNKNOWN));
        return 1;
    }
}

#ifdef _WIN32
// SEH 包装: 捕获底层异常(访问越界 / 延迟加载 DLL 失败等), 静默退出 + 写日志。
// 不做逐 DLL 存在性检查——调用时失败即抛异常, 这里统一兜底。
// 记录 SEH 异常 (独立函数, 避免在 __try 函数内构造需要展开的 C++ 对象)
static void logSehFailure(DWORD code)
{
    // 0xC06D007E = VcppException(SEVERITY_ERROR, ERROR_MOD_NOT_FOUND): 延迟加载 DLL 失败
    if (code == 0xC06D007E)
        appendLog(TR(LOG_DLL_MISSING));
    else
        appendLog(TR(LOG_SEH_EXCEPTION).arg(code, 8, 16, QLatin1Char('0')));
}

static int callRunAppSeh(int argc, char **argv, const QStringList &qargs)
{
    __try {
        return runApp(argc, argv, qargs);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        logSehFailure(::GetExceptionCode());
        return 1;
    }
}

// Windows: 用 wmain 拿 Unicode 参数, 不受控制台代码页(GBK/UTF-8)影响;
// 中文路径在 GBK 控制台下也能正确传入。
int wmain(int argc, wchar_t *argv[])
{
    // 抑制 Win32 错误对话框(缺依赖库/严重错误/崩溃), 改为静默 + 日志
    ::SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX | SEM_NOGPFAULTERRORBOX);

    QStringList qargs;
    static std::vector<QByteArray> storage;
    static std::vector<char *> ptrs;
    storage.reserve((size_t)argc);
    ptrs.reserve((size_t)argc + 1);
    for (int k = 0; k < argc; ++k) {
        qargs << QString::fromWCharArray(argv[k]);
        storage.push_back(qargs.last().toUtf8());
        ptrs.push_back(storage.back().data());
    }
    ptrs.push_back(nullptr);
    return callRunAppSeh(argc, ptrs.data(), qargs);
}
#else
int main(int argc, char *argv[])
{
    QStringList qargs;
    for (int k = 0; k < argc; ++k) qargs << QString::fromLocal8Bit(argv[k]);
    return runApp(argc, argv, qargs);
}
#endif