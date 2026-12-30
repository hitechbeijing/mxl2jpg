#pragma once

#include <QString>
#include <string>

#include "sourcelayout.h"

namespace vrv { class Toolkit; }
struct Args;

// ---- 乐谱加载 + 预处理结果 ----
struct ScorePrep {
    bool loaded = false;
    bool detectedBreaks = false;   // 是否自动检测到显式分页标记
    SourceLayout srcLayout;        // 源文件版式(分页结构 + 页面几何)
    bool hasText = false;          // 是否含需要文本字体的文字
    std::string textData;          // 预处理后的 UTF-8 XML
};

// 加载乐谱(.mxl 自行提取根文档并做 credit/音轨名预处理后 LoadData; .xml 直接读;
// 提取失败回退 Verovio LoadFile 兜底), 并解析源版面/分页标记/是否含文字。
ScorePrep loadAndPrepScore(vrv::Toolkit &tk, const Args &args, const QString &inputPath);