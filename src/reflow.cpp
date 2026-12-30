#include "reflow.h"

#include "cli.h"
#include "console.h"
#include "lang.h"
#include "svgraster.h"
#include "svgutil.h"
#include "vrv/toolkit.h"

#include <QDomDocument>
#include <QDomElement>
#include <QImage>
#include <QStringList>

#include <algorithm>
#include <string>
#include <utility>

InkExtent measureInkBBox(const QByteArray &flatSvg, int probeDpi)
{
    InkExtent e;
    std::string rerr;
    const QImage img = mxl::svgRasterize(flatSvg, probeDpi, &rerr);
    if (img.isNull() || img.width() <= 0 || img.height() <= 0) return e;

    const int w = img.width(), h = img.height();
    const double uPerPx = 254.0 / probeDpi; // viewBox 单位(0.1mm)/像素

    int top = -1, bottom = -1;
    for (int y = 0; y < h; ++y) {
        const uchar *row = img.constScanLine(y);
        for (int x = 0; x < w; ++x) {
            if (row[x] < 0x80) {
                if (top < 0) top = y;
                bottom = y;
                break;
            }
        }
    }
    if (top < 0) return e; // 空白页

    int left = w, right = -1;
    for (int y = top; y <= bottom; ++y) {
        const uchar *row = img.constScanLine(y);
        for (int x = 0; x < w; ++x) {
            if (row[x] < 0x80) {
                if (x < left) left = x;
                if (x > right) right = x;
            }
        }
    }
    e.valid = true;
    e.leftU = (int)qRound(left * uPerPx);
    e.topU = (int)qRound(top * uPerPx);
    e.rightU = (int)qRound((right + 1) * uPerPx);
    e.bottomU = (int)qRound((bottom + 1) * uPerPx);
    return e;
}

QVector<InkBand> detectInkBands(const QByteArray &svg, int probeDpi, int expectedN,
                                InkBand *titleOut)
{
    QVector<InkBand> bands;

    // 探测用的低 dpi 光栅化: 只为找出墨迹行带, 不参与最终输出。
    // 失败就返回空, 上层会退回 Verovio 原生行距(不致命)。
    std::string rerr;
    const QImage qimg = mxl::svgRasterize(svg, probeDpi, &rerr);
    if (qimg.isNull()) return bands;

    const int wPx = qimg.width();
    const int hPx = qimg.height();
    if (wPx <= 0 || hPx <= 0) return bands;

    // viewBox 单位是 0.1mm, 光栅化按 units * dpi / 254 出像素,
    // 所以每像素 = 254/dpi 个 viewBox 单位, 页高(单位) = hPx * 254/dpi。
    // (以前这里写 254/dpi 而渲染却按 dpi/96 出图, 两者差 2.646 倍,
    //  导致行带对不上源结构而静默回退; 现在两边终于一致了。)
    const double uPerPx = 254.0 / probeDpi;
    const double vbH = hPx * uPerPx;

    const int gapPx = qMax(3, (int)qRound(1.0 /*mm*/ * probeDpi / 25.4));

    int runStart = -1, lastInk = -1, blank = 0;
    auto flush = [&]() {
        if (runStart >= 0) {
            bands.append({ (int)qRound(runStart * uPerPx), (int)qRound((lastInk + 1) * uPerPx) });
            runStart = -1;
        }
    };
    for (int y = 0; y < hPx; ++y) {
        const uchar *row = qimg.constScanLine(y);
        bool ink = false;
        for (int x = 0; x < wPx; ++x) {
            if (row[x] < 0x80) { ink = true; break; }
        }
        if (ink) {
            if (runStart < 0) runStart = y;
            lastInk = y;
            blank = 0;
        }
        else if (runStart >= 0 && ++blank >= gapPx) {
            flush();
        }
    }
    flush();
    if (bands.isEmpty()) return bands;

    QVector<int> hs;
    hs.reserve(bands.size());
    for (const InkBand &b : bands) hs.append(b.bottomU - b.topU);
    std::sort(hs.begin(), hs.end());
    const int med = hs[hs.size() / 2];

    // 细带(8va 虚线、行间文字、页码等)并入相邻间隔更小的一条带, 避免切碎行带
    const int INF = 1 << 30;
    QVector<InkBand> kept;
    for (int i = 0; i < bands.size(); ++i) {
        const InkBand b = bands[i];
        if (b.bottomU - b.topU < med * 0.35) {
            const int gp = kept.isEmpty() ? INF : b.topU - kept.last().bottomU;
            const int gn = (i + 1 < bands.size()) ? bands[i + 1].topU - b.bottomU : INF;
            if (gn < gp && i + 1 < bands.size()) { bands[i + 1].topU = b.topU; continue; }
            if (!kept.isEmpty()) { kept.last().bottomU = b.bottomU; continue; }
        }
        kept.append(b);
    }
    // 带数 = 期望行数+1 且首带在页顶 => 首带为页眉(标题/署名)
    if ((int)kept.size() == expectedN + 1 && kept.first().topU < vbH * 0.30) {
        if (titleOut) *titleOut = kept.first();
        kept.removeFirst();
    }
    return kept;
}

QByteArray reflowSystems(const QByteArray &svg, const QVector<InkBand> &bands,
                         const QVector<int> &targetTopU, int scalePct)
{
    QDomDocument doc;
    if (!doc.setContent(svg)) return svg;
    QVector<QDomElement> systems;
    {
        auto walk = [&](QDomElement e, auto &self) -> void {
            for (QDomElement c = e.firstChildElement(); !c.isNull(); c = c.nextSiblingElement()) {
                if (c.tagName() == QLatin1String("g")) {
                    const QStringList cls = c.attribute(QStringLiteral("class"))
                                                .split(QLatin1Char(' '), Qt::SkipEmptyParts);
                    if (cls.contains(QLatin1String("system"))) {
                        systems.append(c); // system 不嵌套, 不再深入
                        continue;
                    }
                }
                self(c, self);
            }
        };
        walk(doc.documentElement(), walk);
    }
    if (systems.size() != bands.size() || systems.size() != targetTopU.size()) return svg;
    for (int i = 0; i < systems.size(); ++i) {
        if (systems[i].hasAttribute(QStringLiteral("transform"))) return svg; // 结构不符, 放弃
        const double dyU = targetTopU[i] - bands[i].topU;
        if (qAbs(dyU) < 1) continue;
        // 物理 0.1mm → system 内层坐标: ×10×(scale/100)
        const double k = 10.0 * qBound(1, scalePct, 400) / 100.0;
        systems[i].setAttribute(QStringLiteral("transform"),
                                QStringLiteral("translate(0, %1)").arg(dyU * k, 0, 'f', 2));
    }
    return doc.toString(0).toUtf8();
}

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
