#include "svgutil.h"

#include <QRectF>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QSet>
#include <QStringList>

// Verovio 用全局 CSS 给描边类图形上色: `<style>#docId path {stroke:currentColor}</style>`,
// 而每个图形只写 stroke-width、省略 stroke 属性。问题: 轻量渲染器的 CSS 引擎都
// 靠不住 —— librsvg 2.40 不支持"ID 在根 <svg> 上的 #id 后代选择器"(实测
// #pg1 path{...} 完全不生效), QtSvg(SVG Tiny 1.2) 的 CSS 选择器支持同样极弱,
// 两者都不支持 CSS3。于是五线谱/符干/小节线/连音线/8va 虚线/tuplet 括线等所有
// 靠描边的符号全部不画, 只剩填充类(符头/文字/符杠)。
//
// 修法: 不依赖 CSS, 把描边直接内联成属性。Verovio 对所有要描边的图形都写了
// stroke-width(或 stroke-dasharray)却省略 stroke, 所以只给"有 stroke-width/_dasharray
// 但没有 stroke"的图形补 stroke=color。纯填充的字形路径(无 stroke-width)不受影响,
// 与浏览器里 Verovio 的原生渲染一致; 且在 librsvg/浏览器/QtSvg 里表现一致。
static void inlineStroke(QString &svg, const QString &color)
{
    static const QRegularExpression reShape(
        QStringLiteral("<(path|polygon|polyline|line|rect|ellipse)\\b([^>]*)>"));
    static const QRegularExpression reHasStroke(QStringLiteral("\\bstroke\\s*="));
    static const QRegularExpression reStroked(
        QStringLiteral("\\bstroke-(width|dasharray)\\s*="));

    QString out;
    out.reserve(svg.size() + 4096);
    int last = 0;
    auto it = reShape.globalMatch(svg);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += svg.mid(last, m.capturedStart() - last);
        const QString attrs = m.captured(2);
        if (reStroked.match(attrs).hasMatch() && !reHasStroke.match(attrs).hasMatch()) {
            out += QLatin1Char('<') + m.captured(1)
                 + QStringLiteral(" stroke=\"") + color + QLatin1Char('"')
                 + attrs + QLatin1Char('>');
        }
        else {
            out += m.captured(0);
        }
        last = m.capturedEnd();
    }
    out += svg.mid(last);
    svg = out;
}

// Verovio 还靠 CSS `g.placeholder {visibility:hidden}` 隐藏占位组(sb/section 等)。
// 同样因 #id 选择器失效而可能露出, 这里内联 visibility 兜底。
static void hidePlaceholders(QString &svg)
{
    static const QRegularExpression rePh(
        QStringLiteral("<g\\b([^>]*\\bclass=\"[^\"]*\\bplaceholder\\b[^\"]*\"[^>]*)>"));
    static const QRegularExpression reHasVis(QStringLiteral("\\bvisibility\\s*="));
    QString out;
    out.reserve(svg.size() + 256);
    int last = 0;
    auto it = rePh.globalMatch(svg);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += svg.mid(last, m.capturedStart() - last);
        const QString attrs = m.captured(1);
        if (!reHasVis.match(attrs).hasMatch())
            out += QStringLiteral("<g visibility=\"hidden\"") + attrs + QLatin1Char('>');
        else
            out += m.captured(0);
        last = m.capturedEnd();
    }
    out += svg.mid(last);
    svg = out;
}

// 输出整理: 按本项目的 QtSvg 兼容性与 SVG 输出要求清除空字形节点。
// 对画不出轮廓的字形(典型是合成粗体面里的空格, 其 extents 可能非零),
// Verovio 可能写出 <path d=""/> 以及引用它的 <use>。
// QtSvg 解析空 d 报 "Invalid path data; path truncated", 该 path 节点没建成 => id 未注册
// => <use> 再报 "link #... is undefined"。这里把空 d 的 path 删掉, 再删掉所有指向不存在
// id 的 <use>。两者本来就不渲染任何墨迹, 删除对画面零影响, 且让 --format svg 输出也干净。
// Verovio 中的项目定制补丁已处理主要路径, 这里继续覆盖其它字体/代码路径。
static void stripDeadGlyphs(QString &svg)
{
    // 1) 删除空轮廓的 <path ... d="" .../> (含纯空白 d)。Verovio 的 path 均为自闭合。
    static const QRegularExpression reEmptyPath(
        QStringLiteral("<path\\b[^>]*?\\bd=\"\\s*\"[^>]*?/>"));
    svg.remove(reEmptyPath);

    // 2) 收集幸存的元素 id。
    QSet<QString> ids;
    static const QRegularExpression reId(QStringLiteral("\\bid=\"([^\"]+)\""));
    QRegularExpressionMatchIterator idIt = reId.globalMatch(svg);
    while (idIt.hasNext()) ids.insert(idIt.next().captured(1));

    // 3) 删除 href 指向已不存在 id 的 <use .../>。
    static const QRegularExpression reUse(QStringLiteral("<use\\b[^>]*?/>"));
    static const QRegularExpression reHref(QStringLiteral("href=\"#([^\"]+)\""));
    QString out;
    out.reserve(svg.size());
    int last = 0;
    QRegularExpressionMatchIterator useIt = reUse.globalMatch(svg);
    while (useIt.hasNext()) {
        const QRegularExpressionMatch m = useIt.next();
        const QRegularExpressionMatch hm = reHref.match(m.captured(0));
        const bool dead = hm.hasMatch() && !ids.contains(hm.captured(1));
        out += svg.mid(last, m.capturedStart() - last);
        if (!dead) out += m.captured(0);
        last = m.capturedEnd();
    }
    out += svg.mid(last);
    svg = out;
}

QByteArray flattenNestedSvg(const QByteArray &in)
{
    const QString svg = QString::fromUtf8(in);

    QRegularExpression reOpen(QStringLiteral("<svg\\b([^>]*)>"));
    QRegularExpressionMatchIterator it = reOpen.globalMatch(svg);
    QString attrs;
    int pos = -1, len = 0, idx = 0;
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (idx++ == 0) continue; // 根 <svg>
        attrs = m.captured(1);
        pos = m.capturedStart();
        len = m.capturedLength();
        break;
    }
    if (pos < 0) {
        // 无嵌套 svg: 仍要内联描边/隐藏占位, 否则同样丢符号
        QString flat = svg;
        inlineStroke(flat, QStringLiteral("black"));
        hidePlaceholders(flat);
        stripDeadGlyphs(flat);
        return flat.toUtf8();
    }

    auto viewBoxOf = [](const QString &s) -> QRectF {
        QRegularExpression re(QStringLiteral("viewBox\\s*=\\s*\"([^\"]+)\""));
        const QRegularExpressionMatch m = re.match(s);
        if (!m.hasMatch()) return QRectF();
        const QStringList p = m.captured(1).split(QRegularExpression(QStringLiteral("[\\s,]+")), Qt::SkipEmptyParts);
        if (p.size() < 4) return QRectF();
        return QRectF(p[0].toDouble(), p[1].toDouble(), p[2].toDouble(), p[3].toDouble());
    };

    const QRectF rootVb = viewBoxOf(svg.left(pos));
    const QRectF nestVb = viewBoxOf(attrs);
    double sx = 1.0, sy = 1.0;
    if (rootVb.width() > 0 && rootVb.height() > 0 && nestVb.width() > 0 && nestVb.height() > 0) {
        sx = rootVb.width() / nestVb.width();
        sy = rootVb.height() / nestVb.height();
    }

    QString color = QStringLiteral("black");
    QRegularExpression reColor(QStringLiteral("color\\s*=\\s*\"([^\"]+)\""));
    const QRegularExpressionMatch mc = reColor.match(attrs);
    if (mc.hasMatch()) color = mc.captured(1);

    QString out = svg;
    out.replace(pos, len,
                QStringLiteral("<g transform=\"scale(%1,%2)\" color=\"%3\">").arg(sx).arg(sy).arg(color));
    // 嵌套 svg 的闭合标签 = 倒数第二个 </svg> (最后一个是根节点的)
    const int lastClose = out.lastIndexOf(QStringLiteral("</svg>"));
    const int nestClose = out.lastIndexOf(QStringLiteral("</svg>"), lastClose - 1);
    if (nestClose >= 0) out.replace(nestClose, 6, QStringLiteral("</g>"));

    inlineStroke(out, color);
    hidePlaceholders(out);
    stripDeadGlyphs(out);
    return out.toUtf8();
}

QByteArray normalizeSvgUnits(const QByteArray &in, int scalePct)
{
    if (scalePct == 100 || scalePct <= 0 || in.isEmpty()) return in;
    const int vbIdx = in.indexOf("viewBox=\"");
    if (vbIdx < 0) return in;
    const int st = vbIdx + 9;
    const int en = in.indexOf('"', st);
    if (en <= st) return in;
    const QStringList p = QString::fromUtf8(in.mid(st, en - st))
                              .split(QRegularExpression(QStringLiteral("[\\s,]+")), Qt::SkipEmptyParts);
    if (p.size() != 4) return in;
    const int tagEnd = in.indexOf('>', en);
    const int closeIdx = in.lastIndexOf("</svg>");
    if (tagEnd < 0 || closeIdx <= tagEnd) return in;

    const double f = 100.0 / scalePct;
    QByteArray out;
    out.reserve(in.size() + 96);
    out.append(in.constData(), tagEnd + 1);
    out.append("<g transform=\"scale(" + QByteArray::number(f, 'f', 6) + ")\">");
    out.append(in.constData() + tagEnd + 1, closeIdx - (tagEnd + 1));
    out.append("</g>");
    out.append(in.constData() + closeIdx, in.size() - closeIdx);
    // 根 viewBox 还原为物理 0.1mm (插入点在 en 之后, 故 st/en 偏移仍有效)
    const QByteArray newVb = QByteArray::number(p[0].toDouble() * f, 'f', 2) + " "
        + QByteArray::number(p[1].toDouble() * f, 'f', 2) + " "
        + QByteArray::number(p[2].toDouble() * f, 'f', 2) + " "
        + QByteArray::number(p[3].toDouble() * f, 'f', 2);
    out.replace(st, en - st, newVb);
    return out;
}

QByteArray flatSvg(const QByteArray &raw, int scalePct)
{
    return normalizeSvgUnits(flattenNestedSvg(raw), scalePct);
}