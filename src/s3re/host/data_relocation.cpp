// Relocation of the pointers in our copies of S3.EXE's data (standalone
// stage 3, step 5).
//
// S3.EXE has no relocations; tools/data_pointers.py finds the words of its
// .rdata and .data that hold pointers (from the compiler's structures,
// re/functions.csv, re/globals.csv and the strings) and lists them in
// host/data_pointers.cpp. In the direct build the host copies both sections
// (host/our_data.cpp) and, once its jumps are written, rewrites each listed
// word in the copies:
//   - an address in .rdata or .data: the same offset in our copy;
//   - an address in .text: the target of the host's `jmp rel32` there (our
//     function); a start the breakpoint handler dispatches (no room for a
//     jump) keeps S3.EXE's address.
// Our vtable copies (msvc6/vtable_tables.cpp) keep the original's RTTI
// locator in their slot -1; it moves to our copy too.

#include "host/data_relocation.h"

#include "game/global_access.h"
#include "log.h"
#include "msvc6/vtable_tables.h"

#include <windows.h>

#include <cstring>

namespace s3re::host {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

namespace {

constexpr std::uintptr_t kCodeBegin = 0x00401000;
constexpr std::uintptr_t kCodeEnd = 0x00655000;  // raw-ok: end of .text
constexpr std::uint8_t kJumpRel32Opcode = 0xE9;
constexpr std::uintptr_t kJumpSize = 5;

bool InCode(std::uintptr_t address) {
    return address >= kCodeBegin && address < kCodeEnd;
}

bool InImageData(std::uintptr_t address) {
    return game::OurDataAddress(address) != address;
}

// The function the host's jump at `address` goes to, or 0.
std::uintptr_t JumpTarget(std::uintptr_t address) {
    const auto* code = reinterpret_cast<const std::uint8_t*>(address);
    if (code[0] != kJumpRel32Opcode) {
        return 0;
    }
    std::int32_t rel = 0;
    std::memcpy(&rel, code + 1, 4);
    return address + kJumpSize + static_cast<std::uintptr_t>(rel);
}

unsigned g_locators = 0;

void RelocateLocator(const game::vtables::OurVtable& vtable) {
    auto* const locator = const_cast<std::uintptr_t*>(&vtable.table[0]);
    DWORD old = 0;
    VirtualProtect(locator, sizeof(*locator), PAGE_READWRITE, &old);
    *locator = game::OurDataAddress(*locator);
    VirtualProtect(locator, sizeof(*locator), old, &old);
    ++g_locators;
}

// The check (S3RE_HOST_GUARD_DATA=1 in the environment): S3.EXE's own
// .rdata and .data become inaccessible, so code that still reads or writes
// the original's data (a pointer the relocation missed, an address our code
// names without the mapping) faults there and the host logs the address.
// Not by default: the original's data stays as it was.
void GuardOriginalDataIfAsked() {
    char value[8] = {};
    if (GetEnvironmentVariableA("S3RE_HOST_GUARD_DATA", value, sizeof(value)) == 0 || value[0] != '1') {
        return;
    }
    constexpr std::uintptr_t kGuardBegin = 0x00655000;  // raw-ok: .rdata
    constexpr std::uintptr_t kGuardEnd = 0x007eb000;    // raw-ok: the end of .data (.rsrc stays)
    DWORD old = 0;
    const BOOL ok =
        VirtualProtect(reinterpret_cast<void*>(kGuardBegin), kGuardEnd - kGuardBegin, PAGE_NOACCESS, &old);
    S3RE_LOG("host: S3.EXE's .rdata and .data made inaccessible (S3RE_HOST_GUARD_DATA): %s",
             ok ? "done" : "FAILED");
}

}  // namespace

void RelocateOurData() {
    std::size_t count = 0;
    const std::uint32_t* const words = DataPointers(&count);
    unsigned toData = 0;
    unsigned toCode = 0;
    unsigned kept = 0;
    unsigned unexpected = 0;
    for (std::size_t k = 0; k < count; ++k) {
        auto* const word = reinterpret_cast<std::uint32_t*>(game::OurDataAddress(words[k]));
        const std::uint32_t value = *word;
        if (InImageData(value)) {
            *word = static_cast<std::uint32_t>(game::OurDataAddress(value));
            ++toData;
        } else if (InCode(value)) {
            const std::uintptr_t target = JumpTarget(value);
            if (target != 0) {
                *word = static_cast<std::uint32_t>(target);
                ++toCode;
            } else {
                ++kept;
            }
        } else {
            ++unexpected;  // the host changed it (none expected)
        }
    }
    // Our vtable copies: slot -1, the RTTI locator.
    game::vtables::ForEachOurVtable(RelocateLocator);
    GuardOriginalDataIfAsked();
    S3RE_LOG("host: %u pointers in our copies of S3.EXE's data relocated (%u to data, %u to our functions, "
             "%u to starts the breakpoint handler dispatches kept, %u unexpected); %u vtable RTTI locators",
             static_cast<unsigned>(count), toData, toCode, kept, unexpected, g_locators);
}

#else

void RelocateOurData() {}

#endif

}  // namespace s3re::host
