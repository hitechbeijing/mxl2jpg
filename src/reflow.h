#pragma once

#include <QByteArray>
#include <QVector>

#include "sourcelayout.h"

namespace vrv { class Toolkit; }
struct Args;

struct InkBand { int topU = 0; int bottomU = 0; }; // 页内绝对纵向位置, 0.1mm

// 整页墨迹包围盒 (0.1mm, 与 viewBox 同单位)。valid=false: 光栅化失败或空白页。
struct InkExtent {
    bool valid = false;
    int leftU = 0, topU = 0, rightU = 0, bottomU = 0;
};

// 低分辨率光栅化后扫描整页墨迹的最小/最大行列, 供版面自适应判断内容是否超出页面。
InkExtent measureInkBBox(const QByteArray &flatSvg, int probeDpi);

// 低分辨率光栅化后按行直方图切出"墨迹带"。
// 页脚细带(页码等)剔除; 若带数 = 期望行数+1 且首带在页顶区域, 则首带为页眉(标题/署名)。
QVector<InkBand> detectInkBands(const QByteArray &svg, int probeDpi, int expectedN,
                                InkBand *titleOut);

// 等高行槽重排: 给第 i 个 <g class="system"> 加 translate(0, dy), 把整行平移到目标槽顶。
// 只平移不缩放 => 行高/谱面大小不变; bands/targetTopU 为物理 0.1mm 单位;
// scalePct 为排版缩放(%): system 内层坐标是外层的 10×(scale/100) 倍。
QByteArray reflowSystems(const QByteArray &svg, const QVector<InkBand> &bands,
                         const QVector<int> &targetTopU, int scalePct = 100);

// ---- 等高行槽重排的"预探测"规划 ----
// 低分辨率光栅化测每页行乐谱的墨迹带, 算出每页独立行槽, 让每页行距一致并铺满页高
// (有标题页留页眉, 无标题页从内容顶起排, 残页不拉伸)。active=false 表示跳过重排。
struct PageProbe { QByteArray raw; QVector<InkBand> sys; InkBand title; };

struct ReflowPlan {
    bool active = false;
    QVector<PageProbe> probes;
    QVector<int> pageTopU, pageSlotH;
};

ReflowPlan planReflow(vrv::Toolkit &tk, const Args &args, bool encodedMode,
                      const SourceLayout &srcLayout, int pageCount, int layoutScale,
                      int contentTopU, int contentBottomU);