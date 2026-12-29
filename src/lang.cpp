#include "lang.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLibrary>
#include <QMutex>
#include <QMutexLocker>

#include <cstring>

#include "appconf.h"

#ifdef MXL_LANG_DEBUG
#include <cstdio>
#define LANG_DBG(...) std::fprintf(stderr, "[lang] " __VA_ARGS__)
#else
#define LANG_DBG(...) ((void)0)
#endif

#include "lang/keys.h"
#include "lang/lang_abi.h"
#include "lang_builtin.h"

namespace {

// 内置兜底表(简体中文)的键索引; 表很小, 线性查找足够
const char *builtinText(const char *key)
{
    for (const MxlLangEntry *e = s_builtinLangTable; e->key; ++e)
        if (std::strcmp(e->key, key) == 0) return e->text;
    return key; // 未知键: 返回键名, 便于发现漏配
}

struct LangState {
    const MxlLangEntry *table = nullptr; // 外部语言库的表(校验通过才用)
    QLibrary *lib = nullptr;             // 保持加载, 进程生命周期内不卸载
    bool tried = false;
};

LangState &state()
{
    static LangState s;
    static QMutex mutex;
    QMutexLocker locker(&mutex);
    if (!s.tried) {
        s.tried = true;
        // 语言选择: 安装目录 conf/mxl2jpg.conf 的 language (无用户配置时 auto 按系统区域)。
        // 三种语言库一次全部编出, 随包在 exe 旁 lang/ 下, 按配置加载对应一个。
        const QString id = appconf::get().language; // zh_CN / zh_TW / en_US
#ifdef Q_OS_MACOS
        const QString base = QStringLiteral("libmxl2jpg_lang_%1.dylib").arg(id);
        const QString legacyBase = QStringLiteral("libmxl2jpg_lang.dylib");
#elif defined(Q_OS_WIN)
        const QString base = QStringLiteral("mxl2jpg_lang_%1.dll").arg(id);
        const QString legacyBase = QStringLiteral("mxl2jpg_lang.dll");
#else
        const QString base = QStringLiteral("libmxl2jpg_lang_%1.so").arg(id);
        const QString legacyBase = QStringLiteral("libmxl2jpg_lang.so");
#endif
        // exe 真实所在目录(经 symlink 也能定位; 构造 QCoreApplication 前可用)
        const QString appDir = appconf::appDir();
        // 候选顺序: exe 旁 lang/ > 工作目录 lang/(开发期) >
        //   旧布局兼容: lang/<id>/同名库(旧 Docker 镜像) > exe 旁单文件(旧安装包)
        QStringList candidates;
        if (!appDir.isEmpty()) {
            candidates << appDir + "/lang/" + base
                       << appDir + "/lang/" + id + "/" + legacyBase
                       << appDir + "/" + legacyBase;
        }
        candidates << QStringLiteral("lang/") + base
                   << legacyBase;
        for (const QString &path : candidates) {
            auto *lib = new QLibrary(path);
            if (!lib->load()) {
                LANG_DBG("load failed: %s (%s)\n", qPrintable(path), qPrintable(lib->errorString()));
                delete lib; continue;
            }
            auto abiFn = reinterpret_cast<MxlLangAbiFn>(lib->resolve("mxlLangAbiVersion"));
            auto tblFn = reinterpret_cast<MxlLangTableFn>(lib->resolve("mxlLangTable"));
            LANG_DBG("loaded %s abiFn=%p tblFn=%p\n", qPrintable(path), (void *)abiFn, (void *)tblFn);
            if (!abiFn || !tblFn || abiFn() != MXL_LANG_ABI_VERSION) {
                LANG_DBG("abi mismatch\n");
                lib->unload(); delete lib; continue;
            }
            const MxlLangEntry *t = tblFn();
            // 校验: 键数与顺序必须和内置表完全一致, 且无空文案
            bool ok = t != nullptr;
            if (ok) {
                const int n = int(sizeof(s_builtinLangKeys) / sizeof(s_builtinLangKeys[0]));
                for (int i = 0; i < n && ok; ++i)
                    ok = t[i].key && std::strcmp(t[i].key, s_builtinLangKeys[i]) == 0 && t[i].text;
                if (ok) ok = (t[n].key == nullptr && t[n].text == nullptr);
            }
            if (!ok) { LANG_DBG("table validation failed\n"); lib->unload(); delete lib; continue; }
            LANG_DBG("using external table\n");
            s.lib = lib;
            s.table = t;
            break;
        }
    }
    return s;
}

} // namespace

namespace lang {

const char *text(const char *key)
{
    const LangState &s = state();
    if (s.table) {
        for (const MxlLangEntry *e = s.table; e->key; ++e)
            if (std::strcmp(e->key, key) == 0) return e->text;
    }
    return builtinText(key);
}

} // namespace lang
