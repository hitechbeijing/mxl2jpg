#include "sourcelayout.h"

#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QRegularExpressionMatchIterator>
#include <QString>
#include <QtGlobal>

SourceLayout parseSourceLayout(const QByteArray &utf8)
{
    SourceLayout L;
    const QString s = QString::fromUtf8(utf8);

    // scaling: 每 tenth 多少毫米
    double mmPerTenth = 0.0;
    {
        QRegularExpression reScale(QStringLiteral(
            "<scaling>\\s*<millimeters>\\s*([0-9.]+)\\s*</millimeters>\\s*<tenths>\\s*([0-9.]+)\\s*</tenths>"));
        const QRegularExpressionMatch m = reScale.match(s);
        if (m.hasMatch()) {
            const double tenths = m.captured(2).toDouble();
            if (tenths > 0) mmPerTenth = m.captured(1).toDouble() / tenths;
        }
    }
    const auto toUnits = [mmPerTenth](const QString &t) -> int {
        return (int)qRound(t.toDouble() * mmPerTenth * 10.0);
    };

    if (mmPerTenth > 0) {
        QRegularExpressionMatch m = QRegularExpression(QStringLiteral(
            "<page-width>\\s*([0-9.]+)\\s*</page-width>")).match(s);
        if (m.hasMatch()) L.pageWidth = toUnits(m.captured(1));
        m = QRegularExpression(QStringLiteral(
            "<page-height>\\s*([0-9.]+)\\s*</page-height>")).match(s);
        if (m.hasMatch()) L.pageHeight = toUnits(m.captured(1));
        m = QRegularExpression(QStringLiteral(
            "<page-margins[^>]*>\\s*<left-margin>\\s*([0-9.]+)\\s*</left-margin>\\s*"
            "<right-margin>\\s*([0-9.]+)\\s*</right-margin>\\s*"
            "<top-margin>\\s*([0-9.]+)\\s*</top-margin>\\s*"
            "<bottom-margin>\\s*([0-9.]+)\\s*</bottom-margin>")).match(s);
        if (m.hasMatch()) {
            L.marginL = toUnits(m.captured(1));
            L.marginR = toUnits(m.captured(2));
            L.marginT = toUnits(m.captured(3));
            L.marginB = toUnits(m.captured(4));
        }
        L.geoOk = L.pageWidth > 0 && L.pageHeight > 0 && L.marginL > 0 && L.marginT > 0;
    }

    // 分页/换行结构: new-page 开新页(其 print 即该页第一行), new-system 开新行。
    // <print> 在每个声部里同步出现, 只数第一声部即可;
    // 全文计数会把行数/页数乘以声部数(多声部大谱尤其严重)。
    const int partStart = s.indexOf(QStringLiteral("<part "));
    const int partEnd = partStart >= 0 ? s.indexOf(QStringLiteral("</part>"), partStart) : -1;
    const QString scope = (partStart >= 0 && partEnd > partStart)
                              ? s.mid(partStart, partEnd - partStart) : s;
    QRegularExpression rePrint(QStringLiteral("<print\\b([^>]*)>"));
    QRegularExpressionMatchIterator it = rePrint.globalMatch(scope);
    int cur = 1;
    bool sawNewPage = false;
    while (it.hasNext()) {
        const QString attrs = it.next().captured(1);
        if (attrs.contains(QStringLiteral("new-page=\"yes\""))) {
            L.systemsPerPage.push_back(cur);
            cur = 1;
            sawNewPage = true;
        }
        else if (attrs.contains(QStringLiteral("new-system=\"yes\""))) {
            ++cur;
        }
    }
    L.systemsPerPage.push_back(cur);
    L.pageCount = sawNewPage ? (int)L.systemsPerPage.size() : 0;
    return L;
}