// Relocation of the pointers in our copies of S3.EXE's data (standalone
// stage 3, step 5).
//
// S3.EXE has no relocations; tools/data_pointers.py finds the words of its
// .rdata and .data that hold pointers (from the compiler's structures,
// re/functions.csv, re/globals.csv and the strings) and lists them in
// host/data_pointers.cpp. In the direct build the host copies both sections
// (host/our_data.cpp) and, once it knows our functions, rewrites each listed
// word in the copies:
//   - an address in .rdata or .data: the same offset in our copy;
//   - an address in .text: our function for it (host::CodeTarget); one we
//     don't provide (S3.EXE's C runtime startup) keeps S3.EXE's address, and
//     calling it would fault.
// Our vtable copies (msvc6/vtable_tables.cpp) keep the original's RTTI
// locator in their slot -1; it moves to our copy too.

#include "host/data_relocation.h"
#include "host/host_mode.h"

#include "game/global_access.h"
#include "log.h"
#include "msvc6/vtable_tables.h"

#include <windows.h>

namespace s3re::host {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

namespace {

constexpr std::uintptr_t kCodeBegin = 0x00401000;
constexpr std::uintptr_t kCodeEnd = 0x00655000;  // raw-ok: end of .text

bool InCode(std::uintptr_t address) {
    return address >= kCodeBegin && address < kCodeEnd;
}

bool InImageData(std::uintptr_t address) {
    return game::VariableAddress(address) != address;
}

unsigned g_locators = 0;

void RelocateLocator(const game::vtables::OurVtable& vtable) {
    auto* const locator = const_cast<std::uintptr_t*>(&vtable.table[0]);
    DWORD old = 0;
    VirtualProtect(locator, sizeof(*locator), PAGE_READWRITE, &old);
    *locator = game::VariableAddress(*locator);
    VirtualProtect(locator, sizeof(*locator), old, &old);
    ++g_locators;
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
        auto* const word = reinterpret_cast<std::uint32_t*>(game::VariableAddress(words[k]));
        const std::uint32_t value = *word;
        if (InImageData(value)) {
            *word = static_cast<std::uint32_t>(game::VariableAddress(value));
            ++toData;
        } else if (InCode(value)) {
            const std::uintptr_t target = CodeTarget(value);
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
    S3RE_LOG("host: %u pointers in our copies of S3.EXE's data relocated (%u to data, %u to our functions, "
             "%u to functions we do not provide kept, %u unexpected); %u vtable RTTI locators",
             static_cast<unsigned>(count), toData, toCode, kept, unexpected, g_locators);
}

#else

void RelocateOurData() {}

#endif

}  // namespace s3re::host
