// Where the program keeps what S3.EXE has in its data sections (game/global_access.h): variables, constant tables and
// texts with storage of their own. S3.EXE's image data file is read into a block of memory; variables and tables are
// filled from it (CopyOurData) before any of our code reads or writes them.

#include "host/components.h"
#include "system/environment_variables.h"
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

namespace {

// Everything of S3.EXE's data that has storage of its own in our program.
struct Place {
    std::uintptr_t address;  // in S3.EXE
    std::uintptr_t storage;  // ours
    std::size_t bytes;       // in S3.EXE
    bool widened;            // its fields are at other places in ours
};

struct Places {
    std::vector<Place> byAddress;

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
        std::sort(byAddress.begin(), byAddress.end(),
                  [](const Place& a, const Place& b) { return a.address < b.address; });
    }

private:
    // `original`, `ours`: its bytes in S3.EXE and in our program (more if it
    // holds pointers).
    void Add(std::uintptr_t address, std::uintptr_t storage, std::size_t original, std::size_t ours) {
        byAddress.push_back({address, storage, original, ours != original});
    }
};

Places& OurPlaces() {
    static Places places;  // (also used by initializers of other files)
    return places;
}

// Where an object at `address` belongs among them.
std::vector<Place>::iterator PlaceAfter(std::uintptr_t address) {
    std::vector<Place>& places = OurPlaces().byAddress;
    return std::upper_bound(places.begin(), places.end(), address,
                            [](std::uintptr_t a, const Place& place) { return a < place.address; });
}

// The object whose bytes in S3.EXE contain `address`, or null.
const Place* FindPlace(std::uintptr_t address) {
    const auto next = PlaceAfter(address);
    if (next == OurPlaces().byAddress.begin()) {
        return nullptr;
    }
    const Place& place = next[-1];
    return address - place.address < place.bytes ? &place : nullptr;
}

}  // namespace

std::uintptr_t VariableAddress(std::uintptr_t address) {
    const Place* const place = FindPlace(address);
    if (place != nullptr && place->widened && address != place->address) {
        S3RE_LOG("host: 0x%08x is inside a variable with pointers (0x%08x), which has another layout in our program",
                 static_cast<unsigned>(address), static_cast<unsigned>(place->address));
        s3re::log::Close();
        KillProgram(0xC4);
    }
    return place != nullptr ? place->storage + (address - place->address) : address;
}

bool CopiedAsItIs(std::uintptr_t address) {
    const Place* const place = FindPlace(address);
    return place != nullptr && !place->widened;
}

std::uintptr_t AddTableString(std::uintptr_t address, const char* text) {
    static std::deque<std::string> strings;  // (a deque: they stay where they are)
    const std::string& ours = strings.emplace_back(text);
    const Place place{address, reinterpret_cast<std::uintptr_t>(ours.c_str()), ours.size() + 1, false};
    OurPlaces().byAddress.insert(PlaceAfter(address), place);
    return place.storage;
}

}  // namespace s3re::game

namespace s3re::host {

namespace {

constexpr std::uintptr_t kPreferredBase = 0x00400000;  // raw-ok: S3.EXE's image base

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

}  // namespace

std::uintptr_t ImageBase() {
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
}

bool CopyOurData() {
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
}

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

void CheckVariables() {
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
}

}  // namespace s3re::host
