#include "simd.h"

#include <QtGlobal>

#if defined(_M_X64) || defined(__x86_64__)
#define MXL_SIMD_X64 1
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <cpuid.h>
#endif
#endif

namespace mxl {
namespace simd {

namespace {

Level g_level = Level::Scalar;
RowFn g_row = rowScalar;
RowFn g_rowStream = rowScalar; // scalar 档无 NT 变体, 大页也走普通核
bool g_fellBack = false;
QString g_requested = QStringLiteral("auto");

#ifdef MXL_SIMD_X64
// XCR0: OS 声明保存哪些扩展寄存器状态。bit1=SSE bit2=YMM(AVX),
// bit5/6/7=opmask/ZMM_hi256/Hi16_ZMM(AVX512)。CPU 有指令而 OS 不保存状态
// (老 OS/虚拟机屏蔽)时照样不能执行, 必须两者都确认。
quint64 xgetbv0()
{
#ifdef _MSC_VER
    return _xgetbv(0);
#else
    unsigned eax, edx;
    __asm__ volatile("xgetbv" : "=a"(eax), "=d"(edx) : "c"(0));
    return (static_cast<quint64>(edx) << 32) | eax;
#endif
}

void cpuidLeaf(int regs[4], int leaf, int subleaf)
{
#ifdef _MSC_VER
    __cpuidex(regs, leaf, subleaf);
#else
    __cpuid_count(leaf, subleaf, regs[0], regs[1], regs[2], regs[3]);
#endif
}
#endif // MXL_SIMD_X64

} // namespace

// 标量基准核: 与融合路径语义逐位一致; MSVC /O2 会自动向量化到 SSE2。
void rowScalar(const unsigned *s, unsigned char *d, int w, int t)
{
    if (t < 0) {
        for (int x = 0; x < w; ++x) {
            const unsigned v = s[x];
            const unsigned r = (v >> 16) & 0xFFu, g = (v >> 8) & 0xFFu, b = v & 0xFFu;
            d[x] = static_cast<unsigned char>((77u * r + 150u * g + 29u * b) >> 8);
        }
    }
    else {
        const unsigned tu = static_cast<unsigned>(t);
        for (int x = 0; x < w; ++x) {
            const unsigned v = s[x];
            const unsigned r = (v >> 16) & 0xFFu, g = (v >> 8) & 0xFFu, b = v & 0xFFu;
            const unsigned gray = (77u * r + 150u * g + 29u * b) >> 8;
            d[x] = (gray < tu) ? 0 : 255;
        }
    }
}

bool parseMode(const QString &s, QString &normalized)
{
    const QString v = s.trimmed().toLower();
    if (v == QLatin1String("auto") || v == QLatin1String("scalar")
        || v == QLatin1String("avx2") || v == QLatin1String("avx512")) {
        normalized = v;
        return true;
    }
    return false;
}

Level maxAvailable()
{
#ifdef MXL_SIMD_X64
    int regs[4] = {0, 0, 0, 0};
    cpuidLeaf(regs, 0, 0);
    const int maxLeaf = regs[0];
    if (maxLeaf < 7) return Level::Scalar;

    cpuidLeaf(regs, 1, 0);
    const unsigned ecx1 = static_cast<unsigned>(regs[2]);
    if (!(ecx1 & (1u << 27)) || !(ecx1 & (1u << 28))) return Level::Scalar; // OSXSAVE | AVX
    const quint64 xcr0 = xgetbv0();
    if ((xcr0 & 0x6) != 0x6) return Level::Scalar; // OS 保存 YMM

    cpuidLeaf(regs, 7, 0);
    const unsigned ebx7 = static_cast<unsigned>(regs[1]);
    if (!(ebx7 & (1u << 5))) return Level::Scalar; // AVX2

    // AVX512: F(16) + DQ(17) + BW(30) + VL(31), 且 OS 保存 opmask/ZMM (0xE6)
    const unsigned need512 = (1u << 16) | (1u << 17) | (1u << 30) | (1u << 31);
    if ((ebx7 & need512) == need512 && (xcr0 & 0xE6) == 0xE6) return Level::Avx512;
    return Level::Avx2;
#else
    return Level::Scalar; // 非 x86-64 (Apple Silicon 等)
#endif
}

const char *levelName(Level lv)
{
    switch (lv) {
    case Level::Avx512: return "avx512";
    case Level::Avx2: return "avx2";
    default: return "scalar";
    }
}

void init(const QString &mode)
{
    QString norm;
    if (!parseMode(mode, norm)) norm = QStringLiteral("auto");
    g_requested = norm;

    const Level avail = maxAvailable();
    Level want = avail; // auto
    if (norm == QLatin1String("scalar")) want = Level::Scalar;
    else if (norm == QLatin1String("avx2")) want = Level::Avx2;
    else if (norm == QLatin1String("avx512")) want = Level::Avx512;

    g_fellBack = (want > avail);
    g_level = g_fellBack ? avail : want;

#ifdef MXL_SIMD_X64
    if (g_level == Level::Avx512) { g_row = rowAvx512; g_rowStream = rowAvx512Stream; }
    else if (g_level == Level::Avx2) { g_row = rowAvx2; g_rowStream = rowAvx2Stream; }
    else { g_row = rowScalar; g_rowStream = rowScalar; }
#else
    g_row = rowScalar;
    g_rowStream = rowScalar;
#endif
}

Level active() { return g_level; }
bool fellBack() { return g_fellBack; }
QString requested() { return g_requested; }
RowFn rowKernel() { return g_row; }
RowFn rowKernelFor(qint64 outBytes) { return outBytes >= kStreamMinBytes ? g_rowStream : g_row; }

} // namespace simd
} // namespace mxl