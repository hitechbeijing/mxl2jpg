#pragma once

#include <QString>

// 规范化 MusicXML 第 1 页 credit(页眉), 绕过 Verovio 导入器的三个坑:
//  1) credit-words 文本首尾空白(含换行)会被 Verovio 渲染成缺字形豆腐块 -> 去除;
//  2) 同一 <credit> 内多行署名(作词/作曲)的后续 credit-words 常缺 default-y,
//     Verovio 会把 default-y=0 判为页脚(pgFoot)而"弄丢" -> 拆成独立 credit 并合成行位(下行 45 tenths);
//  3) Verovio 的 pgHead 按文档顺序堆叠、忽略 default-y -> 按源 default-y 降序重排还原视觉顺序。
void normalizeCredits(QString &xml);

// 首行左侧音轨名/缩进: Verovio 按标签宽度决定首行缩进(原生排版), 但会跳过
// print-object="no" 的 part-name(iomusxmlinput), 且标签只画在全谱首行。
// 通用规则(适用所有 MusicXML):
//  - 源文件有音轨名(part-name/part-name-display 非空): 去掉 print-object="no",
//    让 Verovio 在首行左侧画出音轨名并产生对应缩进;
//  - 源文件无音轨名: 给 part-name 写入两个全角空格(U+3000, 不可见、不属 XML 空白不会被裁剪),
//    借 Verovio 原生机制产生约 2 字符的首行缩进。
void ensurePartLabels(QString &xml);