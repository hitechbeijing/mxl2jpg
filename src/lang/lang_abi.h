#pragma once

// ============================================================================
// mxl2jpg 语言动态库 ABI (exe 与 lang 库之间的唯一契约)
//
// 每种语言编译成一个独立的动态库, 输出文件名统一为:
//   Windows: mxl2jpg_lang.dll   macOS: libmxl2jpg_lang.dylib   Linux: libmxl2jpg_lang.so
// 程序启动时从自身目录动态加载它; 换语言 = 用另一种语言编出的同名文件替换,
// 不需要重新编译/重新打包主程序。
//
// ABI 刻意做成纯 C (不跨库传 QString/std::string, 避免运行库/Qt 版本耦合):
//   * 字符串一律 UTF-8, 返回库内静态常量, 永不为 NULL;
//   * 键表 key 顺序必须与 lang/keys.h 完全一致 (生成脚本保证);
//   * 表以 {NULL, NULL} 结尾, 表长 = MXL_LANG_KEY_COUNT + 1;
//   * ABI 版本不匹配 / 键数不符 / 缺键时, 主程序回退内置简体中文。
// ============================================================================

#define MXL_LANG_ABI_VERSION 1
#define MXL_LANG_FILENAME "mxl2jpg_lang"   // 不含平台前后缀

#ifdef __cplusplus
extern "C" {
#endif

// 一条文案: 键名 + UTF-8 文本
typedef struct MxlLangEntry {
    const char *key;
    const char *text;
} MxlLangEntry;

// 语言库必须导出的两个符号 (Windows 用 .def 文件导出, 名字无修饰):
//   int mxlLangAbiVersion(void);            返回 MXL_LANG_ABI_VERSION
//   const MxlLangEntry *mxlLangTable(void); 返回静态键值表(以 {NULL,NULL} 结尾)

typedef int (*MxlLangAbiFn)(void);
typedef const MxlLangEntry *(*MxlLangTableFn)(void);

#ifdef __cplusplus
}
#endif
