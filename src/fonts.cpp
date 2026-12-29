#include "fonts.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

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
