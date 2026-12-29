#pragma once

#include <QString>

// 语言文案加载: 启动时从可执行文件旁 lang/ 动态加载单个语言库(含三种语言):
//   Windows: lang/mxl2jpg_lang.dll  macOS: lang/libmxl2jpg_lang.dylib
//   Linux: lang/libmxl2jpg_lang.so
// 按安装目录 conf/mxl2jpg.conf 的 language 配置把 id 传给库取表
// (换语言=改配置文件, 无需替换文件/重编)。兼容旧布局(exe 旁单文件)。
// 加载失败/ABI 不符/缺键时逐键回退内置简体中文(lang_builtin.h), 保证永不缺文案。
// 首次调用时加载一次(线程安全), 之后只读。
namespace lang {

// 取键对应的文案(UTF-8 静态字符串, 永不为空; 未知键返回键名本身便于排查)
const char *text(const char *key);

} // namespace lang

// 取文案宏: TR(ERR_NO_INPUT) -> QString(当前语言文案)
#define TR(key) QString::fromUtf8(lang::text(#key))
