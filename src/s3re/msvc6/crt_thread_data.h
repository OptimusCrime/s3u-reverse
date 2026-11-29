#pragma once
// The MSVC 6.0 C runtime's per-thread data block (_tiddata): reached through
// _getptd (0x0062293a, TlsGetValue; allocated with calloc and initialized on
// a thread's first use). Only the fields our code uses.

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

#pragma pack(push, 1)
struct ThreadData {
    std::uint8_t unknown00[0x14];
    std::uint32_t holdrand;          // +0x14: rand's state
    std::uint8_t unknown18[0x68 - 0x18];
    void* translator;                // +0x68: _set_se_translator's function
};
#pragma pack(pop)
static_assert(offsetof(ThreadData, holdrand) == 0x14);
static_assert(offsetof(ThreadData, translator) == 0x68);

using GetPtdFn = ThreadData*(__cdecl*)();
inline const auto CrtGetPtd = reinterpret_cast<GetPtdFn>(0x0062293a);  // _getptd

}  // namespace s3re::msvc6
