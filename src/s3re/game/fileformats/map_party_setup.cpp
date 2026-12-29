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

#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using fileformats::CMapFile;
using watcom::VectorBase;

// Our replacements called here (S3RE_CALL, game/call.h).
fileformats::ChunkHeader* __fastcall CMapFile_GetChunk(CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);  // map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);  // map_file.cpp

namespace {

constexpr std::uintptr_t kGetChunk = 0x004a60f0;      // Dirk::CMapFile::GetChunk (ours)
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;  // Dirk::CMapFile::ReleaseChunk (ours)

constexpr std::uint32_t kHeaderChunk = 1;       // the map header: +0xc the number of player slots
constexpr std::uint32_t kPartySetupChunk = 3;   // the team setups (one per subIndex)
constexpr std::uint8_t kNoParty = 0xff;
constexpr std::uint8_t kComputerSlot = 2;

using VectorResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using VectorInsertAtFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t index,
                                                    const std::int32_t* value);
using VectorIndexFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index);

std::int32_t& Entry(const VectorBase& vector, std::uint32_t index) {
    return static_cast<std::int32_t*>(vector.data)[index];
}

// operator[] with the library's index check (0x428ee0), then the entry.
std::int32_t& CheckedEntry(VectorBase* vector, std::int32_t index) {
    const std::uint32_t at = vector->Index(index);
    return Entry(*vector, at);
}

// 0x4a6931..0x4a6a0d: the inlined resize(n) with the length clamp.
void ResizeInline(VectorBase* vector, std::uint32_t n) {
    const std::int32_t keep = vector->filled < static_cast<std::int32_t>(n) ? vector->filled
                                                                          : static_cast<std::int32_t>(n);
    std::int32_t* block = nullptr;
    if (n != 0) {
        block = static_cast<std::int32_t*>(msvc6::GameOperatorNew(n * 4));
        if (block == nullptr) {
            return;  // (the original calls the library's empty error hook 0x59f200)
        }
        for (std::int32_t k = 0; k < keep; ++k) {
            std::int32_t* const to = block + k;
            if (to != nullptr) {  // placement new's null check
                *to = Entry(*vector, static_cast<std::uint32_t>(k));
            }
        }
    }
    msvc6::GameOperatorDelete(vector->data);
    vector->filled = keep;
    vector->data = block;
    vector->capacity = n;
    if (vector->length > n) {
        vector->length = n;
    }
}

}  // namespace

std::uint32_t __fastcall CMapFile_ReadPartySetup(CMapFile* self, void* edx, std::uint32_t subIndex,
                                                 VectorBase* parties, VectorBase* computers,
                                                 std::uint8_t* hasComputer);

using ReadPartySetupFn = decltype(&CMapFile_ReadPartySetup);
S3RE_HOOK(0x004a67c0, CMapFile_ReadPartySetup, ReadPartySetupFn, Original_CMapFile_ReadPartySetup,
          CMapFile_ReadPartySetup);

// Purpose: Reads a map's team setup: how many player slots each party has
// and how many of them are computer players, so the game setup can show
// and fill the teams.
std::uint32_t __fastcall CMapFile_ReadPartySetup(CMapFile* self, void* /*edx*/, std::uint32_t subIndex,
                                                 VectorBase* parties, VectorBase* computers,
                                                 std::uint8_t* hasComputer) {
    const auto getChunk = S3RE_CALL(kGetChunk, CMapFile_GetChunk);
    const auto releaseChunk = S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk);
    const auto* const header = static_cast<const fileformats::MapInfoChunk*>(getChunk(self, nullptr, kHeaderChunk, 0));
    const auto slotCount = static_cast<std::int32_t>(header->slot_count);
    releaseChunk(self, nullptr, kHeaderChunk, 0);
    const auto* const setup =
        static_cast<const fileformats::MapTeamSetupChunk*>(getChunk(self, nullptr, kPartySetupChunk, subIndex));

    // Step 3: one zero per slot in both vectors.
    parties->Resize(0);
    parties->length = 0;
    computers->Resize(0);
    computers->length = 0;
    for (std::int32_t k = 0; k < slotCount; ++k) {
        watcom::IntVectorOf(parties)->Append(0);
        watcom::IntVectorOf(computers)->Append(0);
    }

    // Step 4: count the slots of each party.
    for (std::int32_t k = 0; k < slotCount; ++k) {
        const std::uint8_t party = setup->slots[k].party;
        const std::uint8_t type = setup->slots[k].type;
        if (party == kNoParty) {
            continue;
        }
        ++CheckedEntry(parties, party);
        if (type == kComputerSlot) {
            ++CheckedEntry(computers, party);
            *hasComputer = 1;
        }
    }

    // Step 5: cut the empty parties at the end.
    std::int32_t last = static_cast<std::int32_t>(parties->length) - 1;
    while (last >= 0 && Entry(*parties, static_cast<std::uint32_t>(last)) == 0) {
        --last;
    }
    const auto used = static_cast<std::uint32_t>(last + 1);
    ResizeInline(parties, used);
    ResizeInline(computers, used);

    const std::uint32_t released = releaseChunk(self, nullptr, kPartySetupChunk, subIndex);
    return (released & 0xFFFFFF00u) | 1;  // AL = true
}

}  // namespace s3re::game
