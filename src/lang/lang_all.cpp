// mxl2jpg 语言动态库 —— 汇总导出层: 三种语言同库, 运行时按 id 选表。
//
// lang_lib.cpp 按语言各编一次, 产出内部表函数 mxlLangTable_<id>;
// 本文件把它们汇总, 只导出 ABI 两符号(见 lang_abi.h / lang.def):
//   mxlLangAbiVersion()  ABI 版本
//   mxlLangTable(id)     按语言 id 返回对应静态键值表, 未知/NULL 回退 zh_CN
//
// 不依赖 Qt: 纯 C ABI, 与主程序零运行库耦合。
#include "lang/lang_abi.h"

#include <cstring>

// 三个 OBJECT 库(lang_lib.cpp 按语言各编一次)提供的内部表函数
extern "C" const MxlLangEntry *mxlLangTable_zh_CN(void);
extern "C" const MxlLangEntry *mxlLangTable_zh_TW(void);
extern "C" const MxlLangEntry *mxlLangTable_en_US(void);
extern "C" const MxlLangEntry *mxlLangTable_en_UK(void);

// 显式导出: Windows 走 lang.def(名字无修饰); macOS/Linux 用 visibility default
// (目标整体 -fvisibility=hidden, 只露这两个 ABI 符号)
#if defined(_WIN32)
#define MXL_LANG_EXPORT
#else
#define MXL_LANG_EXPORT __attribute__((visibility("default")))
#endif

extern "C" MXL_LANG_EXPORT int mxlLangAbiVersion(void)
{
    return MXL_LANG_ABI_VERSION;
}

extern "C" MXL_LANG_EXPORT const MxlLangEntry *mxlLangTable(const char *lang_id)
{
    if (lang_id) {
        if (std::strcmp(lang_id, "zh_TW") == 0) return mxlLangTable_zh_TW();
        if (std::strcmp(lang_id, "en_US") == 0) return mxlLangTable_en_US();
        if (std::strcmp(lang_id, "en_UK") == 0) return mxlLangTable_en_UK();
    }
    return mxlLangTable_zh_CN();
}