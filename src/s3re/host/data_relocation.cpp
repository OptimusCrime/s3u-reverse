// Relocation of the pointers in our variables and constant tables
// (standalone stage 3, steps 5 and 11).
//
// S3.EXE has no relocations; tools/data_pointers.py finds the words of its
// .rdata and .data that hold pointers (from the compiler's structures,
// re/functions.csv, re/globals.csv and the strings) and lists them in
// host/data_pointers.cpp. In the direct build our variables and tables are
// filled from S3.EXE's (host/our_data.cpp); once the host knows our
// functions, each listed word in them is rewritten:
//   - the address of a variable, table or text of ours: where that is;
//   - an address in .text: our function for it (host::CodeTarget); one we
//     don't provide (S3.EXE's C runtime startup) keeps S3.EXE's address, and
//     calling it would fault;
//   - any other address in .rdata or .data: a string only tables point to
//     (map lists, error names, day names), which gets storage of its own.
// (The class data our vtables and exceptions use is msvc6/class_data.cpp.)

#include "host/data_relocation.h"
#include "host/host_mode.h"

#include "game/global_access.h"
#include "host/our_data.h"
#include "log.h"

#include <cstring>

namespace s3re::host {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

namespace {

constexpr std::uintptr_t kCodeBegin = 0x00401000;
constexpr std::uintptr_t kCodeEnd = 0x00655000;  // raw-ok: end of .text
constexpr std::uintptr_t kDataEnd = 0x007eaac8;  // raw-ok: end of .data
// dinput.lib's mouse format: seven object formats and the data format.
constexpr std::uintptr_t kMouseFormatBegin = 0x0062eef0;  // raw-ok
constexpr std::uintptr_t kMouseFormatEnd = 0x0062ef78;    // raw-ok
constexpr std::uintptr_t kPreferredBase = 0x00400000;  // raw-ok: S3.EXE's image base

bool InCode(std::uintptr_t address) {
    return address >= kCodeBegin && address < kCodeEnd;
}

bool InImageData(std::uintptr_t address) {
    return address >= game::kRdataBegin && address < kDataEnd;
}

// The string at `address` in the image block, or null for anything else
// (the longest the tables point to has 60 characters).
const char* ImageString(std::uintptr_t address) {
    constexpr std::size_t kLongest = 256;
    const char* const text = reinterpret_cast<const char*>(ImageBase() + (address - kPreferredBase));
    return strnlen(text, kLongest) < kLongest ? text : nullptr;
}

}  // namespace

void RelocateOurData() {
    std::size_t count = 0;
    const std::uint32_t* const words = DataPointers(&count);
    unsigned toData = 0;
    unsigned toCode = 0;
    unsigned toStrings = 0;
    unsigned kept = 0;
    const auto relocate = [&](std::uintptr_t original) {
        const std::uintptr_t place = game::VariableAddress(original);
        if (place == original) {
            return;  // not in anything of ours
        }
        auto* const word = reinterpret_cast<std::uint32_t*>(place);
        const std::uint32_t value = *word;
        // (Our data first: dinput.lib's mouse format is data in .text.)
        if (const std::uintptr_t ours = game::VariableAddress(value); ours != value) {
            *word = static_cast<std::uint32_t>(ours);
            ++toData;
        } else if (InCode(value)) {
            const std::uintptr_t target = CodeTarget(value);
            if (target != 0) {
                *word = static_cast<std::uint32_t>(target);
                ++toCode;
            } else {
                ++kept;
            }
        } else if (InImageData(value)) {
            if (const char* const text = ImageString(value)) {
                *word = static_cast<std::uint32_t>(game::AddTableString(value, text));
                ++toStrings;
            }
        }
    };
    for (std::size_t k = 0; k < count; ++k) {
        relocate(words[k]);
    }
    // The mouse data format in .text: its object formats' GUID pointers (its
    // other words are sizes and flags).
    for (std::uintptr_t word = kMouseFormatBegin; word < kMouseFormatEnd; word += sizeof(std::uint32_t)) {
        relocate(word);
    }
    S3RE_LOG("host: pointers in our data relocated: %u to data, %u to our functions (%u to functions we do not "
             "provide kept), %u strings added",
             toData, toCode, kept, toStrings);
}

#else

void RelocateOurData() {}

#endif

}  // namespace s3re::host
