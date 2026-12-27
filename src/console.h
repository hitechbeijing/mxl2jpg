#pragma once

#include <QString>
#include <QTextStream>

// 控制台输出流: 按控制台代码页编码, 保证 GBK(936) 与 UTF-8(65001) 控制台都不乱码
QTextStream &makeOut();

// 流式输出一行: 写入后立即 flush, 不等程序结束才可见。
// 线程安全(内部互斥): 并行光栅化的工作线程可直接调用, 每页完成即打印。
void outLine(const QString &message);

// 写日志到 exe 旁的 mxl2jpg.log (追加; 任何失败都静默忽略)
// 用纯 Win32 API, 保证在异常/崩溃路径下也能安全调用
void appendLog(const QString &message);