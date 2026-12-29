#include "console.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QStringConverter>

#include <cstdio>
#include <fstream>

#ifdef _WIN32
#include <windows.h> // GetConsoleOutputCP
#endif

namespace {
// 双方输出流都按控制台代码页编码; 抽成公共函数避免两份重复
void configureConsoleStream(QTextStream &s)
{
#ifdef _WIN32
    const UINT cp = ::GetConsoleOutputCP();
    if (cp != 65001) s.setEncoding(QStringConverter::System);
#else
    s.setEncoding(QStringConverter::System);
#endif
}
}

QTextStream &makeOut()
{
    static QTextStream out(stdout);
    static bool configured = false;
    if (!configured) { configureConsoleStream(out); configured = true; }
    return out;
}

QTextStream &makeErr()
{
    static QTextStream err(stderr);
    static bool configured = false;
    if (!configured) { configureConsoleStream(err); configured = true; }
    return err;
}

void outLine(const QString &message)
{
    // QTextStream 自带写缓冲, 不 flush 的话小消息会攒到程序结束才可见;
    // 这里每行立即 flush, 实现流式输出。互斥锁保证多线程逐行完整不交错。
    static QMutex mutex;
    QMutexLocker locker(&mutex);
    QTextStream &out = makeOut();
    out << message << "\n";
    out.flush();
}

void errLine(const QString &message)
{
    static QMutex mutex;
    QMutexLocker locker(&mutex);
    QTextStream &err = makeErr();
    err << message << "\n";
    err.flush();
}

void appendLog(const QString &message)
{
#ifdef _WIN32
    wchar_t path[MAX_PATH];
    DWORD n = ::GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    while (n > 0 && path[n - 1] != L'\\' && path[n - 1] != L'/') --n;
    const wchar_t *tail = L"mxl2jpg.log";
    wchar_t *p = path + n;
    while (*tail) *p++ = *tail++;
    *p = L'\0';

    HANDLE h = ::CreateFileW(path, FILE_APPEND_DATA,
                             FILE_SHARE_READ | FILE_SHARE_WRITE,
                             nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;

    SYSTEMTIME st;
    ::GetLocalTime(&st);
    char head[96];
    const int hn = ::wsprintfA(head, "[%04u-%02u-%02u %02u:%02u:%02u] ",
                               (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
                               (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond);

    const QByteArray body = message.toUtf8();
    DWORD written = 0;
    ::WriteFile(h, head, (DWORD)hn, &written, nullptr);
    if (!body.isEmpty()) ::WriteFile(h, body.constData(), (DWORD)body.size(), &written, nullptr);
    static const char nl = '\n';
    ::WriteFile(h, &nl, 1, &written, nullptr);
    ::CloseHandle(h);
#else
    // 非 Windows：macOS .app 的 bundle 内写文件会破坏代码签名封条（且 /Applications 下可能只读），
    // 故写到 ~/Library/Logs；其它 POSIX 仍写程序旁。失败静默忽略。
#ifdef Q_OS_MACOS
    const QString logPath = QDir::homePath() + "/Library/Logs/mxl2jpg.log";
    QDir().mkpath(QFileInfo(logPath).absolutePath());
#else
    const QString logPath = QCoreApplication::applicationDirPath() + "/mxl2jpg.log";
#endif
    std::ofstream fs(logPath.toUtf8().constData(), std::ios::app);
    if (!fs.is_open()) return;
    fs << QDateTime::currentDateTime().toString("[yyyy-MM-dd HH:mm:ss] ").toStdString()
       << message.toStdString() << "\n";
#endif
}