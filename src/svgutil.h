#pragma once

#include <QByteArray>

// QtSvg 只支持 SVG Tiny 1.2, 不支持嵌套 <svg> 元素; 而 Verovio 会把整页内容包在
// <svg class="definition-scale" viewBox="0 0 W*10 H*10"> 里, 导致 QtSvg 跳过全部内容(空白图)。
// 这里把嵌套 <svg> 等价替换为 <g transform="scale(sx,sy)">, 闭合标签换成 </g>。
QByteArray flattenNestedSvg(const QByteArray &in);

// Verovio 的 SVG viewBox 随排版 scale 等比缩小(viewBox = 物理页面0.1mm × scale/100)。
// 这里把根 viewBox 还原为物理 0.1mm 并给全部内容套一层 scale(100/scale),
// 使下游(墨迹探测/行槽重排/光栅化/页码叠加)统一按 0.1mm 物理单位工作。
// scalePct=100 时原样返回。
QByteArray normalizeSvgUnits(const QByteArray &in, int scalePct);

// 便捷组合: 展平嵌套 <svg> 并把单位归一化为物理 0.1mm(scale = 排版缩放百分比)。
QByteArray flatSvg(const QByteArray &raw, int scalePct);