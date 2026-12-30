#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>
#include <QtGlobal>

#include <string>

namespace mxl {

// ---- QtSvg 光栅化后端 ------------------------------------------------------
//
// 历史: ImageMagick(~38MB 部署) -> librsvg+cairo(18 个 DLL ~11MB) -> QtSvg。
// QtSvg 只有一个 Qt6Svg.dll(~0.6MB), 且 Qt6Core/Gui 本来就在包里, 净省 ~10MB。
//
// 兼容性前提(由上游管线保证, 见 svgutil.cpp):
//   * Verovio 开了 svgTextAsPaths: 所有文字(含中文歌词)都是 <defs> 字形路径
//     + <use> 引用, 没有 <text> 元素 => 不依赖 QtSvg 的字体/CSS 能力。
//   * QtSvg 实现的是 SVG Tiny 1.2, CSS 选择器支持极弱(rsvg 2.40 同样不支持
//     CSS3)。Verovio 靠 CSS 给的 stroke:currentColor / visibility:hidden
//     已由 flattenNestedSvg() 内联成属性; 嵌套 <svg> 已展平(QtSvg 会跳过)。
//   * 剩下的 CSS(font-weight/font-style 按 class 分组)只作用于 <text>,
//     而文档里没有 <text>, 故无实际影响。

// 自检 + 预热: 在主线程先完整走一遍渲染链路(光栅 paint engine 的字体/
// 绘图全局初始化), 之后 QtConcurrent 并行光栅化才稳妥。
// 成功返回 true; 失败返回 false 并把原因写进 err。
bool svgPrepare(std::string *err);

// 把 SVG 文档光栅化为 8bit 灰度位图(白底, 不二值化, 不做页码)。
//
// 输出像素尺寸 = viewBox 单位 * dpi / 254。
//
// Verovio 的页面尺寸内部以 0.1mm 为单位(viewBox "0 0 2100 2970" 就是 A4),
// 但它在 SVG 里把这串数值原样标成了 "px"(只有开 mmOutput 才会标 mm)。
// 这里按真实物理尺寸换算, --dpi 300 就是真正的 300 dpi(A4 -> 2480x3508 px)。
//
// 线程安全: 每次调用独立 QSvgRenderer + QImage, 无共享状态。
// 失败返回空 QImage, 原因写进 err。
QImage svgRasterize(const QByteArray &svg, int dpi, std::string *err);

// 同上, 但把二值化融合进灰度转换那一趟(缓存优先, 见 svgraster.cpp):
// 灰度中间值只存在于寄存器/L1, 不写回 DRAM 再读回, 省一整趟全图扫描。
// 语义与 svgRasterize + 逐像素 (g < threshold ? 0 : 255) 逐位一致。
// threshold 有效范围 0~255(调用方已校验; 此处仍夹取兜底)。
QImage svgRasterizeMono(const QByteArray &svg, int dpi, int threshold, std::string *err);

// 单页在指定 dpi 下光栅化的峰值内存估算(字节)。
// 用于给并行光栅化限流: ARGB32 中间位图 4 字节/像素必须驻留内存,
// 600dpi 的 A4 单页就接近 1 GB, 不限制并发度会直接 OOM。
qint64 svgEstimatePageBytes(int viewBoxW, int viewBoxH, int dpi);

// 后端描述, 用于日志, 例如 "QtSvg (Qt 6.12.1)"。
QString svgBackendInfo();

} // namespace mxl