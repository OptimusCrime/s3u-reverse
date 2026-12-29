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

#include "game/framework/critical_section.h"
#include "game/net/lobby_message_classes.h"
#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::watcom {
// Our replacements called here.
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// ui/game_settings_local_player.cpp

// Our replacements called here.
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
// framework/win32_locks.cpp
// net/lobby_memory_block.cpp
// net/net_help_types.cpp
std::uint32_t CLMPlayerdata_ClanPack(s3re::game::framework::CLMGeneric* self);
// net/net_player_setup.cpp
// ui/game_player_setup_net_data.cpp
// ui/game_settings.cpp
// ui/game_settings_access.cpp
// ui/game_settings_load.cpp
// ui/game_settings_local_player.cpp
// ui/game_settings_players.cpp
// ui/game_settings_team_requests.cpp
// ui/game_settings_vectors.cpp

namespace {

constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLeft = 3;                  // (the type 3 of re/structs.md: probably a left player)
constexpr std::uint32_t kTypeLocal = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kNoNetId = 0xffffffff;
constexpr std::uint32_t kPlayerDataBytes = 0x400;
constexpr std::uint32_t kTypeOpen = 0;                  // an open (human) slot

}  // namespace

S3RE_METHOD(0x004342a0, GameSettings::AddNetPlayer);

// Purpose: A network player joined the game setup: give it a free slot
// (the one saved for it when a savegame is loaded, one in its clan's team,
// or the first open one) and tell the others; true when it got a slot.
std::uint8_t GameSettings::AddNetPlayer(framework::CPlayer* player, std::uint32_t netId) {
    const GameLock locked(&this->lock);
    std::uint32_t size = kPlayerDataBytes;
    alignas(4) std::uint8_t data[kPlayerDataBytes];
    player->GetPlayerData(data, &size, 0);
    lobby::CLMPlayerdata message(data, size);
    const std::uint32_t team = is_savegame == 0 && by_clan != 0 ? FindTeamForClan(CLMPlayerdata_ClanPack(&message)) : 0;

    // The open slot for the player: a savegame's with the same id, by clan
    // one of the clan's team, otherwise the first.
    const auto fits = [&](std::uint32_t i) {
        const DirkPlayer& setup = player_setups[i];
        if (setup.Type() != kTypeOpen) {
            return false;
        }
        if (is_savegame != 0) {
            return static_cast<std::uint32_t>(net_ids.Checked(static_cast<std::int32_t>(i))) == netId;
        }
        return by_clan == 0 || setup.Party() == team;
    };
    std::uint32_t slot = 0;
    while (slot < player_setups.length && !fits(slot)) {
        ++slot;
    }
    const bool added = slot < player_setups.length;
    if (added) {
        const std::uint32_t freeId = LowestFreeNetId();
        DirkPlayer& setup = player_setups[slot];
        setup.SetType(kTypeLocal);
        setup.AttachNetPlayer(freeId, player->id, player, 0);
        RequestSlotInfos();
    }
    for (const DirkPlayer& setup : player_setups) {
        setup.LogSlot();
    }
    return added ? 1 : 0;
}

S3RE_METHOD(0x00434ec0, GameSettings::NetIdOfPlayer);

// Purpose: The game-setup network id of the local or computer player slot
// that belongs to the network player `id` (-1 if none).
std::uint32_t GameSettings::NetIdOfPlayer(std::uint32_t id) {
    const GameLock locked(&this->lock);
    for (DirkPlayer& setup : player_setups) {
        if (setup.Type() != kTypeLocal && setup.Type() != kTypeComputer) {
            continue;
        }
        const framework::CPlayer* const player = setup.NetPlayer();
        if (player != nullptr && player->id == id && setup.PlayerId() != kNoNetId) {
            return setup.PlayerId();
        }
    }
    return kNoNetId;
}

S3RE_METHOD(0x00434a00, GameSettings::DestroyPlayer);

// Purpose: A network player left the game setup: its slot is marked (type
// 3 with the flag, probably "left"; otherwise reset to an open human slot).
void GameSettings::DestroyPlayer(std::uint32_t id, std::uint32_t flag) {
    const GameLock locked(&this->lock);
    const std::int32_t index = SetupIndexOf(id);
    DebugLog(texts::kParamsDestroyPlayer, id, index, flag & 0xff);
    player_setups.Checked(index).SetType((flag & 0xff) != 0 ? kTypeLeft : kTypeHuman);
}

S3RE_METHOD(0x00434690, GameSettings::AttachNetPlayerToSlot);

// Purpose: On a client, attaches a network player that joined to the game
// setup's slot with the same id.
void GameSettings::AttachNetPlayerToSlot(framework::CPlayer* player) {
    const std::uint32_t playerId = player->id;
    for (DirkPlayer& setup : player_setups) {
        if (setup.NetPlayerId() == playerId) {
            setup.AttachNetPlayer(setup.PlayerId(), playerId, player, 0);
            return;
        }
    }
}

S3RE_METHOD(0x00435820, GameSettings::UpdatePlayerFromNet);

// Purpose: When a player's data arrives over the network during the game
// setup, updates that player's setup; the host also applies the player's
// race choice and settles the party (team) requests.
void GameSettings::UpdatePlayerFromNet(std::uint32_t id) {
    const GameLock locked(&this->lock);
    DirkPlayer& setup = player_setups.Checked(SetupIndexOf(id));
    setup.ReadNetPlayerData();
    if (is_host != 0) {
        setup.SetRace(setup.RequestedRace());
        ResolveTeamRequests();
    }
}

}  // namespace s3re::game
