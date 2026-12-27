#pragma once

#include <QByteArray>
#include <QString>

// 从 .mxl (压缩 MusicXML, ZIP 容器) 中提取根 MusicXML 文档(原始字节, 未做编码转换)。
// 定位规则: 优先 META-INF/container.xml 声明的 rootfile full-path;
// 无容器清单时取 META-INF 之外第一个 .musicxml / .xml 条目。
// 失败(损坏/非 zip/无根文件)返回空 QByteArray, 调用方回退 Verovio 内置解包。
QByteArray mxlExtractRootXml(const QString &mxlPath);