// mxl2jpg 语言动态库 —— 每种语言各编一次: -DMXL_LANG_ZH_CN / -DMXL_LANG_ZH_TW / -DMXL_LANG_EN_US / -DMXL_LANG_EN_UK
//
// 三个语言头是同名键的宏定义, 不能同编译单元包含, 故本文件按语言各编一个 OBJECT
// 库, 表函数名按语言区分(mxlLangTable_<id>, 库内内部符号, 不对外导出);
// lang_all.cpp 汇总三个表, 统一导出 ABI 两符号, 链成单个动态库:
//   mxl2jpg_lang.dll / libmxl2jpg_lang.dylib / libmxl2jpg_lang.so
// 随包部署到安装目录 lang/; 换语言 = 改 conf/mxl2jpg.conf 的 language(或环境变量
// MXL2JPG_LANGUAGE), 无需替换文件/重编主程序。
//
// 本文件不依赖 Qt: 纯 C ABI 静态 UTF-8 键值表, 与主程序零运行库耦合。
#include "lang/lang_abi.h"
#include "lang/keys.h"

// 选中的语言头 (zh_CN.h / zh_TW.h / en_US.h / en_UK.h), 提供全部文案宏;
// 同时决定本编译单元的表函数名。
#if defined(MXL_LANG_ZH_TW)
#include "lang/zh_TW.h"
#define MXL_LANG_TABLE_FN mxlLangTable_zh_TW
#elif defined(MXL_LANG_EN_US)
#include "lang/en_US.h"
#define MXL_LANG_TABLE_FN mxlLangTable_en_US
#elif defined(MXL_LANG_EN_UK)
#include "lang/en_UK.h"
#define MXL_LANG_TABLE_FN mxlLangTable_en_UK
#else
#include "lang/zh_CN.h"
#define MXL_LANG_TABLE_FN mxlLangTable_zh_CN
#endif

// 键值表: 顺序由 keys.h 的 X-macro 保证, 与 exe 内置兜底表一致
#define MXL_LANG_ENTRY(key) { #key, key },
static const MxlLangEntry s_table[] = {
    MXL_LANG_KEYS(MXL_LANG_ENTRY)
    { nullptr, nullptr }
};

// 内部符号: Windows 不在 .def 里即不导出; macOS/Linux 目标整体
// -fvisibility=hidden, 只由 lang_all.cpp 露出两个 ABI 符号。
extern "C" const MxlLangEntry *MXL_LANG_TABLE_FN(void)
{
    return s_table;
}