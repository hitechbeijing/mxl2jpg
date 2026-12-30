// AVX2 行核: 8 px/迭代, 32bit 通道算术。
// 本编译单元单独加 /arch:AVX2 (MSVC) 或 -mavx2 (GCC/Clang), 见 CMakeLists.txt;
// 只含纯函数, 无静态初始化, 不支持 AVX2 的机器上不会被调用(见 simd.cpp 分发)。
//
// 两个变体:
//   rowAvx2       普通缓存写 —— 小页输出留在 LLC, 后续 JPEG/PNG 编码直接缓存命中
//   rowAvx2Stream 非临时写(NT store) —— 大页(输出超出 LLC 有效份额)直写 DRAM:
//                 跳过 RFO(普通写需先把目标缓存行读进来), 每像素省 1B DRAM 读,
//                 写合并缓冲按整行突发写出, 正好利用服务器 DDR5 的写带宽。
//                 要求目标 32B 对齐: 头部标量补齐, 中段 NT, 尾部标量收尾。
#include "simd_kernels.h"

#if defined(_M_X64) || defined(__x86_64__)
#include <immintrin.h>
#include <cstdint>

namespace mxl {
namespace simd {

namespace {

// 8 px ARGB -> 8 字节(置于 __m128i 低 64bit)。t<0 灰度; t>=0 融合二值化。
inline __m128i gray8(const unsigned *s, int t)
{
    const __m256i ff = _mm256_set1_epi32(0xFF);
    const __m256i shuf = _mm256_setr_epi8(
        0, 4, 8, 12, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        0, 4, 8, 12, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1);
    const __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(s));
    const __m256i r = _mm256_and_si256(_mm256_srli_epi32(v, 16), ff);
    const __m256i g = _mm256_and_si256(_mm256_srli_epi32(v, 8), ff);
    const __m256i b = _mm256_and_si256(v, ff);
    const __m256i sum = _mm256_add_epi32(
        _mm256_add_epi32(_mm256_mullo_epi32(r, _mm256_set1_epi32(77)),
                         _mm256_mullo_epi32(g, _mm256_set1_epi32(150))),
        _mm256_mullo_epi32(b, _mm256_set1_epi32(29)));
    __m256i gray = _mm256_srli_epi32(sum, 8); // 0..255, 与标量逐位一致
    if (t >= 0) {
        // gray >= t <=> gray > t-1 (t=0 时 t-1=-1 恒真 -> 全白, 语义正确)
        const __m256i m = _mm256_cmpgt_epi32(gray, _mm256_set1_epi32(t - 1));
        gray = _mm256_and_si256(m, _mm256_set1_epi32(255));
    }
    const __m256i pk = _mm256_shuffle_epi8(gray, shuf);
    const __m128i lo = _mm256_castsi256_si128(pk);
    const __m128i hi = _mm256_extracti128_si256(pk, 1);
    return _mm_unpacklo_epi32(lo, hi);
}

} // namespace

void rowAvx2(const unsigned *s, unsigned char *d, int w, int t)
{
    int x = 0;
    for (; x + 8 <= w; x += 8) {
        // 预取 2KB 后的输入: 隐藏 DRAM 读延迟(硬件预取器之外的显式提示, 无副作用)
        _mm_prefetch(reinterpret_cast<const char *>(s + x + 512), _MM_HINT_T0);
        _mm_storel_epi64(reinterpret_cast<__m128i *>(d + x), gray8(s + x, t));
    }
    rowScalar(s + x, d + x, w - x, t); // 尾部不足 8 px
}

void rowAvx2Stream(const unsigned *s, unsigned char *d, int w, int t)
{
    // NT 写要求 32B 对齐: 先标量写到对齐边界
    const int head = static_cast<int>((32 - (reinterpret_cast<std::uintptr_t>(d) & 31)) & 31);
    if (w < head + 32) { rowScalar(s, d, w, t); return; }
    rowScalar(s, d, head, t);
    int x = head;
    for (; x + 32 <= w; x += 32) {
        _mm_prefetch(reinterpret_cast<const char *>(s + x + 512), _MM_HINT_T0);
        const __m128i a = gray8(s + x, t), b = gray8(s + x + 8, t);
        const __m128i c = gray8(s + x + 16, t), e = gray8(s + x + 24, t);
        const __m256i v = _mm256_set_m128i(_mm_unpacklo_epi64(c, e), _mm_unpacklo_epi64(a, b));
        _mm256_stream_si256(reinterpret_cast<__m256i *>(d + x), v);
    }
    _mm_sfence(); // NT 写对后续(编码器)读可见
    rowScalar(s + x, d + x, w - x, t);
}

} // namespace simd
} // namespace mxl
#endif