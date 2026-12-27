#include "mxlzip.h"

#include <QFile>
#include <QRegularExpression>
#include <QRegularExpressionMatch>

#include <string>
#include <vector>

// Verovio 自带的 header-only zip 读取器(external/miniz-cpp, 已在 include 路径)。
// 与 Verovio 内部解包同一实现, 避免引入额外依赖。
#include "zip_file.hpp"

QByteArray mxlExtractRootXml(const QString &mxlPath)
{
    QFile f(mxlPath);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray();
    const QByteArray raw = f.readAll();
    f.close();
    if (raw.size() < 4) return QByteArray();

    try {
        const std::vector<unsigned char> bytes(raw.constBegin(), raw.constEnd());
        miniz_cpp::zip_file zip(bytes);

        // 1) 容器清单声明的根文件
        QString rootName;
        for (const miniz_cpp::zip_info &zi : zip.infolist()) {
            const QString name = QString::fromStdString(zi.filename);
            if (name.compare(QLatin1String("META-INF/container.xml"), Qt::CaseInsensitive) == 0) {
                const std::string c = zip.read(zi.filename);
                const QString xml = QString::fromUtf8(c.data(), (int)c.size());
                const QRegularExpression re(QStringLiteral("full-path\\s*=\\s*\"([^\"]+)\""));
                const QRegularExpressionMatch m = re.match(xml);
                if (m.hasMatch()) rootName = m.captured(1);
                break;
            }
        }

        // 2) 兜底: META-INF 之外第一个 .musicxml / .xml
        if (rootName.isEmpty()) {
            for (const miniz_cpp::zip_info &zi : zip.infolist()) {
                const QString name = QString::fromStdString(zi.filename);
                if (name.startsWith(QLatin1String("META-INF"), Qt::CaseInsensitive)) continue;
                if (name.endsWith(QLatin1String(".musicxml"), Qt::CaseInsensitive)
                    || name.endsWith(QLatin1String(".xml"), Qt::CaseInsensitive)) {
                    rootName = name;
                    break;
                }
            }
        }
        if (rootName.isEmpty()) return QByteArray();

        for (const miniz_cpp::zip_info &zi : zip.infolist()) {
            if (QString::fromStdString(zi.filename) == rootName) {
                const std::string data = zip.read(zi.filename);
                return QByteArray(data.data(), (int)data.size());
            }
        }
        return QByteArray();
    }
    catch (...) {
        // miniz 对损坏 zip 抛异常: 视为提取失败, 走 Verovio 兜底
        return QByteArray();
    }
}