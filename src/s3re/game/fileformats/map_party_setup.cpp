// Dirk::CMapFile::ReadPartySetup (0x004a67c0; source range SaveGames.cpp ..
// Text.cpp): the party (team) setup of a map, read by the game setup
// dialog (CGameSetupDialog::ApplyTeamSetup 0x48a150), the campaign start,
// the `-map` start (Menus::CDrawThread::Update 0x493880) and 0x4753c0.
// re/file_formats.md (chunk 3/sub), re/game_setup.md.
//
// thiscall (subIndex, parties, computers, hasComputer) ret 0x10, ECX = the
// CMapFile; `parties` and `computers` are Watcom WCValOrderedVector<int>
// (watcom/vector_base.h), `hasComputer` a bool:
//   1. count = the int at +0xc of chunk 1 (GetChunk(1, 0), released again
//      at once): the map's number of player slots.
//   2. chunk 3/subIndex (GetChunk(3, subIndex)): its slots, two bytes each
//      from +0x29: party, type (type 2 = a computer player).
//   3. Both vectors resize(0) (0x429a00) and length 0; then, if count > 0
//      (signed), `count` times insertAt(length, &zero) (0x428d10) on each.
//   4. For each slot whose party is not 0xff: parties[party] += 1 (the index
//      through operator[]'s check 0x428ee0, the data re-read after it); a
//      computer slot also computers[party] += 1 and *hasComputer = 1.
//   5. The empty parties at the end are cut: the last index whose parties
//      entry is not 0 (operator[]'s check inlined; the index never leaves
//      the vector, see below) gives n = that + 1 (0 when all are 0), and
//      both vectors are resized to n inline: a new block of n entries (none
//      for 0; operator new failing: the library's empty error hook, the
//      vector unchanged), the first min(filled, n) (signed) copied with the
//      destination null-checked, the old block freed, filled, data,
//      capacity, and length clamped to n (unsigned).
//   6. ReleaseChunk(3, subIndex). AL = 1; the upper bytes of EAX are
//      ReleaseChunk's (callers test AL).
// The out-of-range part of the inlined index check in step 5 (on an empty
// vector: grow to one entry, the vtable's slot 1, length 1) is dead: the
// loop starts at length - 1 and stops at 0, so it is written as a plain
// read (each read with the original's 32-bit address wrap).

#include "containers/vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using fileformats::CMapFile;

namespace {

constexpr std::uint32_t kHeaderChunk = 1;      // the map header: +0xc the number of player slots
constexpr std::uint32_t kPartySetupChunk = 3;  // the team setups (one per subIndex)
constexpr std::uint8_t kNoParty = 0xff;
constexpr std::uint8_t kComputerSlot = 2;

}  // namespace

S3RE_METHOD(0x004a67c0, fileformats::CMapFile::ReadPartySetup);

// Purpose: Reads a map's team setup: how many player slots each party has
// and how many of them are computer players, so the game setup can show
// and fill the teams.
std::uint32_t fileformats::CMapFile::ReadPartySetup(std::uint32_t subIndex, containers::Vector<int>& parties,
                                                    containers::Vector<int>& computers, std::uint8_t* hasComputer) {
    const auto* const header = static_cast<const fileformats::MapInfoChunk*>(this->GetChunk(kHeaderChunk, 0));
    const auto slotCount = static_cast<std::int32_t>(header->slot_count);
    this->ReleaseChunk(kHeaderChunk, 0);
    const auto* const setup =
        static_cast<const fileformats::MapTeamSetupChunk*>(this->GetChunk(kPartySetupChunk, subIndex));

    // Step 3: one zero per slot in both vectors.
    parties.Clear();
    computers.Clear();
    for (std::int32_t k = 0; k < slotCount; ++k) {
        parties.Append(0);
        computers.Append(0);
    }

    // Step 4: count the slots of each party.
    for (std::int32_t k = 0; k < slotCount; ++k) {
        const std::uint8_t party = setup->slots[k].party;
        const std::uint8_t type = setup->slots[k].type;
        if (party == kNoParty) {
            continue;
        }
        ++parties.At(party);
        if (type == kComputerSlot) {
            ++computers.At(party);
            *hasComputer = 1;
        }
    }

    // Step 5: cut the empty parties at the end.
    std::uint32_t used = parties.size();
    while (used > 0 && parties[used - 1] == 0) {
        --used;
    }
    parties.Shorten(used);
    computers.Shorten(used);

    const std::uint32_t released = this->ReleaseChunk(kPartySetupChunk, subIndex);
    return (released & 0xFFFFFF00u) | 1;  // AL = true
}

}  // namespace s3re::game
