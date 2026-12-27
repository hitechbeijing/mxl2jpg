#pragma once

#include <QString>

// 语言文案加载: 启动时从 exe 自身目录动态加载语言库(换语言=替换该文件):
//   Windows: mxl2jpg_lang.dll  macOS: libmxl2jpg_lang.dylib  Linux: libmxl2jpg_lang.so
// 加载失败/ABI 不符/缺键时逐键回退内置简体中文(lang_builtin.h), 保证永不缺文案。
// 首次调用时加载一次(线程安全), 之后只读。
namespace lang {

// 取键对应的文案(UTF-8 静态字符串, 永不为空; 未知键返回键名本身便于排查)
const char *text(const char *key);

} // namespace lang

// 取文案宏: TR(ERR_NO_INPUT) -> QString(当前语言文案)
#define TR(key) QString::fromUtf8(lang::text(#key))
