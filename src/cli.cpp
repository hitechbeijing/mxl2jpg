#include "cli.h"

#include <QFileInfo>
#include <QtGlobal>

#include <algorithm>

#include "appconf.h"
#include "config.h"
#include "console.h"
#include "simd.h"
#include "vrv/toolkit.h"

void printUsage(const QString &argv0, bool toStderr)
{
    QTextStream &out = toStderr ? makeErr() : makeOut();
    const QString prog = QFileInfo(argv0).fileName(); // 只打印程序名, 不打印完整路径
    out << TR(USAGE_TEXT).arg(prog);
    out.flush();
}

bool parsePageSpec(const QString &specIn, int maxPage, std::vector<int> &out, std::string &badToken)
{
    out.clear();
    QString s = specIn;
    s.remove(' ');
    const QStringList tokens = s.split(',', Qt::SkipEmptyParts);
    for (const QString &t : tokens) {
        const int dash = t.indexOf('-');
        if (dash < 0) {
            bool ok = false;
            const int v = t.toInt(&ok);
            if (!ok || v < 1) { badToken = t.toStdString(); return false; }
            out.push_back(v);
        }
        else {
            bool ok1 = false, ok2 = false;
            const int a = t.left(dash).toInt(&ok1);
            const int b = t.mid(dash + 1).toInt(&ok2);
            if (!ok1 || !ok2 || a < 1 || b < a) { badToken = t.toStdString(); return false; }
            for (int v = a; v <= b; ++v) out.push_back(v);
        }
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    out.erase(std::remove_if(out.begin(), out.end(),
                             [maxPage](int v) { return v > maxPage; }),
              out.end());
    return !out.empty();
}

// 解析格式列表(jpg/jpeg/png/pdf/svg/all, 逗号分隔)并置位输出开关。
// --format 与配置文件 format 共用; 失败时 badToken 返回非法词。
static bool applyFormatSpec(Args &args, const QString &raw, QString &badToken)
{
    args.outJpg = args.outPng = args.outPdf = args.outSvg = false;
    const QStringList tokens = raw.split(',', Qt::SkipEmptyParts);
    for (QString t : tokens) {
        t = t.trimmed().toLower();
        if (t == "all") { args.outJpg = args.outPng = args.outPdf = args.outSvg = true; }
        else if (t == "jpg" || t == "jpeg") args.outJpg = true;
        else if (t == "png") args.outPng = true;
        else if (t == "pdf") args.outPdf = true;
        else if (t == "svg") args.outSvg = true;
        else { badToken = t; return false; }
    }
    return args.outJpg || args.outPng || args.outPdf || args.outSvg;
}

CliStatus parseCli(Args &args, const QStringList &qargs, const QString &progName)
{
    // 参数不全/不合法一律: 报错原因 + 打印帮助 + ExitError, 绝不带着坏参数去执行。
    auto fail = [&progName](const QString &msg) {
        errLine(TR(ERR_PREFIX).arg(msg));
        printUsage(progName, true);
        return CliStatus::ExitError;
    };

    // ---- 配置文件默认值 (安装目录 conf/mxl2jpg.conf; 命令行显式选项优先) ----
    const appconf::Conf &conf = appconf::get();
    args.dpi = conf.dpi;
    args.quality = conf.quality;
    args.threshold = conf.threshold;
    args.threads = conf.threads;
    args.simd = conf.simd;
    args.breaks = conf.breaks;
    args.reflow = conf.reflow;
    args.mono = conf.mono;
    args.pageNum = conf.pageNum;
    args.paper = conf.paper;
    args.landscape = conf.landscape; // appconf 已保证: landscape 仅在 paper 固定规格时为 true
    // 配置/环境变量显式设置的 page-width/page-height: 与 CLI --page-width/--page-height
    // 同语义(固定版面); 未设置时保持 0(auto/源声明), 避免把内置默认 A4 误当成固定版面。
    if (conf.pageWidthSet) args.pageWidth = conf.pageWidth;
    if (conf.pageHeightSet) args.pageHeight = conf.pageHeight;
    {
        QString badToken;
        if (!applyFormatSpec(args, conf.format, badToken)) {
            // appconf 已校验过词法, 正常不会到这里; 兜底回退 jpg,png
            args.outJpg = args.outPng = true;
            args.outPdf = args.outSvg = false;
        }
    }
    // 配置警告(非法值/未知条目): 此时语言库已就绪, 统一打印
    if (!conf.filePath.isEmpty()) {
        for (const appconf::BadValue &bv : conf.badValues)
            errLine(TR(WARN_CONF_BAD_VALUE).arg(conf.filePath, bv.key, bv.value));
        for (const QString &k : conf.unknownKeys)
            errLine(TR(WARN_CONF_UNKNOWN_KEY).arg(conf.filePath, k));
        if (conf.orientIgnored)
            errLine(TR(WARN_CONF_ORIENT_IGNORED).arg(conf.filePath));
    }
    for (const appconf::BadValue &bv : conf.badEnvValues)
        errLine(TR(WARN_ENV_BAD_VALUE).arg(bv.key, bv.value));
    // MXL2JPG_CONF 指向的文件不存在/无法打开: 警告, 避免静默回退内置默认让人误以为配置已生效
    if (!conf.missingConfPath.isEmpty())
        errLine(TR(WARN_CONF_MISSING).arg(conf.missingConfPath));
    // 字体项写了完整路径(而非纯文件名): 格式错误, 任意命令(含只敲 mxl2jpg/--help)都硬报错退出,
    // 绝不静默回退随包字体。此检查放在命令行解析之前, 保证配置错误先于一切命令暴露。
    for (const appconf::BadValue &bv : conf.fontPathErrors)
        errLine(TR(ERR_FONT_PATH_ILLEGAL).arg(bv.key, bv.value));
    if (!conf.fontPathErrors.isEmpty())
        return CliStatus::ExitError;

    const int n = qargs.size();
    int i = 0;
    // 选项后面必须跟一个"值": 不能没有, 也不能是另一个选项。
    // 孤立 "-" 与形如 "-123" 的负数视为合法值(选项都不会以数字开头);
    // 否则 --threshold -1 之类的负值会被误报成"缺少参数值"而非"超出范围"。
    auto hasValue = [&]() -> bool {
        if (i + 1 >= n) return false;
        const QString &v = qargs[i + 1];
        if (!v.startsWith('-') || v == QLatin1String("-")) return true;
        return v.size() >= 2 && v[1].isDigit();
    };
    auto needStr = [&](QString &dst, const QString &opt) -> bool {
        if (!hasValue()) { fail(TR(ERR_MISSING_VALUE).arg(opt)); return false; }
        dst = qargs[++i];
        return true;
    };
    auto needInt = [&](int &dst, const QString &opt, int lo, int hi) -> bool {
        if (!hasValue()) { fail(TR(ERR_MISSING_VALUE).arg(opt)); return false; }
        const QString raw = qargs[++i];
        bool ok = false;
        const int v = raw.toInt(&ok);
        if (!ok) { fail(TR(ERR_NEED_INT).arg(opt, raw)); return false; }
        if (v < lo || v > hi) {
            fail(TR(ERR_OUT_OF_RANGE).arg(opt).arg(lo).arg(hi).arg(v));
            return false;
        }
        dst = v;
        return true;
    };

    for (i = 1; i < n; ++i) { // 跳过 argv[0] 程序名
        const QString a = qargs[i];

        if (a == "-h" || a == "--help") { printUsage(progName); return CliStatus::ExitOk; }
        else if (a == "-v" || a == "--version") {
            outLine(QStringLiteral(CFG_APP_NAME " " CFG_APP_VERSION " (Verovio %1)")
                        .arg(QString::fromStdString(vrv::Toolkit(false).GetVersion())));
            return CliStatus::ExitOk;
        }
        else if (a == "-o" || a == "--output") { if (!needStr(args.outputDir, a)) return CliStatus::ExitError; }
        else if (a == "--dpi") { if (!needInt(args.dpi, a, CFG_DPI_MIN, CFG_DPI_MAX)) return CliStatus::ExitError; }
        else if (a == "--quality") { if (!needInt(args.quality, a, 0, 100)) return CliStatus::ExitError; }
        else if (a == "--threshold") { if (!needInt(args.threshold, a, 0, 255)) return CliStatus::ExitError; }
        else if (a == "--paper") {
            QString tmp;
            if (!needStr(tmp, a)) return CliStatus::ExitError;
            const QString lowered = tmp.toLower();
            if (lowered != "auto" && lowered != "a6" && lowered != "a5" && lowered != "a4"
                && lowered != "a3" && lowered != "a2" && lowered != "a1" && lowered != "a0") {
                return fail(TR(ERR_BAD_PAPER).arg(tmp));
            }
            args.paper = lowered;
        }
        else if (a == "--orientation" || a == "--orient") {
            QString tmp;
            if (!needStr(tmp, a)) return CliStatus::ExitError;
            const QString lowered = tmp.toLower();
            if (lowered == "portrait" || lowered == "p") args.landscape = false;
            else if (lowered == "landscape" || lowered == "l") args.landscape = true;
            else return fail(TR(ERR_BAD_ORIENT).arg(tmp));
        }
        else if (a == "--page-width") { if (!needInt(args.pageWidth, a, 100, 12000)) return CliStatus::ExitError; }
        else if (a == "--page-height") { if (!needInt(args.pageHeight, a, 100, 12000)) return CliStatus::ExitError; }
        else if (a == "--pages") { if (!needStr(args.pages, a)) return CliStatus::ExitError; }
        else if (a == "--threads") { if (!needInt(args.threads, a, 0, 256)) return CliStatus::ExitError; }
        else if (a == "--simd") {
            QString tmp;
            if (!needStr(tmp, a)) return CliStatus::ExitError;
            QString norm;
            if (!mxl::simd::parseMode(tmp, norm)) return fail(TR(ERR_BAD_SIMD).arg(tmp));
            args.simd = norm;
        }
        else if (a == "--breaks") {
            QString tmp;
            if (!needStr(tmp, a)) return CliStatus::ExitError;
            const QString lowered = tmp.toLower();
            if (lowered != "none" && lowered != "auto" && lowered != "line"
                && lowered != "smart" && lowered != "encoded") {
                return fail(TR(ERR_BAD_BREAKS).arg(tmp));
            }
            args.breaks = lowered;
        }
        else if (a == "--format") {
            if (!needStr(args.formatRaw, a)) return CliStatus::ExitError;
            args.formatGiven = true;
        }
        else if (a == "--no-mono") { args.mono = false; }
        else if (a == "--watermark") { if (!needStr(args.watermark, a)) return CliStatus::ExitError; }
        else if (a == "--watermark-opacity") { if (!needInt(args.watermarkOpacity, a, 0, 100)) return CliStatus::ExitError; }
        else if (a == "--watermark-scale") { if (!needInt(args.watermarkScale, a, 1, 100)) return CliStatus::ExitError; }
        else if (a == "--no-reflow") { args.reflow = false; }
        else if (a == "--force") { args.force = true; }
        else if (a == "--page-number" || a == "--pagenum") {
            QString v;
            if (!needStr(v, a)) return CliStatus::ExitError;
            v = v.toLower();
            if (v == QLatin1String("none")) args.pageNum = 0;
            else if (v == QLatin1String("header")) args.pageNum = 1;
            else if (v == QLatin1String("footer")) args.pageNum = 2;
            else if (v == QLatin1String("both")) args.pageNum = 3;
            else return fail(TR(ERR_BAD_PAGENUM).arg(v));
        }
        else if (a.startsWith('-') && a != "-") {
            return fail(TR(ERR_UNKNOWN_OPT).arg(a));
        }
        else {
            args.inputs << a;
        }
    }

    if (args.formatGiven) {
        QString badToken;
        if (!applyFormatSpec(args, args.formatRaw, badToken)) {
            if (!badToken.isEmpty()) return fail(TR(ERR_BAD_FORMAT).arg(badToken));
            return fail(TR(ERR_EMPTY_FORMAT));
        }
    }

    // 必填项检查: 没有输入文件 / 没有 -o 输出目录, 都视为参数不全, 不执行。
    if (args.inputs.isEmpty()) {
        return fail(TR(ERR_NO_INPUT));
    }
    if (args.outputDir.isEmpty()) {
        return fail(TR(ERR_NO_OUTPUT));
    }

    // --orientation 仅配合 --paper 固定规格; auto/未指定时方向由自适应决定
    if (args.landscape && (args.paper.isEmpty() || args.paper == QLatin1String("auto"))) {
        return fail(TR(ERR_ORIENT_NEEDS_PAPER));
    }

    return CliStatus::Proceed;
}
