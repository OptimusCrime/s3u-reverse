// The game setup's players as they join, change and leave over the network.

#include "game/net/net_help_types.h"
#include "game/framework/critical_section.h"
#include "game/net/lobby_message_classes.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLeft = 3;  // (the type 3 of re/structs.md: probably a left player)
constexpr std::uint32_t kTypeLocal = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kNoNetId = 0xffffffff;
constexpr std::uint32_t kTypeOpen = 0;  // an open (human) slot

}  // namespace

S3RE_METHOD(0x004342a0, GameSettings::AddNetPlayer);

// A network player joined the game setup: give it a free slot (the one saved for it when a savegame is loaded, one in
// its clan's team, or the first open one) and tell the others; true when it got a slot.
std::uint8_t GameSettings::AddNetPlayer(framework::CPlayer* player, std::uint32_t netId) {
    const GameLock locked(&this->lock);
    const std::vector<std::uint8_t> data = player->GetPlayerData();
    lobby::CLMPlayerdata message(data.data(), static_cast<std::uint32_t>(data.size()));
    const std::uint32_t team = is_savegame == 0 && by_clan != 0 ? FindTeamForClan(CLMPlayerdata_ClanPack(&message)) : 0;

    // The open slot for the player: a savegame's with the same id, by clan
    // one of the clan's team, otherwise the first.
    const auto fits = [&](std::uint32_t i) {
        const DirkPlayer& setup = player_setups[i];
        if (setup.Type() != kTypeOpen) {
            return false;
        }
        if (is_savegame != 0) {
            return static_cast<std::uint32_t>(net_ids.At(static_cast<std::int32_t>(i))) == netId;
        }
        return by_clan == 0 || setup.Party() == team;
    };
    std::uint32_t slot = 0;
    while (slot < player_setups.size() && !fits(slot)) {
        ++slot;
    }
    const bool added = slot < player_setups.size();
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

// The game-setup network id of the local or computer player slot that belongs to the network player `id` (-1 if none).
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

// A network player left the game setup: its slot is marked (type 3 with the flag, probably "left"; otherwise reset to
// an open human slot).
void GameSettings::DestroyPlayer(std::uint32_t id, std::uint32_t flag) {
    const GameLock locked(&this->lock);
    const std::int32_t index = SetupIndexOf(id);
    DebugLog(texts::kParamsDestroyPlayer, id, index, flag & 0xff);
    player_setups.At(index).SetType((flag & 0xff) != 0 ? kTypeLeft : kTypeHuman);
}

S3RE_METHOD(0x00434690, GameSettings::AttachNetPlayerToSlot);

// On a client, attaches a network player that joined to the game setup's slot with the same id.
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

// When a player's data arrives over the network during the game setup, updates that player's setup; the host also
// applies the player's race choice and settles the party (team) requests.
void GameSettings::UpdatePlayerFromNet(std::uint32_t id) {
    const GameLock locked(&this->lock);
    DirkPlayer& setup = player_setups.At(SetupIndexOf(id));
    setup.ReadNetPlayerData();
    if (is_host != 0) {
        setup.SetRace(setup.RequestedRace());
        ResolveTeamRequests();
    }
}

}  // namespace s3re::game
