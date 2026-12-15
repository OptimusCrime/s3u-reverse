// Our copies of S3.EXE's .data and .rdata (standalone stage 3, steps 4
// and 5; see game/global_access.h): the direct build's game variables,
// constant tables and texts live here. The host reads S3.EXE's image data
// file into a block of memory; they are filled from it (CopyOurData) before
// any of our code reads or writes them.

#include "host/our_data.h"

#include "game/global_access.h"

#include <windows.h>

#include <cstdio>
#include <cstring>

namespace s3re::game {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
alignas(4096) std::uint8_t g_ourData[kDataBytes];
alignas(4096) std::uint8_t g_ourRdata[kRdataBytes];
alignas(16) std::uint8_t g_ourCodeData[kCodeDataBytes];
#endif

}  // namespace s3re::game

namespace s3re::host {

namespace {

constexpr std::uintptr_t kPreferredBase = 0x00400000;  // raw-ok: S3.EXE's image base

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
void CopyFromImage(void* to, std::uintptr_t address, std::size_t bytes) {
    std::memcpy(to, reinterpret_cast<const void*>(ImageBase() + (address - kPreferredBase)), bytes);
}
#endif

}  // namespace

std::uintptr_t ImageBase() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    static const std::uintptr_t base = [] {
        char text[16] = {};
        unsigned value = 0;
        const DWORD length = GetEnvironmentVariableA("S3RE_HOST_BLOCK", text, sizeof(text));
        if (length == 0 || length >= sizeof(text) || sscanf_s(text, "%x", &value) != 1) {
            return kPreferredBase;
        }
        return static_cast<std::uintptr_t>(value);
    }();
    return base;
#else
    return kPreferredBase;
#endif
}

bool CopyOurData() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    CopyFromImage(game::g_ourData, game::kDataBegin, game::kDataBytes);
    CopyFromImage(game::g_ourRdata, game::kRdataBegin, game::kRdataBytes);
    CopyFromImage(game::g_ourCodeData, game::kCodeDataBegin, game::kCodeDataBytes);
    return true;
#else
    return false;
#endif
}

}  // namespace s3re::host
