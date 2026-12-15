// GameSettings::UpdatePlayerFromNet (0x00435820; was GameSetup_sub_435820)
// (Dirk\GameParams.cpp, wip/neta-r17): (id) ret 4, under the settings' lock
// (Win32::CLock 0x60da00 / 0x60da20 on the settings): a local
// DirkPlayer(id) (0x49e9f0) is looked up in the player vector (+0x58)
// through its slot 3 (find(&local, 1, &index); index -1 when the vector is
// empty or nothing is found), the local destroyed (0x49ec80); the setup at
// that index (the inlined operator[] growing through resize 0x437820,
// game_settings_vector_access.h) reads its player's data from the network
// (Net_sub_49fbc0); on the host (IsHost 0x4318a0, AL) the setup's requested
// race (getter 0x49f540) is applied (SetRace 0x49f520; both setups looked up
// again the same way, the first index first, the addresses taken from the
// data afterwards) and the party requests resolved (ResolveTeamRequests
// 0x4360e0). EAX: ~CLock's. Caller: CNetSession::SetPlayerData 0x470aa0.
// GameSettings::AttachNetPlayerToSlot (0x00434690; was GameSetup_sub_434690)
//   (player*) ret 4, without the lock: the first player setup (0..length-1,
//   the length re-read; through the out-of-line index check 0x437950)
//   whose id (+4, folded getter 0x618250) equals the player's id (+8); none
//   found: EAX = the length (0 for an empty vector). Otherwise the setup at
//   that index is looked up twice through the inlined operator[] (growth
//   through resize 0x437820; the first lookup first, the addresses taken
//   from the data afterwards) and the second one gets
//   AttachNetPlayer(the first one's network id (getter 0x49f4d0), the
//   player's id, player, 0) (0x49f190); EAX: its. Caller: CNetSession's
//   slot 3 (0x470490) on a client, with the player made by 0x5bd080.
// GameSettings::DestroyPlayer (0x00434a00; was GameSetup_sub_434a00) (id,
//   flag) ret 8, under the lock: the setup index found as in
//   UpdatePlayerFromNet (-1: none), DebugLog("PARAMS: DestroyPlayer %i %i
//   %i", id, index, flag & 0xff); then with the flag the setup (inlined
//   operator[] growing through resize 0x437820) gets SetType(3) (0x49f360),
//   without it the setup (inlined operator[] growing inline: copy 0x49eaf0,
//   destroy 0x49ec80) gets SetType(0). EAX: ~CLock's. Callers: CNetSession
//   slots 4 and 7 (0x470980, 0x470b40).
// GameSettings::NetIdOfPlayer (0x00434ec0; was GameSetup_sub_434ec0) (id)
//   ret 4, under the lock: for each player setup (the length re-read) while
//   nothing is found: its type (GetMemberDword5C 0x49f350, through the
//   index check 0x437950; read a second time when not 1) must be 1 (the
//   local player) or 2 (computer); then its net player (NetPlayer
//   0x49fbb0; the setup through the inlined operator[] growing through
//   resize 0x438070, no length clamp) must be set and, looked up again,
//   have the id (+8); then the result is its network id (getter 0x49f4d0;
//   the setup through the inlined operator[] growing inline: copy
//   0x49eaf0, old elements destroyed by the scalar deleting destructor
//   0x437fc0 with 0). EAX: that id, or -1. The index is always in range
//   (0..length-1 with a non-empty vector), so the growth paths of the three
//   lookups are unreachable here (written out as the original has them).
// GameSettings::AddNetPlayer (0x004342a0; was GameSetup_sub_4342a0)
//   (player*, netId) ret 8, under the lock: the player's data read into a
//   0x400-byte local (the player's slot 2 (buffer, &size, 0), size 0x400
//   before), a Dirk::priv::CLMPlayerdata built from it (0x49cb70 (buffer,
//   size)); the lowest free network id (LowestFreeNetId 0x433c80). Then a
//   slot is chosen: for a savegame (+0x28) the first setup whose saved
//   network id (+0x90's entry, PtrVector index check 0x428ee0) is netId and
//   whose type (0x49f350, through the index check 0x437950) is 0; by clan
//   (+0x2b) the team for the message's clan (FindTeamForClan 0x433a90 with
//   ClanPack 0x49cc00) and the first setup of type 0 with that party
//   (getter 0x49f590), whose team (team index check 0x437e20 with that
//   party) then checks the clan (CTeam::CheckClans 0x4a0e10); otherwise the
//   first setup of type 0. With a slot: SetType(1) (0x49f360) and
//   AttachNetPlayer(the free id, the player's id (+8), player, 0)
//   (0x49f190) on it (each through the inlined operator[] growing through
//   resize 0x438070, no clamp), RequestSlotInfos (0x437060), result 1.
//   Then every setup is logged (LogSlot 0x4a01c0; operator[] growing
//   through 0x437820), the message destroyed (~CLMGeneric 0x602190).
//   AL: 1 when a slot was taken, else 0 (the rest of EAX: the lock's
//   destructor's).
//
// Known difference (as elsewhere): an exception in a callee leaves the
// local setup undestroyed (the original's EH frame destroys it).

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/game_settings_local_player.cpp
std::uint32_t __fastcall CTeam_CheckClans(CTeam* self, void*, std::uint32_t);
std::uint32_t __fastcall GameSettings_FindTeamForClan(GameSettings* self, void*, std::uint32_t clan);

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);
std::uint32_t __fastcall GetMemberDword10(void* self, void*);
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);
// net/net_help_types.cpp
std::uint32_t __fastcall CLMPlayerdata_ClanPack(std::uintptr_t self, void*);
std::uint32_t __fastcall CLMPlayerdata_ConstructFromData(std::uintptr_t self, void*, std::uint32_t data,
                                                         std::uint32_t size);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_NetPlayer(std::uintptr_t self, void*);
std::uint32_t __fastcall DirkPlayer_RequestedRace(std::uintptr_t self, void*);
std::uint32_t __fastcall DirkPlayer_SetRace(std::uintptr_t self, void*, std::uint32_t race);
// ui/game_player_setup_net_data.cpp
std::uint32_t __fastcall DirkPlayer_ReadNetPlayerData(void* self, void*);
// ui/game_settings.cpp
DirkPlayer* __fastcall DirkPlayer_ScalarDeletingDestructor(DirkPlayer* self, void*, std::uint32_t flags);
// ui/game_settings_access.cpp
void __fastcall GameSettings_RequestSlotInfos(GameSettings* self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_IsHost(GameSettings* self, void*);
// ui/game_settings_local_player.cpp
std::uint32_t __fastcall CTeam_CheckClans(CTeam* self, void*, std::uint32_t);
std::uint32_t __fastcall DirkPlayer_AttachNetPlayer(DirkPlayer* self, void*, std::uint32_t id, std::uint32_t b,
                                                    std::uint32_t netPlayer, std::uint32_t flag);
std::uint32_t __fastcall GameSettings_FindTeamForClan(GameSettings* self, void*, std::uint32_t clan);
std::uint32_t __fastcall GameSettings_LowestFreeNetId(GameSettings* self, void*);
void __fastcall DirkPlayer_SetType(DirkPlayer* self, void*, std::uint32_t type);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_ConstructId(DirkPlayer* self, void* edx, std::uint32_t id);
DirkPlayer* __fastcall DirkPlayer_CopyConstruct(DirkPlayer* self, void*, const DirkPlayer* from);
// ui/game_settings_team_requests.cpp
std::uint32_t __fastcall GameSettings_ResolveTeamRequests(GameSettings* self, void*);
// ui/game_settings_vectors.cpp
std::int32_t __fastcall PlayerVector_Index(watcom::VectorBase* self, void*, std::int32_t index);
std::int32_t __fastcall TeamVector_Index(watcom::VectorBase* self, void*, std::int32_t index);
std::uint32_t __fastcall DirkPlayer_LogSlot(const DirkPlayer* self, void*);

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock
constexpr std::uintptr_t kSetupConstruct = 0x0049e9f0;  // DirkPlayer(id)
S3RE_CODE_CONSTANT std::uintptr_t kSetupDestruct = S3RE_CODE(0x0049ec80, DirkPlayer_Destruct);   // ~DirkPlayer
S3RE_CODE_CONSTANT std::uintptr_t kPlayerResize = S3RE_CODE(0x00437820, PlayerVector_Resize);    // WCValOrderedVector<CPlayer>::resize
constexpr std::uintptr_t kReadNetData = 0x0049fbc0;     // Net_sub_49fbc0
constexpr std::uintptr_t kIsHost = 0x004318a0;          // GameSettings::IsHost (AL)
constexpr std::uintptr_t kRequestedRace = 0x0049f540;   // Dirk::CPlayer::RequestedRace
constexpr std::uintptr_t kSetRace = 0x0049f520;         // Dirk::CPlayer::SetRace
constexpr std::uintptr_t kResolveRequests = 0x004360e0;  // GameSettings::ResolveTeamRequests
constexpr std::uintptr_t kIndexCheck = 0x00437950;     // WCValOrderedVector<CPlayer>::IndexCheck
constexpr std::uintptr_t kGetMember4 = 0x00618250;     // Folded_GetMember4 (the setup's id04)
constexpr std::uintptr_t kGetNetId = 0x0049f4d0;       // GetMemberDword10 (the setup's network id)
constexpr std::uintptr_t kAttachNetPlayer = 0x0049f190;  // Dirk::CPlayer::AttachNetPlayer
S3RE_CODE_CONSTANT std::uintptr_t kSetupCopy = S3RE_CODE(0x0049eaf0, DirkPlayer_CopyConstruct);       // DirkPlayer(const&)
constexpr std::uintptr_t kSetType = 0x0049f360;         // Dirk::CPlayer::SetType
constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLeft = 3;                  // (the type 3 of re/structs.md: probably a left player)
S3RE_CODE_CONSTANT std::uintptr_t kSetupType = S3RE_CODE(0x0049f350, GetMemberDword5C);       // GetMemberDword5C (the setup's type)
constexpr std::uintptr_t kNetPlayer = 0x0049fbb0;       // Dirk::CPlayer::NetPlayer
S3RE_CODE_CONSTANT std::uintptr_t kResizeNoClamp = S3RE_CODE(0x00438070, PlayerVector_ResizeClampLength);   // WCValOrderedVector<CPlayer>::resize_clamp_length
constexpr std::uintptr_t kSetupDelete = 0x00437fc0;     // DirkPlayer scalar deleting destructor
constexpr std::uint32_t kTypeLocal = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kNoNetId = 0xffffffff;
constexpr std::uintptr_t kPlayerdataConstruct = 0x0049cb70;  // CLMPlayerdata(data, size)
constexpr std::uintptr_t kClanPack = 0x0049cc00;        // CLMPlayerdata::ClanPack
constexpr std::uintptr_t kMessageDestroy = 0x00602190;  // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kLowestFreeNetId = 0x00433c80;  // GameSettings::LowestFreeNetId
constexpr std::uintptr_t kFindTeamForClan = 0x00433a90;  // GameSettings::FindTeamForClan
S3RE_CODE_CONSTANT std::uintptr_t kParty = S3RE_CODE(0x0049f590, GetMemberDword14);           // GetMemberDword14 (the setup's party)
constexpr std::uintptr_t kTeamIndexCheck = 0x00437e20;  // WCValSortedVector<CTeam>::IndexCheck
constexpr std::uintptr_t kCheckClans = 0x004a0e10;      // Dirk::CTeam::CheckClans
constexpr std::uintptr_t kNetIdIndexCheck = 0x00428ee0;  // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kRequestSlotInfos = 0x00437060;  // GameSettings::RequestSlotInfos
constexpr std::uintptr_t kLogSlot = 0x004a01c0;         // Dirk::CPlayer::LogSlot
constexpr std::size_t kPlayerDataSlot = 2;              // (buffer, size*, 0)
constexpr std::uint32_t kPlayerDataBytes = 0x400;
constexpr std::uint32_t kTeamBytes = 0x40;              // sizeof(Dirk::CTeam)
constexpr std::uint32_t kTypeOpen = 0;                  // an open (human) slot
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
        InlinedVectorAtResize<sizeof(DirkPlayer), kPlayerResize, true>(setups, index);
    return static_cast<std::int32_t>((at - setups->data) / sizeof(DirkPlayer));
}

std::uintptr_t SetupAddress(GameSettings* self, std::int32_t index) {
    return Setups(self)->data + static_cast<std::uint32_t>(index) * sizeof(DirkPlayer);
}

// The index of the setup made for `id`, found through the vector's slot 3
// (-1: none or an empty vector); the local setup destroyed.
std::int32_t FindSetup(GameSettings* self, std::uint32_t id) {
    alignas(4) std::uint8_t local[sizeof(DirkPlayer)];
    S3RE_CALL(kSetupConstruct, DirkPlayer_ConstructId)(reinterpret_cast<game::DirkPlayer*>(Word(local)), nullptr, id);
    std::int32_t found = 0;
    std::int32_t index = kNotFound;
    if (self->player_setups.length != 0) {
        const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(self->player_setups.vtable));
        if (vtable[kFindSlot](&self->player_setups, nullptr, local, kFirstOccurrence, &found) != 0) {
            index = found;
        }
    }
    S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct)(reinterpret_cast<void*>(Word(local)), nullptr);
    return index;
}

// The inlined operator[] of NetIdOfPlayer's last lookup: as
// InlinedVectorAt, but the old elements are destroyed by the scalar
// deleting destructor with 0 (0x435076..0x43516f).
std::uintptr_t SetupAtDeleting(watcom::VectorBase* vector, std::int32_t index) {
    using NotifyFn = void(__fastcall*)(void* self, void* edx, std::uint32_t argument);
    auto at = [vector](std::int32_t i) {
        return static_cast<std::uintptr_t>(vector->data + static_cast<std::uint32_t>(i) * sizeof(DirkPlayer));
    };
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return at(index);
    }
    if (length != 0) {
        return at(index < 0 ? 0 : last);
    }
    if (vector->capacity == 0) {
        const std::int32_t keep = vector->filled < 1 ? vector->filled : 1;
        const std::uintptr_t block = Word(msvc6::GameOperatorNew(sizeof(DirkPlayer)));
        if (block == 0) {
            return at(0);
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uintptr_t to = block + static_cast<std::uint32_t>(i) * sizeof(DirkPlayer);
            if (to != 0) {
                S3RE_CALL(kSetupCopy, DirkPlayer_CopyConstruct)(
                    reinterpret_cast<game::DirkPlayer*>(to), nullptr,
                    reinterpret_cast<const game::DirkPlayer*>(static_cast<std::uint32_t>(at(i))));
            }
        }
        for (std::int32_t i = 0; i < vector->filled; ++i) {
            S3RE_CALL(kSetupDelete, DirkPlayer_ScalarDeletingDestructor)(reinterpret_cast<game::DirkPlayer*>(at(i)),
                                                                         nullptr, 0);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(vector->data)));
        vector->filled = keep;
        vector->data = static_cast<std::uint32_t>(block);
        vector->capacity = 1;
        if (vector->length > 1) {
            vector->length = 1;
        }
    }
    reinterpret_cast<const NotifyFn*>(static_cast<std::uintptr_t>(vector->vtable))[1](vector, nullptr, 0);
    vector->length = 1;
    return at(0);
}

}  // namespace

std::uint32_t __fastcall GameSettings_AddNetPlayer(GameSettings* self, void* edx, std::uintptr_t player,
                                                   std::uint32_t netId);
using AddFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uintptr_t player, std::uint32_t netId);
S3RE_HOOK(0x004342a0, GameSettings_AddNetPlayer, AddFn, Original_GameSettings_AddNetPlayer, GameSettings_AddNetPlayer);

// Purpose: A network player joined the game setup: give it a free slot
// (the one saved for it when a savegame is loaded, one in its clan's team,
// or the first open one) and tell the others; true when it got a slot.
std::uint32_t __fastcall GameSettings_AddNetPlayer(GameSettings* self, void*, std::uintptr_t player,
                                                   std::uint32_t netId) {
    using IndexFn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t index);
    using DataFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, void* buffer, std::uint32_t* size,
                                              std::uint32_t zero);
    using AttachNetFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t netId,
                                                   std::uint32_t id, std::uintptr_t player, std::uint32_t flag);
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(reinterpret_cast<void*>(Word(&lock)), nullptr,
                                                     reinterpret_cast<void*>(static_cast<std::uint32_t>(Word(self))));
    std::uint8_t added = 0;
    __try {
        std::uint32_t size = kPlayerDataBytes;
        alignas(4) std::uint8_t data[kPlayerDataBytes];
        const auto* playerVtable =
            reinterpret_cast<const DataFn*>(static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(player)));
        playerVtable[kPlayerDataSlot](player, nullptr, data, &size, 0);
        alignas(4) std::uint8_t message[0x14];  // Dirk::priv::CLMPlayerdata (a Lobby::CLMGeneric)
        S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_ConstructFromData)(Word(message), nullptr,
                                                                         static_cast<std::uint32_t>(Word(data)), size);
        const std::uint32_t freeId = S3RE_CALL(kLowestFreeNetId, GameSettings_LowestFreeNetId)(
            reinterpret_cast<game::GameSettings*>(Word(self)), nullptr);
        auto setupField = [self](std::uintptr_t getter, std::uint32_t i) {
            const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
                reinterpret_cast<watcom::VectorBase*>(Setups(self)), nullptr, static_cast<std::int32_t>(i));
            return reinterpret_cast<Member0>(getter)(SetupAddress(self, checked), nullptr);
        };
        std::uint32_t i = 0;
        if (self->is_savegame != 0) {
            for (; i < self->player_setups.length; ++i) {
                const std::int32_t entry = S3RE_CALL(kNetIdIndexCheck, watcom::PtrVector_Index)(
                    reinterpret_cast<watcom::PtrVector*>(&self->net_ids), nullptr, static_cast<std::int32_t>(i));
                const auto* ids = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(self->net_ids.data));
                if (ids[entry] == netId && setupField(kSetupType, i) == kTypeOpen) {
                    break;
                }
            }
        } else if (self->by_clan != 0) {
            const std::uint32_t team = S3RE_CALL(kFindTeamForClan, GameSettings_FindTeamForClan)(
                reinterpret_cast<game::GameSettings*>(Word(self)), nullptr,
                S3RE_CALL(kClanPack, CLMPlayerdata_ClanPack)(Word(message), nullptr));
            for (; i < self->player_setups.length; ++i) {
                if (setupField(kSetupType, i) == kTypeOpen && setupField(kParty, i) == team) {
                    break;
                }
            }
            if (i < self->player_setups.length) {
                const std::uint32_t party = setupField(kParty, i);
                const std::int32_t checked = S3RE_CALL(kTeamIndexCheck, TeamVector_Index)(
                    reinterpret_cast<watcom::VectorBase*>(&self->teams), nullptr, static_cast<std::int32_t>(party));
                const std::uintptr_t teamAddress = self->teams.data + static_cast<std::uint32_t>(checked) * kTeamBytes;
                S3RE_CALL(kCheckClans, CTeam_CheckClans)(
                    reinterpret_cast<game::CTeam*>(teamAddress), nullptr,
                    S3RE_CALL(kClanPack, CLMPlayerdata_ClanPack)(Word(message), nullptr));
            }
        } else {
            for (; i < self->player_setups.length; ++i) {
                if (setupField(kSetupType, i) == kTypeOpen) {
                    break;
                }
            }
        }
        if (i < self->player_setups.length) {
            const std::uint32_t playerId = *reinterpret_cast<const std::uint32_t*>(player + 8);
            const auto index = static_cast<std::int32_t>(i);
            S3RE_CALL_AS(kSetType, DirkPlayer_SetType, Member1)(
                InlinedVectorAtResize<sizeof(DirkPlayer), kResizeNoClamp, false>(Setups(self), index), nullptr,
                kTypeLocal);
            S3RE_CALL_AS(kAttachNetPlayer, DirkPlayer_AttachNetPlayer, AttachNetFn)(
                InlinedVectorAtResize<sizeof(DirkPlayer), kResizeNoClamp, false>(Setups(self), index), nullptr, freeId,
                playerId, player, 0);
            S3RE_CALL(kRequestSlotInfos, GameSettings_RequestSlotInfos)(
                reinterpret_cast<game::GameSettings*>(Word(self)), nullptr);
            added = 1;
        }
        for (std::uint32_t j = 0; j < self->player_setups.length; ++j) {
            S3RE_CALL_AS(kLogSlot, DirkPlayer_LogSlot, Member0)(
                InlinedVectorAtResize<sizeof(DirkPlayer), kPlayerResize, true>(Setups(self),
                                                                               static_cast<std::int32_t>(j)),
                nullptr);
        }
        S3RE_CALL(kMessageDestroy, Lobby_CLMGeneric_Destroy)(reinterpret_cast<void*>(Word(message)), nullptr);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
        }
    }
    const std::uint32_t eax =
        S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
    return (eax & 0xffffff00u) | added;
}

std::uint32_t __fastcall GameSettings_NetIdOfPlayer(GameSettings* self, void* edx, std::uint32_t id);
using NetIdFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x00434ec0, GameSettings_NetIdOfPlayer, NetIdFn, Original_GameSettings_NetIdOfPlayer,
          GameSettings_NetIdOfPlayer);

// Purpose: The game-setup network id of the local or computer player slot
// that belongs to the network player `id` (-1 if none).
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(GameSettings* self, void*, std::uint32_t id) {
    using IndexFn = std::int32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(reinterpret_cast<void*>(Word(&lock)), nullptr,
                                                     reinterpret_cast<void*>(static_cast<std::uint32_t>(Word(self))));
    std::uint32_t result = kNoNetId;
    __try {
        auto typeAt = [self](std::int32_t i) {
            const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
                reinterpret_cast<watcom::VectorBase*>(Setups(self)), nullptr, i);
            return S3RE_CALL(kSetupType, GetMemberDword5C)(reinterpret_cast<void*>(SetupAddress(self, checked)),
                                                           nullptr);
        };
        auto netPlayerAt = [self](std::int32_t i) {
            return S3RE_CALL_AS(kNetPlayer, DirkPlayer_NetPlayer, Member0)(
                InlinedVectorAtResize<sizeof(DirkPlayer), kResizeNoClamp, false>(Setups(self), i), nullptr);
        };
        for (std::uint32_t i = 0; i < self->player_setups.length && result == kNoNetId; ++i) {
            const auto index = static_cast<std::int32_t>(i);
            if (typeAt(index) != kTypeLocal && typeAt(index) != kTypeComputer) {
                continue;
            }
            if (netPlayerAt(index) == 0) {
                continue;
            }
            const std::uint32_t player = netPlayerAt(index);
            if (*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(player) + 8) != id) {
                continue;
            }
            result = S3RE_CALL(kGetNetId, GetMemberDword10)(
                reinterpret_cast<void*>(SetupAtDeleting(Setups(self), index)), nullptr);
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
    return result;
}

std::uint32_t __fastcall GameSettings_DestroyPlayer(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag);
using DestroyFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag);
S3RE_HOOK(0x00434a00, GameSettings_DestroyPlayer, DestroyFn, Original_GameSettings_DestroyPlayer,
          GameSettings_DestroyPlayer);

// Purpose: A network player left the game setup: its slot is marked (type
// 3 with the flag, probably "left"; otherwise reset to an open human slot).
std::uint32_t __fastcall GameSettings_DestroyPlayer(GameSettings* self, void*, std::uint32_t id, std::uint32_t flag) {
    std::uint32_t lock = 0;
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(reinterpret_cast<void*>(Word(&lock)), nullptr,
                                                     reinterpret_cast<void*>(static_cast<std::uint32_t>(Word(self))));
    __try {
        const std::int32_t index = FindSetup(self, id);
        GameDebugLog(texts::kParamsDestroyPlayer, id, index, flag & 0xff);
        if (flag & 0xff) {
            S3RE_CALL(kSetType, DirkPlayer_SetType)(
                reinterpret_cast<game::DirkPlayer*>(SetupAddress(self, SetupIndex(self, index))), nullptr, kTypeLeft);
        } else {
            const std::uintptr_t setup =
                InlinedVectorAt<sizeof(DirkPlayer), kSetupCopy, kSetupDestruct>(Setups(self), index);
            S3RE_CALL(kSetType, DirkPlayer_SetType)(reinterpret_cast<game::DirkPlayer*>(setup), nullptr, kTypeHuman);
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
        }
    }
    return S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
}

std::uint32_t __fastcall GameSettings_AttachNetPlayerToSlot(GameSettings* self, void* edx, std::uintptr_t player);
using AttachFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uintptr_t player);
S3RE_HOOK(0x00434690, GameSettings_AttachNetPlayerToSlot, AttachFn, Original_GameSettings_AttachNetPlayerToSlot,
          GameSettings_AttachNetPlayerToSlot);

// Purpose: On a client, attaches a network player that joined to the game
// setup's slot with the same id.
std::uint32_t __fastcall GameSettings_AttachNetPlayerToSlot(GameSettings* self, void*, std::uintptr_t player) {
    using IndexFn = std::int32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
    using AttachNetFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t netId,
                                                   std::uint32_t id, std::uintptr_t player, std::uint32_t flag);
    const std::uint32_t playerId = *reinterpret_cast<const std::uint32_t*>(player + 8);
    std::uint32_t i = 0;
    for (; i < self->player_setups.length; ++i) {
        const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
            reinterpret_cast<watcom::VectorBase*>(Setups(self)), nullptr, static_cast<std::int32_t>(i));
        if (S3RE_CALL(kGetMember4, Folded_GetMember4)(reinterpret_cast<void*>(SetupAddress(self, checked)), nullptr) ==
            playerId) {
            break;
        }
    }
    if (i >= self->player_setups.length) {
        return self->player_setups.length;
    }
    const std::int32_t first = SetupIndex(self, static_cast<std::int32_t>(i));
    const std::int32_t second = SetupIndex(self, static_cast<std::int32_t>(i));
    const std::uint32_t netId =
        S3RE_CALL(kGetNetId, GetMemberDword10)(reinterpret_cast<void*>(SetupAddress(self, first)), nullptr);
    return S3RE_CALL(kAttachNetPlayer, DirkPlayer_AttachNetPlayer)(
        reinterpret_cast<game::DirkPlayer*>(SetupAddress(self, second)), nullptr, netId, playerId, player, 0);
}

std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void* edx, std::uint32_t id);
using UpdateFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x00435820, GameSettings_UpdatePlayerFromNet, UpdateFn, Original_GameSettings_UpdatePlayerFromNet,
          GameSettings_UpdatePlayerFromNet);

// Purpose: When a player's data arrives over the network during the game
// setup, updates that player's setup; the host also applies the player's
// race choice and settles the party (team) requests.
std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void*, std::uint32_t id) {
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(reinterpret_cast<void*>(Word(&lock)), nullptr,
                                                     reinterpret_cast<void*>(static_cast<std::uint32_t>(Word(self))));
    __try {
        const std::int32_t index = FindSetup(self, id);
        S3RE_CALL(kReadNetData, DirkPlayer_ReadNetPlayerData)(
            reinterpret_cast<void*>(SetupAddress(self, SetupIndex(self, index))), nullptr);
        if (S3RE_CALL(kIsHost, GameSettings_IsHost)(reinterpret_cast<game::GameSettings*>(Word(self)), nullptr) &
            0xff) {
            const std::int32_t from = SetupIndex(self, index);
            const std::int32_t to = SetupIndex(self, index);
            const std::uint32_t race =
                S3RE_CALL(kRequestedRace, DirkPlayer_RequestedRace)(SetupAddress(self, from), nullptr);
            S3RE_CALL(kSetRace, DirkPlayer_SetRace)(SetupAddress(self, to), nullptr, race);
            S3RE_CALL(kResolveRequests, GameSettings_ResolveTeamRequests)(
                reinterpret_cast<game::GameSettings*>(Word(self)), nullptr);
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
        }
    }
    return S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(reinterpret_cast<void*>(Word(&lock)), nullptr);
}

#if S3RE_WITH_TESTS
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
constexpr std::size_t kNewSetup = 0x2a00;     // operator new's block (one setup)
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
        case kFindTeamForClan:
            return g_choices.race & 3;
        case kTeamIndexCheck:
            return raw[0] & 3;
        case kNetIdIndexCheck:
            return raw[0] < 8 ? raw[0] : 7;
        case msvc6::kOperatorNew:
            return g_choices.resize != 0 ? static_cast<std::uint32_t>(kit::Current().base + kNewSetup) : 0;
        default:
            return 0x5a5a0000u ^ call.callee;
    }
}

// AttachNetPlayerToSlot: the setups' ids (+4) and the player's id (+8)
// from a small set, so that some match; the getters and the index check
// are the real ones.
constexpr std::size_t kPlayer = 0x2800;
void SetupAttach(test::Rng& r, std::uint8_t* b) {
    Setup(r, b);
    const std::size_t vector = kThis + offsetof(GameSettings, player_setups);
    const std::uint32_t length = r.Chance(1, 8) ? 0 : 1 + r.Below(6);
    kit::Put(b, vector + 0x14, length);
    for (std::uint32_t i = 0; i < 6; ++i) {
        kit::Put(b, kSetupBlock + sizeof(DirkPlayer) * i + 4, r.Below(8));
    }
    kit::Put(b, kPlayer + 8, r.Below(8));
}

// NetIdOfPlayer: types 0..3, net players (objects in the buffer with ids
// from a small set) or none; the getters and the index check real.
constexpr std::size_t kNetPlayers = 0x2c00;  // 6 net player objects (0x10 bytes each)
void SetupNetIds(test::Rng& r, std::uint8_t* b) {
    SetupAttach(r, b);
    for (std::uint32_t i = 0; i < 6; ++i) {
        const std::size_t setup = kSetupBlock + sizeof(DirkPlayer) * i;
        kit::Put(b, setup + offsetof(DirkPlayer, type), r.Below(4));
        if (r.Chance(1, 4)) {
            kit::Put(b, setup, 0);
        } else {
            kit::Link(b, setup, kNetPlayers + 0x10 * i);
        }
        kit::Put(b, kNetPlayers + 0x10 * i + 8, r.Below(5));
    }
}

// AddNetPlayer: the player at kPlayer with its own vtable (slot 2 records
// 3 arguments, the buffer not recorded), types 0..2, parties 0..3, the
// savegame and clan flags random, the saved network ids (+0x90) in the
// buffer, the teams' block in the buffer.
constexpr std::size_t kPlayerTable = 0x2700;
constexpr std::size_t kNetIds = 0x2740;      // 8 ints
constexpr std::size_t kTeams = 0x3000;       // 4 teams (0x40 each)
constexpr std::uint32_t kPlayerDataId = kit::kVirtual3Id + 0x800 + 4 * kPlayerDataSlot;
void SetupAdd(test::Rng& r, std::uint8_t* b) {
    SetupNetIds(r, b);
    kit::Link(b, kPlayer, kPlayerTable);
    kit::Put(b, kPlayerTable + 4 * kPlayerDataSlot,
             static_cast<std::uint32_t>(Word(kit::ThisOutStubFor<kPlayerDataId>(std::make_index_sequence<3>{}))));
    for (std::uint32_t i = 0; i < 6; ++i) {
        const std::size_t setup = kSetupBlock + sizeof(DirkPlayer) * i;
        kit::Put(b, setup + offsetof(DirkPlayer, type), r.Chance(1, 2) ? 0 : r.Below(3));
        kit::Put(b, setup + offsetof(DirkPlayer, party), r.Below(4));
    }
    b[kThis + offsetof(GameSettings, is_savegame)] = r.Chance(1, 3) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    b[kThis + offsetof(GameSettings, by_clan)] = r.Chance(1, 2) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    kit::Link(b, kThis + offsetof(GameSettings, net_ids) + 8, kNetIds);
    for (std::uint32_t i = 0; i < 8; ++i) {
        kit::Put(b, kNetIds + 4 * i, r.Below(4));
    }
    kit::Link(b, kThis + offsetof(GameSettings, teams) + 8, kTeams);
}

int Compare(test::Context& ctx, UpdateFn ours, int cases, AttachFn attach = &GameSettings_AttachNetPlayerToSlot,
            DestroyFn destroy = &GameSettings_DestroyPlayer, NetIdFn netId = &GameSettings_NetIdOfPlayer,
            AddFn add = &GameSettings_AddNetPlayer) {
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
        .This<kResolveRequests, 0>()
        .This<kAttachNetPlayer, 4>()
        .This<kSetType, 1>()
        .This<kSetupCopy, 1>()
        .Cdecl<0x00428720, 4>()  // DebugLog (format, id, index, flag)
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    stubs.This<kResizeNoClamp, 1>().This<kSetupDelete, 1>();
    stubs.ThisOut<kPlayerdataConstruct, 2>()
        .This<kClanPack, 0>()
        .This<kMessageDestroy, 0>()
        .This<kLowestFreeNetId, 0>()
        .This<kFindTeamForClan, 1>()
        .This<kTeamIndexCheck, 1>()
        .This<kCheckClans, 1>()
        .This<kNetIdIndexCheck, 1>()
        .This<kRequestSlotInfos, 0>()
        .This<kLogSlot, 0>();
    kit::Compare(
        ctx, "AddNetPlayer", cases, SetupAdd,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_GameSettings_AddNetPlayer(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                      base + kPlayer, r.Below(4));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return add(reinterpret_cast<GameSettings*>(base + kThis), nullptr, base + kPlayer, r.Below(4));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "NetIdOfPlayer", cases, SetupNetIds,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_GameSettings_NetIdOfPlayer(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                       r.Below(5));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return netId(reinterpret_cast<GameSettings*>(base + kThis), nullptr, r.Below(5));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "DestroyPlayer", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t id = r.Next32();
            return Original_GameSettings_DestroyPlayer(reinterpret_cast<GameSettings*>(base + kThis), nullptr, id,
                                                       r.Chance(1, 2) ? 0 : r.Next32());
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t id = r.Next32();
            return destroy(reinterpret_cast<GameSettings*>(base + kThis), nullptr, id, r.Chance(1, 2) ? 0 : r.Next32());
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "AttachNetPlayerToSlot", cases, SetupAttach,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_GameSettings_AttachNetPlayerToSlot(reinterpret_cast<GameSettings*>(base + kThis), nullptr,
                                                               base + kPlayer);
        },
        [&](std::uintptr_t base, test::Rng&) {
            return attach(reinterpret_cast<GameSettings*>(base + kThis), nullptr, base + kPlayer);
        },
        0xffffffffu, &Effect);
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

// Wrong: the last matching setup instead of the first.
std::uint32_t __fastcall WrongAttach(GameSettings* self, void* edx, std::uintptr_t player) {
    const std::uint32_t playerId = *reinterpret_cast<const std::uint32_t*>(player + 8);
    const std::uint32_t length = self->player_setups.length;
    for (std::uint32_t i = length; i-- > 0;) {
        auto* setup = reinterpret_cast<DirkPlayer*>(SetupAddress(self, static_cast<std::int32_t>(i)));
        if (setup->id04 == playerId) {
            for (std::uint32_t k = 0; k < i; ++k) {  // hide the earlier matches
                auto* other = reinterpret_cast<DirkPlayer*>(SetupAddress(self, static_cast<std::int32_t>(k)));
                if (other->id04 == playerId) {
                    other->id04 ^= 0x100;
                    const std::uint32_t result = GameSettings_AttachNetPlayerToSlot(self, edx, player);
                    other->id04 ^= 0x100;
                    return result;
                }
            }
            break;
        }
    }
    return GameSettings_AttachNetPlayerToSlot(self, edx, player);
}

// Wrong: computer players not considered.
std::uint32_t __fastcall WrongNetId(GameSettings* self, void* edx, std::uint32_t id) {
    std::vector<std::uint32_t> types;
    for (std::uint32_t i = 0; i < self->player_setups.length; ++i) {
        auto* setup = reinterpret_cast<DirkPlayer*>(SetupAddress(self, static_cast<std::int32_t>(i)));
        types.push_back(setup->type);
        if (setup->type == kTypeComputer) {
            setup->type = 0;
        }
    }
    const std::uint32_t result = GameSettings_NetIdOfPlayer(self, edx, id);
    for (std::uint32_t i = 0; i < types.size(); ++i) {
        reinterpret_cast<DirkPlayer*>(SetupAddress(self, static_cast<std::int32_t>(i)))->type = types[i];
    }
    return result;
}

// Wrong: the savegame flag ignored.
std::uint32_t __fastcall WrongAdd(GameSettings* self, void* edx, std::uintptr_t player, std::uint32_t netId) {
    const std::uint8_t saved = self->is_savegame;
    self->is_savegame = 0;
    const std::uint32_t result = GameSettings_AddNetPlayer(self, edx, player, netId);
    self->is_savegame = saved;
    return result;
}

// Wrong: the flag's whole dword tested.
std::uint32_t __fastcall WrongDestroy(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag) {
    return GameSettings_DestroyPlayer(self, edx, id, flag != 0 ? 1 : 0);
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
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe2, &GameSettings_UpdatePlayerFromNet, 3000, &WrongAttach) > 0);
    test::Context probe3(ctx.name(), 3, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe3, &GameSettings_UpdatePlayerFromNet, 3000, &GameSettings_AttachNetPlayerToSlot,
                        &WrongDestroy) > 0);
    test::Context probe4(ctx.name(), 4, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe4, &GameSettings_UpdatePlayerFromNet, 3000, &GameSettings_AttachNetPlayerToSlot,
                        &GameSettings_DestroyPlayer, &WrongNetId) > 0);
    test::Context probe5(ctx.name(), 5, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe5, &GameSettings_UpdatePlayerFromNet, 3000, &GameSettings_AttachNetPlayerToSlot,
                        &GameSettings_DestroyPlayer, &GameSettings_NetIdOfPlayer, &WrongAdd) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
