#include "fonts.h"

#include "appconf.h"
#include "console.h"
#include "lang.h"
#include "vrv/toolkit.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <string>

// 资源根目录候选(按优先级, 去重):
//   1) applicationDirPath() —— exe 所在目录(Windows/Linux; macOS 直接运行真身时同此)
//   2) macOS: 解析 symlink 后的真身目录。pkg 安装入口 /usr/local/bin/mxl2jpg 是指向
//      ../lib/mxl2jpg/mxl2jpg 的 symlink(见 macos-app/60-make-pkg.sh); Qt 通常已解析,
//      这里再显式 canonicalize 一次兜底, 保证经 symlink 启动也能找到旁边的 fonts/data。
//   3) macOS: /usr/local/lib/mxl2jpg —— pkg 固定安装位置, 仅作最后兜底。
static QStringList resourceRoots()
{
    QStringList roots;
    roots << QCoreApplication::applicationDirPath();
#ifdef Q_OS_MACOS
    const QString canon = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    if (!canon.isEmpty()) {
        const QString realDir = QFileInfo(canon).absolutePath();
        if (!roots.contains(realDir)) roots << realDir;
    }
    const QString installed = QStringLiteral("/usr/local/lib/mxl2jpg");
    if (!roots.contains(installed)) roots << installed;
#endif
    return roots;
}

LocatedFont locateMusicFont(const QString &explicitPath)
{
    QStringList candidates;
    bool explicitFirst = !explicitPath.isEmpty();
    if (explicitFirst) candidates << explicitPath; // conf/mxl2jpg.conf 的 music-font
    for (const QString &root : resourceRoots()) {
        candidates << root + "/fonts/Bravura.otf"                // 随包: exe 旁 fonts/ (Windows 部署 / macOS pkg)
                   << root + "/../Resources/fonts/Bravura.otf";  // macOS .app: Contents/Resources (历史布局)
    }
    const QString appDir = QCoreApplication::applicationDirPath();
    candidates << appDir + "/../Bravura.otf"      // 开发: build 目录上一级(源码根)
               << appDir + "/../../Bravura.otf";  // 开发: macos-app/build-<arch>-clang23 → 项目根

    for (int i = 0; i < candidates.size(); ++i) {
        const QString &p = candidates[i];
        if (!QFile::exists(p)) continue;
        // 元数据: 同目录 Bravura.json 或 <stem>.json
        const QFileInfo fi(p);
        const QString meta1 = fi.absolutePath() + "/Bravura.json";
        const QString meta2 = fi.absolutePath() + "/" + fi.completeBaseName() + ".json";
        if (QFile::exists(meta1) || QFile::exists(meta2)) {
            LocatedFont out;
            out.path = p;
            out.userSpecified = explicitFirst && i == 0;
            return out;
        }
    }
    return LocatedFont{};
}

LocatedFont locateTextFont(const QString &explicitPath)
{
    QStringList candidates;
    const bool explicitFirst = !explicitPath.isEmpty();
    if (explicitFirst) candidates << explicitPath;
    const QByteArray env = qgetenv("MXL2JPG_TEXT_FONT");
    const bool envSecond = !env.isEmpty();
    if (envSecond) candidates << QString::fromLocal8Bit(env);
    // 用户显式指定(conf 或环境变量)占用的前部候选数; 其后均为随包/自动定位
    const int userCount = (explicitFirst ? 1 : 0) + (envSecond ? 1 : 0);

    for (const QString &root : resourceRoots()) {
        candidates << root + "/fonts/NotoSansCJKsc-Regular.otf"
                   << root + "/../Resources/fonts/NotoSansCJKsc-Regular.otf"; // .app 历史布局
    }
#ifdef Q_OS_MACOS
    // 开发机裸跑: macos-app/build-<arch>-clang23 → 项目根/mxl2jpg/build/fonts
    // (与 60-make-pkg.sh 打包取字体同一来源; macOS 构建不部署资源到 build 目录)
    candidates << QCoreApplication::applicationDirPath()
                  + "/../../mxl2jpg/build/fonts/NotoSansCJKsc-Regular.otf";
#endif

    for (int i = 0; i < candidates.size(); ++i) {
        const QString &p = candidates[i];
        if (QFile::exists(p)) {
            LocatedFont out;
            out.path = p;
            out.userSpecified = i < userCount;
            return out;
        }
    }
    return LocatedFont{};
}

QString locateVerovioData()
{
    QStringList candidates;

    const QByteArray env = qgetenv("VEROVIO_DATA");
    if (!env.isEmpty()) candidates << QString::fromLocal8Bit(env);

    for (const QString &root : resourceRoots()) {
        candidates << root + "/data"                    // 随包: exe 旁 data/ (Windows 部署 / macOS pkg)
                   << root + "/../Resources/data"       // macOS .app (历史布局)
                   << root + "/verovio/data"
                   << root + "/resources/verovio/data";
    }
#ifdef Q_OS_MACOS
    // 开发机裸跑: macos-app/CMakeLists.txt 只编译不部署资源, 直接用源码树 data
    candidates << QCoreApplication::applicationDirPath() + "/../../verovio-version-6.5.0/data";
#endif

    for (const QString &dir : candidates) {
        if (QFile::exists(dir + "/fonts/Leipzig.woff2")) return QDir::cleanPath(dir);
    }
    return QString();
}

bool setupFonts(vrv::Toolkit &tk, const appconf::Conf &conf, const QString &dataDir, FontSetup &out)
{
    const LocatedFont bravLoc = locateMusicFont(conf.musicFont);
    const LocatedFont cjkLoc = locateTextFont(conf.textFont);
    const QString bravPath = bravLoc.path;
    out.cjkPath = cjkLoc.path;

    bool musicFontOk = false;
    if (!bravPath.isEmpty()) {
        const QFileInfo bfi(bravPath);
        QString meta = bfi.absolutePath() + "/Bravura.json";
        if (!QFile::exists(meta)) meta = bfi.absolutePath() + "/" + bfi.completeBaseName() + ".json";

        const QString fontsDir = dataDir + "/fonts/";
        const std::string leipzig = tk.RegisterMusicFontFile(
            (fontsDir + "Leipzig.woff2").toLocal8Bit().toStdString(),
            (fontsDir + "Leipzig_metadata.json").toLocal8Bit().toStdString());
        out.musicFamily = tk.RegisterMusicFontFile(
            bravPath.toLocal8Bit().toStdString(), meta.toLocal8Bit().toStdString());
        for (const char *style : { "Regular", "Italic", "Bold", "BoldItalic" })
            tk.RegisterTextFontFile((fontsDir + "Tinos-" + style + ".woff2").toLocal8Bit().toStdString());

        out.manualFonts = !out.musicFamily.empty() && !leipzig.empty();
        musicFontOk = out.manualFonts;
        if (!out.manualFonts) {
            if (bravLoc.userSpecified && out.musicFamily.empty())
                errLine(TR(WARN_CONF_MUSIC_FONT_BAD).arg(bravPath));
            appendLog(TR(LOG_BRAVURA_REG_FAIL));
        }
    }
    if (!out.manualFonts) {
        // SetResourcePath 会走 InitFonts 实际加载并校验 data 内字体 ——
        // 文件"存在但损坏"同样返回 false, 故用返回值而非只看文件是否存在。
        const bool dataOk = tk.SetResourcePath(dataDir.toLocal8Bit().toStdString());
        if (!dataOk) {
            appendLog(TR(LOG_RESOURCE_PATH_FAIL).arg(dataDir));
            appendLog(QFile::exists(dataDir + "/fonts/Bravura.woff2")
                          ? TR(LOG_MUSIC_FONT_CORRUPT)
                          : TR(LOG_MUSIC_FONT_MISSING));
        }
        musicFontOk = dataOk;
        out.musicFamily = "Bravura";
    }
    if (!musicFontOk) {
        errLine(TR(ERR_MUSIC_FONT_UNAVAILABLE));
        appendLog(TR(LOG_MUSIC_FONT_UNAVAILABLE));
        const std::string vlog = tk.GetLog();
        if (!vlog.empty()) appendLog(QString::fromStdString(vlog));
        return false;
    }

    // 文本字体缺失不在此处报错——是否真的需要文本字体取决于乐谱里有无文字,
    // 待加载后按 hasText 决定告警询问或照常继续(纯器乐谱无需)。
    if (!out.cjkPath.isEmpty()) {
        out.cjkFamily = tk.RegisterTextFontFile(out.cjkPath.toLocal8Bit().toStdString());
        out.textFontOk = !out.cjkFamily.empty();
        if (!out.textFontOk) {
            if (cjkLoc.userSpecified)
                errLine(TR(WARN_CONF_TEXT_FONT_BAD).arg(out.cjkPath));
            appendLog(TR(LOG_CJK_REG_FAIL).arg(out.cjkPath));
        }
    }
    return true;
}
