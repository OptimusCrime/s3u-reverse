// Choosing the local player of a game's setup, which NewGame, LoadSaveGame and the lobby do once the player setups
// exist.

#include "game/net/net_session_layout.h"
#include "containers/vector.h"
#include "game/debug_log.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kHuman = 0;        // Dirk::CPlayer::type
constexpr std::uint32_t kLocalPlayer = 1;  // set by SetupLocalPlayer, reset by SetType
constexpr std::uint32_t kType3 = 3;        // unknown; keeps the race and the text +0x18 in SetType
constexpr std::uint32_t kNoNetId = 0xffffffff;
constexpr std::int32_t kNoTeam = -1;

void CopyRaceAndParty(DirkPlayer* setup) {
    setup->requested_race = setup->race;
    setup->requested_party = setup->party;
}

}  // namespace

S3RE_METHOD(0x00433e50, GameSettings::SetupLocalPlayer);
S3RE_METHOD(0x00433c80, GameSettings::LowestFreeNetId);
S3RE_METHOD(0x00433a90, GameSettings::FindTeamForClan);
S3RE_METHOD(0x004a0cd0, CTeam::FirstClan);
S3RE_METHOD(0x0049f360, DirkPlayer::SetType);
S3RE_METHOD(0x0049f190, DirkPlayer::AttachNetPlayer);

// Decides which player slot of a new or loaded game is the one played on this computer, gives it a free network id and
// marks it as the local player (the net player object, if any, is attached to it).
void GameSettings::SetupLocalPlayer(framework::CPlayer* netPlayer, std::uint32_t clan) {
    const GameLock locked(&this->lock);
    const auto count = static_cast<std::int32_t>(player_setups.size());
    std::int32_t slot = 0;
    if (is_savegame != 0) {
        DebugLog(texts::kSearchingForNetId, local_net_id);
        while (slot < count && static_cast<std::uint32_t>(net_ids.At(slot)) != local_net_id) {
            ++slot;
        }
    } else if (by_clan == 0) {
        while (slot < count && player_setups[slot].type != kHuman) {
            ++slot;
        }
    } else {
        const std::uint32_t team = FindTeamForClan(clan);
        while (slot < count && (player_setups[slot].type != kHuman || player_setups[slot].party != team)) {
            ++slot;
        }
    }
    const std::uint32_t id = LowestFreeNetId();
    local_player_id = id;
    DirkPlayer& setup = player_setups.At(slot);  // (none found: the last one)
    setup.SetType(kLocalPlayer);
    setup.AttachNetPlayer(id, netPlayer != nullptr ? netPlayer->id : 0, netPlayer, 1);
    for (const DirkPlayer& each : player_setups) {
        each.LogSlot();
    }
}

// The lowest network id no player setup uses yet (given to the local player).
std::uint32_t GameSettings::LowestFreeNetId() {
    const GameLock locked(&this->lock);
    containers::SortedVector<int> ids;
    for (const DirkPlayer& setup : player_setups) {
        if (setup.player_id != kNoNetId) {
            ids.Insert(static_cast<int>(setup.player_id));
        }
    }
    std::uint32_t free = 0;
    while (free < ids.size() && static_cast<std::uint32_t>(ids[free]) == free) {
        ++free;
    }
    return free;
}

// The party the local player joins in a game set up by clans: the party of the setup with that clan, else the first
// team without a clan, else -1.
std::uint32_t GameSettings::FindTeamForClan(std::uint32_t clan) {
    for (const DirkPlayer& setup : player_setups) {
        if (setup.clan == clan && setup.party != static_cast<std::uint32_t>(kNoTeam)) {
            return setup.party;
        }
    }
    for (std::uint32_t team = 0; team < teams.size(); ++team) {
        if (teams[team].FirstClan() == 0) {
            return team;
        }
    }
    return static_cast<std::uint32_t>(kNoTeam);
}

// The first clan set among a team's players (0: none), so that a team without one can be offered to a clan.
std::uint32_t CTeam::FirstClan() {
    for (const int id : player_ids) {
        const std::uint32_t clan = g_gameSettings->PlayerSetup(id)->clan;
        if (clan != 0) {
            return clan;
        }
    }
    return 0;
}

// Changes what kind of player a setup slot is (human, the local player, computer, ...); a slot that stops being the
// local player loses its network identity.
void DirkPlayer::SetType(std::uint32_t type) {
    if (this->type == type) {
        return;
    }
    if (this->type == kLocalPlayer) {
        player_id = kNoNetId;
        id04 = 0;
        net_player = nullptr;
        sync_flags = 0;
        is_local = 0;
        chat_line = &g_setupWideText.get()[0];
        if (race_locked == 0 && type != kType3) {
            race = kRandomRace;
        }
        CopyRaceAndParty(this);
        if (type != kType3) {
            name = texts::kEmpty.c_str();
        }
        ping_count = 0;
        ping_next = 0;
        clan = 0;
    }
    this->type = type;
    if (type != kLocalPlayer && type != kType3) {
        ready = 1;
        if (race_locked == 0) {
            race = kRandomRace;
        }
    }
    if (g_gameSettings.get().IsHost()) {
        RefreshSlots();
    }
}

// Connects a player setup slot with a network player (or with none) and gives it its network id; the slot takes the net
// player's name.
void DirkPlayer::AttachNetPlayer(std::uint32_t id, std::uint32_t b, s3re::game::framework::CPlayer* netPlayer,
                                 std::uint32_t flag) {
    const framework::CPlayer* const previous = net_player;
    is_local = static_cast<std::uint8_t>(flag);
    id04 = b;
    player_id = id;
    net_player = netPlayer;
    if (netPlayer == nullptr || netPlayer != previous) {
        ready = netPlayer == nullptr ? 1 : 0;
        chat_line = &g_setupWideText.get()[0];
        CopyRaceAndParty(this);
        ping_count = 0;
        ping_next = 0;
        sync_flags = 0;
        version = 0;
        clan = 0;
    }
    if (net_player == nullptr) {
        return;
    }
    const std::string* const name = net_player->GetName();
    this->name = *name;
    DebugLog(texts::kReadingName, id, name->c_str());
    ReadNetPlayerData();
    if (is_local == 0) {
        return;
    }
    version = net::kPlayerDataVersion;
}

}  // namespace s3re::game
