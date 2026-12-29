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

int convertOne(const QString &inputPath, const Args &args)
{
    const appconf::Conf &conf = appconf::get(); // 安装目录 conf/mxl2jpg.conf (版面兜底/资源限额/缩放提醒阈值)
    QFileInfo fi(inputPath);
    if (!fi.exists()) {
        errLine(TR(ERR_FILE_NOT_FOUND).arg(inputPath));
        return 1;
    }

    const QString baseName = fi.completeBaseName(); // 去掉 .mxl/.xml
    QString outDir = args.outputDir.isEmpty() ? fi.absolutePath() : args.outputDir;
    QDir().mkpath(outDir);

    // ---- 1. 初始化 Verovio, 设置资源路径(字体) ----
    const QString dataDir = locateVerovioData();
    if (dataDir.isEmpty()) {
        appendLog(TR(LOG_NO_DATA_DIR));
        return 1; // 找不到库: 不报错, 静默返回, 只记日志
    }

    vrv::Toolkit tk(false); // 不自动初始化字体, 我们显式注册
    vrv::EnableLogToBuffer(true); // Verovio 日志进 buffer 而非 stderr, 保证异常时命令行输出空白
    tk.GetLog();                  // 清空上一文件残留日志 (ResetLogBuffer 为 protected, 用 GetLog 代清)

    // ---- 1b/1c. 字体注册 ----
    // 优先用根目录的 Bravura.otf(+Bravura.json) 作为乐谱字体:
    //   走"手动注册"路径(不调 InitFonts), 避免与 data 内 Bravura.woff2 同名冲突。
    // 找不到 otf 时回退到 SetResourcePath(data 内的 Leipzig/Bravura.woff2/Tinos)。
    std::string musicFamily;
    std::string cjkFamily;
    const LocatedFont bravLoc = locateMusicFont(conf.musicFont);
    const LocatedFont cjkLoc = locateTextFont(conf.textFont);
    const QString bravPath = bravLoc.path;
    const QString cjkPath = cjkLoc.path;
    bool manualFonts = false;

    // 乐谱字体: Bravura.otf 手动注册; 失败/缺失则回退 data 内 Bravura.woff2
    bool musicFontOk = false;
    if (!bravPath.isEmpty()) {
        const QFileInfo bfi(bravPath);
        QString meta = bfi.absolutePath() + "/Bravura.json";
        if (!QFile::exists(meta)) meta = bfi.absolutePath() + "/" + bfi.completeBaseName() + ".json";

        const QString fontsDir = dataDir + "/fonts/";
        const std::string leipzig = tk.RegisterMusicFontFile(
            (fontsDir + "Leipzig.woff2").toLocal8Bit().toStdString(),
            (fontsDir + "Leipzig_metadata.json").toLocal8Bit().toStdString());
        musicFamily = tk.RegisterMusicFontFile(
            bravPath.toLocal8Bit().toStdString(), meta.toLocal8Bit().toStdString());
        for (const char *style : { "Regular", "Italic", "Bold", "BoldItalic" }) {
            tk.RegisterTextFontFile((fontsDir + "Tinos-" + style + ".woff2").toLocal8Bit().toStdString());
        }
        manualFonts = !musicFamily.empty() && !leipzig.empty();
        musicFontOk = manualFonts;
        if (!manualFonts) {
            if (bravLoc.userSpecified && musicFamily.empty())
                errLine(TR(WARN_CONF_MUSIC_FONT_BAD).arg(bravPath));
            appendLog(TR(LOG_BRAVURA_REG_FAIL));
        }
    }
    if (!manualFonts) {
        // 回退 data: SetResourcePath 会走 InitFonts 并实际加载/校验 data/fonts 下的
        // Leipzig/Bravura.woff2/Tinos —— 文件"存在但损坏(无法解析)"同样返回 false,
        // 因此用返回值判可用性, 不能只看 Bravura.woff2 是否存在。
        const bool dataOk = tk.SetResourcePath(dataDir.toLocal8Bit().toStdString());
        if (!dataOk) {
            appendLog(TR(LOG_RESOURCE_PATH_FAIL).arg(dataDir));
            appendLog(QFile::exists(dataDir + "/fonts/Bravura.woff2")
                          ? TR(LOG_MUSIC_FONT_CORRUPT)
                          : TR(LOG_MUSIC_FONT_MISSING));
        }
        musicFontOk = dataOk;
        musicFamily = "Bravura";
    }
    if (!musicFontOk) {
        errLine(TR(ERR_MUSIC_FONT_UNAVAILABLE));
        appendLog(TR(LOG_MUSIC_FONT_UNAVAILABLE));
        const std::string vlog = tk.GetLog();
        if (!vlog.empty()) appendLog(QString::fromStdString(vlog));
        return 1;
    }

    // 文本字体: conf text-font / 环境变量 MXL2JPG_TEXT_FONT / 随包 Noto; 不回退系统字体。
    // 缺失不在此处报错——是否真的需要文本字体取决于乐谱 XML 里有没有文字(歌词/标题/
    // 音轨名/文字标注等), 待加载后按 hasText 决定告警询问或照常继续(纯器乐谱无需)。
    bool textFontOk = false;
    if (!cjkPath.isEmpty()) {
        cjkFamily = tk.RegisterTextFontFile(cjkPath.toLocal8Bit().toStdString());
        textFontOk = !cjkFamily.empty();
        if (!textFontOk) {
            if (cjkLoc.userSpecified)
                errLine(TR(WARN_CONF_TEXT_FONT_BAD).arg(cjkPath));
            appendLog(TR(LOG_CJK_REG_FAIL).arg(cjkPath));
        }
    }

    // ---- 2. 设置渲染选项 (字体已注册, SetOptions 内的 SetFont/SetTextFont 不会报警告) ----
    std::string opts = std::string("{\"scale\":100")
        + ",\"svgViewBox\":true"
        + ",\"svgTextAsPaths\":true"
        + ",\"font\":\"" + musicFamily + "\"";
    if (manualFonts) opts += ",\"fontFallback\":\"Leipzig\"";
    const std::string textFamily = cjkFamily.empty() ? std::string("Tinos") : cjkFamily;
    opts += ",\"fontText\":\"" + textFamily + "\"";
    if (args.pageWidth > 0) opts += ",\"pageWidth\":" + std::to_string(args.pageWidth);
    if (args.pageHeight > 0) opts += ",\"pageHeight\":" + std::to_string(args.pageHeight);
    opts += ",\"adjustPageHeight\":false}";

    if (!tk.SetOptions(opts)) {
        appendLog(TR(LOG_OPTIONS_FAIL));
    }

    // ---- 3. 加载乐谱 (自动识别 .mxl 压缩 / .xml 未压缩) ----
    bool loaded = false;
    bool detectedBreaks = false; // 是否自动检测到显式分页标记
    SourceLayout srcLayout;      // 源文件版式(分页结构 + 页面几何)
    bool hasText = false;        // 乐谱 XML 是否含需要文本字体的文字(歌词/标题/文字标注等)
    std::string textData;        // 预处理后的 UTF-8 XML(版面自适应改尺寸后需重新 LoadData)
    {
        QFile probe(inputPath);
        QByteArray head;
        if (probe.open(QIODevice::ReadOnly)) { head = probe.read(4); probe.close(); }
        const bool isZip = head.startsWith("PK");

        // 统一走 UTF-8 XML 文本: .mxl 先自行提取根文档——只有拿到原始 XML 才能
        // 解析 page-layout/分页标记并做 credit/音轨名预处理(Verovio 内置解包
        // 不暴露原始 XML, 以前 .mxl 因此丢失源版面, 大谱被压回 A4)。
        // 提取失败时回退 Verovio LoadFile 兜底。
        QByteArray data;
        if (isZip) {
            data = mxlExtractRootXml(inputPath);
            if (data.isEmpty())
                appendLog(TR(LOG_MXL_EXTRACT_FAIL));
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
            // 提示级检测: 数据中途截断(但 XML 前缀合法)会让 Verovio 静默只渲染
            // 前半段; 这里先校验完整性并警告, 不再无提示地出半张谱。
            QString truncReason;
            if (!xmlWellFormed(xmlText, truncReason)) {
                const QString warn = TR(WARN_XML_TRUNCATED).arg(truncReason);
                errLine(warn);
                appendLog(warn);
            }
            hasText = detectHasText(xmlText); // 看 XML 是否有文字: 决定缺失文本字体时是否告警询问
            normalizeCredits(xmlText); // 页眉署名(作词/作曲)规范化: 去空白/拆行/还原顺序
            ensurePartLabels(xmlText); // 首行音轨名/缩进: 有名则显示, 无名则留 2 字符缩进
            data = xmlText.toUtf8();
            if (args.breaks.isEmpty() && data.contains("new-page=\"yes\"")) detectedBreaks = true;
            srcLayout = parseSourceLayout(data);
            textData.assign(data.constData(), (size_t)data.size());
        }

        // 页面几何回填: Verovio 不导入 MusicXML 的 page-layout(默认 A4+5mm 边距),
        // 源文件声明了边距/尺寸则尊重之(--page-width/--page-height 手动值优先)
        if (srcLayout.geoOk) {
            std::string geo = "{\"pageMarginLeft\":" + std::to_string(srcLayout.marginL)
                + ",\"pageMarginRight\":" + std::to_string(srcLayout.marginR)
                + ",\"pageMarginTop\":" + std::to_string(srcLayout.marginT)
                + ",\"pageMarginBottom\":" + std::to_string(srcLayout.marginB);
            if (args.pageWidth <= 0 && srcLayout.pageWidth > 0) geo += ",\"pageWidth\":" + std::to_string(srcLayout.pageWidth);
            if (args.pageHeight <= 0 && srcLayout.pageHeight > 0) geo += ",\"pageHeight\":" + std::to_string(srcLayout.pageHeight);
            geo += "}";
            tk.SetOptions(geo);
        }

        // 分页符策略: --breaks 显式优先, 否则按自动检测(有显式分页则 encoded)
        if (!args.breaks.isEmpty()) {
            tk.SetOptions("{\"breaks\":\"" + args.breaks.toStdString() + "\"}");
        }
        else if (detectedBreaks) {
            tk.SetOptions("{\"breaks\":\"encoded\"}");
        }

        if (!textData.empty()) {
            loaded = tk.LoadData(textData);
        }
        else {
            loaded = tk.LoadFile(inputPath.toLocal8Bit().toStdString()); // 兜底: Verovio 自行解包/转码
        }
    }
    if (!loaded) {
        errLine(TR(ERR_LOAD_FAIL).arg(inputPath));
        appendLog(TR(LOG_LOAD_FAIL)
                      .arg(inputPath, QString::fromStdString(tk.GetLog())));
        return 1;
    }
    if (detectedBreaks) appendLog(TR(LOG_ENCODED_BREAKS));

    // 文本字体缺失且乐谱确实含文字: 告警并询问是否继续(默认否, 无交互时拒绝);
    // 纯器乐谱(无文字)则不需要文本字体, 静默继续。
    if (!textFontOk && hasText) {
        errLine(TR(WARN_TEXT_FONT_MISSING));
        appendLog(TR(LOG_TEXT_FONT_UNAVAILABLE));
        if (!askYesNo(TR(PROMPT_NO_TEXT_FONT)))
            return 1;
    }

    // ---- 3b. 版面自适应: 不再固定 A4, 按内容选合适的标准规格, 最小 A6, 最大 A0 ----
    // 优先级: --page-width/--page-height 手动值(固定, 不适应) > --paper 指定规格
    //         (固定规格, 方向由 --orientation 决定, 默认竖向) > 源文件声明 > A4。
    // auto 模式: 初始按内容(源声明/默认 A4)在标准表内选能容纳的最小规格(A6~A0,
    // 含横版, 按面积升序); 内容放不下时跳到能容纳的最小更大规格;
    // 已到 A0 上限或版面被固定(--paper/--page-*)时: 自动缩小排版 scale 直到放得下。
    // 内容放不下的判据: 墨迹贴到页缘(被裁切) / 超出下(右)边距 /
    // encoded 模式下 Verovio 把源页进一步拆页(页数 > 源结构页数)。
    const int marginL = srcLayout.geoOk ? srcLayout.marginL : conf.margin;
    const int marginR = srcLayout.geoOk ? srcLayout.marginR : conf.margin;
    const int appliedMT = srcLayout.geoOk ? srcLayout.marginT : conf.margin;
    const int appliedMB = srcLayout.geoOk ? srcLayout.marginB : conf.margin;
    const bool encodedMode = (args.breaks == QLatin1String("encoded"))
                             || (args.breaks.isEmpty() && detectedBreaks);
    const bool fixedW = args.pageWidth > 0;
    const bool fixedH = args.pageHeight > 0;
    const bool fixedPaper = !args.paper.isEmpty() && args.paper != QLatin1String("auto");

    // 标准规格表(0.1mm), 按面积升序; 同面积竖版优先。最小 A6, 最大 A0。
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
    // 纸张显示名: 基础名 + 语言对应的横版后缀 (zh "横" / en "-L")
    auto paperName = [](const PaperSpec &ps) {
        return QLatin1String(ps.name) + (ps.land ? TR(PAPER_LANDSCAPE_SUFFIX) : QString());
    };

    int pageW = fixedW ? args.pageWidth : (srcLayout.pageWidth > 0 ? srcLayout.pageWidth : conf.pageWidth);
    int pageH = fixedH ? args.pageHeight : (srcLayout.pageHeight > 0 ? srcLayout.pageHeight : conf.pageHeight);
    if (fixedPaper) {
        // 固定规格: 表内竖版下标 0/2/4/6/8/10/12 (A6..A0); 横向 = 竖版下标+1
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
            // 固定规格必须写回 Verovio 并重新加载, 否则仍按源声明/A4 排版
            tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                          + ",\"pageHeight\":" + std::to_string(pageH) + "}");
            if (!textData.empty()) tk.LoadData(textData);
            appendLog(TR(LOG_PAPER_FIXED)
                          .arg(paperName(ps)).arg(pageW / 10.0).arg(pageH / 10.0));
        }
    }
    else if (!fixedW && !fixedH) {
        // auto: 按初始几何(源声明或 A4)选能容纳的最小标准规格(A6~A0, 同面积竖版优先);
        // 小谱面自动落到 A5/A6, 后续探测循环仍可按内容放大。
        // 1mm 容差: 源声明与标准规格相差≤1mm 视为同规格(如 297.5mm→A4横),
        // 避免舍入误差把版面放大一号。
        const PaperSpec *pick = nullptr;
        for (const PaperSpec &ps : kPapers) {
            if (ps.w >= pageW - 10 && ps.h >= pageH - 10) { pick = &ps; break; }
        }
        if (!pick) pick = &kPapers[12]; // 超 A0: 封顶 A0 竖版, 交由缩排版承接
        pageW = pick->w;
        pageH = pick->h;
        tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                      + ",\"pageHeight\":" + std::to_string(pageH) + "}");
        if (!textData.empty()) tk.LoadData(textData);
        appendLog(TR(LOG_PAPER_AUTO_INIT)
                      .arg(paperName(*pick)).arg(pageW / 10.0).arg(pageH / 10.0));
    }
    // breaks=none: Verovio 硬编码按内容幅面输出连续单行(toolkit.cpp: breaks==none 时
    // 页面尺寸设置无效, 输出永不裁切)。版面自适应/缩排对该模式无意义,
    // 直接取 SVG 实际幅面作为页面几何, 保证报告尺寸/PDF 页面/页码定位与实际输出一致。
    const bool noneBreaks = args.breaks == QLatin1String("none");
    if (noneBreaks) {
        const std::string s = tk.RenderToSVG(1);
        const QByteArray svg = QByteArray(s.data(), (int)s.size());
        const int vbIdx = svg.indexOf("viewBox=\"");
        if (vbIdx >= 0) {
            const int st = vbIdx + 9;
            const int en = svg.indexOf('"', st);
            if (en > st) {
                const QStringList p = QString::fromUtf8(svg.mid(st, en - st))
                                          .split(' ', Qt::SkipEmptyParts);
                if (p.size() == 4) {
                    const int w = qRound(p[2].toDouble()), h = qRound(p[3].toDouble());
                    if (w > 0 && h > 0) { pageW = w; pageH = h; }
                }
            }
        }
        appendLog(TR(LOG_NONE_BREAKS_GEOM)
                      .arg(pageW / 10.0).arg(pageH / 10.0));
    }

    const int startW = pageW, startH = pageH;
    // XML 无显式分页且未指定 --breaks: 一切按 XML —— 不允许自动换页, 强制单页。
    // expectedPages=1 使自适应循环把"页数>1"视为放不下, 通过扩版面/缩排版收敛到单页。
    const bool singlePageMode = args.breaks.isEmpty() && !detectedBreaks;
    const int expectedPages = encodedMode ? srcLayout.pageCount : (singlePageMode ? 1 : 0);
    const bool canGrow = !fixedW && !fixedH && !fixedPaper; // 仅 auto 允许换更大规格
    int layoutScale = 100; // 初始排版缩放固定 100%, 仅版面自适应可自动缩小
    // Verovio 在 LoadData 之后改页面/scale 只会垂直撑满、不重排水平宽度,
    // 造成墨迹恒贴底的假性裁切。每次改版面参数后重新 LoadData 才能得到正确排版。
    auto reload = [&]() { if (!textData.empty()) tk.LoadData(textData); };

    if (!noneBreaks && (!fixedW || !fixedH || singlePageMode)) {
        constexpr int kProbeDpi = 100; // 低分辨率探测: 1px≈0.25mm, 判断贴合足够
        constexpr int kEdgeU = 4;      // 墨迹距页缘 <0.4mm => 视为被裁切
        constexpr int kOverTolU = 25;  // 超出边距容差 2.5mm(探测误差 + Verovio 微调)
        for (int iter = 0; iter < 24; ++iter) {
            const int n = tk.GetPageCount();
            if (n <= 0) break;
            bool clipH = false, clipW = false, overH = false, overW = false;
            int needH = 0, needW = 0;        // 已知超出量(含边距)
            int maxRight = 0, maxBottom = 0; // 墨迹右/底缘, 供横向缩放与横版旋转计算
            for (int p = 1; p <= n; ++p) {
                const std::string s = tk.RenderToSVG(p);
                if (s.empty()) continue;
                const QByteArray flat = normalizeSvgUnits(
                    flattenNestedSvg(QByteArray(s.data(), (int)s.size())), layoutScale);
                const InkExtent e = measureInkBBox(flat, kProbeDpi);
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

            // 1) auto 且未到 A0 上限: 跳到能容纳的最小标准规格(含横版)
            //    被裁切/被拆页时真实范围未知, 该维度要求"比现在更大", 换规格后重测;
            //    无问题的一侧按实际墨迹范围计算需求(而非沿用当前页尺寸),
            //    使"宽而矮"的内容能旋转到横版(如 A3横), 而不是被迫一路放大竖版。
            //    被拆页时宽度保持不缩(缩宽会加剧换行拆页)。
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
                // 没有更大的标准规格(已 A0): 落到下面的缩排版
            }

            // 2) 版面固定或已 A0: 仅当"横向放不下"或"被拆页"时才缩小排版。
            //    纵向不用缩: Verovio 会把行垂直撑满页高(正常排版), 墨迹贴底是
            //    撑满而非裁切, 据此缩排会一路缩到下限。真正放不下表现为:
            //      splitH = 输出页数 > 源结构页数(内容被进一步拆页);
            //      clipW/overW = 系统横向超出页宽。
            const bool needShrink = splitH || clipW || overW;
            if (!needShrink) break;
            //    已知横向超出量 => 按 可用宽/墨迹右缘 比例一步到位(留 2% 余量);
            //    拆页/裁切真实范围未知 => 每轮 ×0.85 逐步逼近。
            double ratio = 1.0;
            if (overW && maxRight > 0)
                ratio = qMin(ratio, double(pageW - marginR) / maxRight);
            if (clipW || splitH) ratio = qMin(ratio, 0.85);
            int newScale = qMax(10, int(layoutScale * ratio * 0.98));
            if (newScale >= layoutScale) newScale = layoutScale - 1; // 保证收敛
            // 缩放下限 10%: 产品硬限制, 不可配置, 不可再低。
            // 已到下限仍放不下 => 会裁切, 记日志(统一裁切警告在循环后)
            if (newScale < 10) {
                appendLog(TR(LOG_SCALE_FLOOR));
                break;
            }
            // 低于提醒阈值(默认 50%, conf/mxl2jpg.conf 可改)字体过小: 默认拒绝;
            // --force 允许继续缩放(警告必输出, 不可关)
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

    // XML 无分页(单页模式): 若缩到下限 10% 仍被 Verovio 拆成多页,
    // 为遵守"XML 无换页则不准换页": auto 版面把页高扩到能容纳全部内容(单页, 不丢内容);
    // 固定版面(--paper/--page-*)无法扩页 => 仍强制单页, 超出部分裁切(下面统一警告)。
    bool forceSinglePage = false;
    if (singlePageMode && tk.GetPageCount() > 1) {
        if (canGrow) {
            const int n = tk.GetPageCount();
            const int extendedH = n * pageH + appliedMT + appliedMB; // 放宽到足以容纳全部系统
            pageH = extendedH;
            tk.SetOptions("{\"pageWidth\":" + std::to_string(pageW)
                          + ",\"pageHeight\":" + std::to_string(pageH) + "}");
            reload();
            if (tk.GetPageCount() == 1) {
                // 裁掉多余空白: 页高收到墨迹底缘 + 下边距 + 安全余量(末行谱表下沉空间比墨迹更低)。
                // 收得过紧会让 Verovio 重新拆页 => 回退到扩高值, 保证单页不丢内容。
                const std::string s = tk.RenderToSVG(1);
                const QByteArray flat = normalizeSvgUnits(
                    flattenNestedSvg(QByteArray(s.data(), (int)s.size())), layoutScale);
                const InkExtent e = measureInkBBox(flat, 100);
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

    // 最终裁切检查: 内容仍超出页面(横向超出 / 被拆页 / 强制单页) => 提醒用户输出可能被裁切
    // (breaks=none 幅面即内容, 永不裁切, 跳过)
    if (!noneBreaks) {
        const int n = tk.GetPageCount();
        bool clipW = false, overW = false;
        for (int p = 1; p <= n; ++p) {
            const std::string s = tk.RenderToSVG(p);
            if (s.empty()) continue;
            const QByteArray flat = normalizeSvgUnits(
                flattenNestedSvg(QByteArray(s.data(), (int)s.size())), layoutScale);
            const InkExtent e = measureInkBBox(flat, 100);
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

    // 实际生效的页面几何 (供重排槽位与 PDF 页面尺寸使用)
    const int appliedPageW = pageW;
    const int appliedPageH = pageH;
    const PageGeomU geomU{ appliedPageW, appliedPageH, marginL, marginR, appliedMT, appliedMB };
    {
        // 诊断: 生效页面(物理 0.1mm) / 排版 scale / 首页归一化后 viewBox
        const std::string s1 = tk.RenderToSVG(1);
        const QByteArray svg1 = normalizeSvgUnits(
            flattenNestedSvg(QByteArray(s1.data(), (int)s1.size())), layoutScale);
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

    int pageCount = tk.GetPageCount();
    if (pageCount <= 0) {
        errLine(TR(ERR_NO_PAGES));
        return 1;
    }
    // 单页模式但版面被固定无法扩页: 仍只输出第 1 页(不换页), 超出部分裁切(已警告)
    if (forceSinglePage) pageCount = 1;

    // ---- 4. 确定要转换的页 (分页) ----
    // 先于"正在转换"横幅校验 --pages: 参数无效时不再先打印转换横幅再报错(观感)。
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

    QString fmtList;
    if (args.outJpg) fmtList += "jpg ";
    if (args.outPng) fmtList += "png ";
    if (args.outPdf) fmtList += "pdf ";
    if (args.outSvg) fmtList += "svg";
    outLine(TR(OUT_CONVERTING).arg(inputPath).arg(pageCount));
    if (noneBreaks)
        outLine(TR(OUT_NONE_BREAKS));
    if (appliedPageW != startW || appliedPageH != startH)
        outLine(TR(OUT_PAPER_GREW)
                    .arg(startW / 10.0).arg(startH / 10.0)
                    .arg(appliedPageW / 10.0).arg(appliedPageH / 10.0));
    if (layoutScale != 100)
        outLine(TR(OUT_SCALE_REDUCED)
                    .arg(layoutScale)
                    .arg(layoutScale < conf.scaleWarnThreshold
                             ? TR(OUT_SCALE_FORCE_WARN).arg(conf.scaleWarnThreshold) : QString()));
    outLine(TR(OUT_PAGE_SIZE)
                .arg(appliedPageW / 10.0).arg(appliedPageH / 10.0)
                .arg(qRound(appliedPageW * args.dpi / 254.0))
                .arg(qRound(appliedPageH * args.dpi / 254.0))
                .arg(args.dpi));
    appendLog(TR(LOG_PARAMS)
                  .arg(args.dpi).arg(fmtList.trimmed())
                  .arg(QString::fromStdString(musicFamily))
                  .arg(cjkFamily.empty() ? QString() : TR(LOG_TEXT_FONT_PART).arg(QString::fromStdString(cjkFamily))));
    if (args.pageNum)
        appendLog(TR(LOG_PAGENUM_POS).arg(args.pageNum == 3 ? TR(PAGENUM_BOTH)
                              : args.pageNum == 1 ? TR(PAGENUM_HEADER)
                                                  : TR(PAGENUM_FOOTER)));
    if (!args.pages.isEmpty()) {
        QString list;
        for (int p : pagesToRender) list += (list.isEmpty() ? "" : ",") + QString::number(p);
        outLine(TR(OUT_ONLY_PAGES).arg(list).arg(pageCount));
    }

    // 页号零填充宽度: 保证 p01..p12 在文件管理器中排序正确
    const int pad = std::max(2, (int)QString::number(pageCount).size());

    // ---- 5. 两阶段渲染: ① 串行排版收集 SVG → ② 并行光栅化 + 编码输出 ----
    const bool wantJpg = args.outJpg;
    const bool wantPng = args.outPng;
    const bool wantPdf = args.outPdf;
    const bool wantSvg = args.outSvg;

    int failures = 0;

    // ① 串行: Verovio Toolkit 是单实例状态机, 必须串行排版; 此处只生成并收集每页展平后的 SVG
    // 页码/叠加文字只用自带字体（注册进 Qt 字体库并设为应用默认字体），
    // **不用系统默认字体**：QGuiApplication::font() 原本是系统字体，目标机可能没有。
    // 只注册一次（多文件循环不重复 addApplicationFont）。
    static bool guiFontReady = false;
    if (!guiFontReady) {
        QFont f(QStringLiteral("sans-serif"));
        const int id = QFontDatabase::addApplicationFont(cjkPath);
        if (id >= 0) {
            const QStringList fams = QFontDatabase::applicationFontFamilies(id);
            if (!fams.isEmpty()) f = QFont(fams.first());
        }
        f.setStyleStrategy(QFont::PreferAntialias);
        QGuiApplication::setFont(f);   // SVG 光栅化时的缺省字体也走自带字体
        guiFontReady = true;
    }
    const QFont baseFont = QGuiApplication::font();
    QList<RenderJob> jobs;
    jobs.reserve((int)pagesToRender.size());

    // ---- 等高行槽重排预探测 (仅显式分页谱): 低分辨率光栅化测每行乐谱的墨迹带 ----
    // 目标: 每页内行距一致并铺满页高; 有标题的页保留页眉区, 无标题的页从内容顶
    // 直接起排(标题区也让给乐谱, 行槽相应拉伸); 残页(如末页)沿用满页槽高不拉伸。
    struct PageProbe { QByteArray raw; QVector<InkBand> sys; InkBand title; };
    QVector<PageProbe> probes;
    bool reflowActive = args.reflow && encodedMode
        && (int)srcLayout.systemsPerPage.size() == pageCount;
    int hRef = 0;
    QVector<int> pageTopU, pageSlotH; // 每页独立的乐谱区顶 / 行槽高
    const int contentTopU = appliedMT;
    const int contentBottomU = appliedPageH - appliedMB;
    if (reflowActive) {
        probes.reserve(pageCount);
        for (int p = 1; p <= pageCount; ++p) {
            const std::string s = tk.RenderToSVG(p);
            PageProbe pb;
            pb.raw = QByteArray(s.data(), (int)s.size());
            // 行带探测必须用展平+单位归一化后的 SVG: QtSvg 不认 Verovio 的嵌套 <svg>,
            // 原样渲染是空白图; 归一化后行带/页眉坐标为物理 0.1mm
            const QByteArray flat = normalizeSvgUnits(flattenNestedSvg(pb.raw), layoutScale);
            pb.sys = detectInkBands(flat, 150, srcLayout.systemsPerPage[p - 1], &pb.title);
            if ((int)pb.sys.size() != srcLayout.systemsPerPage[p - 1]) {
                QString diag = TR(LOG_REFLOW_DIAG)
                                   .arg(p).arg(pb.sys.size()).arg(srcLayout.systemsPerPage[p - 1]);
                for (const InkBand &b : pb.sys)
                    diag += QStringLiteral(" [%1,%2]").arg(b.topU).arg(b.bottomU);
                appendLog(diag);
                reflowActive = false;
                probes.clear();
                break;
            }
            probes.append(std::move(pb));
        }
        if (reflowActive) {
            // nFull = 每页行数的众数; hRef = 满页行高中位数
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
                for (const InkBand &b : probes[p - 1].sys) hs.append(b.bottomU - b.topU);
            }
            if (!hs.isEmpty()) {
                std::sort(hs.begin(), hs.end());
                hRef = hs[hs.size() / 2];
            }
            // 每页独立分配行槽:
            //   有标题的页: 乐谱区顶 = 该页页眉(标题/署名)底缘 + 8mm 间隔;
            //   无标题的页: 直接从内容顶(页眉下方)起排, 标题区也让给乐谱,
            //               行槽相应拉伸铺满到下边距;
            //   残页(行数 < 众数): 沿用无标题满页的行槽, 不单独拉伸填满。
            auto slotFor = [&](int topU, int n) -> int {
                return (n > 1) ? (contentBottomU - topU - hRef) / (n - 1)
                               : (contentBottomU - topU - hRef);
            };
            const int slotRef = slotFor(contentTopU, nFull); // 无标题满页行槽
            pageTopU.resize(pageCount);
            pageSlotH.resize(pageCount);
            for (int p = 1; p <= pageCount; ++p) {
                const int n = srcLayout.systemsPerPage[p - 1];
                int top = contentTopU;
                if (probes[p - 1].title.bottomU > 0)
                    top = probes[p - 1].title.bottomU + 80; // 8mm 页眉-乐谱间隔
                int slot = (n >= nFull) ? slotFor(top, n) : slotRef;
                if (slot <= 0) { // 页眉过高挤不出槽: 退回内容顶
                    top = contentTopU;
                    slot = slotRef;
                }
                pageTopU[p - 1] = top;
                pageSlotH[p - 1] = slot;
            }
            if (slotRef <= 0 || hRef <= 0) {
                reflowActive = false;
                probes.clear();
            }
        }
        if (reflowActive)
            appendLog(TR(LOG_REFLOW_ACTIVE));
        else if (args.reflow && encodedMode)
            appendLog(TR(LOG_REFLOW_SKIP));
    }

    for (int page : pagesToRender) {
        QByteArray raw;
        if (reflowActive) {
            const PageProbe &pb = probes[page - 1];
            const int n = srcLayout.systemsPerPage[page - 1];
            QVector<int> targets;
            targets.reserve(n);
            for (int i = 0; i < n; ++i)
                targets.append(pageTopU[page - 1] + i * pageSlotH[page - 1]);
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
        j.flat = normalizeSvgUnits(flattenNestedSvg(raw), layoutScale);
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

    // PDF: 位图 PDF。每页与 jpg/png 走同一条光栅化路径(同 DPI / 二值化阈值 /
    //      页码), 内嵌位图 1:1 不做缩放, 因此 PDF 里位图的实际 DPI
    //      恰好等于 --dpi, 画质与同时生成的 JPG 一致。
    if (wantPdf) {
        const QString pdfPath = QDir(outDir).filePath(baseName + ".pdf");
        QString perr;
        // 逐页进度回调: 每写入一页立即打印, 不等整个 PDF 完成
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

    // ② 并行: jpg / png / svg (每页相互独立, 线程池并行光栅化 + 编码)
    if (wantJpg || wantPng || wantSvg) {
        int poolThreads = args.threads;
        if (poolThreads <= 0)
            poolThreads = std::min(std::max(1, QThread::idealThreadCount()), conf.threadsCap); // 封顶控制内存峰值, conf 可改
        poolThreads = qBound(1, poolThreads, 64);

        // 再按内存限流: QtSvg 的 ARGB32 中间位图必须整页常驻内存,
        // A4@600dpi 单页峰值几百 MB, A2@1200dpi 单页约 2.8 GB。
        // 不限并发度的话多线程 x 高 dpi 很容易 OOM 直接把进程打死。
        const qint64 perPage = mxl::svgEstimatePageBytes(appliedPageW, appliedPageH, args.dpi);
        if (perPage > 0) {
            const qint64 kRasterBudget = qint64(conf.rasterMemBudgetMb) * 1024 * 1024; // 光栅化内存预算, conf 可改
            const int byMem = static_cast<int>(qMax<qint64>(1, kRasterBudget / perPage));
            if (byMem < poolThreads) {
                appendLog(TR(LOG_MEM_THROTTLE)
                              .arg(perPage / (1024 * 1024)).arg(byMem));
                poolThreads = byMem;
            }
        }

        QThreadPool::globalInstance()->setMaxThreadCount(poolThreads);
        if (jobs.size() > 1) {
            appendLog(TR(LOG_PARALLEL)
                          .arg(jobs.size()).arg(std::min(poolThreads, (int)jobs.size())));
        }

        // 流式输出: 在工作线程内每页完成即打印(outLine 线程安全),
        // 而不是 blockingMapped 全部结束后才统一打印。打印顺序 = 完成顺序。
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
