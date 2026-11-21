#pragma once
#include <cstdint>
namespace gem5 {
inline bool isPowerOf2(uint64_t n) { return n && !(n & (n - 1)); }
inline int ceilLog2(uint64_t n) { int l = 0; while ((1ULL << l) < n) ++l; return l; }
}
