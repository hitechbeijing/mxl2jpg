#include "appconf.h"

#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QThread>

#include <cstddef>
#include <cstring>

#ifdef _WIN32
#include <windows.h>   // GetModuleFileNameW / GlobalMemoryStatusEx
#elif defined(__APPLE__)
#include <mach-o/dyld.h> // _NSGetExecutablePath
#include <sys/sysctl.h>  // sysctl / CTL_HW / HW_MEMSIZE
#endif

namespace {

// 整行注释 / 空行跳过; 每行第一个 '=' 分隔 key/value; 不支持行尾注释
// (字体路径可能含 '#' 字符)。
QStringList splitLines(const QByteArray &data)
{
    QByteArray d = data;
    if (d.startsWith("\xEF\xBB\xBF")) d.remove(0, 3); // UTF-8 BOM
    return QString::fromUtf8(d).split('\n', Qt::SkipEmptyParts); // 行尾 '\r' 由 trimmed() 处理
}

bool parseBool(const QString &v, bool &out)
{
    const QString s = v.toLower();
    if (s == QLatin1String("true") || s == QLatin1String("yes")
        || s == QLatin1String("on") || s == QLatin1String("1")) { out = true; return true; }
    if (s == QLatin1String("false") || s == QLatin1String("no")
        || s == QLatin1String("off") || s == QLatin1String("0")) { out = false; return true; }
    return false;
}

bool parseInt(const QString &v, int lo, int hi, int &out)
{
    bool ok = false;
    const int n = v.toInt(&ok);
    if (!ok || n < lo || n > hi) return false;
    out = n;
    return true;
}

// auto -> 按系统区域选语言: 中文繁体地区(台/港/澳) zh_TW, 其余中文 zh_CN;
// 英式英语拼写地区(英/澳/新/爱/南非/印度等) en_UK, 其它 en_US。
QString resolveLanguage(const QString &v)
{
    const QString s = v.trimmed();
    if (s.compare(QLatin1String("zh_CN"), Qt::CaseInsensitive) == 0) return QStringLiteral("zh_CN");
    if (s.compare(QLatin1String("zh_TW"), Qt::CaseInsensitive) == 0) return QStringLiteral("zh_TW");
    if (s.compare(QLatin1String("en_US"), Qt::CaseInsensitive) == 0) return QStringLiteral("en_US");
    if (s.compare(QLatin1String("en_UK"), Qt::CaseInsensitive) == 0) return QStringLiteral("en_UK");
    if (s.compare(QLatin1String("auto"), Qt::CaseInsensitive) != 0) return QString(); // 非法
    const QString loc = QLocale::system().name(); // 如 zh_CN / zh_TW / en_US / en_GB
    const QString up = loc.toUpper();
    if (loc.startsWith(QLatin1String("zh"), Qt::CaseInsensitive)) {
        if (up.contains(QLatin1String("TW")) || up.contains(QLatin1String("HK"))
            || up.contains(QLatin1String("MO")) || up.contains(QLatin1String("HANT")))
            return QStringLiteral("zh_TW");
        return QStringLiteral("zh_CN");
    }
    if (up.startsWith(QLatin1String("EN_"))) {
        if (up.contains(QLatin1String("GB")) || up.contains(QLatin1String("AU"))
            || up.contains(QLatin1String("NZ")) || up.contains(QLatin1String("IE"))
            || up.contains(QLatin1String("ZA")) || up.contains(QLatin1String("IN")))
            return QStringLiteral("en_UK");
    }
    return QStringLiteral("en_US");
}

// 字体项只允许纯文件名; 若值含路径成分(目录分隔符 / \、盘符 :、或 . 开头如 ../ ./),
// 视为用户误写了完整路径 —— 这是格式错误, 须单独硬报错(见 fontPathErrors), 而不是
// 当作"文件不存在"静默回退随包字体。
bool fontValueHasPath(const QString &v)
{
    return v.contains(QLatin1Char('/')) || v.contains(QLatin1Char('\\'))
        || v.contains(QLatin1Char(':')) || v.startsWith(QLatin1Char('.'));
}

// 已通过 fontValueHasPath 校验(纯文件名): 拼出安装目录 fonts/ 内绝对路径。
QString fontPathInFontsDir(const QString &name, const QString &baseDir)
{
    if (name.isEmpty() || baseDir.isEmpty()) return QString();
    return baseDir + "/fonts/" + name;
}

// 已知配置键清单: 驱动环境变量覆盖(MXL2JPG_<大写键, '-'→'_'>)。
// Docker 里用 docker run -e MXL2JPG_LANGUAGE=en_US 等即可配置, 无需挂载 conf。
const char *const kKnownKeys[] = {
    "language", "text-font", "music-font",
    "dpi", "quality", "threshold", "threads", "format", "breaks",
    "reflow", "mono", "page-number", "paper", "orientation",
    "page-width", "page-height", "margin",
    "threads-cap", "raster-mem-budget-mb", "scale-warn-threshold", "simd",
};

// 应用单个配置项。返回: 1=成功 0=值非法(警告回退) -1=未知键 2=字体路径非法(硬错误)
int applyKey(appconf::Conf &c, const QString &key, const QString &val, const QString &dir)
{
        bool ok = true;
        if (key == QLatin1String("language")) {
            const QString lang = resolveLanguage(val);
            if (lang.isEmpty()) ok = false;
            else c.language = lang;
        }
        else if (key == QLatin1String("text-font") || key == QLatin1String("music-font")) {
            const bool isMusic = (key == QLatin1String("music-font"));
            if (val.isEmpty()) {
                if (isMusic) c.musicFont.clear(); else c.textFont.clear();
            }
            else if (fontValueHasPath(val)) {
                return 2; // 写了完整路径: 硬错误, 由调用方记入 fontPathErrors, 绝不回退
            }
            else {
                const QString p = fontPathInFontsDir(val, dir);
                if (p.isEmpty() || !QFile::exists(p)) {
                    // 文件不在安装目录 fonts/ 内: 警告并回退随包字体
                    ok = false;
                }
                else if (isMusic) {
                    // 乐谱字体必须带 SMuFL 元数据(同目录 Bravura.json 或 <同名>.json)
                    const QFileInfo fi(p);
                    const QString meta1 = fi.absolutePath() + "/Bravura.json";
                    const QString meta2 = fi.absolutePath() + "/" + fi.completeBaseName() + ".json";
                    if (!QFile::exists(meta1) && !QFile::exists(meta2)) ok = false;
                    else c.musicFont = p;
                }
                else {
                    c.textFont = p;
                }
            }
        }
        else if (key == QLatin1String("dpi")) ok = parseInt(val, CFG_DPI_MIN, CFG_DPI_MAX, c.dpi);
        else if (key == QLatin1String("quality")) ok = parseInt(val, 0, 100, c.quality);
        else if (key == QLatin1String("threshold")) ok = parseInt(val, 0, 255, c.threshold);
        else if (key == QLatin1String("threads")) ok = parseInt(val, 0, 256, c.threads);
        else if (key == QLatin1String("format")) {
            // 与 --format 同一套词法: jpg/jpeg/png/pdf/svg/all, 逗号分隔, 非空
            const QStringList tokens = val.split(',', Qt::SkipEmptyParts);
            bool any = false;
            for (QString t : tokens) {
                t = t.trimmed().toLower();
                if (t == QLatin1String("all") || t == QLatin1String("jpg")
                    || t == QLatin1String("jpeg") || t == QLatin1String("png")
                    || t == QLatin1String("pdf") || t == QLatin1String("svg")) any = true;
                else { ok = false; break; }
            }
            if (ok && !any) ok = false;
            if (ok) c.format = val.toLower();
        }
        else if (key == QLatin1String("breaks")) {
            const QString s = val.toLower();
            if (s.isEmpty() || s == QLatin1String("none") || s == QLatin1String("auto")
                || s == QLatin1String("line") || s == QLatin1String("smart")
                || s == QLatin1String("encoded")) c.breaks = s;
            else ok = false;
        }
        else if (key == QLatin1String("reflow")) ok = parseBool(val, c.reflow);
        else if (key == QLatin1String("mono")) ok = parseBool(val, c.mono);
        else if (key == QLatin1String("page-number")) {
            const QString s = val.toLower();
            if (s == QLatin1String("none")) c.pageNum = 0;
            else if (s == QLatin1String("header")) c.pageNum = 1;
            else if (s == QLatin1String("footer")) c.pageNum = 2;
            else if (s == QLatin1String("both")) c.pageNum = 3;
            else ok = false;
        }
        else if (key == QLatin1String("paper")) {
            const QString s = val.toLower();
            if (s.isEmpty() || s == QLatin1String("auto") || s == QLatin1String("a6")
                || s == QLatin1String("a5") || s == QLatin1String("a4")
                || s == QLatin1String("a3") || s == QLatin1String("a2")
                || s == QLatin1String("a1") || s == QLatin1String("a0")) c.paper = s;
            else ok = false;
        }
        else if (key == QLatin1String("orientation")) {
            const QString s = val.toLower();
            if (s == QLatin1String("portrait") || s == QLatin1String("p")) c.landscape = false;
            else if (s == QLatin1String("landscape") || s == QLatin1String("l")) c.landscape = true;
            else ok = false;
        }
        else if (key == QLatin1String("page-width")) {
            ok = parseInt(val, 100, 12000, c.pageWidth);
            if (ok) c.pageWidthSet = true;
        }
        else if (key == QLatin1String("page-height")) {
            ok = parseInt(val, 100, 12000, c.pageHeight);
            if (ok) c.pageHeightSet = true;
        }
        else if (key == QLatin1String("margin")) ok = parseInt(val, 0, 2000, c.margin);
        else if (key == QLatin1String("threads-cap")) ok = parseInt(val, 0, 256, c.threadsCap);
        else if (key == QLatin1String("raster-mem-budget-mb")) ok = parseInt(val, 0, 262144, c.rasterMemBudgetMb);
        else if (key == QLatin1String("scale-warn-threshold")) ok = parseInt(val, 10, 100, c.scaleWarnThreshold);
        else if (key == QLatin1String("simd")) {
            const QString s = val.toLower();
            if (s == QLatin1String("auto") || s == QLatin1String("scalar")
                || s == QLatin1String("avx2") || s == QLatin1String("avx512")) c.simd = s;
            else ok = false;
        }
        else return -1;
        return ok ? 1 : 0;
}

// 探测物理内存总量 (MB); 失败返回 0 (调用方回退保守默认)。
qint64 detectTotalRamMb()
{
#ifdef _WIN32
    MEMORYSTATUSEX ms;
    std::memset(&ms, 0, sizeof(ms));
    ms.dwLength = sizeof(ms);
    if (::GlobalMemoryStatusEx(&ms))
        return static_cast<qint64>(ms.ullTotalPhys / (1024ull * 1024ull));
    return 0;
#elif defined(__APPLE__)
    int mib[2] = { CTL_HW, HW_MEMSIZE };
    quint64 mem = 0;
    std::size_t len = sizeof(mem);
    if (::sysctl(mib, 2, &mem, &len, nullptr, 0) == 0 && len == sizeof(mem))
        return static_cast<qint64>(mem / (1024ull * 1024ull));
    return 0;
#else
    // Linux: /proc/meminfo 的 MemTotal (单位 kB)
    QFile f(QStringLiteral("/proc/meminfo"));
    if (f.open(QIODevice::ReadOnly)) {
        const QByteArray data = f.readAll();
        f.close();
        for (const QByteArray &line : data.split('\n')) {
            if (!line.startsWith("MemTotal:")) continue;
            QByteArray v = line.mid(9).trimmed(); // "16384000 kB"
            const int sp = v.indexOf(' ');
            if (sp >= 0) v = v.left(sp);
            bool ok = false;
            const qint64 kb = v.toLongLong(&ok);
            return ok ? kb / 1024 : 0;
        }
    }
    return 0;
#endif
}

// 资源限额自动档 (0 = 自适应本机): 线程上限=逻辑核数; 内存预算=物理内存约 60%。
void resolveAutoLimits(appconf::Conf &c)
{
    if (c.threadsCap <= 0)
        c.threadsCap = qBound(1, QThread::idealThreadCount(), 256);
    if (c.rasterMemBudgetMb <= 0) {
        const qint64 ramMb = detectTotalRamMb();
        if (ramMb <= 0) {
            c.rasterMemBudgetMb = 2048; // 探测失败回退旧默认 2GB
        }
        else {
            const qint64 budget = ramMb * 6 / 10; // 物理内存约 60%
            c.rasterMemBudgetMb = static_cast<int>(budget < 2048 ? 2048
                                                   : budget > 262144 ? 262144 : budget);
        }
    }
}

void loadConf(appconf::Conf &c)
{
    const QString dir = appconf::appDir();
    c.language = resolveLanguage(QStringLiteral("auto")); // 连 .default 都缺失时的兜底

    // ---- 1. 配置文件查找顺序 ----
    //   环境变量 MXL2JPG_CONF(开发/测试, 指定即精确使用) >
    //   安装目录 conf/mxl2jpg.conf(用户自建) >
    //   安装目录 conf/mxl2jpg.conf.default(随包默认配置, 只读勿改)
    // 用户未建 mxl2jpg.conf 时即以 .default 为准(默认语言 zh_CN);
    // 升级/重装只覆盖 .default, 不会动用户的 mxl2jpg.conf。
    QString path;
    const QByteArray env = qgetenv("MXL2JPG_CONF");
    const QString userPath = dir.isEmpty() ? QString() : dir + "/conf/mxl2jpg.conf";
    const QString defPath  = dir.isEmpty() ? QString() : dir + "/conf/mxl2jpg.conf.default";
    if (!env.isEmpty()) path = QString::fromLocal8Bit(env);
    else if (!userPath.isEmpty() && QFile::exists(userPath)) path = userPath;
    else if (!defPath.isEmpty() && QFile::exists(defPath)) path = defPath;

    QFile f(path);
    if (!path.isEmpty() && f.open(QIODevice::ReadOnly)) {
        c.filePath = QFileInfo(f).absoluteFilePath();
        const QByteArray data = f.readAll();
        f.close();
        const QStringList lines = splitLines(data);
        for (const QString &rawLine : lines) {
            const QString line = rawLine.trimmed();
            if (line.isEmpty() || line.startsWith('#') || line.startsWith(';')) continue;
            const int eq = line.indexOf('=');
            if (eq <= 0) { c.badValues.append({ QStringLiteral("(行)"), line }); continue; }
            const QString key = line.left(eq).trimmed().toLower();
            const QString val = line.mid(eq + 1).trimmed();
            const int rv = applyKey(c, key, val, dir);
            if (rv < 0) c.unknownKeys << key;
            else if (rv == 0) c.badValues.append({ key, val });
            else if (rv == 2) c.fontPathErrors.append({ key, val });
        }
    }
    else if (!env.isEmpty()) {
        // MXL2JPG_CONF 指定但文件不存在/无法打开: 记录路径, 由 cli 打印警告(而非静默回退)
        c.missingConfPath = QString::fromLocal8Bit(env);
    }

    // ---- 2. 环境变量覆盖 (优先于配置文件; Docker 部署的主要配置方式) ----
    // 键名映射: text-font -> MXL2JPG_TEXT_FONT, scale-warn-threshold -> MXL2JPG_SCALE_WARN_THRESHOLD
    for (const char *k : kKnownKeys) {
        const QString key = QString::fromLatin1(k);
        QString envName = QStringLiteral("MXL2JPG_") + key.toUpper();
        envName.replace('-', '_');
        const QByteArray ev = qgetenv(envName.toLatin1().constData());
        if (ev.isEmpty()) continue;
        const QString val = QString::fromLocal8Bit(ev).trimmed();
        const int rv = applyKey(c, key, val, dir);
        if (rv == 0) c.badEnvValues.append({ envName, val });
        else if (rv == 2) c.fontPathErrors.append({ envName, val });
    }

    // orientation=landscape 仅配合固定纸张规格; paper=auto 时忽略并提示
    if (c.landscape && (c.paper.isEmpty() || c.paper == QLatin1String("auto"))) {
        c.landscape = false;
        c.orientIgnored = true;
    }

    // 资源限额自动档: 0 = 自适应本机(线程=核数, 内存=物理内存约 60%), 见 resolveAutoLimits
    resolveAutoLimits(c);
}

} // namespace

namespace appconf {

QString appDir()
{
    // exe 真实所在目录(经 symlink 调用时也能定位)。不能用
    // QCoreApplication::applicationDirPath(): --help/--version 在构造
    // QCoreApplication 之前就要取文案/配置, 那时它返回空且会缓存空值。
#ifdef _WIN32
    wchar_t mod[MAX_PATH];
    const DWORD n = ::GetModuleFileNameW(nullptr, mod, MAX_PATH);
    if (n > 0 && n < MAX_PATH) return QFileInfo(QString::fromWCharArray(mod)).absolutePath();
    return QString();
#elif defined(__APPLE__)
    char mod[4096];
    uint32_t sz = sizeof(mod);
    if (_NSGetExecutablePath(mod, &sz) == 0) return QFileInfo(QString::fromUtf8(mod)).absolutePath();
#else
    // Linux: /proc/self/exe 是指向真实可执行文件的符号链接, 必须用
    // canonicalFilePath() 解析(absolutePath() 不解析符号链接, 会得到 /proc/self)。
    const QString exe = QFileInfo(QStringLiteral("/proc/self/exe")).canonicalFilePath();
    return exe.isEmpty() ? QString() : QFileInfo(exe).absolutePath();
#endif
}

const Conf &get()
{
    // C++11 魔静态: 首次调用时加载一次, 线程安全, 之后只读无锁
    static const Conf s_conf = [] {
        Conf c;
        loadConf(c);
        return c;
    }();
    return s_conf;
}

} // namespace appconf