#pragma once

#include <string>

#include "render.h"          // PageGeomU
#include "sourcelayout.h"

namespace vrv { class Toolkit; }
struct Args;
namespace appconf { struct Conf; }

// ---- 版面自适应结果 ----
struct LayoutResult {
    int pageW = 0, pageH = 0;      // 最终生效页面(0.1mm)
    int startW = 0, startH = 0;    // 初始页面(输出"版面扩展"提示用)
    int layoutScale = 100;
    bool noneBreaks = false;
    bool forceSinglePage = false;
    PageGeomU geom;
};

// 版面自适应: 按内容在标准规格表(A6~A0, 含横版)内选能容纳的最小规格, 放不下则
// 扩版/缩排版; 固定版面(--paper/--page-*)或到 A0 后缩排版直到放得下; 结尾做裁切检查。
// 返回 0 = 成功(结果写入 out); 非 0 = 致命(缩排低于阈值被拒, 已报错), 调用方应直接失败。
int adaptLayout(vrv::Toolkit &tk, const Args &args, const appconf::Conf &conf,
                const SourceLayout &srcLayout, const std::string &textData,
                bool detectedBreaks, LayoutResult &out);