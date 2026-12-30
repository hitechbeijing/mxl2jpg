#include "svgraster.h"

#include "config.h"
#include "simd.h"

#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QSvgRenderer>

#include <cmath>
#include <cstddef>

namespace mxl {
namespace {

QMutex g_mutex;
bool g_tried = false;
bool g_ready = false;
std::string g_err;

// 真正的渲染实现。每次调用独立的 QSvgRenderer/QImage/QPainter, 无共享状态,
// 可在 QtConcurrent 线程池里并行调用。
// monoThreshold < 0: 只转灰度; >= 0: 灰度+二值化融合成一趟(见下方注释)。
QImage rasterizeImpl(const QByteArray &svg, int dpi, int monoThreshold, std::string *err)
{
    auto fail = [&](const QString &m) -> QImage {
        if (err) *err = m.toStdString();
        return QImage();
    };

    if (svg.isEmpty()) return fail(TR(ERR_SVG_EMPTY));

    const int d = qBound(1, dpi, 4800);

    QSvgRenderer renderer(svg);
    if (!renderer.isValid()) return fail(TR(ERR_SVG_PARSE));

    // 自然尺寸优先取 viewBox: Verovio 根元素只有 viewBox 没有 width/height。
    // 不依赖 defaultSize() 的缺省行为, 与旧后端一样自己定尺寸。
    QRectF vb = renderer.viewBoxF();
    double natW = vb.width(), natH = vb.height();
    if (natW <= 0 || natH <= 0) {
        const QSize ds = renderer.defaultSize();
        natW = ds.width();
        natH = ds.height();
    }
    if (natW <= 0 || natH <= 0)
        return fail(TR(ERR_SVG_NO_SIZE));

    // 目标像素 = viewBox 单位 * dpi / 254
    //
    // 为什么是 254 而不是 96:
    //   Verovio 的页面尺寸内部以 0.1mm 为单位(GetWidth() 返回 2100 = 210mm),
    //   但 SvgDeviceContext::Commit() 默认把这串 0.1mm 数值原样标成 "px"。
    //   viewBox "0 0 2100 2970" 物理上就是 A4(210x297mm), 单位标错了而已。
    //   1 viewBox 单位 = 0.1mm = 0.1/25.4 inch  =>  px = 单位 * dpi / 254。
    const double k = d / 254.0;
    const int outW = qMax(1, static_cast<int>(std::llround(natW * k)));
    const int outH = qMax(1, static_cast<int>(std::llround(natH * k)));

    // 白底: Verovio 的 SVG 不画背景, 位图初始为全透明。
    QImage canvas(outW, outH, QImage::Format_ARGB32_Premultiplied);
    if (canvas.isNull())
        return fail(TR(ERR_BITMAP_ALLOC)
                        .arg(outW)
                        .arg(outH)
                        .arg(static_cast<qint64>(outW) * outH * 4 / (1024 * 1024)));
    canvas.fill(Qt::white);

    {
        QPainter p(&canvas);
        if (!p.isActive()) return fail(TR(ERR_PAINTER_INIT));
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);
        // render() 把 viewBox 等比缩放到目标矩形; 目标与 viewBox 同比例, 无留白。
        renderer.render(&p, QRectF(0, 0, outW, outH));
    }

    // 转 8bit 灰度。权重与旧 cairo 后端一致(77/150/29 >>8), 保证二值化阈值
    // 的语义不变。白底合成后 alpha 恒为 255, 预乘分量即原色。
    //
    // 缓存优先(SRAM-first): 逐行流式处理 —— ARGB 行读入 L1/L2, 加权灰度在
    // 寄存器里算完, mono 时立即阈值化, 只把最终 1B/px 写回 DRAM。灰度中间值
    // 全程不落内存, 相比"先全图转灰度、再全图二值化"省掉一整趟读+写
    // (每像素 2B 的 DRAM 往返), 且两条路径的权重/阈值语义逐位一致。
    // 每个字节只碰一次, 这已是该格式转换的 DRAM 流量下限(读4B+写1B)。
    QImage out(outW, outH, QImage::Format_Grayscale8);
    if (out.isNull()) return fail(TR(ERR_GRAY_ALLOC).arg(outW).arg(outH));
    // 行核指针: init() 已在主线程选定(scalar/avx2/avx512), 此处只读解引用,
    // 并行光栅化各线程共享同一指针, 无锁无竞态。monoThreshold<0 只转灰度,
    // >=0 融合二值化。各档/各变体与标量参考逐位一致(见 simd*.cpp)。
    // 大页(输出>=16MB)自动用 NT 写变体: 跳过 RFO 直写 DRAM(服务器 DDR5 友好);
    // 小页普通缓存写, 输出留 LLC 供后续编码器命中。
    const mxl::simd::RowFn row =
        mxl::simd::rowKernelFor(static_cast<qint64>(outW) * outH);
    for (int y = 0; y < outH; ++y) {
        const unsigned *s = reinterpret_cast<const unsigned *>(canvas.constScanLine(y));
        uchar *q = out.scanLine(y);
        row(s, q, outW, monoThreshold);
    }
    return out;
}

} // namespace

// ---- 对外接口 -------------------------------------------------------------

bool svgPrepare(std::string *err)
{
    QMutexLocker lk(&g_mutex);
    if (g_tried) {
        if (err) *err = g_err;
        return g_ready;
    }
    g_tried = true;

    // 自检 + 预热: 先在主线程完整走一遍解析->光栅->灰度链路, 把光栅 paint
    // engine 的全局初始化做完, 再进并行。失败时给出可读错误而不是中途崩。
    static const QByteArray probe =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" height=\"16\" viewBox=\"0 0 16 16\">"
        "<rect x=\"2\" y=\"2\" width=\"12\" height=\"12\" fill=\"black\"/></svg>";
    std::string perr;
    const QImage img = rasterizeImpl(probe, 96, -1, &perr);
    if (img.isNull()) {
        g_ready = false;
        g_err = (TR(ERR_SELFTEST) + QString::fromStdString(perr)).toStdString();
        if (err) *err = g_err;
        return false;
    }

    g_ready = true;
    g_err.clear();
    if (err) err->clear();
    return true;
}

QImage svgRasterize(const QByteArray &svg, int dpi, std::string *err)
{
    if (!svgPrepare(err)) return QImage();
    return rasterizeImpl(svg, dpi, -1, err);
}

QImage svgRasterizeMono(const QByteArray &svg, int dpi, int threshold, std::string *err)
{
    if (!svgPrepare(err)) return QImage();
    return rasterizeImpl(svg, dpi, qBound(0, threshold, 255), err);
}

qint64 svgEstimatePageBytes(int viewBoxW, int viewBoxH, int dpi)
{
    // 与 rasterizeImpl 的换算保持一致: 1 viewBox 单位 = 0.1mm
    const double k = qMax(1, dpi) / 254.0;
    const qint64 w = qMax<qint64>(1, static_cast<qint64>(std::llround(qMax(1, viewBoxW) * k)));
    const qint64 h = qMax<qint64>(1, static_cast<qint64>(std::llround(qMax(1, viewBoxH) * k)));
    // 4 B/px 的 ARGB32 中间位图 + 1 B/px 的输出灰度图 + JPEG/PNG 编码器缓冲余量
    return w * h * 6;
}

QString svgBackendInfo()
{
    return QStringLiteral("QtSvg (Qt %1)").arg(QLatin1String(QT_VERSION_STR));
}

} // namespace mxl