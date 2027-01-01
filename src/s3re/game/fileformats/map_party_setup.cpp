// The team setups of a map (chunk 3; re/file_formats.md, re/game_setup.md).

#include "containers/vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kHeaderChunk = 1;      // the map header: +0xc the number of player slots
constexpr std::uint32_t kPartySetupChunk = 3;  // the team setups (one per subIndex)
constexpr std::uint8_t kNoParty = 0xff;
constexpr std::uint8_t kComputerSlot = 2;

}  // namespace

S3RE_METHOD(0x004a67c0, fileformats::CMapFile::ReadPartySetup);

// Reads a map's team setup: how many player slots each party has and how many of them are computer players (type 2), so
// the game setup can show and fill the teams. The empty parties at the end are cut off.
std::uint32_t fileformats::CMapFile::ReadPartySetup(std::uint32_t subIndex, containers::Vector<int>& parties,
                                                    containers::Vector<int>& computers, std::uint8_t* hasComputer) {
    const auto* const header = static_cast<const fileformats::MapInfoChunk*>(this->GetChunk(kHeaderChunk, 0));
    const auto slotCount = static_cast<std::int32_t>(header->slot_count);
    this->ReleaseChunk(kHeaderChunk, 0);
    const auto* const setup =
        static_cast<const fileformats::MapTeamSetupChunk*>(this->GetChunk(kPartySetupChunk, subIndex));

    // One zero per slot in both vectors.
    parties.Clear();
    computers.Clear();
    for (std::int32_t k = 0; k < slotCount; ++k) {
        parties.Append(0);
        computers.Append(0);
    }

    // Count the slots of each party (0xff: none).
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

    // Cut the empty parties at the end.
    std::uint32_t used = parties.size();
    while (used > 0 && parties[used - 1] == 0) {
        --used;
    }
    parties.Shorten(used);
    computers.Shorten(used);

    const std::uint32_t released = this->ReleaseChunk(kPartySetupChunk, subIndex);
    return (released & 0xFFFFFF00u) | 1;
}

}  // namespace s3re::game
