#pragma once

#include <QString>

#include "simd_kernels.h"

// ============================================================================
// SIMD 分级加速 (可选, 配置文件 simd / 命令行 --simd / 环境变量 MXL2JPG_SIMD)
//
//   auto    运行时按 CPUID+XGETBV 选本机支持的最高档 (avx512 > avx2 > scalar)
//   scalar  编译器默认标量路径(任何 CPU 可跑; /O2 仍会自动向量化到 SSE2)
//   avx2    8 px/迭代; 需 CPU AVX2 + OS 保存 YMM 状态
//   avx512  16 px/迭代; 需 AVX512F+DQ+BW+VL + OS 保存 ZMM/opmask 状态
//           (Skylake-X/Ice Lake/EPYC Zen4+ 等高性能服务器)
//
// 显式指定而本机不支持: 警告并自动回退到本机最高档(同一份二进制/配置可
// 直接部署到新老机器)。非 x86-64 平台(如 Apple Silicon)一律 scalar。
//
// init() 必须在主线程、任何光栅化(含 svgPrepare 预热)之前调用一次;
// 之后内核指针只读, 并行光栅化线程直接解引用, 无锁无竞态。
// ============================================================================

namespace mxl {
namespace simd {

enum class Level { Scalar = 0, Avx2 = 1, Avx512 = 2 };

// 解析模式词法(auto/scalar/avx2/avx512, 大小写不敏感)。非法返回 false。
bool parseMode(const QString &s, QString &normalized);

// 本机 CPU+OS 支持的最高档 (CPUID leaf1/leaf7 + XGETBV XCR0)。
Level maxAvailable();

// 档位名(ASCII 技术标识, 不翻译): "scalar" / "avx2" / "avx512"
const char *levelName(Level lv);

// 按请求模式选核。mode 非法时按 auto 兜底(调用方已先经 parseMode 校验)。
void init(const QString &mode);

Level active();          // 实际生效档
bool fellBack();         // 显式请求的档本机不支持, 已降档
QString requested();     // 归一化后的请求 (auto/scalar/avx2/avx512)
RowFn rowKernel();       // 当前行核指针(init 后只读)

// 大页阈值: 输出灰度图 >= 16MB 时改用非临时写(NT store)变体。
// 小页输出留在 LLC, 后续 JPEG/PNG 编码直接缓存命中; 大页(尤其多线程
// 并发光栅化时聚合工作集远超 LLC)NT 写跳过 RFO 直写 DRAM 更划算,
// 正好利用服务器 DDR5 的写带宽。scalar 档无 NT 变体, 退回普通核。
inline constexpr qint64 kStreamMinBytes = 16 * 1024 * 1024;

// 按输出字节数选核: >= kStreamMinBytes 用 streaming 变体, 否则普通核。
RowFn rowKernelFor(qint64 outBytes);

} // namespace simd
} // namespace mxl