#pragma once

// ============================================================================
// SIMD 像素核 —— 纯类型声明, 不依赖 Qt。
//
// 行核签名: 把一行 ARGB32(预乘, 白底合成后 alpha 恒 255) 转成 8bit 输出。
//   threshold < 0 : 只转灰度, 权重 (77r+150g+29b)>>8 (与旧 cairo 后端一致)
//   threshold >= 0: 灰度+二值化融合(缓存优先), gray < t -> 0, 否则 255
// 三档实现逐位一致:
//   rowScalar  simd.cpp        编译器默认(/O2 自动向量化到 SSE2), 任何 CPU 可跑
//   rowAvx2    simd_avx2.cpp   8 px/迭代, 仅 x86-64, 编译加 /arch:AVX2
//   rowAvx512  simd_avx512.cpp 16 px/迭代, 需 F+DQ+BW+VL, 编译加 /arch:AVX512
// AVX 档只在 CPUID+XGETBV 确认 CPU 与 OS 都支持后才会被调用(见 simd.cpp),
// 老机器上这些函数指针永远不会被解引用, 不会触发非法指令。
// ============================================================================

namespace mxl {
namespace simd {

using RowFn = void (*)(const unsigned *src, unsigned char *dst, int width, int threshold);

void rowScalar(const unsigned *src, unsigned char *dst, int width, int threshold);

#if defined(_M_X64) || defined(__x86_64__)
void rowAvx2(const unsigned *src, unsigned char *dst, int width, int threshold);
void rowAvx512(const unsigned *src, unsigned char *dst, int width, int threshold);
// 大页变体: 非临时写(NT store)直写 DRAM, 跳过 RFO, 吃服务器 DDR5 写带宽。
// 目标对齐由核内自行处理(头部标量补齐 + 尾部标量收尾), 调用方无需保证。
void rowAvx2Stream(const unsigned *src, unsigned char *dst, int width, int threshold);
void rowAvx512Stream(const unsigned *src, unsigned char *dst, int width, int threshold);
#endif

} // namespace simd
} // namespace mxl