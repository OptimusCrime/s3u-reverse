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
#include "game/ui/game_settings_vectors.h"
#include "hooks.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// ui/game_settings_local_player.cpp
// ui/game_settings_players.cpp
std::uint32_t __fastcall DirkPlayer_SetHook(DirkPlayer* self, void* edx, std::uint32_t type, std::uint32_t byte60,
                                            std::uint32_t party, std::uint32_t race, std::uint32_t raceByte,
                                            std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t colour);
// ui/game_settings_vectors.cpp
std::int32_t __fastcall PlayerVector_Index(PlayerSetupVector* self, void*, std::int32_t index);
std::uint32_t __fastcall TeamVector_InsertAt(TeamVector* self, void*, std::int32_t index, const CTeam* value);
// ui/game_teams.cpp
CTeam* __fastcall CTeam_ConstructId(CTeam* self, void*, std::int32_t id);
void __fastcall CTeam_Destroy(CTeam* self, void*);

namespace {

constexpr std::uintptr_t kPlayerIndexCheck = 0x00437950;  // WCValOrderedVector<CPlayer>::IndexCheck
constexpr std::uintptr_t kParty = 0x0049f590;             // GetMemberDword14 (the setup's party)
constexpr std::uintptr_t kTeamConstruct = 0x004a02d0;     // Dirk::CTeam::CTeam(id)
constexpr std::uintptr_t kTeamInsertAt = 0x00438090;      // WCValSortedVector<CTeam>::insertAt(index, &team)
constexpr std::uintptr_t kTeamDestroy = 0x004a04d0;       // Dirk::CTeam::~CTeam
S3RE_CODE_CONSTANT std::uintptr_t kTeamResize = S3RE_CODE(0x004382a0, TeamVector_ResizeClampLength);        // the team vector's resize(1)
constexpr std::uintptr_t kAddPlayerId = 0x004a06d0;       // Dirk::CTeam::AddPlayerId
S3RE_CODE_CONSTANT std::uintptr_t kSetupResize = S3RE_CODE(0x00438070, PlayerVector_ResizeClampLength);       // the player vector's resize(1), no clamp
S3RE_CODE_CONSTANT std::uintptr_t kSetupResizeClamp = S3RE_CODE(0x00437820, PlayerVector_Resize);  // the player vector's resize(1), length clamped
constexpr std::uintptr_t kSetupSet = 0x0049f120;          // Dirk::CPlayer::Set (9 arguments)
constexpr std::uintptr_t kAttachNetPlayer = 0x0049f190;   // Dirk::CPlayer::AttachNetPlayer
constexpr std::uintptr_t kLogSlot = 0x004a01c0;           // Dirk::CPlayer::LogSlot
constexpr std::size_t kFindSlot = 3;                      // the vector's find(value*, occurrence, index*)
constexpr std::int32_t kNoParty = -1;

std::uint32_t Dword09(const SlotInfo& info) {
    std::uint32_t value;
    std::memcpy(&value, &info.byte09, 4);
    return value;
}

TeamVector* Teams(GameSettings* self) { return self->teams.get(); }
PlayerSetupVector* Setups(GameSettings* self) { return self->player_setups.get(); }

// Adds teams until `party` is a valid team index, then puts the slot into it.
void JoinTeam(GameSettings* self, std::uint32_t party, std::uint32_t slot) {
    TeamVector* teams = Teams(self);
    while (party >= teams->length) {
        alignas(void*) CTeam team;
        S3RE_CALL(kTeamConstruct, CTeam_ConstructId)(&team, nullptr,
                                                     static_cast<std::int32_t>(teams->length));
        std::int32_t index = 0;
        if (teams->length > 0) {
            teams->Find(&team, watcom::FindMode::AfterLast, &index);
        }
        S3RE_CALL(kTeamInsertAt, TeamVector_InsertAt)(teams, nullptr, index, &team);
        S3RE_CALL(kTeamDestroy, CTeam_Destroy)(&team, nullptr);
    }
    InlinedVectorAtResize<false>(teams, static_cast<std::int32_t>(party),
                                 S3RE_CALL(kTeamResize, TeamVector_ResizeClampLength))
        ->AddPlayerId(slot);
}

}  // namespace

// Purpose: Applies one player slot's settings received from the network
// host to the game settings (team, type, race, colour, the net player),
// probably while the multiplayer game setup is being negotiated.
std::uint32_t __fastcall GameSettings_ApplySlotInfo(GameSettings* self, void*, SlotInfo info, s3re::game::framework::CPlayer* netPlayer,
                                                    std::uint32_t isLocal) {
    const std::uint32_t slot = info.slot;
    const auto index = static_cast<std::int32_t>(slot);
    PlayerSetupVector* setups = Setups(self);
    const auto checked = static_cast<std::uint32_t>(
        static_cast<std::uint32_t>(S3RE_CALL(kPlayerIndexCheck, PlayerVector_Index)(setups, nullptr, static_cast<std::int32_t>(slot))));
    DirkPlayer* const setup = setups->Elements() + checked;
    if (static_cast<std::int32_t>(setup->Party()) == kNoParty) {
        JoinTeam(self, info.party, slot);
    }
    DirkPlayer* const forSet = InlinedVectorAtResize<false>(setups, index, S3RE_CALL(kSetupResize, PlayerVector_ResizeClampLength));
    S3RE_CALL(kSetupSet, DirkPlayer_SetHook)(forSet, nullptr, info.type, 0u, info.party, info.race, Dword09(info), info.a, info.b, info.c, info.colour);
    auto* forAttach = InlinedVectorAtResize<false>(setups, index, S3RE_CALL(kSetupResize, PlayerVector_ResizeClampLength));
    forAttach->AttachNetPlayer(static_cast<std::uint32_t>(info.id), info.netId, netPlayer, isLocal);
    const DirkPlayer* const forLog = InlinedVectorAtResize<true>(setups, index, S3RE_CALL(kSetupResizeClamp, PlayerVector_Resize));
    const std::uint32_t eax = forLog->LogSlot();
    const auto local = static_cast<std::uint8_t>(isLocal);
    if (local != 0) {
        self->local_player_id = info.id;
    }
    return (eax & 0xffffff00u) | local;
}

using ApplySlotInfoFn = decltype(&GameSettings_ApplySlotInfo);
S3RE_HOOK(0x00437080, GameSettings_ApplySlotInfo, ApplySlotInfoFn, Original_GameSettings_ApplySlotInfo,
          GameSettings_ApplySlotInfo);

}  // namespace s3re::game
