// Our copies of S3.EXE's .data and .rdata (standalone stage 3, steps 4
// and 5; see game/global_access.h): the direct build's game variables,
// constant tables and texts live here. The host reads S3.EXE's image data
// file into a block of memory; they are filled from it (CopyOurData) before
// any of our code reads or writes them.

#include "host/our_data.h"

#include "game/global_access.h"
#include "log.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace s3re::game {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
alignas(4096) std::uint8_t g_ourData[kDataBytes];
alignas(4096) std::uint8_t g_ourRdata[kRdataBytes];
alignas(16) std::uint8_t g_ourCodeData[kCodeDataBytes];

std::uintptr_t VariableAddress(std::uintptr_t address) {
    std::size_t count = 0;
    const GameVariableRow* const rows = GameVariables(&count);
    const GameVariableRow* const next = std::upper_bound(
        rows, rows + count, address, [](std::uintptr_t a, const GameVariableRow& row) { return a < row.address; });
    if (next != rows) {
        const GameVariableRow& row = next[-1];
        if (address - row.address < row.bytes) {
            return reinterpret_cast<std::uintptr_t>(row.storage) + (address - row.address);
        }
    }
    return OurDataAddress(address);
}

bool InVariable(std::uintptr_t address) {
    std::size_t count = 0;
    const GameVariableRow* const rows = GameVariables(&count);
    return std::any_of(rows, rows + count, [address](const GameVariableRow& row) {
        return address - reinterpret_cast<std::uintptr_t>(row.storage) < row.bytes;
    });
}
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
    // S3.EXE's import slots (the start of .rdata): the game calls Windows
    // through g_import... variables instead.
    constexpr std::size_t kImportSlotBytes = 0x38c;  // up to 0x655384 and the closing zero (raw-ok)
    constexpr int kUnusedSlotByte = 0xDD;
    std::memset(game::g_ourRdata, kUnusedSlotByte, kImportSlotBytes);
    FillGameImports();
    // The variables get their initial values; their places in the copies are
    // overwritten, so that code that still uses one shows.
    std::size_t count = 0;
    const game::GameVariableRow* const rows = game::GameVariables(&count);
    for (std::size_t k = 0; k < count; ++k) {
        CopyFromImage(rows[k].storage, rows[k].address, rows[k].bytes);
        std::memset(rows[k].storage + rows[k].bytes, game::kRedZoneByte, game::kRedZoneBytes);
    }
    constexpr int kStaleByte = 0xDD;
    for (std::size_t k = 0; k < count; ++k) {
        const std::uintptr_t offset = rows[k].address - game::kDataBegin;
        if (offset < game::kDataBytes) {
            std::memset(game::g_ourData + offset, kStaleByte,
                        (std::min<std::size_t>)(rows[k].bytes, game::kDataBytes - offset));
        }
    }
    S3RE_LOG("host: %u variables of our own filled with S3.EXE's initial values", static_cast<unsigned>(count));
    return true;
#else
    return false;
#endif
}

void CheckVariables() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    std::size_t count = 0;
    const game::GameVariableRow* const rows = game::GameVariables(&count);
    unsigned damaged = 0;
    for (std::size_t k = 0; k < count; ++k) {
        const std::uint8_t* const zone = rows[k].storage + rows[k].bytes;
        for (std::size_t i = 0; i < game::kRedZoneBytes; ++i) {
            if (zone[i] != game::kRedZoneByte) {
                S3RE_LOG("host: VARIABLE TOO SMALL: %s (0x%x, %u bytes) was written past its end, at +0x%x",
                         rows[k].name, static_cast<unsigned>(rows[k].address), static_cast<unsigned>(rows[k].bytes),
                         static_cast<unsigned>(rows[k].bytes + i));
                ++damaged;
                break;
            }
        }
    }
    S3RE_LOG("host: %u variables checked, %u written past their end", static_cast<unsigned>(count), damaged);
#endif
}

}  // namespace s3re::host
