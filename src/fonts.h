#pragma once

#include <QString>

// 资源根目录(见 fonts.cpp resourceRoots): exe 所在目录; macOS 另加解析 symlink 后的
// 真身目录与 pkg 固定安装位置 /usr/local/lib/mxl2jpg(入口 /usr/local/bin/mxl2jpg 是 symlink)。

// 定位结果: path 为解析出的字体文件绝对路径(空=未找到); userSpecified 表示该路径来自
// 用户显式配置(conf 的 music-font/text-font, 或环境变量 MXL2JPG_TEXT_FONT), 而非随包默认。
// 用于区分"用户指定的文件不是字体"与"随包字体缺失/损坏"两种不同的警告口径。
struct LocatedFont {
    QString path;
    bool userSpecified = false;
};

// 定位乐谱字体(otf + 同目录 .json SMuFL 元数据)。查找顺序:
//   conf/mxl2jpg.conf 的 music-font 指定(需存在且带元数据) -> 各资源根/fonts/ 自带 Bravura
//   -> .app Resources(历史) -> 向上一/两级目录(源码根); 找不到则返回空串。
LocatedFont locateMusicFont(const QString &explicitPath = QString());

// 定位中文文本字体(Noto Sans CJK SC)。查找顺序:
//   conf/mxl2jpg.conf 的 text-font 指定 -> 环境变量 MXL2JPG_TEXT_FONT
//   -> 各资源根/fonts/ -> macOS 开发布局(mxl2jpg/build/fonts)。
//   不回退系统字体; 找不到返回空串(调用方报错退出)。
LocatedFont locateTextFont(const QString &explicitPath);

// 定位 Verovio 运行资源目录(包含 fonts/Leipzig.woff2 等)。
// 查找顺序: 环境变量 VEROVIO_DATA -> 各资源根/data -> .app Resources(历史)
//   -> verovio/data、resources/verovio/data -> macOS 开发布局(源码树 data)。
QString locateVerovioData();