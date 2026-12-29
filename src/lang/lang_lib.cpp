// mxl2jpg 语言动态库 —— 编译期三选一: -DMXL_LANG_ZH_CN / -DMXL_LANG_ZH_TW / -DMXL_LANG_EN_US
//
// 每种语言一个独立动态库(见 lang_abi.h), 三种一次全部编出, 输出:
//   mxl2jpg_lang_<id>.dll / libmxl2jpg_lang_<id>.dylib / libmxl2jpg_lang_<id>.so
// 随包部署到安装目录 lang/; 换语言 = 改 conf/mxl2jpg.conf 的 language(或环境变量
// MXL2JPG_LANGUAGE), 无需替换文件/重编主程序。
//
// 本文件不依赖 Qt: 纯 C ABI 导出静态 UTF-8 键值表, 与主程序零运行库耦合。
#include "lang/lang_abi.h"
#include "lang/keys.h"

// 选中的语言头 (zh_CN.h / zh_TW.h / en_US.h), 提供全部文案宏
#if defined(MXL_LANG_ZH_TW)
#include "lang/zh_TW.h"
#elif defined(MXL_LANG_EN_US)
#include "lang/en_US.h"
#else
#include "lang/zh_CN.h"
#endif

// 键值表: 顺序由 keys.h 的 X-macro 保证, 与 exe 内置兜底表一致
#define MXL_LANG_ENTRY(key) { #key, key },
static const MxlLangEntry s_table[] = {
    MXL_LANG_KEYS(MXL_LANG_ENTRY)
    { nullptr, nullptr }
};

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

extern "C" MXL_LANG_EXPORT const MxlLangEntry *mxlLangTable(void)
{
    return s_table;
}
