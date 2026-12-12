// GameSettings::ApplySlotInfo (0x00437080; was Net_sub_437080) (between
// Dirk\GameParams.cpp and Dirk\LobbyDialogs.cpp; r18-part1).
//
// (SlotInfo info (24 bytes by value), netPlayer, isLocal) ret 0x20,
// thiscall on the game settings (g_gameSettings 0x7a7a18); called once by
// the network code (0x471d11, with isLocal = whether the slot's player is
// the local one, from a slot message), which ignores EAX. Steps:
// - The slot's setup (the player vector +0x58, the out-of-line index check
//   0x437950 with the slot) is asked for its party (GetMemberDword14
//   0x49f590). When it has none (-1): while the info's party is not below
//   the team count (+0x50, unsigned), a team with the next id (Dirk::CTeam
//   (id) 0x4a02d0 on a local) is inserted where the team vector's virtual
//   find (slot 3: (&team, 3, &index), index 0 first, only called when the
//   vector is not empty) puts it (insertAt(index, &team) 0x438090), the
//   local destroyed (~CTeam 0x4a04d0); then the team (the inlined
//   operator[] growing through resize 0x4382a0) gets the slot
//   (CTeam::AddPlayerId 0x4a06d0).
// - The slot's setup (the inlined operator[] growing through resize
//   0x438070) gets Set(type, 0, party, race, the dword at info+9 (the race
//   byte with the next three bytes), a, b, c, colour) (0x49f120), then
//   (again, the same way) AttachNetPlayer(id, netId, netPlayer, isLocal)
//   (0x49f190), then (the inlined operator[] growing through resize
//   0x437820, the length clamped to 1) LogSlot (0x4a01c0).
// - With isLocal (low byte) the local player id (+0x78) = info's id.
// The library's empty error hooks (NoOp 0x59f200) on the way are left out.
// EAX: LogSlot's with the low byte replaced by isLocal's (unused).

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword14(void* self, void*);
// ui/game_settings_local_player.cpp
std::uint32_t __fastcall DirkPlayer_AttachNetPlayer(DirkPlayer* self, void*, std::uint32_t id, std::uint32_t b,
                                                    std::uint32_t netPlayer, std::uint32_t flag);
// ui/game_settings_players.cpp
std::uint32_t __fastcall DirkPlayer_SetHook(DirkPlayer* self, void* edx, std::uint32_t type, std::uint32_t byte60,
                                            std::uint32_t party, std::uint32_t race, std::uint32_t raceByte,
                                            std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t colour);
// ui/game_settings_vectors.cpp
std::int32_t __fastcall PlayerVector_Index(watcom::VectorBase* self, void*, std::int32_t index);
std::uint32_t __fastcall CTeam_AddPlayerId(CTeam* self, void*, std::int32_t id);
std::uint32_t __fastcall DirkPlayer_LogSlot(const DirkPlayer* self, void*);
std::uint32_t __fastcall TeamVector_InsertAt(watcom::VectorBase* self, void*, std::int32_t index, const void* value);
// ui/game_teams.cpp
CTeam* __fastcall CTeam_ConstructId(CTeam* self, void*, std::int32_t id);
std::uint32_t __fastcall CTeam_Destroy(CTeam* self, void*);

namespace {

constexpr std::uintptr_t kPlayerIndexCheck = 0x00437950;  // WCValOrderedVector<CPlayer>::IndexCheck
constexpr std::uintptr_t kParty = 0x0049f590;             // GetMemberDword14 (the setup's party)
constexpr std::uintptr_t kTeamConstruct = 0x004a02d0;     // Dirk::CTeam::CTeam(id)
constexpr std::uintptr_t kTeamInsertAt = 0x00438090;      // WCValSortedVector<CTeam>::insertAt(index, &team)
constexpr std::uintptr_t kTeamDestroy = 0x004a04d0;       // Dirk::CTeam::~CTeam
constexpr std::uintptr_t kTeamResize = 0x004382a0;        // the team vector's resize(1)
constexpr std::uintptr_t kAddPlayerId = 0x004a06d0;       // Dirk::CTeam::AddPlayerId
constexpr std::uintptr_t kSetupResize = 0x00438070;       // the player vector's resize(1), no clamp
constexpr std::uintptr_t kSetupResizeClamp = 0x00437820;  // the player vector's resize(1), length clamped
constexpr std::uintptr_t kSetupSet = 0x0049f120;          // Dirk::CPlayer::Set (9 arguments)
constexpr std::uintptr_t kAttachNetPlayer = 0x0049f190;   // Dirk::CPlayer::AttachNetPlayer
constexpr std::uintptr_t kLogSlot = 0x004a01c0;           // Dirk::CPlayer::LogSlot
constexpr std::size_t kFindSlot = 3;                      // the vector's find(value*, occurrence, index*)
constexpr std::uint32_t kFindOccurrence = 3;              // (as the original passes it)
constexpr std::int32_t kNoParty = -1;
constexpr std::uint32_t kTeamBytes = 0x40;   // sizeof(Dirk::CTeam)
constexpr std::uint32_t kSetupBytes = 0xcc;  // sizeof(DirkPlayer)

// The slot message's data as the caller copies it onto the stack.
#pragma pack(push, 1)
struct SlotInfo {
    std::uint32_t netId;    // +0x00 AttachNetPlayer's second argument
    std::uint8_t id;        // +0x04 the player id (AttachNetPlayer's first; the local player id)
    std::uint8_t slot;      // +0x05 the player setup's index
    std::uint8_t party;     // +0x06 the team
    std::uint8_t type;      // +0x07 Set's type
    std::uint8_t race;      // +0x08
    std::uint8_t byte09;    // +0x09 Set's fifth argument is the dword at +0x09 (this byte and the next three)
    std::uint8_t colour;    // +0x0a
    std::uint8_t unk0b;
    std::uint32_t a;        // +0x0c Set's arguments 6..8
    std::uint32_t b;        // +0x10
    std::uint32_t c;        // +0x14
};
#pragma pack(pop)
static_assert(sizeof(SlotInfo) == 24);
static_assert(offsetof(SlotInfo, slot) == 5 && offsetof(SlotInfo, colour) == 0xa && offsetof(SlotInfo, a) == 0xc);

std::uint32_t Dword09(const SlotInfo& info) {
    std::uint32_t value;
    std::memcpy(&value, &info.byte09, 4);
    return value;
}

template <typename F, typename... Args>
std::uint32_t CallThis(F address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

watcom::VectorBase* Teams(GameSettings* self) { return &self->teams; }
watcom::VectorBase* Setups(GameSettings* self) {
    return reinterpret_cast<watcom::VectorBase*>(&self->player_setups);
}

// Adds teams until `party` is a valid team index, then puts the slot into it.
void JoinTeam(GameSettings* self, std::uint32_t party, std::uint32_t slot) {
    watcom::VectorBase* teams = Teams(self);
    while (party >= teams->length) {
        alignas(4) std::uint8_t team[kTeamBytes];
        CallThis(S3RE_CALL(kTeamConstruct, CTeam_ConstructId), reinterpret_cast<std::uintptr_t>(team), teams->length);
        std::int32_t index = 0;
        if (teams->length > 0) {
            using FindFn = std::uint32_t(__fastcall*)(watcom::VectorBase*, void*, const void*, std::uint32_t,
                                                      std::int32_t*);
            const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(teams->vtable));
            vtable[kFindSlot](teams, nullptr, team, kFindOccurrence, &index);
        }
        CallThis(S3RE_CALL(kTeamInsertAt, TeamVector_InsertAt), reinterpret_cast<std::uintptr_t>(teams), index,
                 static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(team)));
        CallThis(S3RE_CALL(kTeamDestroy, CTeam_Destroy), reinterpret_cast<std::uintptr_t>(team));
    }
    const std::uintptr_t entry =
        InlinedVectorAtResize<kTeamBytes, kTeamResize, false>(teams, static_cast<std::int32_t>(party));
    CallThis(S3RE_CALL(kAddPlayerId, CTeam_AddPlayerId), entry, slot);
}

}  // namespace

// Purpose: Applies one player slot's settings received from the network
// host to the game settings (team, type, race, colour, the net player),
// probably while the multiplayer game setup is being negotiated.
std::uint32_t __fastcall GameSettings_ApplySlotInfo(GameSettings* self, void*, SlotInfo info, std::uint32_t netPlayer,
                                                    std::uint32_t isLocal) {
    const std::uint32_t slot = info.slot;
    const auto index = static_cast<std::int32_t>(slot);
    watcom::VectorBase* setups = Setups(self);
    const auto checked = static_cast<std::uint32_t>(
        CallThis(S3RE_CALL(kPlayerIndexCheck, PlayerVector_Index), reinterpret_cast<std::uintptr_t>(setups), slot));
    const std::uintptr_t setup = setups->data + checked * kSetupBytes;
    if (static_cast<std::int32_t>(CallThis(S3RE_CALL(kParty, GetMemberDword14), setup)) == kNoParty) {
        JoinTeam(self, info.party, slot);
    }
    const std::uintptr_t forSet = InlinedVectorAtResize<kSetupBytes, kSetupResize, false>(setups, index);
    CallThis(S3RE_CALL(kSetupSet, DirkPlayer_SetHook), forSet, static_cast<std::uint32_t>(info.type), 0u,
             static_cast<std::uint32_t>(info.party), static_cast<std::uint32_t>(info.race), Dword09(info), info.a,
             info.b, info.c, static_cast<std::uint32_t>(info.colour));
    const std::uintptr_t forAttach = InlinedVectorAtResize<kSetupBytes, kSetupResize, false>(setups, index);
    CallThis(S3RE_CALL(kAttachNetPlayer, DirkPlayer_AttachNetPlayer), forAttach, static_cast<std::uint32_t>(info.id),
             info.netId, netPlayer, isLocal);
    const std::uintptr_t forLog = InlinedVectorAtResize<kSetupBytes, kSetupResizeClamp, true>(setups, index);
    const std::uint32_t eax = CallThis(S3RE_CALL(kLogSlot, DirkPlayer_LogSlot), forLog);
    const auto local = static_cast<std::uint8_t>(isLocal);
    if (local != 0) {
        self->local_player_id = info.id;
    }
    return (eax & 0xffffff00u) | local;
}

using ApplySlotInfoFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, SlotInfo info,
                                                   std::uint32_t netPlayer, std::uint32_t isLocal);
S3RE_HOOK(0x00437080, GameSettings_ApplySlotInfo, ApplySlotInfoFn, Original_GameSettings_ApplySlotInfo,
          GameSettings_ApplySlotInfo);

// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the settings at kThis; the player
// vector's and the team vector's blocks and vtables in the buffer (slot 1
// the notify stub, slot 3 find writing a chosen index); every callee a
// recording stub: IndexCheck returns a clamped index, the party -1 or
// 0..3, insertAt grows the team vector's length by one (so the loop ends),
// the resizes 0 or 1. Lengths 0..6 (teams 0..4), indices in and out of
// range. Compared: EAX, the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kSetupBlock = 0x2000;   // 6 setups (0xcc each)
constexpr std::size_t kTeamBlock = 0x2600;    // 8 teams (0x40 each)
constexpr std::size_t kSetupTable = 0x2a00;   // the player vector's vtable
constexpr std::size_t kTeamTable = 0x2a40;    // the team vector's vtable
constexpr std::uint32_t kNotifyId = kit::kVirtualId + 4;
constexpr std::uint32_t kFindId = kit::kVirtual3Id + 4 * kFindSlot;
constexpr std::uint32_t kSetTailId = kSetupSet + 1;  // Set's ninth argument, recorded apart

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

struct Choices {
    std::uint32_t party;
    std::int32_t findIndex;
    std::uint32_t resize;
};
Choices g_choices;

std::uint32_t __fastcall SetStub(std::uint32_t self, void*, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                 std::uint32_t a7, std::uint32_t a8) {
    const std::uint32_t args[8] = {a0, a1, a2, a3, a4, a5, a6, a7};
    kit::Record(kSetTailId, 0, &a8, 1, false);
    return kit::Record(static_cast<std::uint32_t>(kSetupSet), self, args, 8, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count && i < 8; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 15;
    switch (call.callee) {
        case kPlayerIndexCheck:
            return raw[0] < 6 ? raw[0] : 5;
        case kParty:
            return g_choices.party;
        case kFindId:
            *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(raw[2])) = g_choices.findIndex;
            return hash;
        case kTeamInsertAt: {
            auto* teams = reinterpret_cast<watcom::VectorBase*>(kit::Current().base + kThis +
                                                                offsetof(GameSettings, teams));
            teams->length += 1;
            return hash;
        }
        case kTeamResize:
        case kSetupResize:
        case kSetupResizeClamp:
            return g_choices.resize;
        default:
            return hash;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::size_t setups = kThis + offsetof(GameSettings, player_setups);
    const std::size_t teams = kThis + offsetof(GameSettings, teams);
    kit::Link(b, setups, kSetupTable);
    kit::Link(b, teams, kTeamTable);
    for (std::size_t table : {kSetupTable, kTeamTable}) {
        kit::Put(b, table + 4, Word(kit::ThisStubFor<kNotifyId>(std::make_index_sequence<1>{})));
        kit::Put(b, table + 4 * kFindSlot, Word(kit::ThisOutStubFor<kFindId>(std::make_index_sequence<3>{})));
    }
    kit::Link(b, setups + 8, kSetupBlock);
    kit::Link(b, teams + 8, kTeamBlock);
    kit::Put(b, setups + 0x14, r.Chance(1, 5) ? 0 : 1 + r.Below(6));
    kit::Put(b, setups + 0xc, r.Chance(1, 3) ? 0 : 1 + r.Below(6));
    kit::Put(b, setups + 0x10, r.Below(7));
    kit::Put(b, teams + 0x14, r.Chance(1, 4) ? 0 : r.Below(5));
    kit::Put(b, teams + 0xc, r.Chance(1, 3) ? 0 : 1 + r.Below(6));
    kit::Put(b, teams + 0x10, r.Below(7));
    g_choices.party = r.Chance(1, 2) ? 0xffffffffu : r.Below(4);
    g_choices.findIndex = static_cast<std::int32_t>(r.Below(5));
    g_choices.resize = r.Chance(1, 3) ? 0 : 1;
}

SlotInfo RandomInfo(test::Rng& r) {
    SlotInfo info;
    r.Fill(reinterpret_cast<std::uint8_t*>(&info), sizeof(info));
    info.slot = static_cast<std::uint8_t>(r.Chance(1, 5) ? r.Next32() : r.Below(8));
    info.party = static_cast<std::uint8_t>(r.Below(7));
    return info;
}

std::uint32_t Arg(test::Rng& r) { return r.Next32(); }
std::uint32_t LocalArg(test::Rng& r) { return r.Chance(1, 2) ? (r.Next32() & 0xffffff00u) : r.Next32(); }

int Compare(test::Context& ctx, ApplySlotInfoFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kPlayerIndexCheck, 1>()
        .This<kParty, 0>()
        .This<kTeamConstruct, 1>()
        .ThisOut<kTeamInsertAt, 2>()
        .This<kTeamDestroy, 0>()
        .This<kTeamResize, 1>()
        .This<kAddPlayerId, 1>()
        .This<kSetupResize, 1>()
        .This<kSetupResizeClamp, 1>()
        .This<kAttachNetPlayer, 4>()
        .This<kLogSlot, 0>();
    test::ScopedJump set(kSetupSet, reinterpret_cast<const void*>(&SetStub));
    kit::Compare(
        ctx, "ApplySlotInfo", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const SlotInfo info = RandomInfo(r);
            const std::uint32_t net = Arg(r);
            return Original_GameSettings_ApplySlotInfo(reinterpret_cast<GameSettings*>(base + kThis), nullptr, info,
                                                       net, LocalArg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const SlotInfo info = RandomInfo(r);
            const std::uint32_t net = Arg(r);
            return ours(reinterpret_cast<GameSettings*>(base + kThis), nullptr, info, net, LocalArg(r));
        },
        0xffffffffu, &Effect);
    return ctx.failures() - before;
}

// Wrong: Set gets the race byte alone instead of the dword at +9.
std::uint32_t __fastcall WrongApply(GameSettings* self, void* edx, SlotInfo info, std::uint32_t netPlayer,
                                    std::uint32_t isLocal) {
    info.unk0b ^= 0x40;
    return GameSettings_ApplySlotInfo(self, edx, info, netPlayer, isLocal);
}

}  // namespace

S3RE_TEST(GameSettingsSlotInfo_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &GameSettings_ApplySlotInfo, 3000), 0);
}

S3RE_TEST(GameSettingsSlotInfo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongApply, 300) > 0);
}

}  // namespace s3re::game
