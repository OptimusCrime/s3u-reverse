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

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);  // watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);    // watcom/ptr_vector.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using fileformats::CMapFile;
using watcom::VectorBase;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint8_t* __fastcall CMapFile_GetChunk(CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);  // map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);  // map_file.cpp

namespace {

constexpr std::uintptr_t kGetChunk = 0x004a60f0;      // Dirk::CMapFile::GetChunk (ours)
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;  // Dirk::CMapFile::ReleaseChunk (ours)
constexpr std::uintptr_t kVectorResize = 0x00429a00;  // WCValVector<int>::resize (ours)
constexpr std::uintptr_t kVectorInsertAt = 0x00428d10;  // WCValOrderedVector<int>::insertAt (ours)
constexpr std::uintptr_t kVectorIndex = 0x00428ee0;     // operator[]'s index check (ours)

constexpr std::uint32_t kHeaderChunk = 1;       // the map header: +0xc the number of player slots
constexpr std::uint32_t kPartySetupChunk = 3;   // the team setups (one per subIndex)
constexpr std::uint32_t kSlotCountOffset = 0x0c;
constexpr std::uint32_t kSlotsOffset = 0x29;    // two bytes per slot: party, type
constexpr std::uint8_t kNoParty = 0xff;
constexpr std::uint8_t kComputerSlot = 2;

using VectorResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using VectorInsertAtFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t index,
                                                    const std::int32_t* value);
using VectorIndexFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index);

std::int32_t& Entry(const VectorBase& vector, std::uint32_t index) {
    return *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(vector.data + index * 4));
}

// operator[] with the library's index check (0x428ee0), then the entry.
std::int32_t& CheckedEntry(VectorBase* vector, std::int32_t index) {
    const std::uint32_t at = S3RE_CALL_AS(kVectorIndex, watcom::PtrVector_Index, VectorIndexFn)(vector, nullptr, index);
    return Entry(*vector, at);
}

// 0x4a6931..0x4a6a0d: the inlined resize(n) with the length clamp.
void ResizeInline(VectorBase* vector, std::uint32_t n) {
    const std::int32_t keep = vector->filled < static_cast<std::int32_t>(n) ? vector->filled
                                                                          : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(n * 4));
        if (block == 0) {
            return;  // (the original calls the library's empty error hook 0x59f200)
        }
        for (std::int32_t k = 0; k < keep; ++k) {
            const std::uint32_t to = block + static_cast<std::uint32_t>(k) * 4;
            if (to != 0) {  // placement new's null check
                *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(to)) =
                    Entry(*vector, static_cast<std::uint32_t>(k));
            }
        }
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(vector->data)));
    vector->filled = keep;
    vector->data = block;
    vector->capacity = n;
    if (vector->length > n) {
        vector->length = n;
    }
}

}  // namespace

using ReadPartySetupFn = std::uint32_t(__fastcall*)(CMapFile* self, void* edx, std::uint32_t subIndex,
                                                    VectorBase* parties, VectorBase* computers,
                                                    std::uint8_t* hasComputer);

std::uint32_t __fastcall CMapFile_ReadPartySetup(CMapFile* self, void* edx, std::uint32_t subIndex,
                                                 VectorBase* parties, VectorBase* computers,
                                                 std::uint8_t* hasComputer);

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
    const std::uint8_t* header = getChunk(self, nullptr, kHeaderChunk, 0);
    std::int32_t slotCount = 0;
    std::memcpy(&slotCount, header + kSlotCountOffset, 4);
    releaseChunk(self, nullptr, kHeaderChunk, 0);
    const std::uint8_t* setup = getChunk(self, nullptr, kPartySetupChunk, subIndex);

    // Step 3: one zero per slot in both vectors.
    S3RE_CALL_AS(kVectorResize, watcom::PtrVector_Resize, VectorResizeFn)(parties, nullptr, 0);
    parties->length = 0;
    S3RE_CALL_AS(kVectorResize, watcom::PtrVector_Resize, VectorResizeFn)(computers, nullptr, 0);
    computers->length = 0;
    const auto insertAt = S3RE_CALL_AS(kVectorInsertAt, watcom::WordVectorInsertAt, VectorInsertAtFn);
    for (std::int32_t k = 0; k < slotCount; ++k) {
        const std::int32_t zero = 0;
        insertAt(parties, nullptr, parties->length, &zero);
        insertAt(computers, nullptr, computers->length, &zero);
    }

    // Step 4: count the slots of each party.
    for (std::int32_t k = 0; k < slotCount; ++k) {
        const std::uint8_t party = setup[kSlotsOffset + 2 * k];
        const std::uint8_t type = setup[kSlotsOffset + 2 * k + 1];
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: GetChunk and ReleaseChunk replaced by stubs that hand out fixed
// chunk buffers (chunk 1 with a slot count of -2..24, mostly 1..20; chunk 3
// with random parties: 0..7 mostly, 0xff, anything; types 0..3, mostly 2)
// and record the calls; ReleaseChunk returns a random value. The vectors
// start with a block or none (capacity, filled, length random), steps
// 1..6. Compared: EAX, the vectors'
// fields and entries, *hasComputer and the stub calls.
// ---------------------------------------------------------------------------

namespace {

std::uint8_t g_headerChunk[0x20];
std::uint8_t g_setupChunk[0x29 + 2 * 32];
std::uint32_t g_releaseResult = 0;

struct VectorState {
    std::uint32_t vtable, unk04, capacity, length, grow;
    std::int32_t filled;
    bool hasBlock;
    std::vector<std::int32_t> entries;
    bool operator==(const VectorState&) const = default;
};

VectorState StateOf(const VectorBase& v) {
    VectorState s{v.vtable, v.unk04, v.capacity, v.length, v.grow, v.filled, v.data != 0, {}};
    if (v.data != 0) {
        const std::uint32_t shown = v.length < v.capacity ? v.length : v.capacity;
        for (std::uint32_t k = 0; k < shown; ++k) {
            s.entries.push_back(Entry(v, k));
        }
    }
    return s;
}

struct VectorSpec {
    std::uint32_t capacity, length, grow;
    std::int32_t filled;
    bool block;
    std::int32_t values[8];
};

VectorSpec RandomVector(test::Rng& rng) {
    VectorSpec spec{};
    spec.capacity = rng.Below(9);
    spec.filled = static_cast<std::int32_t>(rng.Below(spec.capacity + 1));
    spec.length = rng.Below(spec.capacity + 1);
    spec.grow = 1 + rng.Below(6);  // (step 0 would leave the vectors empty: operator[] calls the vtable)
    spec.block = spec.capacity != 0;
    for (auto& value : spec.values) {
        value = static_cast<std::int32_t>(rng.Below(4));
    }
    return spec;
}

void BuildVector(VectorBase* v, const VectorSpec& spec) {
    std::memset(v, 0, sizeof(*v));
    v->vtable = 0;  // never called: the vectors are never empty when indexed
    v->capacity = spec.capacity;
    v->filled = spec.filled;
    v->length = spec.length;
    v->grow = spec.grow;
    if (spec.block) {
        auto* block = static_cast<std::int32_t*>(msvc6::GameOperatorNew(spec.capacity * 4));
        std::memcpy(block, spec.values, spec.capacity * 4);
        v->data = reinterpret_cast<std::uintptr_t>(block);
    }
}

struct Result {
    std::uint32_t eax = 0;
    VectorState parties, computers;
    std::uint8_t hasComputer = 0;
    std::vector<test::StubCall> calls;
};

Result RunOnce(ReadPartySetupFn fn, std::uint32_t subIndex, const VectorSpec& a, const VectorSpec& b,
               std::uint8_t hasComputer) {
    Result r;
    std::uint8_t file[sizeof(CMapFile)] = {};
    VectorBase parties{}, computers{};
    BuildVector(&parties, a);
    BuildVector(&computers, b);
    r.hasComputer = hasComputer;
    {
        test::CalleeStubs stubs;
        stubs.Install<2, kGetChunk>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
            const std::uint8_t* chunk = args[0] == kHeaderChunk ? g_headerChunk : g_setupChunk;
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(chunk));
        });
        stubs.Install<2, kReleaseChunk>(
            [](game::CGameData*, std::uint32_t, const std::uint32_t*) { return g_releaseResult; });
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(file));
        r.eax = fn(reinterpret_cast<CMapFile*>(file), nullptr, subIndex, &parties, &computers, &r.hasComputer);
        r.calls = stubs.Take();
    }
    r.parties = StateOf(parties);
    r.computers = StateOf(computers);
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(parties.data)));
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(computers.data)));
    return r;
}

bool Compare(test::Context& ctx, ReadPartySetupFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(g_headerChunk, sizeof(g_headerChunk));
        rng.Fill(g_setupChunk, sizeof(g_setupChunk));
        const std::int32_t slots = rng.Chance(1, 10) ? rng.Range(-2, 0) : rng.Range(1, rng.Chance(1, 5) ? 24 : 8);
        std::memcpy(g_headerChunk + kSlotCountOffset, &slots, 4);
        for (int k = 0; k < 32; ++k) {
            std::uint8_t& party = g_setupChunk[kSlotsOffset + 2 * k];
            party = static_cast<std::uint8_t>(rng.Chance(1, 6) ? 0xff : rng.Chance(1, 10) ? rng.Below(256) : rng.Below(8));
            g_setupChunk[kSlotsOffset + 2 * k + 1] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 2 : rng.Below(4));
        }
        g_releaseResult = rng.Next32();
        const std::uint32_t subIndex = rng.Below(10);
        const VectorSpec a = RandomVector(rng), b = RandomVector(rng);
        const std::uint8_t hasComputer = static_cast<std::uint8_t>(rng.Below(3));
        const Result ra = RunOnce(Original_CMapFile_ReadPartySetup, subIndex, a, b, hasComputer);
        const Result rb = RunOnce(ours, subIndex, a, b, hasComputer);
        if (!S3RE_EXPECT_EQ(ra.eax, rb.eax) || !S3RE_EXPECT(ra.parties == rb.parties) ||
            !S3RE_EXPECT(ra.computers == rb.computers) || !S3RE_EXPECT_EQ(ra.hasComputer, rb.hasComputer) ||
            !S3RE_EXPECT(ra.calls == rb.calls)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: slots %d", i, slots);
            return false;
        }
    }
    return true;
}

// Wrong: computer slots are counted for any type above 1.
std::uint32_t __fastcall WrongReadPartySetup(CMapFile* self, void* edx, std::uint32_t subIndex, VectorBase* parties,
                                             VectorBase* computers, std::uint8_t* hasComputer) {
    for (int k = 0; k < 32; ++k) {
        std::uint8_t& type = g_setupChunk[kSlotsOffset + 2 * k + 1];
        if (type == 3) {
            type = kComputerSlot;
        }
    }
    return CMapFile_ReadPartySetup(self, edx, subIndex, parties, computers, hasComputer);
}

}  // namespace

S3RE_TEST(MapPartySetup_MatchOriginal) {
    Compare(ctx, &CMapFile_ReadPartySetup, 3000);
}

S3RE_TEST(MapPartySetup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongReadPartySetup, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
