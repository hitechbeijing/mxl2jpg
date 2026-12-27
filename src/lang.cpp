#include "lang.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLibrary>
#include <QMutex>
#include <QMutexLocker>

#include <cstring>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h> // _NSGetExecutablePath
#endif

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
        // exe 真实所在目录(经 symlink 调用时也能定位: macOS 读 _NSGetExecutablePath,
        // Linux 读 /proc/self/exe, Windows 读模块路径)。构造 QCoreApplication 前可用。
        QString base;
#ifdef Q_OS_MACOS
        base = "libmxl2jpg_lang.dylib";
#elif defined(Q_OS_WIN)
        base = "mxl2jpg_lang.dll";
#else
        base = "libmxl2jpg_lang.so";
#endif
        // 定位 exe 真实所在目录。注意: 不能用 QCoreApplication::applicationDirPath() ——
        // --help/--version 路径在构造 QCoreApplication 之前就取文案, 那时它返回空,
        // 且首次调用会缓存空值。这里直接取模块路径, 任何时刻都可靠。
        QString appDir;
#ifdef _WIN32
        wchar_t mod[MAX_PATH];
        const DWORD n = ::GetModuleFileNameW(nullptr, mod, MAX_PATH);
        if (n > 0 && n < MAX_PATH) appDir = QFileInfo(QString::fromWCharArray(mod)).absolutePath();
#elif defined(__APPLE__)
        char mod[4096];
        uint32_t sz = sizeof(mod);
        if (_NSGetExecutablePath(mod, &sz) == 0) appDir = QFileInfo(QString::fromUtf8(mod)).absolutePath();
#else
        appDir = QFileInfo(QStringLiteral("/proc/self/exe")).absolutePath(); // Linux: 解析符号链接
#endif
        // 优先 exe 旁; 其次工作目录(开发期便利)
        QStringList candidates;
        if (!appDir.isEmpty()) candidates << appDir + "/" + base;
        candidates << base;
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
