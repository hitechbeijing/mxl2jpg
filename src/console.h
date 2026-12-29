#pragma once

#include <QString>
#include <QTextStream>

// 控制台输出流: 按控制台代码页编码, 保证 GBK(936) 与 UTF-8(65001) 控制台都不乱码
QTextStream &makeOut();
QTextStream &makeErr();

// 流式输出一行(标准输出): 写入后立即 flush, 不等程序结束才可见。
// 线程安全(内部互斥): 并行光栅化的工作线程可直接调用, 每页完成即打印。
void outLine(const QString &message);

// 流式输出一行(标准错误): 诊断信息([错误]/[警告]/参数错误后的帮助)统一走 stderr,
// 便于脚本用 > 重定向把正常产物路径与告警分开(退出码本身已区分业务错误/参数错误)。
void errLine(const QString &message);

// 写日志到 exe 旁的 mxl2jpg.log (追加; 任何失败都静默忽略)
// 用纯 Win32 API, 保证在异常/崩溃路径下也能安全调用
void appendLog(const QString &message);