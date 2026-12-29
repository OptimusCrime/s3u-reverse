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
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/game_settings_vectors.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/game_settings_local_player.cpp
void __fastcall CTeam_CheckClans(CTeam* self, void*, std::uint32_t);
std::uint32_t __fastcall GameSettings_FindTeamForClan(GameSettings* self, void*, std::uint32_t clan);

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(s3re::game::DirkPlayer* self, void*);
// framework/win32_locks.cpp
// net/lobby_memory_block.cpp
// net/net_help_types.cpp
std::uint32_t __fastcall CLMPlayerdata_ClanPack(s3re::game::framework::CLMGeneric* self, void*);
framework::CLMGeneric* __fastcall CLMPlayerdata_ConstructFromData(s3re::game::framework::CLMGeneric* self, void*, const void* data,
                                                         std::uint32_t size);
// net/net_player_setup.cpp
s3re::game::framework::CPlayer* __fastcall DirkPlayer_NetPlayer(DirkPlayer* self, void*);
// ui/game_player_setup_net_data.cpp
// ui/game_settings.cpp
// ui/game_settings_access.cpp
// ui/game_settings_load.cpp
// ui/game_settings_local_player.cpp
void __fastcall CTeam_CheckClans(CTeam* self, void*, std::uint32_t);
void __fastcall DirkPlayer_AttachNetPlayer(DirkPlayer* self, void*, std::uint32_t id, std::uint32_t b,
                                                    s3re::game::framework::CPlayer* netPlayer, std::uint32_t flag);
std::uint32_t __fastcall GameSettings_FindTeamForClan(GameSettings* self, void*, std::uint32_t clan);
void __fastcall DirkPlayer_SetType(DirkPlayer* self, void*, std::uint32_t type);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_ConstructId(DirkPlayer* self, void* edx, std::uint32_t id);
DirkPlayer* __fastcall DirkPlayer_CopyConstruct(DirkPlayer* self, void*, const DirkPlayer* from);
// ui/game_settings_team_requests.cpp
// ui/game_settings_vectors.cpp
std::int32_t __fastcall PlayerVector_Index(PlayerSetupVector* self, void*, std::int32_t index);
std::int32_t __fastcall TeamVector_Index(TeamVector* self, void*, std::int32_t index);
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
constexpr std::uintptr_t kAttachNetPlayer = 0x0049f190;  // Dirk::CPlayer::AttachNetPlayer
S3RE_CODE_CONSTANT std::uintptr_t kSetupCopy = S3RE_CODE(0x0049eaf0, DirkPlayer_CopyConstruct);       // DirkPlayer(const&)
constexpr std::uintptr_t kSetType = 0x0049f360;         // Dirk::CPlayer::SetType
constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLeft = 3;                  // (the type 3 of re/structs.md: probably a left player)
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
constexpr std::uintptr_t kTeamIndexCheck = 0x00437e20;  // WCValSortedVector<CTeam>::IndexCheck
constexpr std::uintptr_t kCheckClans = 0x004a0e10;      // Dirk::CTeam::CheckClans
constexpr std::uintptr_t kNetIdIndexCheck = 0x00428ee0;  // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kRequestSlotInfos = 0x00437060;  // GameSettings::RequestSlotInfos
constexpr std::uintptr_t kLogSlot = 0x004a01c0;         // Dirk::CPlayer::LogSlot
constexpr std::size_t kPlayerDataSlot = 2;              // (buffer, size*, 0)
constexpr std::uint32_t kPlayerDataBytes = 0x400;
constexpr std::uint32_t kTypeOpen = 0;                  // an open (human) slot
constexpr std::size_t kFindSlot = 3;                     // find(value*, occurrence, index*)
constexpr watcom::FindMode kFindMode{1};  // (an ordered vector ignores it)
constexpr std::int32_t kNotFound = -1;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* value, std::uint32_t occurrence,
                                          std::int32_t* index);

PlayerSetupVector* Setups(GameSettings* self) { return self->player_setups.get(); }

// The setup's index through the inlined operator[] (with growth).
std::int32_t SetupIndex(GameSettings* self, std::int32_t index) {
    PlayerSetupVector* const setups = Setups(self);
    const DirkPlayer* const at = InlinedVectorAtResize<true>(setups, index, S3RE_CALL(kPlayerResize, PlayerVector_Resize));
    return static_cast<std::int32_t>(at - setups->Elements());
}

DirkPlayer* SetupAddress(GameSettings* self, std::int32_t index) {
    return Setups(self)->Elements() + index;
}

// The index of the setup made for `id`, found through the vector's slot 3
// (-1: none or an empty vector); the local setup destroyed.
std::int32_t FindSetup(GameSettings* self, std::uint32_t id) {
    alignas(void*) DirkPlayer local;
    S3RE_CALL(0x0049e9f0, DirkPlayer_ConstructId)(&local, nullptr, id);
    std::int32_t found = 0;
    std::int32_t index = kNotFound;
    if (self->player_setups->length != 0) {
        if (self->player_setups->Find(&local, kFindMode, &found) != 0) {
            index = found;
        }
    }
    local.Destruct();
    return index;
}

// The inlined operator[] of NetIdOfPlayer's last lookup: as
// InlinedVectorAt, but the old elements are destroyed by the scalar
// deleting destructor with 0 (0x435076..0x43516f).
DirkPlayer* SetupAtDeleting(PlayerSetupVector* vector, std::int32_t index) {
    const std::uint32_t length = vector->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return vector->Elements() + index;
    }
    if (length != 0) {
        return vector->Elements() + (index < 0 ? 0 : last);
    }
    if (vector->capacity == 0) {
        const std::int32_t keep = vector->filled < 1 ? vector->filled : 1;
        DirkPlayer* const block = framework::AllocateObject<DirkPlayer>(sizeof(DirkPlayer));
        if (block == nullptr) {
            return vector->Elements();
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            DirkPlayer* const to = block + i;
            if (to != nullptr) {
                to->CopyConstruct(vector->Elements() + i);
            }
        }
        for (std::int32_t i = 0; i < vector->filled; ++i) {
            (vector->Elements() + i)->ScalarDeletingDestructor(0);
        }
        msvc6::GameOperatorDelete(vector->Elements());
        vector->filled = keep;
        vector->SetElements(block);
        vector->capacity = 1;
        if (vector->length > 1) {
            vector->length = 1;
        }
    }
    vector->InitUpTo(0);
    vector->length = 1;
    return vector->Elements();
}

}  // namespace

std::uint8_t __fastcall GameSettings_AddNetPlayer(GameSettings* self, void* edx, s3re::game::framework::CPlayer* player,
                                                   std::uint32_t netId);
using AddFn = decltype(&GameSettings_AddNetPlayer);
S3RE_HOOK(0x004342a0, GameSettings_AddNetPlayer, AddFn, Original_GameSettings_AddNetPlayer, GameSettings_AddNetPlayer);

// Purpose: A network player joined the game setup: give it a free slot
// (the one saved for it when a savegame is loaded, one in its clan's team,
// or the first open one) and tell the others; true when it got a slot.
std::uint8_t __fastcall GameSettings_AddNetPlayer(GameSettings* self, void*, s3re::game::framework::CPlayer* player,
                                                   std::uint32_t netId) {
    using IndexFn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t index);
    using AttachNetFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t netId,
                                                   std::uint32_t id, framework::CPlayer* player, std::uint32_t flag);
    framework::CLock lock{};
    lock.Lock(&self->lock);
    std::uint8_t added = 0;
    S3RE_TRY {
        std::uint32_t size = kPlayerDataBytes;
        alignas(4) std::uint8_t data[kPlayerDataBytes];
        player->GetPlayerData(data, &size, 0);
        msvc6::ObjectBytes<framework::CLMGeneric> message;  // Dirk::priv::CLMPlayerdata (a Lobby::CLMGeneric)
        S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_ConstructFromData)(message.get(), nullptr, data, size);
        const std::uint32_t freeId = self->LowestFreeNetId();
        auto setupField = [self](auto getter, std::uint32_t i) {
            const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
                Setups(self), nullptr, static_cast<std::int32_t>(i));
            return getter(SetupAddress(self, checked));
        };
        auto typeOf = [](const DirkPlayer* setup) { return setup->Type(); };
        auto partyOf = [](const DirkPlayer* setup) { return setup->Party(); };
        std::uint32_t i = 0;
        if (self->is_savegame != 0) {
            for (; i < self->player_setups->length; ++i) {
                const std::int32_t entry =
                    self->net_ids->Plain()->Index(static_cast<std::int32_t>(i));
                if (static_cast<std::uint32_t>((*self->net_ids)[entry]) == netId &&
                    setupField(typeOf, i) == kTypeOpen) {
                    break;
                }
            }
        } else if (self->by_clan != 0) {
            const std::uint32_t team = self
                                           ->FindTeamForClan(S3RE_CALL(kClanPack, CLMPlayerdata_ClanPack)(
                                               message.get(), nullptr));
            for (; i < self->player_setups->length; ++i) {
                if (setupField(typeOf, i) == kTypeOpen && setupField(partyOf, i) == team) {
                    break;
                }
            }
            if (i < self->player_setups->length) {
                const std::uint32_t party = setupField(partyOf, i);
                const std::int32_t checked = S3RE_CALL(kTeamIndexCheck, TeamVector_Index)(
                    self->teams.get(), nullptr, static_cast<std::int32_t>(party));
                CTeam* const teamAddress = self->teams->Elements() + checked;
                teamAddress->CheckClans(S3RE_CALL(kClanPack, CLMPlayerdata_ClanPack)(message.get(), nullptr));
            }
        } else {
            for (; i < self->player_setups->length; ++i) {
                if (setupField(typeOf, i) == kTypeOpen) {
                    break;
                }
            }
        }
        if (i < self->player_setups->length) {
            const std::uint32_t playerId = player->id;
            const auto index = static_cast<std::int32_t>(i);
            InlinedVectorAtResize<false>(Setups(self), index, S3RE_CALL(kResizeNoClamp, PlayerVector_ResizeClampLength))
                ->SetType(kTypeLocal);
            InlinedVectorAtResize<false>(Setups(self), index, S3RE_CALL(kResizeNoClamp, PlayerVector_ResizeClampLength))
                ->AttachNetPlayer(static_cast<std::uint32_t>(freeId), static_cast<std::uint32_t>(playerId), player, 0);
            self->RequestSlotInfos();
            added = 1;
        }
        for (std::uint32_t j = 0; j < self->player_setups->length; ++j) {
            S3RE_CALL(kLogSlot, DirkPlayer_LogSlot)(
                InlinedVectorAtResize<true>(Setups(self), static_cast<std::int32_t>(j), S3RE_CALL(kPlayerResize, PlayerVector_Resize)), nullptr);
        }
        message->Destroy();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    return added;
}

std::uint32_t __fastcall GameSettings_NetIdOfPlayer(GameSettings* self, void* edx, std::uint32_t id);
using NetIdFn = decltype(&GameSettings_NetIdOfPlayer);
S3RE_HOOK(0x00434ec0, GameSettings_NetIdOfPlayer, NetIdFn, Original_GameSettings_NetIdOfPlayer,
          GameSettings_NetIdOfPlayer);

// Purpose: The game-setup network id of the local or computer player slot
// that belongs to the network player `id` (-1 if none).
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(GameSettings* self, void*, std::uint32_t id) {
    using IndexFn = std::int32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
    framework::CLock lock{};
    lock.Lock(&self->lock);
    std::uint32_t result = kNoNetId;
    S3RE_TRY {
        auto typeAt = [self](std::int32_t i) {
            const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
                Setups(self), nullptr, i);
            return SetupAddress(self, checked)->Type();
        };
        auto netPlayerAt = [self](std::int32_t i) {
            return InlinedVectorAtResize<false>(Setups(self), i,
                                                S3RE_CALL(kResizeNoClamp, PlayerVector_ResizeClampLength))
                ->NetPlayer();
        };
        for (std::uint32_t i = 0; i < self->player_setups->length && result == kNoNetId; ++i) {
            const auto index = static_cast<std::int32_t>(i);
            if (typeAt(index) != kTypeLocal && typeAt(index) != kTypeComputer) {
                continue;
            }
            if (netPlayerAt(index) == nullptr) {
                continue;
            }
            const framework::CPlayer* const player = netPlayerAt(index);
            if (player->id != id) {
                continue;
            }
            result = SetupAtDeleting(Setups(self), index)->PlayerId();
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    return result;
}

void __fastcall GameSettings_DestroyPlayer(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag);
using DestroyFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id, std::uint32_t flag);
S3RE_HOOK(0x00434a00, GameSettings_DestroyPlayer, decltype(&GameSettings_DestroyPlayer), Original_GameSettings_DestroyPlayer,
          GameSettings_DestroyPlayer);

// Purpose: A network player left the game setup: its slot is marked (type
// 3 with the flag, probably "left"; otherwise reset to an open human slot).
void __fastcall GameSettings_DestroyPlayer(GameSettings* self, void*, std::uint32_t id, std::uint32_t flag) {
    framework::CLock lock{};
    lock.Lock(&self->lock);
    S3RE_TRY {
        const std::int32_t index = FindSetup(self, id);
        GameDebugLog(texts::kParamsDestroyPlayer, id, index, flag & 0xff);
        if (flag & 0xff) {
            (SetupAddress(self, SetupIndex(self, index)))->SetType(kTypeLeft);
        } else {
            DirkPlayer* const setup = InlinedVectorAt(Setups(self), index, S3RE_CALL(kSetupCopy, DirkPlayer_CopyConstruct),
                                                      S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct));
            setup->SetType(kTypeHuman);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

void __fastcall GameSettings_AttachNetPlayerToSlot(GameSettings* self, void* edx, s3re::game::framework::CPlayer* player);
using AttachFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, framework::CPlayer* player);
S3RE_HOOK(0x00434690, GameSettings_AttachNetPlayerToSlot, decltype(&GameSettings_AttachNetPlayerToSlot), Original_GameSettings_AttachNetPlayerToSlot,
          GameSettings_AttachNetPlayerToSlot);

// Purpose: On a client, attaches a network player that joined to the game
// setup's slot with the same id.
void __fastcall GameSettings_AttachNetPlayerToSlot(GameSettings* self, void*, s3re::game::framework::CPlayer* player) {
    using IndexFn = std::int32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index);
    using AttachNetFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t netId,
                                                   std::uint32_t id, framework::CPlayer* player, std::uint32_t flag);
    const std::uint32_t playerId = player->id;
    std::uint32_t i = 0;
    for (; i < self->player_setups->length; ++i) {
        const std::int32_t checked = S3RE_CALL(kIndexCheck, PlayerVector_Index)(
            Setups(self), nullptr, static_cast<std::int32_t>(i));
        if (SetupAddress(self, checked)->NetPlayerId() ==
            playerId) {
            break;
        }
    }
    if (i >= self->player_setups->length) {
        return;
    }
    const std::int32_t first = SetupIndex(self, static_cast<std::int32_t>(i));
    const std::int32_t second = SetupIndex(self, static_cast<std::int32_t>(i));
    const std::uint32_t netId =
        SetupAddress(self, first)->PlayerId();
    SetupAddress(self, second)
        ->AttachNetPlayer(netId, playerId, player, 0);
}

void __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void* edx, std::uint32_t id);
using UpdateFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx, std::uint32_t id);
S3RE_HOOK(0x00435820, GameSettings_UpdatePlayerFromNet, decltype(&GameSettings_UpdatePlayerFromNet), Original_GameSettings_UpdatePlayerFromNet,
          GameSettings_UpdatePlayerFromNet);

// Purpose: When a player's data arrives over the network during the game
// setup, updates that player's setup; the host also applies the player's
// race choice and settles the party (team) requests.
void __fastcall GameSettings_UpdatePlayerFromNet(GameSettings* self, void*, std::uint32_t id) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(&self->lock);
    S3RE_TRY {
        const std::int32_t index = FindSetup(self, id);
        (SetupAddress(self, SetupIndex(self, index)))->ReadNetPlayerData();
        if (self->IsHost() & 0xff) {
            const std::int32_t from = SetupIndex(self, index);
            const std::int32_t to = SetupIndex(self, index);
            const std::uint32_t race =
                (SetupAddress(self, from))->RequestedRace();
            (SetupAddress(self, to))->SetRace(race);
            self->ResolveTeamRequests();
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

}  // namespace s3re::game
