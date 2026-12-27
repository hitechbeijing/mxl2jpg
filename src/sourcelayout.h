#pragma once

#include <QByteArray>
#include <vector>

// ---- 源文件版式信息: 显式分页/换行结构 + 声明的页面几何(尺寸/边距) ----
// MusicXML 的 <page-layout> 以 tenths 为单位, 需按 <scaling> 换算成毫米;
// Verovio 不导入这些声明(只用自己默认的 A4 + 5mm 边距), 故在此自行解析回填。
struct SourceLayout {
    bool geoOk = false;                 // 页面几何(scaling+page-layout)解析成功
    std::vector<int> systemsPerPage;    // 每页行数(由第一声部的 new-page / new-system 推出)
    int pageCount = 0;                  // 源文件页数(第一声部有 new-page 标记时才可靠, 否则 0)
    int pageWidth = 0, pageHeight = 0;  // 0.1mm
    int marginL = 0, marginR = 0, marginT = 0, marginB = 0; // 0.1mm
};

SourceLayout parseSourceLayout(const QByteArray &utf8);