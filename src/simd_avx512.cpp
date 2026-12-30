// AVX512 行核: 16 px/迭代, 需 F+DQ+BW+VL (Skylake-X/Ice Lake/Zen4+ 等服务器)。
// 本编译单元单独加 /arch:AVX512 (MSVC) 或 -mavx512f/bw/vl/dq (GCC/Clang);
// 只含纯函数, 无静态初始化, 分发前经 CPUID+XGETBV 双重确认(见 simd.cpp)。
//
// 两个变体:
//   rowAvx512       普通缓存写(小页, 输出留 LLC 供编码器缓存命中)
//   rowAvx512Stream 非临时写(大页): 64B 整缓存行直写 DRAM, 跳过 RFO,
//                   写合并整行突发, 吃满服务器 DDR5 写带宽。目标需 64B 对齐:
//                   头部标量补齐, 中段 NT, 尾部标量收尾。
#include "simd_kernels.h"

#if defined(_M_X64) || defined(__x86_64__)
#include <immintrin.h>
#include <cstdint>

namespace mxl {
namespace simd {

namespace {

// 16 px ARGB -> 16 字节。t<0 灰度; t>=0 融合二值化。与标量逐位一致。
inline __m128i gray16(const unsigned *s, int t)
{
    const __m512i ff = _mm512_set1_epi32(0xFF);
    const __m512i v = _mm512_loadu_si512(reinterpret_cast<const void *>(s));
    const __m512i r = _mm512_and_si512(_mm512_srli_epi32(v, 16), ff);
    const __m512i g = _mm512_and_si512(_mm512_srli_epi32(v, 8), ff);
    const __m512i b = _mm512_and_si512(v, ff);
    const __m512i sum = _mm512_add_epi32(
        _mm512_add_epi32(_mm512_mullo_epi32(r, _mm512_set1_epi32(77)),
                         _mm512_mullo_epi32(g, _mm512_set1_epi32(150))),
        _mm512_mullo_epi32(b, _mm512_set1_epi32(29)));
    const __m512i gray = _mm512_srli_epi32(sum, 8); // 0..255
    if (t < 0)
        return _mm512_cvtepi32_epi8(gray); // VPMOVDB 截断, 值域无损
    // gray >= t <=> gray > t-1 (t=0 -> -1 恒真, 全白)
    const __mmask16 m = _mm512_cmpgt_epi32_mask(gray, _mm512_set1_epi32(t - 1));
    return _mm_maskz_set1_epi8(m, static_cast<char>(255)); // AVX512BW+VL
}

} // namespace

void rowAvx512(const unsigned *s, unsigned char *d, int w, int t)
{
    int x = 0;
    for (; x + 16 <= w; x += 16) {
        _mm_prefetch(reinterpret_cast<const char *>(s + x + 512), _MM_HINT_T0);
        _mm_storeu_si128(reinterpret_cast<__m128i *>(d + x), gray16(s + x, t));
    }
    rowScalar(s + x, d + x, w - x, t); // 尾部不足 16 px
}

void rowAvx512Stream(const unsigned *s, unsigned char *d, int w, int t)
{
    // NT 写要求 64B 对齐: 先标量写到对齐边界
    const int head = static_cast<int>((64 - (reinterpret_cast<std::uintptr_t>(d) & 63)) & 63);
    if (w < head + 64) { rowScalar(s, d, w, t); return; }
    rowScalar(s, d, head, t);
    int x = head;
    for (; x + 64 <= w; x += 64) {
        _mm_prefetch(reinterpret_cast<const char *>(s + x + 512), _MM_HINT_T0);
        __m512i v = _mm512_castsi128_si512(gray16(s + x, t));
        v = _mm512_inserti32x4(v, gray16(s + x + 16, t), 1);
        v = _mm512_inserti32x4(v, gray16(s + x + 32, t), 2);
        v = _mm512_inserti32x4(v, gray16(s + x + 48, t), 3);
        _mm512_stream_si512(reinterpret_cast<__m512i *>(d + x), v);
    }
    _mm_sfence(); // NT 写对后续(编码器)读可见
    rowScalar(s + x, d + x, w - x, t);
}

} // namespace simd
} // namespace mxl
#endif