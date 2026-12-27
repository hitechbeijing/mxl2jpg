#include "xmlprep.h"

#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QRegularExpressionMatchIterator>
#include <QStringList>
#include <QVector>

#include <algorithm>

void normalizeCredits(QString &xml)
{
    struct Entry { double y; QString type; QString attrs; QString content; };
    auto attr = [](const QString &s, const char *name) -> QString {
        QRegularExpression r(QStringLiteral("\\b") + QString::fromLatin1(name) + QStringLiteral("\\s*=\\s*\"([^\"]*)\""));
        const QRegularExpressionMatch m = r.match(s);
        return m.hasMatch() ? m.captured(1) : QString();
    };

    QRegularExpression reCredit(QStringLiteral("<credit\\b([^>]*)>(.*?)</credit>"),
                                QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatchIterator it = reCredit.globalMatch(xml);
    QVector<QRegularExpressionMatch> credits;
    while (it.hasNext()) credits.append(it.next());
    if (credits.isEmpty()) return;

    QVector<Entry> entries;
    int firstPage1 = -1;
    for (int ci = 0; ci < credits.size(); ++ci) {
        if (attr(credits[ci].captured(1), "page") != QLatin1String("1")) continue;
        if (firstPage1 < 0) firstPage1 = ci;
        QString type;
        {
            const QRegularExpressionMatch mt
                = QRegularExpression(QStringLiteral("<credit-type>([^<]*)</credit-type>"))
                      .match(credits[ci].captured(2));
            if (mt.hasMatch()) type = mt.captured(1).trimmed();
        }
        QRegularExpression reWords(QStringLiteral("<credit-words\\b([^>]*)>(.*?)</credit-words>"),
                                   QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatchIterator wi = reWords.globalMatch(credits[ci].captured(2));
        double lastX = 0, lastY = 0;
        QString lastJustify, lastValign;
        bool hasLast = false;
        while (wi.hasNext()) {
            const QRegularExpressionMatch mw = wi.next();
            QString wattrs = mw.captured(1);
            const QString content = mw.captured(2).trimmed();
            if (content.isEmpty()) continue;
            const QString sy = attr(wattrs, "default-y");
            double y = 0;
            if (!sy.isEmpty()) {
                y = sy.toDouble();
                lastX = attr(wattrs, "default-x").toDouble();
                lastY = y;
                lastJustify = attr(wattrs, "justify");
                lastValign = attr(wattrs, "valign");
                hasLast = true;
            }
            else if (hasLast) {
                y = lastY - 45.0;
                wattrs = QStringLiteral(" default-x=\"%1\" default-y=\"%2\"")
                             .arg(lastX, 0, 'f', 2).arg(y, 0, 'f', 2)
                         + (lastJustify.isEmpty() ? QString() : QStringLiteral(" justify=\"%1\"").arg(lastJustify))
                         + (lastValign.isEmpty() ? QString() : QStringLiteral(" valign=\"%1\"").arg(lastValign))
                         + wattrs;
                lastY = y;
            }
            else {
                continue; // 无位置且无参照行: 跳过(Verovio 亦会误判入页脚)
            }
            entries.append({ y, type, wattrs, content });
        }
    }
    if (firstPage1 < 0 || entries.isEmpty()) return;
    std::stable_sort(entries.begin(), entries.end(),
                     [](const Entry &a, const Entry &b) { return a.y > b.y; });

    // Word 式标题层级: 标题 > 副标题 > 署名(作词/作曲等)。
    // Verovio 默认把页眉所有文字按歌词字号渲染, 这里按 credit-type 显式定字号拉开层次。
    // 取源文件字号与基准的较大值(不缩小源文件刻意放大的标题), 并保证非标题不超过标题。
    auto sourceSize = [&attr](const QString &attrs) -> double {
        bool ok = false;
        const double v = attr(attrs, "font-size").toDouble(&ok);
        return ok ? v : 0.0;
    };
    auto baseline = [](const QString &type) -> double {
        if (type == QLatin1String("title")) return 26.0;
        if (type == QLatin1String("subtitle")) return 16.0;
        return 12.0;
    };
    double titleSize = 0.0;
    for (const Entry &e : entries)
        if (e.type == QLatin1String("title"))
            titleSize = std::max(titleSize, std::max(sourceSize(e.attrs), baseline(e.type)));

    const QRegularExpression reFontSize(QStringLiteral("\\s*font-size\\s*=\\s*\"[^\"]*\""));
    QString joined;
    for (const Entry &e : entries) {
        double sz = std::max(sourceSize(e.attrs), baseline(e.type));
        if (e.type != QLatin1String("title") && titleSize > 0.0)
            sz = std::min(sz, titleSize - 4.0);
        QString attrs = e.attrs;
        attrs.remove(reFontSize);
        attrs += QStringLiteral(" font-size=\"%1\"").arg(sz, 0, 'f', 0);
        joined += QStringLiteral("<credit page=\"1\">");
        if (!e.type.isEmpty()) joined += QStringLiteral("<credit-type>%1</credit-type>").arg(e.type);
        joined += QStringLiteral("<credit-words%1>%2</credit-words></credit>\n  ")
                      .arg(attrs, e.content);
    }
    // 首个 page-1 credit 位置替换为全部新块, 其余 page-1 credit 置空(倒序保持偏移)
    for (int ci = credits.size() - 1; ci >= 0; --ci) {
        if (attr(credits[ci].captured(1), "page") != QLatin1String("1")) continue;
        const QString repl = (ci == firstPage1) ? joined : QString();
        xml.replace(credits[ci].capturedStart(), credits[ci].capturedLength(), repl);
    }
}

void ensurePartLabels(QString &xml)
{
    const QString blank = QStringLiteral("\u3000\u3000");
    QRegularExpression rePart(QStringLiteral("<score-part\\b([^>]*)>(.*?)</score-part>"),
                              QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatchIterator it = rePart.globalMatch(xml);
    QVector<QRegularExpressionMatch> parts;
    while (it.hasNext()) parts.append(it.next());
    if (parts.isEmpty()) return;

    bool namesExist = false;
    {
        QRegularExpression reNameText(QStringLiteral(
            "<part-name(?:-display)?\\b[^>]*>([^<]*)</part-name(?:-display)?>"));
        QRegularExpressionMatchIterator ni = reNameText.globalMatch(xml);
        while (ni.hasNext()) {
            if (!ni.next().captured(1).trimmed().isEmpty()) { namesExist = true; break; }
        }
    }

    // 仅作用于 part-name / part-name-display 开标签的 print-object="no"
    QRegularExpression reHide(QStringLiteral(
        "(<part-name(?:-display)?\\b[^>]*?)\\s*print-object\\s*=\\s*\"no\"([^>]*>)"));
    QRegularExpression reNameOpen(QStringLiteral("<part-name\\b([^>]*)>([^<]*)</part-name>"));
    QRegularExpression reNameSelf(QStringLiteral("<part-name\\b([^>]*?)/>"));
    QRegularExpression reOpenTag(QStringLiteral("<score-part\\b[^>]*>"));

    for (int i = parts.size() - 1; i >= 0; --i) {
        QString body = parts[i].captured(2);
        if (namesExist) {
            body.replace(reHide, QStringLiteral("\\1\\2"));
        }
        else {
            body.replace(reHide, QStringLiteral("\\1\\2"));
            body.replace(reNameOpen, QStringLiteral("<part-name\\1>" ) + blank + QStringLiteral("</part-name>"));
            body.replace(reNameSelf, QStringLiteral("<part-name\\1>") + blank + QStringLiteral("</part-name>"));
            if (!body.contains(QStringLiteral("<part-name"))) {
                const QRegularExpressionMatch mo = reOpenTag.match(body);
                if (mo.hasMatch())
                    body.insert(mo.capturedEnd(),
                                QStringLiteral("<part-name>") + blank + QStringLiteral("</part-name>"));
            }
        }
        xml.replace(parts[i].capturedStart(2), parts[i].capturedLength(2), body);
    }
}