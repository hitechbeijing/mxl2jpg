#include "render.h"

#include "config.h"
#include "svgraster.h"

#include <QDir>
#include <QFile>
#include <QIODevice>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QtGlobal>

#include <cstddef>
#include <string>

QImage renderFlatSvg(const QByteArray &flatSvg, int dpi, int threshold, bool mono, std::string *err)
{
    // 光栅化全部交给 QtSvg(见 svgraster.cpp): 白底 + 8bit 灰度, 尺寸按 dpi 换算。
    QImage qimg = mxl::svgRasterize(flatSvg, dpi, err);
    if (qimg.isNull()) return qimg;

    if (mono) {
        // 二值化: 低于阈值归黑, 其余归白。页码是在这之后用 QPainter
        // 叠加的, 它们的抗锯齿中间调不受这里影响。
        const int w = qimg.width();
        const int h = qimg.height();
        const int stride = qimg.bytesPerLine();
        uchar *bits = qimg.bits();
        for (int y = 0; y < h; ++y) {
            uchar *r = bits + static_cast<std::size_t>(y) * stride;
            for (int x = 0; x < w; ++x) r[x] = (r[x] < threshold) ? 0 : 255;
        }
    }
    return qimg;
}

void paintPageNumber(QPainter &p, const QRectF &pageRect, int page, int mode,
                     int dpi, const PageGeomU &g, const QFont &baseFont)
{
    if (mode == 0) return;
    QFont f = baseFont;
    f.setPixelSize(qMax(8, qRound(dpi * 10.5 / 72.0)));
    p.setFont(f);
    p.setPen(Qt::black);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    const QString num = QString::number(page);
    if (mode & 1) {
        const QRectF r(pageRect.x(), pageRect.y(),
                       pageRect.width() * (g.w - g.mr) / (qreal)g.w,
                       pageRect.height() * g.mt / (qreal)g.h);
        p.drawText(r, Qt::AlignRight | Qt::AlignVCenter, num);
    }
    if (mode & 2) {
        const QRectF r(pageRect.x(),
                       pageRect.y() + pageRect.height() * (g.h - g.mb) / (qreal)g.h,
                       pageRect.width(), pageRect.height() * g.mb / (qreal)g.h);
        p.drawText(r, Qt::AlignHCenter | Qt::AlignVCenter, num);
    }
}

QByteArray injectSvgPageNumber(const QByteArray &flat, int page, int mode, const PageGeomU &g)
{
    if (mode == 0) return flat;
    QString s = QString::fromUtf8(flat);
    const int idx = s.lastIndexOf(QStringLiteral("</svg>"));
    if (idx < 0) return flat;
    const QString num = QString::number(page);
    QString add;
    if (mode & 1)
        add += QStringLiteral("<text x=\"%1\" y=\"%2\" text-anchor=\"end\" font-size=\"37\" "
                              "font-family=\"sans-serif\" fill=\"black\">%3</text>")
                   .arg(g.w - g.mr).arg(g.mt / 2 + 13).arg(num);
    if (mode & 2)
        add += QStringLiteral("<text x=\"%1\" y=\"%2\" text-anchor=\"middle\" font-size=\"37\" "
                              "font-family=\"sans-serif\" fill=\"black\">%3</text>")
                   .arg(g.w / 2).arg(g.h - g.mb / 2 + 13).arg(num);
    s.insert(idx, add);
    return s.toUtf8();
}

// ---- 单页最终位图 (jpg / png / pdf 共用) ----
//
// 光栅化 -> 页码, 三种输出走同一条路径, 保证画面逐像素一致。
// 返回空 QImage 表示失败, 原因写入 err。
static QImage composePageImage(const RenderJob &job, QString *err)
{
    std::string e;
    QImage img = renderFlatSvg(job.flat, job.dpi, job.threshold, job.mono, &e);
    if (img.isNull()) {
        if (err) *err = QString::fromStdString(e);
        return img;
    }
    if (job.pageNum) {
        QPainter p(&img);
        paintPageNumber(p, QRectF(img.rect()), job.page, job.pageNum,
                        job.dpi, job.geom, job.baseFont);
        p.end();
    }
    return img;
}

// ---- 单页渲染 (jpg / png / svg) ----
// 使用 QtSvg 光栅化 SVG, 线程安全(每页独立 QSvgRenderer / QImage;
// 光栅 paint engine 的全局初始化已在主线程的 svgPrepare 里预热完成)。
RenderOut renderOnePage(const RenderJob &job)
{
    RenderOut o;
    o.page = job.page;
    o.stem = job.stem;

    auto fail = [&](const QString &m) {
        if (!o.err.isEmpty()) o.err += QLatin1String("; ");
        o.err += m;
        o.ok = false;
    };

    QImage img;
    if (job.wantJpg || job.wantPng) {
        QString err;
        img = composePageImage(job, &err);
        if (img.isNull()) { o.ok = false; o.err = err; return o; }
        o.width = img.width();
        o.height = img.height();
    }

    if (job.wantSvg) {
        QByteArray svgOut = job.flat;
        if (job.pageNum) svgOut = injectSvgPageNumber(svgOut, job.page, job.pageNum, job.geom);
        o.svgPath = QDir(job.outDir).filePath(job.stem + ".svg");
        QFile sf(o.svgPath);
        if (sf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            sf.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
            sf.write(svgOut);
            sf.close();
            o.svgSize = QFile(o.svgPath).size();
        }
        else fail(TR(ERR_SVG_WRITE));
    }
    if (job.wantJpg) {
        o.jpgPath = QDir(job.outDir).filePath(job.stem + ".jpg");
        if (img.save(o.jpgPath, "JPG", job.quality)) o.jpgSize = QFile(o.jpgPath).size();
        else fail(TR(ERR_JPG_WRITE));
    }
    if (job.wantPng) {
        o.pngPath = QDir(job.outDir).filePath(job.stem + ".png");
        if (img.convertToFormat(QImage::Format_Mono).save(o.pngPath, "PNG")) o.pngSize = QFile(o.pngPath).size();
        else fail(TR(ERR_PNG_WRITE));
    }
    return o;
}

// ---- 位图 PDF 输出 ----
//
// 用 QPdfWriter 把每页位图 1:1 内嵌为 PDF 图像对象:
//   * setResolution(dpi) + 页面尺寸 = 像素数/dpi  => 不做任何缩放,
//     PDF 里位图的实际 DPI 恰好等于 --dpi, 画质与 JPG 一致。
//   * 二值化模式下位图仍为 8bpp 灰度(页码的抗锯齿会引入中间调),
//     与 JPG 输出用同一张图, 不再做 1bpp 转换以免额外阈值失真。
//
// 逐页 compose -> drawImage -> 释放, 不同时持有全部页位图, 控制内存峰值。
bool renderPdfFile(const QList<RenderJob> &jobs, const QString &pdfPath, QString *err,
                   const std::function<void(int page, int done)> &progress)
{
    auto failAll = [&](const QString &m) {
        if (err) {
            if (!err->isEmpty()) err->append(QLatin1String("; "));
            err->append(m);
        }
        return false;
    };

    if (jobs.isEmpty()) return failAll(TR(ERR_NO_VALID_PAGES));

    const int dpi = qMax(1, jobs.first().dpi);

    // 首页先渲染: 用它的像素尺寸定下页面物理尺寸(同一份谱子各页尺寸一致)
    QString firstErr;
    QImage firstImg = composePageImage(jobs.first(), &firstErr);
    if (firstImg.isNull())
        return failAll(TR(ERR_PDF_PAGE).arg(jobs.first().page).arg(firstErr));

    QPdfWriter writer(pdfPath);
    writer.setCreator(QStringLiteral("mxl2jpg"));
    writer.setResolution(dpi);
    // 页面 = 位图物理尺寸, 使 drawImage 恰好 1:1
    const QSizeF pageMm(firstImg.width() * 25.4 / dpi, firstImg.height() * 25.4 / dpi);
    writer.setPageSize(QPageSize(pageMm, QPageSize::Millimeter));
    writer.setPageMargins(QMarginsF(0, 0, 0, 0), QPageLayout::Millimeter);

    QPainter p(&writer);
    if (!p.isActive())
        return failAll(TR(ERR_PDF_CANNOT_WRITE) + pdfPath);

    // setResolution(dpi) 后 width()/height() 即像素数, 与位图尺寸一致 => 无缩放
    const QRectF full(0, 0, writer.width(), writer.height());

    int done = 0;
    QString partial;

    p.drawImage(full, firstImg);
    ++done;
    if (progress) progress(jobs.first().page, done);

    for (int i = 1; i < jobs.size(); ++i) {
        QString e;
        QImage img = composePageImage(jobs.at(i), &e);
        if (img.isNull()) {
            const QString m = TR(ERR_PDF_PAGE).arg(jobs.at(i).page).arg(e);
            if (partial.isEmpty()) partial = m;
            else partial += QLatin1String("; ") + m;
            continue;
        }
        if (!writer.newPage()) {
            const QString m = TR(ERR_PDF_NEWPAGE).arg(jobs.at(i).page);
            if (partial.isEmpty()) partial = m;
            else partial += QLatin1String("; ") + m;
            continue;
        }
        p.drawImage(full, img);
        ++done;
        if (progress) progress(jobs.at(i).page, done);
    }
    p.end();

    if (done == 0) {
        QFile::remove(pdfPath);
        return failAll(partial.isEmpty() ? TR(ERR_NO_VALID_PAGES) : partial);
    }
    if (!partial.isEmpty()) failAll(partial);  // 部分页失败: 仍算成功, 但把详情带回去
    return true;
}
