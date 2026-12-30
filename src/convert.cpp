#include "convert.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSizeF>

#include <QSet>
#include <QStringList>
#include <QStringDecoder>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QThread>
#include <QThreadPool>
#include <QtConcurrent/QtConcurrent>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

#include "appconf.h"
#include "config.h"
#include "console.h"
#include "fonts.h"
#include "mxlzip.h"
#include "reflow.h"
#include "render.h"
#include "svgraster.h"
#include "sourcelayout.h"
#include "svgutil.h"
#include "xmlprep.h"
#include "vrv/toolkit.h"

// 校验 MusicXML 结构是否完整。被截断/不完整的 XML 会让 QXmlStreamReader
// 在文档结束前报错(如 Premature end of document); 完整文档读到底无报错。
// 返回 true = 合法完整; false = 截断/格式错误, reason 为其原因(可读文案)。
static bool xmlWellFormed(const QString &xml, QString &reason)
{
    QXmlStreamReader r(xml);
    while (!r.atEnd() && !r.hasError()) r.readNext();
    if (!r.hasError()) return true;
    reason = r.errorString();
    return false;
}

// MusicXML 中承载"文本"的元素(需文本字体渲染); 乐谱符号(音符/谱号/休止符/强弱记号
// 等 SMuFL 字形)由 Bravura 渲染, 不在此列。检测到任一元素含非空白文字即返回 true,
// 用于在文本字体缺失时决定是否告警询问(纯器乐谱无文字则无需文本字体)。
static bool detectHasText(const QString &xml)
{
    static const QSet<QString> kTextTags {
        QStringLiteral("text"), QStringLiteral("elision"),             // 歌词音节/连音
        QStringLiteral("credit-words"),                                // 页眉标题/署名/版权
        QStringLiteral("work-title"), QStringLiteral("movement-title"),
        QStringLiteral("work-number"), QStringLiteral("movement-number"),
        QStringLiteral("opus"), QStringLiteral("creator"),
        QStringLiteral("rights"), QStringLiteral("dedication"), QStringLiteral("source"),
        QStringLiteral("part-name"), QStringLiteral("part-abbreviation"),
        QStringLiteral("instrument-name"), QStringLiteral("instrument-abbreviation"),
        QStringLiteral("group-name"), QStringLiteral("group-abbreviation"),
        QStringLiteral("words"), QStringLiteral("per-minute"),        // 速度/演奏说明/文字强弱/拍速数字
    };
    QXmlStreamReader r(xml);
    while (!r.atEnd() && !r.hasError()) {
        r.readNext();
        if (r.isStartElement() && kTextTags.contains(r.name().toString())) {
            const QString t = r.readElementText().trimmed();
            if (!t.isEmpty()) return true;
        }
    }
    return false;
}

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

// 展平嵌套 <svg> 并把单位归一化为物理 0.1mm(scale = 排版缩放百分比)。
static QByteArray flatSvg(const QByteArray &raw, int scalePct)
{
    return normalizeSvgUnits(flattenNestedSvg(raw), scalePct);
}

// 从 SVG 根 <svg viewBox=".."> 取宽高(0.1mm, p[2]/p[3])。失败返回 false。
static bool svgViewBoxWH(const QByteArray &svg, int &w, int &h)
{
    const int vbIdx = svg.indexOf("viewBox=\"");
    if (vbIdx < 0) return false;
    const int st = vbIdx + 9;
    const int en = svg.indexOf('"', st);
    if (en <= st) return false;
    const QStringList p = QString::fromUtf8(svg.mid(st, en - st)).split(' ', Qt::SkipEmptyParts);
    if (p.size() != 4) return false;
    w = qRound(p[2].toDouble());
    h = qRound(p[3].toDouble());
    return w > 0 && h > 0;
}

namespace {

struct FontSetup {
    std::string musicFamily;   // 乐谱字体家族名
    std::string cjkFamily;     // 文本字体家族名(注册失败为空)
    QString cjkPath;           // 文本字体文件路径(供页码/叠加文字注册进 Qt)
    bool manualFonts = false;  // 是否走"手动注册"路径(有 fontFallback)
    bool textFontOk = false;   // 文本字体是否注册成功
};

struct ScorePrep {
    bool loaded = false;
    bool detectedBreaks = false;   // 是否自动检测到显式分页标记
    SourceLayout srcLayout;        // 源文件版式(分页结构 + 页面几何)
    bool hasText = false;          // 是否含需要文本字体的文字
    std::string textData;          // 预处理后的 UTF-8 XML
};

struct LayoutResult {
    int pageW = 0, pageH = 0;      // 最终生效页面(0.1mm)
    int startW = 0, startH = 0;    // 初始页面(输出"版面扩展"提示用)
    int layoutScale = 100;
    bool noneBreaks = false;
    bool forceSinglePage = false;
    PageGeomU geom;
};

struct PageProbe { QByteArray raw; QVector<InkBand> sys; InkBand title; };

struct ReflowPlan {
    bool active = false;
    QVector<PageProbe> probes;
    QVector<int> pageTopU, pageSlotH;
};

// ---- 1b/1c. 字体注册 ----
// 乐谱字体优先 Bravura.otf 手动注册, 缺失/失败回退 data 内 Bravura.woff2;
// 文本字体 conf text-font / 环境变量 / 随包 Noto (不回退系统字体)。
// 返回 false = 连兜底乐谱字体都不可用(已报错并记日志), 调用方应直接失败。
bool setupFonts(vrv::Toolkit &tk, const appconf::Conf &conf, const QString &dataDir, FontSetup &out)
{
    const LocatedFont bravLoc = locateMusicFont(conf.musicFont);
    const LocatedFont cjkLoc = locateTextFont(conf.textFont);
    const QString bravPath = bravLoc.path;
    out.cjkPath = cjkLoc.path;

    bool musicFontOk = false;
    if (!bravPath.isEmpty()) {
        const QFileInfo bfi(bravPath);
        QString meta = bfi.absolutePath() + "/Bravura.json";
        if (!QFile::exists(meta)) meta = bfi.absolutePath() + "/" + bfi.completeBaseName() + ".json";

        const QString fontsDir = dataDir + "/fonts/";
        const std::string leipzig = tk.RegisterMusicFontFile(
            (fontsDir + "Leipzig.woff2").toLocal8Bit().toStdString(),
            (fontsDir + "Leipzig_metadata.json").toLocal8Bit().toStdString());
        out.musicFamily = tk.RegisterMusicFontFile(
            bravPath.toLocal8Bit().toStdString(), meta.toLocal8Bit().toStdString());
        for (const char *style : { "Regular", "Italic", "Bold", "BoldItalic" })
            tk.RegisterTextFontFile((fontsDir + "Tinos-" + style + ".woff2").toLocal8Bit().toStdString());

        out.manualFonts = !out.musicFamily.empty() && !leipzig.empty();
        musicFontOk = out.manualFonts;
        if (!out.manualFonts) {
            if (bravLoc.userSpecified && out.musicFamily.empty())
                errLine(TR(WARN_CONF_MUSIC_FONT_BAD).arg(bravPath));
            appendLog(TR(LOG_BRAVURA_REG_FAIL));
        }
    }
    if (!out.manualFonts) {
        // SetResourcePath 会走 InitFonts 实际加载并校验 data 内字体 ——
        // 文件"存在但损坏"同样返回 false, 故用返回值而非只看文件是否存在。
        const bool dataOk = tk.SetResourcePath(dataDir.toLocal8Bit().toStdString());
        if (!dataOk) {
            appendLog(TR(LOG_RESOURCE_PATH_FAIL).arg(dataDir));
            appendLog(QFile::exists(dataDir + "/fonts/Bravura.woff2")
                          ? TR(LOG_MUSIC_FONT_CORRUPT)
                          : TR(LOG_MUSIC_FONT_MISSING));
        }
        musicFontOk = dataOk;
        out.musicFamily = "Bravura";
    }
    if (!musicFontOk) {
        errLine(TR(ERR_MUSIC_FONT_UNAVAILABLE));
        appendLog(TR(LOG_MUSIC_FONT_UNAVAILABLE));
        const std::string vlog = tk.GetLog();
        if (!vlog.empty()) appendLog(QString::fromStdString(vlog));
        return false;
    }

    // 文本字体缺失不在此处报错——是否真的需要文本字体取决于乐谱里有无文字,
    // 待加载后按 hasText 决定告警询问或照常继续(纯器乐谱无需)。
    if (!out.cjkPath.isEmpty()) {
        out.cjkFamily = tk.RegisterTextFontFile(out.cjkPath.toLocal8Bit().toStdString());
        out.textFontOk = !out.cjkFamily.empty();
        if (!out.textFontOk) {
            if (cjkLoc.userSpecified)
                errLine(TR(WARN_CONF_TEXT_FONT_BAD).arg(out.cjkPath));
            appendLog(TR(LOG_CJK_REG_FAIL).arg(out.cjkPath));
        }
    }
    return true;
}

// ---- 2. 设置渲染选项 ----
void applyRenderOptions(vrv::Toolkit &tk, const Args &args, const FontSetup &fonts)
{
    std::string opts = std::string("{\"scale\":100")
        + ",\"svgViewBox\":true"
        + ",\"svgTextAsPaths\":true"
        + ",\"font\":\"" + fonts.musicFamily + "\"";
    if (fonts.manualFonts) opts += ",\"fontFallback\":\"Leipzig\"";
    const std::string textFamily = fonts.cjkFamily.empty() ? std::string("Tinos") : fonts.cjkFamily;
    opts += ",\"fontText\":\"" + textFamily + "\"";
    if (args.pageWidth > 0) opts += ",\"pageWidth\":" + std::to_string(args.pageWidth);
    if (args.pageHeight > 0) opts += ",\"pageHeight\":" + std::to_string(args.pageHeight);
    opts += ",\"adjustPageHeight\":false}";
    if (!tk.SetOptions(opts)) appendLog(TR(LOG_OPTIONS_FAIL));
}

// ---- 3. 加载乐谱 + 预处理 ----
// .mxl 先自行提取根文档(只有原始 XML 才能解析 page-layout/分页标记并做 credit/
// 音轨名预处理); .xml 直接读。提取失败回退 Verovio LoadFile 兜底。
ScorePrep loadAndPrepScore(vrv::Toolkit &tk, const Args &args, const QString &inputPath)
{
    ScorePrep out;

    QByteArray head;
    QFile probe(inputPath);
    if (probe.open(QIODevice::ReadOnly)) { head = probe.read(4); probe.close(); }
    const bool isZip = head.startsWith("PK");

    QByteArray data;
    if (isZip) {
        data = mxlExtractRootXml(inputPath);
        if (data.isEmpty()) appendLog(TR(LOG_MXL_EXTRACT_FAIL));
    }
    else {
        QFile f(inputPath);
        if (f.open(QIODevice::ReadOnly)) { data = f.readAll(); f.close(); }
    }

    if (!data.isEmpty()) {
        QString xmlText;
        if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
            QStringDecoder dec(QStringDecoder::Utf16); // 按 BOM 自动识别 LE/BE
            xmlText = dec(data);
        }
        else {
            if (data.startsWith("\xEF\xBB\xBF")) data.remove(0, 3);
            xmlText = QString::fromUtf8(data);
        }
        // 数据中途截断(但 XML 前缀合法)会让 Verovio 静默只渲染前半段; 先校验并警告。
        QString truncReason;
        if (!xmlWellFormed(xmlText, truncReason)) {
            const QString warn = TR(WARN_XML_TRUNCATED).arg(truncReason);
            errLine(warn);
            appendLog(warn);
        }
        out.hasText = detectHasText(xmlText);
        normalizeCredits(xmlText); // 页眉署名(作词/作曲)规范化
        ensurePartLabels(xmlText); // 首行音轨名/缩进
        data = xmlText.toUtf8();
        if (args.breaks.isEmpty() && data.contains("new-page=\"yes\"")) out.detectedBreaks = true;
        out.srcLayout = parseSourceLayout(data);
        out.textData.assign(data.constData(), (size_t)data.size());
    }

    // 页面几何回填: Verovio 不导入 page-layout, 源文件声明了则尊重之(手动值优先)
    if (out.srcLayout.geoOk) {
        std::string geo = "{\"pageMarginLeft\":" + std::to_string(out.srcLayout.marginL)
            + ",\"pageMarginRight\":" + std::to_string(out.srcLayout.marginR)
            + ",\"pageMarginTop\":" + std::to_string(out.srcLayout.marginT)
            + ",\"pageMarginBottom\":" + std::to_string(out.srcLayout.marginB);
        if (args.pageWidth <= 0 && out.srcLayout.pageWidth > 0)
            geo += ",\"pageWidth\":" + std::to_string(out.srcLayout.pageWidth);
        if (args.pageHeight <= 0 && out.srcLayout.pageHeight > 0)
            geo += ",\"pageHeight\":" + std::to_string(out.srcLayout.pageHeight);
        geo += "}";
        tk.SetOptions(geo);
    }
    // 分页符策略: --breaks 显式优先, 否则按自动检测(有显式分页则 encoded)
    if (!args.breaks.isEmpty()) {
        tk.SetOptions("{\"breaks\":\"" + args.breaks.toStdString() + "\"}");
    }
    else if (out.detectedBreaks) {
        tk.SetOptions("{\"breaks\":\"encoded\"}");
    }

    if (!out.textData.empty()) out.loaded = tk.LoadData(out.textData);
    else out.loaded = tk.LoadFile(inputPath.toLocal8Bit().toStdString()); // 兜底解包/转码
    return out;
}

// ---- 3b. 版面自适应 ----
// 不再固定 A4: 按内容在标准规格表(A6~A0, 含横版)内选能容纳的最小规格,
// 放不下则扩版/缩排版; 固定版面(--paper/--page-*)或到 A0 后缩排版直到放得下。
// 返回 0 = 成功(结果写入 out); 非 0 = 致命(缩排低于阈值被拒, 已报错)。
int adaptLayout(vrv::Toolkit &tk, const Args &args, const appconf::Conf &conf,
                const SourceLayout &srcLayout, const std::string &textData,
                bool detectedBreaks, LayoutResult &out)
{
    const int marginL = srcLayout.geoOk ? srcLayout.marginL : conf.margin;
    const int marginR = srcLayout.geoOk ? srcLayout.marginR : conf.margin;
    const int appliedMT = srcLayout.geoOk ? srcLayout.marginT : conf.margin;
    const int appliedMB = srcLayout.geoOk ? srcLayout.marginB : conf.margin;
    const bool encodedMode = (args.breaks == QLatin1String("encoded"))
                             || (args.breaks.isEmpty() && detectedBreaks);
    const bool fixedW = args.pageWidth > 0;
    const bool fixedH = args.pageHeight > 0;
    const bool fixedPaper = !args.paper.isEmpty() && args.paper != QLatin1String("auto");

    // 标准规格表(0.1mm), 按面积升序; 同面积竖版优先。
    struct PaperSpec { int w, h; const char *name; bool land; };
    static const PaperSpec kPapers[] = {
        { 1050, 1480, "A6", false },   { 1480, 1050, "A6", true },
        { 1480, 2100, "A5", false },   { 2100, 1480, "A5", true },
        { 2100, 2970, "A4", false },   { 2970, 2100, "A4", true },
        { 2970, 4200, "A3", false },   { 4200, 2970, "A3", true },
        { 4200, 5940, "A2", false },   { 5940, 4200, "A2", true },
        { 5940, 8410, "A1", false },   { 8410, 5940, "A1", true },
        { 8410, 11890, "A0", false },  { 11890, 8410, "A0", true },
    };
    auto paperName = [](const PaperSpec &ps) {
        return QLatin1String(ps.name) + (ps.land ? TR(PAPER_LANDSCAPE_SUFFIX) : QString());
    };

    int pageW = fixedW ? args.pageWidth : (srcLayout.pageWidth > 0 ? srcLayout.pageWidth : conf.pageWidth);
    int pageH = fixedH ? args.pageHeight : (srcLayout.pageHeight > 0 ? srcLayout.pageHeight : conf.pageHeight);

    // 初始规格: 固定 --paper / auto 自适应 / 沿用源声明
    if (fixedPaper) {
        int idx = -1;
        if (args.paper == QLatin1String("a6")) idx = 0;
        else if (args.paper == QLatin1String("a5")) idx = 2;
        else if (args.paper == QLatin1String("a4")) idx = 4;
        else if (args.paper == QLatin1String("a3")) idx = 6;
        else if (args.paper == QLatin1String("a2")) idx = 8;
        else if (args.paper == QLatin1String("a1")) idx = 10;
        else if (args.paper == QLatin1String("a0")) idx = 12;
        if (idx >= 0) {
            const PaperSpec &ps = kPapers[idx + (args.landscape ? 1 : 0)];
            if (!fixedW) pageW = ps.w;
            if (!fixedH) pageH = ps.h;
            tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                          + ",\"pageHeight\":" + std::to_string(pageH) + "}");
            if (!textData.empty()) tk.LoadData(textData);
            appendLog(TR(LOG_PAPER_FIXED)
                          .arg(paperName(ps)).arg(pageW / 10.0).arg(pageH / 10.0));
        }
    }
    else if (!fixedW && !fixedH) {
        // 1mm 容差: 源声明与标准规格相差 ≤1mm 视为同规格, 避免舍入误差放大一号。
        const PaperSpec *pick = nullptr;
        for (const PaperSpec &ps : kPapers) {
            if (ps.w >= pageW - 10 && ps.h >= pageH - 10) { pick = &ps; break; }
        }
        if (!pick) pick = &kPapers[12]; // 超 A0 封顶, 交由缩排版承接
        pageW = pick->w;
        pageH = pick->h;
        tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                      + ",\"pageHeight\":" + std::to_string(pageH) + "}");
        if (!textData.empty()) tk.LoadData(textData);
        appendLog(TR(LOG_PAPER_AUTO_INIT)
                      .arg(paperName(*pick)).arg(pageW / 10.0).arg(pageH / 10.0));
    }

    // breaks=none: 页面尺寸设置无效且输出永不裁切, 直接取 SVG 实际幅面作为页面几何。
    const bool noneBreaks = args.breaks == QLatin1String("none");
    if (noneBreaks) {
        const std::string s = tk.RenderToSVG(1);
        const QByteArray svg = QByteArray(s.data(), (int)s.size());
        int w = 0, h = 0;
        if (svgViewBoxWH(svg, w, h)) { pageW = w; pageH = h; }
        appendLog(TR(LOG_NONE_BREAKS_GEOM)
                      .arg(pageW / 10.0).arg(pageH / 10.0));
    }

    const int startW = pageW, startH = pageH;
    const bool singlePageMode = args.breaks.isEmpty() && !detectedBreaks;
    const int expectedPages = encodedMode ? srcLayout.pageCount : (singlePageMode ? 1 : 0);
    const bool canGrow = !fixedW && !fixedH && !fixedPaper; // 仅 auto 允许换更大规格
    int layoutScale = 100;
    // Verovio 在 LoadData 后改页面/scale 只垂直撑满不重排水平宽度, 故每次改参数后重载。
    auto reload = [&]() { if (!textData.empty()) tk.LoadData(textData); };

    // 自适应主循环: 探测墨迹是否被裁切/超边距/被拆页, 扩版或缩排版直到放得下。
    if (!noneBreaks && (!fixedW || !fixedH || singlePageMode)) {
        constexpr int kProbeDpi = 100;
        constexpr int kEdgeU = 4;      // 墨迹距页缘 <0.4mm 视为被裁切
        constexpr int kOverTolU = 25;  // 超出边距容差 2.5mm
        for (int iter = 0; iter < 24; ++iter) {
            const int n = tk.GetPageCount();
            if (n <= 0) break;
            bool clipH = false, clipW = false, overH = false, overW = false;
            int needH = 0, needW = 0;
            int maxRight = 0, maxBottom = 0;
            for (int p = 1; p <= n; ++p) {
                const std::string s = tk.RenderToSVG(p);
                if (s.empty()) continue;
                const InkExtent e = measureInkBBox(flatSvg(QByteArray(s.data(), (int)s.size()), layoutScale), kProbeDpi);
                if (!e.valid) continue;
                if (e.bottomU >= pageH - kEdgeU) clipH = true;
                else if (e.bottomU > pageH - appliedMB + kOverTolU) {
                    overH = true;
                    needH = qMax(needH, e.bottomU + appliedMB);
                }
                if (e.rightU >= pageW - kEdgeU) clipW = true;
                else if (e.rightU > pageW - marginR + kOverTolU) {
                    overW = true;
                    needW = qMax(needW, e.rightU + marginR);
                }
                maxRight = qMax(maxRight, e.rightU);
                maxBottom = qMax(maxBottom, e.bottomU);
            }
            const bool splitH = expectedPages > 0 && n > expectedPages;
            if (!clipH && !overH && !splitH && !clipW && !overW) break;

            // 1) auto 且未到 A0: 跳到能容纳的最小标准规格后再重测。
            if (canGrow) {
                const int reqW = clipW ? pageW + 1
                             : overW ? needW
                             : splitH ? pageW
                             : maxRight + marginR;
                const int reqH = (clipH || splitH) ? pageH + 1
                             : overH ? needH
                             : maxBottom + appliedMB;
                const PaperSpec *pick = nullptr;
                for (const PaperSpec &ps : kPapers) {
                    if (ps.w >= reqW && ps.h >= reqH && (ps.w > pageW || ps.h > pageH)) {
                        pick = &ps;
                        break;
                    }
                }
                if (pick) {
                    pageW = pick->w;
                    pageH = pick->h;
                    tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                                  + ",\"pageHeight\":" + std::to_string(pageH) + "}");
                    reload();
                    appendLog(TR(LOG_AUTO_GROW)
                                  .arg(iter + 1).arg(paperName(*pick))
                                  .arg(pageW / 10.0).arg(pageH / 10.0));
                    continue;
                }
            }

            // 2) 版面固定或已 A0: 仅横向放不下/被拆页时缩排版(纵向贴底是撑满而非裁切)。
            const bool needShrink = splitH || clipW || overW;
            if (!needShrink) break;
            // 已知横向超出量 => 按比例一步到位(留 2% 余量); 拆页/裁切 => 每轮 ×0.85 收敛。
            double ratio = 1.0;
            if (overW && maxRight > 0)
                ratio = qMin(ratio, double(pageW - marginR) / maxRight);
            if (clipW || splitH) ratio = qMin(ratio, 0.85);
            int newScale = qMax(10, int(layoutScale * ratio * 0.98));
            if (newScale >= layoutScale) newScale = layoutScale - 1; // 保证收敛
            if (newScale < 10) { // 缩放下限 10% 硬限制
                appendLog(TR(LOG_SCALE_FLOOR));
                break;
            }
            if (newScale < conf.scaleWarnThreshold && !args.force) {
                const QString msg = TR(ERR_TOO_SMALL)
                    .arg(fixedPaper || fixedW || fixedH ? TR(PAPER_CHOSEN) : TR(PAPER_MAX_A0))
                    .arg(newScale)
                    .arg(conf.scaleWarnThreshold);
                errLine(msg);
                appendLog(msg);
                return 1;
            }
            layoutScale = newScale;
            tk.SetOptions("{\"scale\":" + std::to_string(layoutScale) + "}");
            reload();
            if (layoutScale < conf.scaleWarnThreshold)
                appendLog(TR(LOG_FORCE_SCALE_WARN).arg(layoutScale).arg(conf.scaleWarnThreshold));
            appendLog(TR(LOG_AUTO_SHRINK)
                          .arg(iter + 1)
                          .arg(fixedPaper ? TR(PAPER_CHOSEN) : TR(PAPER_MAX_A0))
                          .arg(layoutScale));
        }
    }

    // 单页模式若缩到下限仍被拆成多页: auto 版面把页高扩到容纳全部内容;
    // 固定版面无法扩页 => 强制单页, 超出部分裁切(统一警告在后)。
    bool forceSinglePage = false;
    if (singlePageMode && tk.GetPageCount() > 1) {
        if (canGrow) {
            const int n = tk.GetPageCount();
            const int extendedH = n * pageH + appliedMT + appliedMB;
            pageH = extendedH;
            tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                          + ",\"pageHeight\":" + std::to_string(pageH) + "}");
            reload();
            if (tk.GetPageCount() == 1) {
                // 收掉多余空白(留安全余量); 收得过紧会重新拆页 => 回退扩高值。
                const std::string s = tk.RenderToSVG(1);
                const InkExtent e = measureInkBBox(flatSvg(QByteArray(s.data(), (int)s.size()), layoutScale), 100);
                if (e.valid && e.bottomU + appliedMB + 100 < pageH) {
                    pageH = e.bottomU + appliedMB + 100;
                    tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                                  + ",\"pageHeight\":" + std::to_string(pageH) + "}");
                    reload();
                    if (tk.GetPageCount() != 1) {
                        pageH = extendedH;
                        tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                                      + ",\"pageHeight\":" + std::to_string(pageH) + "}");
                        reload();
                    }
                }
            }
            const QString msg = TR(WARN_SINGLE_PAGE_EXTEND).arg(layoutScale).arg(pageH / 10.0);
            errLine(msg);
            appendLog(msg);
        }
        forceSinglePage = tk.GetPageCount() > 1;
    }

    // 最终裁切检查: 内容仍超出(横向/被拆页/强制单页) => 提醒可能被裁切。
    if (!noneBreaks) {
        const int n = tk.GetPageCount();
        bool clipW = false, overW = false;
        for (int p = 1; p <= n; ++p) {
            const std::string s = tk.RenderToSVG(p);
            if (s.empty()) continue;
            const InkExtent e = measureInkBBox(flatSvg(QByteArray(s.data(), (int)s.size()), layoutScale), 100);
            if (!e.valid) continue;
            if (e.rightU >= pageW - 4) clipW = true;
            else if (e.rightU > pageW - marginR + 25) overW = true;
        }
        const bool splitOver = expectedPages > 0 && n > expectedPages;
        if (clipW || overW || splitOver || forceSinglePage) {
            const QString msg = TR(WARN_CLIPPED);
            errLine(msg);
            appendLog(msg);
        }
    }

    // 诊断: 生效页面 / 排版 scale / 首页归一化 viewBox
    {
        const std::string s1 = tk.RenderToSVG(1);
        const QByteArray svg1 = flatSvg(QByteArray(s1.data(), (int)s1.size()), layoutScale);
        const int vbIdx = svg1.indexOf("viewBox=\"");
        QByteArray vb;
        if (vbIdx >= 0) {
            const int st = vbIdx + 9;
            const int en = svg1.indexOf('"', st);
            if (en > st) vb = svg1.mid(st, en - st);
        }
        appendLog(TR(LOG_GEOM_DIAG)
                      .arg(pageW).arg(pageH)
                      .arg(layoutScale).arg(QString::fromUtf8(vb)));
    }

    out.pageW = pageW;
    out.pageH = pageH;
    out.startW = startW;
    out.startH = startH;
    out.layoutScale = layoutScale;
    out.noneBreaks = noneBreaks;
    out.forceSinglePage = forceSinglePage;
    out.geom = PageGeomU{ pageW, pageH, marginL, marginR, appliedMT, appliedMB };
    return 0;
}

// 等高行槽重排预探测: 低分辨率光栅化测每页行乐谱的墨迹带, 算出每页独立行槽,
// 让每页行距一致并铺满页高(有标题页留页眉, 无标题页从内容顶起排, 残页不拉伸)。
ReflowPlan planReflow(vrv::Toolkit &tk, const Args &args, bool encodedMode,
                      const SourceLayout &srcLayout, int pageCount, int layoutScale,
                      int contentTopU, int contentBottomU)
{
    ReflowPlan plan;
    const bool want = args.reflow && encodedMode;
    // 仅显式分页谱 + 源结构行数吻合时才尝试; 不吻合则不记日志静默跳过。
    if (!want || (int)srcLayout.systemsPerPage.size() != pageCount)
        return plan;

    plan.probes.reserve(pageCount);
    for (int p = 1; p <= pageCount; ++p) {
        const std::string s = tk.RenderToSVG(p);
        PageProbe pb;
        pb.raw = QByteArray(s.data(), (int)s.size());
        const QByteArray flat = flatSvg(pb.raw, layoutScale);
        pb.sys = detectInkBands(flat, 150, srcLayout.systemsPerPage[p - 1], &pb.title);
        if ((int)pb.sys.size() != srcLayout.systemsPerPage[p - 1]) {
            QString diag = TR(LOG_REFLOW_DIAG)
                               .arg(p).arg(pb.sys.size()).arg(srcLayout.systemsPerPage[p - 1]);
            for (const InkBand &b : pb.sys)
                diag += QStringLiteral(" [%1,%2]").arg(b.topU).arg(b.bottomU);
            appendLog(diag);
            appendLog(TR(LOG_REFLOW_SKIP));
            plan.probes.clear();
            return plan;
        }
        plan.probes.append(std::move(pb));
    }

    // nFull = 每页行数众数; hRef = 满页行高中位数
    std::vector<int> counts = srcLayout.systemsPerPage;
    std::sort(counts.begin(), counts.end());
    int nFull = counts[counts.size() / 2], bestRun = 0;
    for (size_t a = 0; a < counts.size();) {
        size_t b = a;
        while (b < counts.size() && counts[b] == counts[a]) ++b;
        if ((int)(b - a) >= bestRun) { bestRun = (int)(b - a); nFull = counts[a]; }
        a = b;
    }
    QVector<int> hs;
    for (int p = 1; p <= pageCount; ++p) {
        if (srcLayout.systemsPerPage[p - 1] != nFull) continue;
        for (const InkBand &b : plan.probes[p - 1].sys) hs.append(b.bottomU - b.topU);
    }
    int hRef = 0;
    if (!hs.isEmpty()) {
        std::sort(hs.begin(), hs.end());
        hRef = hs[hs.size() / 2];
    }
    auto slotFor = [&](int topU, int n) -> int {
        return (n > 1) ? (contentBottomU - topU - hRef) / (n - 1)
                       : (contentBottomU - topU - hRef);
    };
    const int slotRef = slotFor(contentTopU, nFull); // 无标题满页行槽
    QVector<int> pageTopU(pageCount), pageSlotH(pageCount);
    for (int p = 1; p <= pageCount; ++p) {
        const int n = srcLayout.systemsPerPage[p - 1];
        int top = contentTopU;
        if (plan.probes[p - 1].title.bottomU > 0)
            top = plan.probes[p - 1].title.bottomU + 80; // 8mm 页眉-乐谱间隔
        int slot = (n >= nFull) ? slotFor(top, n) : slotRef;
        if (slot <= 0) { // 页眉过高挤不出槽: 退回内容顶
            top = contentTopU;
            slot = slotRef;
        }
        pageTopU[p - 1] = top;
        pageSlotH[p - 1] = slot;
    }
    if (slotRef <= 0 || hRef <= 0) {
        appendLog(TR(LOG_REFLOW_SKIP));
        plan.probes.clear();
        return plan;
    }
    plan.pageTopU = std::move(pageTopU);
    plan.pageSlotH = std::move(pageSlotH);
    plan.active = true;
    appendLog(TR(LOG_REFLOW_ACTIVE));
    return plan;
}

} // namespace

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

    // ---- 1b/1c. 字体 + 2. 渲染选项 ----
    FontSetup fonts;
    if (!setupFonts(tk, conf, dataDir, fonts)) return 1;
    applyRenderOptions(tk, args, fonts);

    // ---- 3. 加载乐谱 ----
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
        j.mono = args.mono;
        j.wantJpg = wantJpg;
        j.wantPng = wantPng;
        j.wantSvg = wantSvg;
        j.pageNum = args.pageNum;
        j.geom = geomU;
        j.baseFont = baseFont;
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
        poolThreads = qBound(1, poolThreads, 64);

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