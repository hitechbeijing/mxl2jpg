#include "layout.h"

#include "appconf.h"
#include "cli.h"
#include "console.h"
#include "lang.h"
#include "reflow.h"          // measureInkBBox
#include "svgutil.h"         // flatSvg
#include "vrv/toolkit.h"

#include <QByteArray>
#include <QStringList>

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