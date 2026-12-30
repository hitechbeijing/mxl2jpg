#include "scoreprep.h"

#include "cli.h"
#include "console.h"
#include "lang.h"
#include "mxlzip.h"
#include "xmlprep.h"
#include "vrv/toolkit.h"

#include <QFile>
#include <QSet>
#include <QStringDecoder>
#include <QXmlStreamReader>

// 校验 MusicXML 结构是否完整。被截断/不完整的 XML 会让 QXmlStreamReader
// 在文档结束前报错(如 Premature end of document); 完整文档读到底无报错。
static bool xmlWellFormed(const QString &xml, QString &reason)
{
    QXmlStreamReader r(xml);
    while (!r.atEnd() && !r.hasError()) r.readNext();
    if (!r.hasError()) return true;
    reason = r.errorString();
    return false;
}

// MusicXML 中承载"文本"的元素(需文本字体渲染); 乐谱符号由 Bravura 渲染不在此列。
// 检测到任一元素含非空白文字即返回 true(用于决定文本字体缺失时是否告警询问)。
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