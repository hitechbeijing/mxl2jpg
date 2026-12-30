#pragma once

#include <QByteArray>
#include <QFont>
#include <QImage>
#include <QList>
#include <QPainter>
#include <QRectF>
#include <QString>
#include <functional>
#include <string>

// 把已展平的 SVG 渲染为灰度位图(二值化由 mono/threshold 控制)
QImage renderFlatSvg(const QByteArray &flatSvg, int dpi, int threshold, bool mono, std::string *err);

// 页面几何 (0.1mm, 与 SVG viewBox 同单位)
struct PageGeomU {
    int w = 2100, h = 2970;
    int ml = 50, mr = 50, mt = 50, mb = 50;
};

// Word 式页码: 页眉 = 右上角(右边距处右对齐, 上边距带内垂直居中);
//              页脚 = 底部水平居中(下边距带内垂直居中)。mode: 1=页眉 2=页脚 3=两者。
void paintPageNumber(QPainter &p, const QRectF &pageRect, int page, int mode,
                     int dpi, const PageGeomU &g, const QFont &baseFont);

// 供 svg 输出: 以 viewBox 单位(0.1mm)注入页码文本
QByteArray injectSvgPageNumber(const QByteArray &flat, int page, int mode, const PageGeomU &g);

// ---- 并行光栅化: 单页任务与结果 ----
struct RenderJob {
    int page = 0;
    QString stem;
    QByteArray flat;          // 展平后的 SVG (文字已转 path)
    QString outDir;
    int dpi = 300;
    int threshold = 128;
    int quality = 95;
    bool mono = true;
    bool wantJpg = false;
    bool wantPng = false;
    bool wantSvg = false;
    int pageNum = 0;          // 页码: 1=页眉右上 2=页脚居中 3=两者
    PageGeomU geom;
    QFont baseFont;
    QImage watermark;          // 水印 logo (空=无水印); 只读, 跨任务共享(COW)
    int watermarkOpacity = 20; // 不透明度 0-100
    int watermarkScale = 15;   // logo 宽占页宽百分比 1-100
};

struct RenderOut {
    int page = 0;
    QString stem;
    QString svgPath, jpgPath, pngPath;
    qint64 svgSize = -1, jpgSize = -1, pngSize = -1;
    int width = 0, height = 0;
    bool ok = true;
    QString err;
};

// 在独立线程中完成单个页的 jpg / png / svg 输出。
// 光栅化走 QtSvg(见 svgraster.cpp); 每页只用自己私有的 QSvgRenderer /
// QImage / QPainter / QFile, 无共享可变状态, 线程安全。
// (光栅 paint engine 的全局初始化已由主线程的 svgPrepare 预热。)
RenderOut renderOnePage(const RenderJob &job);

// ---- 位图 PDF 输出 (多页合并为一个文件) ----
//
// 每页走与 jpg/png **完全相同**的光栅化 + 页码流程, 因此 PDF 里的
// 画面与同时生成的 JPG/PNG 逐像素一致。内嵌位图 1:1 写入(不做任何缩放),
// 页面物理尺寸 = 像素数 / dpi, 所以 PDF 里位图的实际 DPI 恰好等于 --dpi。
//
// 成功返回 true; 失败返回 false 并通过 err 给出原因(不抛异常)。
// 部分页失败但仍有页写出时返回 true, err 里附失败详情。
// progress: 可选逐页回调 (页号, 已写入页数), 每页写入 PDF 后立即调用, 供流式进度输出。
bool renderPdfFile(const QList<RenderJob> &jobs, const QString &pdfPath, QString *err,
                   const std::function<void(int page, int done)> &progress = {});