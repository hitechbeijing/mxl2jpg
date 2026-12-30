#include "convert.h"

#include "appconf.h"
#include "console.h"
#include "fonts.h"
#include "lang.h"
#include "layout.h"
#include "reflow.h"
#include "render.h"
#include "scoreprep.h"
#include "svgraster.h"
#include "svgutil.h"
#include "vrv/toolkit.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QList>
#include <QStringList>
#include <QThread>
#include <QThreadPool>
#include <QtConcurrent/QtConcurrent>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

// 交互确认(默认拒绝): prompt 输出到 stdout, 读 stdin 一行, 接受 y/yes。
// stdin 为 EOF(脚本管道等非交互)时立即返回 false —— 默认拒绝是安全行为。
static bool askYesNo(const QString &prompt)
{
    QTextStream &out = makeOut();
    out << prompt;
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

// 转换单个输入文件: 初始化 → 设字体 → 配选项 → 加载 → 版面 → 分页 → 两阶段渲染。
// 各阶段的细节实现拆分到 fonts / scoreprep / layout / reflow 模块。
int convertOne(const QString &inputPath, const Args &args)
{
    const appconf::Conf &conf = appconf::get();
    QFileInfo fi(inputPath);
    if (!fi.exists()) {
        errLine(TR(ERR_FILE_NOT_FOUND).arg(inputPath));
        return 1;
    }

    const QString baseName = fi.completeBaseName();
    QString outDir = args.outputDir.isEmpty() ? fi.absolutePath() : args.outputDir;
    QDir().mkpath(outDir);

    // ---- 1. 初始化 Verovio ----
    const QString dataDir = locateVerovioData();
    if (dataDir.isEmpty()) {
        appendLog(TR(LOG_NO_DATA_DIR));
        return 1; // 找不到库: 不报错, 静默返回, 只记日志
    }
    vrv::Toolkit tk(false);          // 不自动初始化字体, 显式注册
    vrv::EnableLogToBuffer(true);    // 日志进 buffer 而非 stderr, 异常时命令行不刷屏
    tk.GetLog();                     // 清空上一文件残留日志

    // ---- 1b/1c/2. 字体注册 + 渲染选项 ----
    FontSetup fonts;
    if (!setupFonts(tk, conf, dataDir, fonts)) return 1;
    const std::string textFamily = fonts.cjkFamily.empty() ? std::string("Tinos") : fonts.cjkFamily;
    {
        std::string opts = std::string("{\"scale\":100")
            + ",\"svgViewBox\":true"
            + ",\"svgTextAsPaths\":true"
            + ",\"font\":\"" + fonts.musicFamily + "\"";
        if (fonts.manualFonts) opts += ",\"fontFallback\":\"Leipzig\"";
        opts += ",\"fontText\":\"" + textFamily + "\"";
        if (args.pageWidth > 0) opts += ",\"pageWidth\":" + std::to_string(args.pageWidth);
        if (args.pageHeight > 0) opts += ",\"pageHeight\":" + std::to_string(args.pageHeight);
        opts += ",\"adjustPageHeight\":false}";
        if (!tk.SetOptions(opts)) appendLog(TR(LOG_OPTIONS_FAIL));
    }

    // ---- 3. 加载乐谱 + 预处理 ----
    ScorePrep prep = loadAndPrepScore(tk, args, inputPath);
    if (!prep.loaded) {
        errLine(TR(ERR_LOAD_FAIL).arg(inputPath));
        appendLog(TR(LOG_LOAD_FAIL)
                      .arg(inputPath, QString::fromStdString(tk.GetLog())));
        return 1;
    }
    if (prep.detectedBreaks) appendLog(TR(LOG_ENCODED_BREAKS));
    if (!fonts.textFontOk && prep.hasText) {
        errLine(TR(WARN_TEXT_FONT_MISSING));
        appendLog(TR(LOG_TEXT_FONT_UNAVAILABLE));
        if (!askYesNo(TR(PROMPT_NO_TEXT_FONT)))
            return 1;
    }

    // ---- 3b. 版面自适应 ----
    LayoutResult L;
    if (adaptLayout(tk, args, conf, prep.srcLayout, prep.textData, prep.detectedBreaks, L))
        return 1;
    const int pageW = L.pageW, pageH = L.pageH;
    const int startW = L.startW, startH = L.startH;
    const int layoutScale = L.layoutScale;
    const bool noneBreaks = L.noneBreaks;
    const bool forceSinglePage = L.forceSinglePage;
    const PageGeomU geomU = L.geom;
    const bool encodedMode = (args.breaks == QLatin1String("encoded"))
                             || (args.breaks.isEmpty() && prep.detectedBreaks);

    int pageCount = tk.GetPageCount();
    if (pageCount <= 0) {
        errLine(TR(ERR_NO_PAGES));
        return 1;
    }
    if (forceSinglePage) pageCount = 1; // 固定版面无法扩页: 只出第 1 页, 超出裁切(已警告)

    // ---- 4. 确定要转换的页 ----
    std::vector<int> pagesToRender;
    if (!args.pages.isEmpty()) {
        std::string badToken;
        if (!parsePageSpec(args.pages, pageCount, pagesToRender, badToken)) {
            if (badToken.empty())
                errLine(TR(ERR_PAGES_ALL_OUT).arg(pageCount));
            else
                errLine(TR(ERR_PAGES_BAD)
                            .arg(QString::fromStdString(badToken)).arg(pageCount));
            return 1;
        }
    }
    else {
        pagesToRender.reserve(pageCount);
        for (int p = 1; p <= pageCount; ++p) pagesToRender.push_back(p);
    }

    // ---- 输出横幅 ----
    QString fmtList;
    if (args.outJpg) fmtList += "jpg ";
    if (args.outPng) fmtList += "png ";
    if (args.outPdf) fmtList += "pdf ";
    if (args.outSvg) fmtList += "svg";
    outLine(TR(OUT_CONVERTING).arg(inputPath).arg(pageCount));
    if (noneBreaks)
        outLine(TR(OUT_NONE_BREAKS));
    if (pageW != startW || pageH != startH)
        outLine(TR(OUT_PAPER_GREW)
                    .arg(startW / 10.0).arg(startH / 10.0)
                    .arg(pageW / 10.0).arg(pageH / 10.0));
    if (layoutScale != 100)
        outLine(TR(OUT_SCALE_REDUCED)
                    .arg(layoutScale)
                    .arg(layoutScale < conf.scaleWarnThreshold
                             ? TR(OUT_SCALE_FORCE_WARN).arg(conf.scaleWarnThreshold) : QString()));
    outLine(TR(OUT_PAGE_SIZE)
                .arg(pageW / 10.0).arg(pageH / 10.0)
                .arg(qRound(pageW * args.dpi / 254.0))
                .arg(qRound(pageH * args.dpi / 254.0))
                .arg(args.dpi));
    appendLog(TR(LOG_PARAMS)
                  .arg(args.dpi).arg(fmtList.trimmed())
                  .arg(QString::fromStdString(fonts.musicFamily))
                  .arg(fonts.cjkFamily.empty()
                           ? QString()
                           : TR(LOG_TEXT_FONT_PART).arg(QString::fromStdString(fonts.cjkFamily))));
    if (args.pageNum)
        appendLog(TR(LOG_PAGENUM_POS).arg(args.pageNum == 3 ? TR(PAGENUM_BOTH)
                              : args.pageNum == 1 ? TR(PAGENUM_HEADER)
                                                  : TR(PAGENUM_FOOTER)));
    if (!args.pages.isEmpty()) {
        QString list;
        for (int p : pagesToRender) list += (list.isEmpty() ? "" : ",") + QString::number(p);
        outLine(TR(OUT_ONLY_PAGES).arg(list).arg(pageCount));
    }

    const int pad = std::max(2, (int)QString::number(pageCount).size());

    // ---- 5. 两阶段渲染: ① 串行排版收集 SVG → ② 并行光栅化 + 编码输出 ----
    const bool wantJpg = args.outJpg;
    const bool wantPng = args.outPng;
    const bool wantPdf = args.outPdf;
    const bool wantSvg = args.outSvg;
    int failures = 0;

    // ---- 水印 logo 加载(所有页共享, COW 跨任务安全; 有水印强制 RGB) ----
    QImage watermarkLogo;
    if (!args.watermark.isEmpty()) {
        if (!watermarkLogo.load(args.watermark) || watermarkLogo.isNull()) {
            errLine(TR(ERR_WATERMARK_LOAD).arg(args.watermark));
            return 1;
        }
        appendLog(TR(LOG_WATERMARK).arg(args.watermark)
                      .arg(args.watermarkOpacity).arg(args.watermarkScale));
    }

    // 页码/叠加文字只用自带字体(注册进 Qt 并设为默认), 不用系统字体(目标机可能没有)。
    static bool guiFontReady = false;
    if (!guiFontReady) {
        QFont f(QStringLiteral("sans-serif"));
        const int id = QFontDatabase::addApplicationFont(fonts.cjkPath);
        if (id >= 0) {
            const QStringList fams = QFontDatabase::applicationFontFamilies(id);
            if (!fams.isEmpty()) f = QFont(fams.first());
        }
        f.setStyleStrategy(QFont::PreferAntialias);
        QGuiApplication::setFont(f);
        guiFontReady = true;
    }
    const QFont baseFont = QGuiApplication::font();
    QList<RenderJob> jobs;
    jobs.reserve((int)pagesToRender.size());

    const ReflowPlan reflow = planReflow(tk, args, encodedMode, prep.srcLayout, pageCount,
                                         layoutScale, geomU.mt, pageH - geomU.mb);

    for (int page : pagesToRender) {
        QByteArray raw;
        if (reflow.active) {
            const PageProbe &pb = reflow.probes[page - 1];
            const int n = prep.srcLayout.systemsPerPage[page - 1];
            QVector<int> targets;
            targets.reserve(n);
            for (int i = 0; i < n; ++i)
                targets.append(reflow.pageTopU[page - 1] + i * reflow.pageSlotH[page - 1]);
            raw = reflowSystems(pb.raw, pb.sys, targets, layoutScale);
        }
        else {
            const std::string s = tk.RenderToSVG(page);
            raw = QByteArray(s.data(), (int)s.size());
        }
        if (raw.isEmpty()) {
            appendLog(TR(LOG_EMPTY_SVG).arg(page));
            ++failures;
            continue;
        }
        const QString stem = (pageCount == 1 && args.pages.isEmpty())
                                 ? baseName
                                 : baseName + QString("-p%1").arg(page, pad, 10, QLatin1Char('0'));
        RenderJob j;
        j.page = page;
        j.stem = stem;
        j.flat = flatSvg(raw, layoutScale);
        j.outDir = outDir;
        j.dpi = args.dpi;
        j.threshold = args.threshold;
        j.quality = args.quality;
        j.mono = args.mono && watermarkLogo.isNull(); // 水印强制 RGB(不二值化)
        j.wantJpg = wantJpg;
        j.wantPng = wantPng;
        j.wantSvg = wantSvg;
        j.pageNum = args.pageNum;
        j.geom = geomU;
        j.baseFont = baseFont;
        j.watermark = watermarkLogo;
        j.watermarkOpacity = args.watermarkOpacity;
        j.watermarkScale = args.watermarkScale;
        jobs.append(std::move(j));
    }

    // PDF: 每页与 jpg/png 同一条光栅化路径(同 DPI/阈值/页码), 内嵌位图 1:1。
    if (wantPdf) {
        const QString pdfPath = QDir(outDir).filePath(baseName + ".pdf");
        QString perr;
        const int pdfTotal = (int)jobs.size();
        auto pdfProgress = [pdfTotal](int page, int done) {
            appendLog(TR(LOG_PDF_PAGE_WRITTEN).arg(page).arg(done).arg(pdfTotal));
        };
        if (renderPdfFile(jobs, pdfPath, &perr, pdfProgress)) {
            outLine(TR(OUT_PDF_DONE)
                        .arg(pdfPath).arg(jobs.size()).arg(QFile(pdfPath).size() / 1024));
            if (!perr.isEmpty()) {
                errLine(TR(WARN_PDF_PARTIAL));
                appendLog(TR(LOG_PDF_PARTIAL).arg(perr));
                ++failures;
            }
        }
        else {
            errLine(TR(ERR_PDF_FAIL));
            appendLog(TR(LOG_PDF_FAIL).arg(perr));
            ++failures;
        }
    }

    // ② 并行: jpg / png / svg, 每页相互独立。
    if (wantJpg || wantPng || wantSvg) {
        int poolThreads = args.threads;
        if (poolThreads <= 0)
            poolThreads = std::min(std::max(1, QThread::idealThreadCount()), conf.threadsCap);
        poolThreads = qBound(1, poolThreads, 256);

        // 按内存限流: ARGB32 中间位图整页常驻, 高 dpi 大版面多线程易 OOM。
        const qint64 perPage = mxl::svgEstimatePageBytes(pageW, pageH, args.dpi);
        if (perPage > 0) {
            const qint64 kRasterBudget = qint64(conf.rasterMemBudgetMb) * 1024 * 1024;
            const int byMem = static_cast<int>(qMax<qint64>(1, kRasterBudget / perPage));
            if (byMem < poolThreads) {
                appendLog(TR(LOG_MEM_THROTTLE)
                              .arg(perPage / (1024 * 1024)).arg(byMem));
                poolThreads = byMem;
            }
        }

        QThreadPool::globalInstance()->setMaxThreadCount(poolThreads);
        if (jobs.size() > 1)
            appendLog(TR(LOG_PARALLEL)
                          .arg(jobs.size()).arg(std::min(poolThreads, (int)jobs.size())));

        // 流式输出: 工作线程内每页完成即打印(打印顺序 = 完成顺序)。
        const QList<RenderOut> outs = QtConcurrent::blockingMapped(jobs,
            [&](const RenderJob &j) -> RenderOut {
                const RenderOut o = renderOnePage(j);
                if (!o.ok) {
                    errLine(TR(ERR_PAGE_FAIL).arg(o.page));
                    appendLog(TR(LOG_PAGE_FAIL).arg(o.page).arg(o.err));
                    return o;
                }
                QString msg = TR(OUT_GENERATED);
                if (wantSvg) msg += " " + o.svgPath + " (" + QString::number(o.svgSize / 1024) + " KB)";
                if (wantJpg) msg += " " + o.jpgPath + " (" + QString::number(o.jpgSize / 1024) + " KB)";
                if (wantPng) msg += " " + o.pngPath + " (" + QString::number(o.pngSize / 1024) + " KB)";
                outLine(msg);
                return o;
            });
        for (const RenderOut &o : outs)
            if (!o.ok) ++failures;
    }

    if (failures == 0)
        outLine(TR(OUT_DONE).arg(baseName));
    return failures == 0 ? 0 : 1;
}