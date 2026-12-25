// Where the direct build keeps what S3.EXE has in its data sections
// (standalone stage 3, steps 4 to 11; game/global_access.h): variables,
// constant tables and texts with storage of their own. The host reads
// S3.EXE's image data file into a block of memory; variables and tables are
// filled from it (CopyOurData) before any of our code reads or writes them.

#include "common/word_size.h"
#include "host/components.h"
#include "system/environment_variables.h"
#include "host/registry_view.h"
#include "host/our_data.h"

#include "game/global_access.h"
#include "log.h"
#include "system/c_library.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

namespace s3re::game {

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
namespace {

// Everything of S3.EXE's data that has storage of its own in our program.
struct Place {
    std::uintptr_t address;  // in S3.EXE
    std::uintptr_t storage;  // ours
    std::size_t bytes;       // in the one or the other
    bool widened;            // its fields are at other places in ours
};

struct Places {
    std::vector<Place> by_address;
    std::vector<Place> by_storage;

    Places() {
        std::size_t count = 0;
        const GameVariableRow* const variables = GameVariables(&count);
        for (std::size_t k = 0; k < count; ++k) {
            Add(variables[k].address, reinterpret_cast<std::uintptr_t>(variables[k].storage), variables[k].original,
                variables[k].bytes);
        }
        const GameTextRow* const texts = GameTexts(&count);
        for (std::size_t k = 0; k < count; ++k) {
            Add(texts[k].address, reinterpret_cast<std::uintptr_t>(texts[k].text), texts[k].bytes, texts[k].bytes);
        }
        const GameConstantRow* const constants = GameConstants(&count);
        for (std::size_t k = 0; k < count; ++k) {
            Add(constants[k].address, reinterpret_cast<std::uintptr_t>(constants[k].storage) + kConstantMargin,
                constants[k].original, constants[k].bytes);
        }
        std::sort(by_address.begin(), by_address.end(),
                  [](const Place& a, const Place& b) { return a.address < b.address; });
        std::sort(by_storage.begin(), by_storage.end(),
                  [](const Place& a, const Place& b) { return a.storage < b.storage; });
    }

private:
    // `original`, `ours`: its bytes in S3.EXE and in our program (more in a
    // 64-bit build if it holds pointers).
    void Add(std::uintptr_t address, std::uintptr_t storage, std::size_t original, std::size_t ours) {
        by_address.push_back({address, storage, original, ours != original});
        by_storage.push_back({address, storage, ours, ours != original});
    }
};

Places& OurPlaces() {
    static Places places;  // (also used by initializers of other files)
    return places;
}

// The place whose range, starting at `Start`, contains `address`, or null.
template <std::uintptr_t Place::*Start>
const Place* FindPlace(const std::vector<Place>& places, std::uintptr_t address) {
    const auto next = std::upper_bound(places.begin(), places.end(), address,
                                       [](std::uintptr_t a, const Place& place) { return a < place.*Start; });
    if (next == places.begin()) {
        return nullptr;
    }
    const Place& place = next[-1];
    return address - place.*Start < place.bytes ? &place : nullptr;
}

}  // namespace

std::uintptr_t VariableAddress(std::uintptr_t address) {
    const Place* const place = FindPlace<&Place::address>(OurPlaces().by_address, address);
#if S3RE_64BIT()
    if (place != nullptr && place->widened && address != place->address) {
        S3RE_LOG("host: 0x%08x is inside a variable with pointers (0x%08x), which has another layout in 64 bits",
                 static_cast<unsigned>(address), static_cast<unsigned>(place->address));
        s3re::log::Close();
        KillProgram(0xC4);
    }
#endif
    return place != nullptr ? place->storage + (address - place->address) : address;
}

bool CopiedAsItIs(std::uintptr_t address) {
    const Place* const place = FindPlace<&Place::address>(OurPlaces().by_address, address);
    return place != nullptr && !place->widened;
}

bool InOurData(std::uintptr_t address) {
    return FindPlace<&Place::storage>(OurPlaces().by_storage, address) != nullptr;
}

namespace {

std::vector<host::OriginalRange> g_tableStrings;

}  // namespace

std::vector<host::OriginalRange> TableStrings() {
    return g_tableStrings;
}

std::uintptr_t AddTableString(std::uintptr_t address, const char* text) {
    static std::deque<std::string> strings;  // (a deque: they stay where they are)
    const std::string& ours = strings.emplace_back(text);
    const Place place{address, reinterpret_cast<std::uintptr_t>(ours.c_str()), ours.size() + 1, false};
    g_tableStrings.push_back({address, place.bytes});
    Places& places = OurPlaces();
    places.by_address.insert(
        std::upper_bound(places.by_address.begin(), places.by_address.end(), address,
                         [](std::uintptr_t a, const Place& other) { return a < other.address; }),
        place);
    places.by_storage.insert(
        std::upper_bound(places.by_storage.begin(), places.by_storage.end(), place.storage,
                         [](std::uintptr_t a, const Place& other) { return a < other.storage; }),
        place);
    return place.storage;
}
#endif

}  // namespace s3re::game

namespace s3re::host {

namespace {

constexpr std::uintptr_t kPreferredBase = 0x00400000;  // raw-ok: S3.EXE's image base

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
// What a constant is filled from: the table with its neighbours, or just
// the table for dinput.lib's mouse format in S3.EXE's code section (its
// neighbours are code, which we neither need nor store).
struct ConstantFill {
    OriginalRange from;
    std::size_t offset;  // in its storage
};

ConstantFill FillOf(const game::GameConstantRow& row) {
    if (row.original != row.bytes) {
        return {{row.address, row.original}, game::kConstantMargin};  // widened, see WidenOurData
    }
    if (row.address < game::kRdataBegin) {
        return {{row.address, row.bytes}, game::kConstantMargin};
    }
    return {{row.address - game::kConstantMargin, row.stored}, 0};
}

void CopyFromImage(void* to, std::uintptr_t address, std::size_t bytes) {
    std::memcpy(to, reinterpret_cast<const void*>(ImageBase() + (address - kPreferredBase)), bytes);
}

// A variable or table with pointers, where ours are wider than S3.EXE's.
// Returns false if its data can't be converted (host/widen.h).
template <typename Row>
bool WidenRow(const Row& row, std::uint8_t* to) {
    if (row.original == row.bytes) {
        return true;
    }
    const auto* const from = reinterpret_cast<const std::uint8_t*>(ImageBase() + (row.address - kPreferredBase));
    if (row.widen != nullptr) {
        row.widen(to, from);
        return true;
    }
    return std::all_of(from, from + row.original, [](std::uint8_t byte) { return byte == 0; });
}
#endif

}  // namespace

std::uintptr_t ImageBase() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    static const std::uintptr_t base = [] {
        // (Set by this program itself: getenv would not see it on Windows.)
        char text[24] = {};
        if (LauncherOption("S3RE_HOST_BLOCK", text, sizeof(text)) == 0) {
            return kPreferredBase;
        }
        const unsigned long long value = std::strtoull(text, nullptr, 16);
        return value != 0 ? static_cast<std::uintptr_t>(value) : kPreferredBase;
    }();
    return base;
#else
    return kPreferredBase;
#endif
}

bool CopyOurData() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#ifndef S3RE_PORTABLE  // (it answers the system's functions itself: src/portable/system)
    FillGameImports();
#if S3RE_64BIT()
    host::InstallRegistryView();
#endif
#endif
    host::InstallOwnObjects();
    // The variables get their initial values.
    std::size_t count = 0;
    const game::GameVariableRow* const rows = game::GameVariables(&count);
    for (std::size_t k = 0; k < count; ++k) {
        if (rows[k].original == rows[k].bytes) {
            CopyFromImage(rows[k].storage, rows[k].address, rows[k].bytes);
        }
        std::memset(rows[k].storage + rows[k].bytes, game::kRedZoneByte, game::kRedZoneBytes);
    }
    std::size_t textCount = 0;
    const game::GameTextRow* const texts = game::GameTexts(&textCount);
    for (std::size_t k = 0; k < textCount; ++k) {
        if (texts[k].fill != nullptr) {
            CopyFromImage(texts[k].fill, texts[k].address, texts[k].bytes);
        }
    }
    std::size_t constantCount = 0;
    const game::GameConstantRow* const constants = game::GameConstants(&constantCount);
    for (std::size_t k = 0; k < constantCount; ++k) {
        if (constants[k].original != constants[k].bytes) {
            continue;
        }
        const ConstantFill fill = FillOf(constants[k]);
        CopyFromImage(constants[k].storage + fill.offset, fill.from.address, fill.from.bytes);
    }
    S3RE_LOG("host: %u variables, %u constants and %u texts of our own", static_cast<unsigned>(count),
             static_cast<unsigned>(constantCount), static_cast<unsigned>(textCount));
    return true;
#else
    return false;
#endif
}

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
bool WidenOurData() {
    bool ok = true;
    const auto widen = [&ok](const auto& row, std::uint8_t* to) {
        if (!WidenRow(row, to)) {
            S3RE_LOG("host: no 64-bit form for the data at 0x%08x (host/widen.h)", static_cast<unsigned>(row.address));
            ok = false;
        }
    };
    std::size_t count = 0;
    const game::GameVariableRow* const variables = game::GameVariables(&count);
    for (std::size_t k = 0; k < count; ++k) {
        widen(variables[k], variables[k].storage);
    }
    const game::GameConstantRow* const constants = game::GameConstants(&count);
    for (std::size_t k = 0; k < count; ++k) {
        widen(constants[k], constants[k].storage + game::kConstantMargin);
    }
    return ok;
}

namespace {

// What CopyOurData fills, as it fills it (the constants with their margins).
std::vector<OriginalRange> FilledRanges() {
    std::vector<OriginalRange> ranges;
    std::size_t count = 0;
    const game::GameVariableRow* const variables = game::GameVariables(&count);
    for (std::size_t k = 0; k < count; ++k) {
        ranges.push_back({variables[k].address, variables[k].original});
    }
    const game::GameTextRow* const texts = game::GameTexts(&count);
    for (std::size_t k = 0; k < count; ++k) {
        if (texts[k].fill != nullptr) {
            ranges.push_back({texts[k].address, texts[k].bytes});
        }
    }
    const game::GameConstantRow* const constants = game::GameConstants(&count);
    for (std::size_t k = 0; k < count; ++k) {
        ranges.push_back(FillOf(constants[k]).from);
    }
    return ranges;
}

}  // namespace

std::vector<OriginalRange> UsedRanges() {
    std::vector<OriginalRange> ranges = FilledRanges();
    const std::vector<OriginalRange> strings = game::TableStrings();
    ranges.insert(ranges.end(), strings.begin(), strings.end());
    std::sort(ranges.begin(), ranges.end(),
              [](const OriginalRange& a, const OriginalRange& b) { return a.address < b.address; });
    std::vector<OriginalRange> merged;
    for (const OriginalRange& range : ranges) {
        if (!merged.empty() && range.address <= merged.back().address + merged.back().bytes) {
            OriginalRange& last = merged.back();
            last.bytes = (std::max)(last.bytes, range.address + range.bytes - last.address);
        } else {
            merged.push_back(range);
        }
    }
    return merged;
}

std::uint32_t ContentsStamp() {
    // FNV-1a over the ranges (the strings follow from the tables).
    std::uint32_t hash = 0x811c9dc5u;
    const auto add = [&hash](std::size_t value) {
        for (int shift = 0; shift < 32; shift += 8) {
            hash = (hash ^ static_cast<std::uint8_t>(value >> shift)) * 0x01000193u;
        }
    };
    for (const OriginalRange& range : FilledRanges()) {
        add(range.address);
        add(range.bytes);
    }
    return hash;
}
#endif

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
