// GameSettings::UpdatePlayerFromNet (0x00435820; was GameSetup_sub_435820)
// (Dirk\GameParams.cpp, wip/neta-r17): (id) ret 4, under the settings' lock
// (Win32::CLock 0x60da00 / 0x60da20 on the settings): a local
// GamePlayerSetup(id) (0x49e9f0) is looked up in the player vector (+0x58)
// through its slot 3 (find(&local, 1, &index); index -1 when the vector is
// empty or nothing is found), the local destroyed (0x49ec80); the setup at
// that index (the inlined operator[] growing through resize 0x437820,
// game_settings_vector_access.h) reads its player's data from the network
// (Net_sub_49fbc0); on the host (IsHost 0x4318a0, AL) the setup's requested
// race (getter 0x49f540) is applied (SetRace 0x49f520; both setups looked up
// again the same way, the first index first, the addresses taken from the
// data afterwards) and the party requests resolved (ResolveTeamRequests
// 0x4360e0). EAX: ~CLock's. Caller: CNetSession::SetPlayerData 0x470aa0.
//
// Known difference (as elsewhere): an exception in a callee leaves the
// local setup undestroyed (the original's EH frame destroys it).

#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock
constexpr std::uintptr_t kSetupConstruct = 0x0049e9f0;  // GamePlayerSetup(id)
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;   // ~GamePlayerSetup
constexpr std::uintptr_t kPlayerResize = 0x00437820;    // WCValOrderedVector<CPlayer>::resize
constexpr std::uintptr_t kReadNetData = 0x0049fbc0;     // Net_sub_49fbc0
constexpr std::uintptr_t kIsHost = 0x004318a0;          // GameSettings::IsHost (AL)
constexpr std::uintptr_t kRequestedRace = 0x0049f540;   // GamePlayerSetup::RequestedRace
constexpr std::uintptr_t kSetRace = 0x0049f520;         // GamePlayerSetup::SetRace
constexpr std::uintptr_t kResolveRequests = 0x004360e0;  // GameSettings::ResolveTeamRequests
constexpr std::size_t kFindSlot = 3;                     // find(value*, occurrence, index*)
constexpr std::uint32_t kFirstOccurrence = 1;
constexpr std::int32_t kNotFound = -1;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* value, std::uint32_t occurrence,
                                          std::int32_t* index);

std::uintptr_t Word(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

watcom::VectorBase* Setups(GameSettings* self) {
    return reinterpret_cast<watcom::VectorBase*>(&self->player_setups);
}

// The setup's index through the inlined operator[] (with growth).
std::int32_t SetupIndex(GameSettings* self, std::int32_t index) {
    watcom::VectorBase* const setups = Setups(self);
    const std::uintptr_t at =
        InlinedVectorAtResize<sizeof(GamePlayerSetup), kPlayerResize, true>(setups, index);
    return static_cast<std::int32_t>((at - setups->data) / sizeof(GamePlayerSetup));
}

std::uintptr_t SetupAddress(GameSettings* self, std::int32_t index) {
    return Setups(self)->data + static_cast<std::uint32_t>(index) * sizeof(GamePlayerSetup);
}

}  // namespace

std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void* edx, std::uint32_t id);
using UpdateFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x00435820, GameSettings_UpdatePlayerFromNet, UpdateFn, Original_GameSettings_UpdatePlayerFromNet,
          GameSettings_UpdatePlayerFromNet);

// Purpose: When a player's data arrives over the network during the game
// setup, updates that player's setup; the host also applies the player's
// race choice and settles the party (team) requests.
std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void*, std::uint32_t id) {
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    reinterpret_cast<Member1>(kLockConstruct)(Word(&lock), nullptr, static_cast<std::uint32_t>(Word(self)));
    alignas(4) std::uint8_t local[sizeof(GamePlayerSetup)];
    reinterpret_cast<Member1>(kSetupConstruct)(Word(local), nullptr, id);
    std::int32_t found = 0;
    std::int32_t index = kNotFound;
    if (self->player_setups.length != 0) {
        const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(self->player_setups.vtable));
        if (vtable[kFindSlot](&self->player_setups, nullptr, local, kFirstOccurrence, &found) != 0) {
            index = found;
        }
    }
    reinterpret_cast<Member0>(kSetupDestruct)(Word(local), nullptr);
    reinterpret_cast<Member0>(kReadNetData)(SetupAddress(self, SetupIndex(self, index)), nullptr);
    if (reinterpret_cast<Member0>(kIsHost)(Word(self), nullptr) & 0xff) {
        const std::int32_t from = SetupIndex(self, index);
        const std::int32_t to = SetupIndex(self, index);
        const std::uint32_t race = reinterpret_cast<Member0>(kRequestedRace)(SetupAddress(self, from), nullptr);
        reinterpret_cast<Member1>(kSetRace)(SetupAddress(self, to), nullptr, race);
        reinterpret_cast<Member0>(kResolveRequests)(Word(self), nullptr);
    }
    return reinterpret_cast<Member0>(kLockDestroy)(Word(&lock), nullptr);
}

// ---------------------------------------------------------------------------
// Tests (the kit, game/ui/member_test_kit.h): the settings at kThis, their
// player vector's block of up to 6 setups in the buffer (length, capacity
// and filled random, sometimes 0), its vtable a table in the buffer whose
// slot 1 records (1 argument) and slot 3 (find, 3 arguments, the local not
// recorded: its bytes are the stub's) writes the chosen index and returns
// the chosen result; every callee a recording stub (resize, IsHost and the
// race getter with chosen results). Compared: EAX, the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kSetupBlock = 0x2000;   // up to 6 setups (0xcc each)
constexpr std::size_t kVectorTable = 0x2600;  // the player vector's vtable (4 slots)
constexpr std::uint32_t kFindId = kit::kVirtual3Id + 4 * kFindSlot;
constexpr std::uint32_t kNotifyId = kit::kVirtualId + 4;

struct Choices {
    std::uint32_t found;
    std::int32_t index;
    std::uint32_t resize;
    std::uint32_t host;
    std::uint32_t race;
};
Choices g_choices;

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::size_t vector = kThis + offsetof(GameSettings, player_setups);
    kit::Link(b, vector, kVectorTable);
    kit::Put(b, kVectorTable + 4,
             static_cast<std::uint32_t>(Word(kit::ThisStubFor<kNotifyId>(std::make_index_sequence<1>{}))));
    kit::Put(b, kVectorTable + 4 * kFindSlot,
             static_cast<std::uint32_t>(Word(kit::ThisOutStubFor<kFindId>(std::make_index_sequence<3>{}))));
    kit::Link(b, vector + 8, kSetupBlock);
    const std::uint32_t length = r.Chance(1, 4) ? 0 : 1 + r.Below(6);
    kit::Put(b, vector + 0x14, length);
    kit::Put(b, vector + 0xc, r.Chance(1, 3) ? 0 : 1 + r.Below(6));
    kit::Put(b, vector + 0x10, r.Below(7));
    g_choices.found = r.Chance(1, 4) ? 0 : r.Next32() | 1;
    g_choices.index = r.Chance(1, 6) ? r.Range(-3, 9) : static_cast<std::int32_t>(r.Below(length + 1));
    g_choices.resize = r.Chance(1, 3) ? 0 : 1;
    g_choices.host = r.Next32();
    g_choices.race = r.Next32();
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    switch (call.callee) {
        case kFindId:
            *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(raw[2])) = g_choices.index;
            return g_choices.found;
        case kPlayerResize:
            return g_choices.resize;
        case kIsHost:
            return g_choices.host;
        case kRequestedRace:
            return g_choices.race;
        default:
            return 0x5a5a0000u ^ call.callee;
    }
}

int Compare(test::Context& ctx, UpdateFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .ThisOut<kSetupConstruct, 1>()
        .ThisOut<kSetupDestruct, 0>()
        .This<kPlayerResize, 1>()
        .This<kReadNetData, 0>()
        .This<kIsHost, 0>()
        .This<kRequestedRace, 0>()
        .This<kSetRace, 1>()
        .This<kResolveRequests, 0>();
    kit::Compare(
        ctx, "UpdatePlayerFromNet", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_GameSettings_UpdatePlayerFromNet(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                             r.Next32());
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours(reinterpret_cast<GameSettings*>(base + kThis), nullptr, r.Next32());
        },
        0xffffffffu, &Effect);
    return ctx.failures() - before;
}

// Wrong: the race applied without asking IsHost.
std::uint32_t __fastcall WrongUpdate(GameSettings* self, void* edx, std::uint32_t id) {
    const std::uint32_t host = g_choices.host;
    g_choices.host = 1;
    const std::uint32_t result = GameSettings_UpdatePlayerFromNet(self, edx, id);
    g_choices.host = host;
    return result;
}

}  // namespace

S3RE_TEST(GameSettingsPlayerUpdate_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &GameSettings_UpdatePlayerFromNet, 3000), 0);
}

S3RE_TEST(GameSettingsPlayerUpdate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongUpdate, 3000) > 0);
}

}  // namespace s3re::game
