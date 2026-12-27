#pragma once

#include <QString>

#include "cli.h"

// 转换单个输入文件(可能多页)。返回 0=成功, 非 0=失败(会打印错误/进度到控制台与日志)。
int convertOne(const QString &inputPath, const Args &args);