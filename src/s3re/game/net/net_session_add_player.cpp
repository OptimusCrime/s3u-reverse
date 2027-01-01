// A player joined the network session (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kAllPlayers = 0xffffffffu;  // SendKillPlayer's "to everyone" / AddNetPlayer's any slot
constexpr std::uint32_t kKillReasonGameStart = 1;
constexpr std::uint32_t kKillReasonGameFull = 2;
constexpr std::uint8_t kPacketGameSetup = 0x19;
constexpr std::uint8_t kToEveryone = 0xff;
constexpr std::size_t kMapNameBytes = 256;

// The game setup the host sends a joining player (type 0x19).
#pragma pack(push, 1)
struct GameSetupPacket {
    std::uint8_t type;  // 0x19
    std::uint8_t unk01;
    std::uint8_t to;  // 0xff
    std::uint8_t unk03;
    std::uint8_t alliances;  // 0: Option2A off, 1: on, 2: on and by clan
    std::uint8_t team_count;
    char map_name[kMapNameBytes];
    std::uint8_t start_goods;
    std::uint32_t random_map[5];  // RandomMapParams' five values
    std::uint32_t player_count;   // (GameSettings::PlayerCount)
    std::uint32_t map_checksum;
    std::uint8_t game_guid[16];
    std::uint32_t saved_tick;
    std::uint16_t saved_seed;
    std::uint8_t flags;  // bit 0 savegame, 1 random race amazons, 2 goods objective, 3.. ValueC8
    std::uint8_t ngo_timeout;
};
#pragma pack(pop)
static_assert(offsetof(GameSetupPacket, start_goods) == 0x106);
static_assert(offsetof(GameSetupPacket, player_count) == 0x11b);
static_assert(offsetof(GameSetupPacket, game_guid) == 0x123);
static_assert(offsetof(GameSetupPacket, flags) == 0x139);
static_assert(sizeof(GameSetupPacket) == 0x13b);

// Logs; the caller lets the exception go on.
void LogAndPass(const GameText& text) { DebugLog(text); }

// As the host while the game starts (0x4704f2).
void KillJoiningPlayer(net::NetSession* self, std::uint32_t id, std::uint32_t reason, const GameText& catchText) {
    try {
        (self)->SendKillPlayer(self->GetPlayer(id), kAllPlayers, reason);
    } catch (...) {
        LogAndPass(catchText);
        throw;
    }
}

void AttachPlayerGuarded(framework::CGameNetSession* self, std::uint32_t id) {
    try {
        g_gameSettings->AttachNetPlayerToSlot((self)->GetPlayer(id));
    } catch (...) {
        LogAndPass(texts::kLobGetPlayerFromId1_5);
        throw;
    }
}

// True for a savegame, or when the settings took the player.
std::uint8_t AddPlayerGuarded(framework::CGameNetSession* self, std::uint32_t id) {
    std::uint8_t added = 1;
    try {
        if (g_gameSettings->IsSavegame() == 0) {
            added = g_gameSettings->AddNetPlayer((self)->GetPlayer(id), kAllPlayers);
        }
    } catch (...) {
        LogAndPass(texts::kLobGetPlayerFromId2);
        throw;
    }
    return added;
}

void SendSetupGuarded(net::NetSession* self, std::uint32_t id, const GameSetupPacket* packet) {
    try {
        framework::CPlayer* const player = self->GetPlayer(id);
        self->local_player->Send(player, AsBytes(packet, sizeof(GameSetupPacket)));
    } catch (...) {
        LogAndPass(texts::kLobGetPlayerFromId3);
        throw;
    }
}

// The game setup from the settings (0x470610).
void BuildGameSetup(GameSetupPacket* packet) {
    std::memset(packet, 0, sizeof(*packet));
    g_gameSettings->IsSavegame();  // called once more, the result unused
    std::uint32_t values[5] = {};
    g_gameSettings->RandomMapParams(&values[0], &values[1], &values[2], &values[3], &values[4]);
    packet->type = kPacketGameSetup;
    packet->to = kToEveryone;
    if (g_gameSettings->Option2A() != 0) {
        packet->alliances = static_cast<std::uint8_t>(g_gameSettings->ByClan() != 0 ? 2 : 1);
    } else {
        packet->alliances = 0;
    }
    packet->team_count = static_cast<std::uint8_t>(g_gameSettings->TeamCount());
    packet->start_goods = static_cast<std::uint8_t>(g_gameSettings->StartGoods());
    std::memcpy(packet->random_map, values, sizeof(values));
    packet->player_count = g_gameSettings->PlayerCount();
    std::strcpy(packet->map_name, g_gameSettings->MapName().c_str());
    packet->map_checksum = g_gameSettings->GetMapFile()->GetChecksum();
    const std::uint8_t savegame = g_gameSettings->IsSavegame() & 1;
    std::uint32_t guid[4];
    std::memcpy(packet->game_guid, g_gameSettings->GameGuid(guid), sizeof(packet->game_guid));
    g_gameSettings->SavedTickAndSeed(&packet->saved_tick, &packet->saved_seed);
    std::uint8_t flags =
        static_cast<std::uint8_t>(static_cast<std::uint8_t>(g_gameSettings->ValueC8()) << 3) | savegame;
    flags = static_cast<std::uint8_t>((flags & ~0x02) | ((g_gameSettings->RandomRaceAmazons() & 1) << 1));
    flags = static_cast<std::uint8_t>((flags & ~0x04) | ((g_gameSettings->GoodsObjective() & 1) << 2));
    packet->flags = flags;
    packet->ngo_timeout = static_cast<std::uint8_t>(g_gameSettings->NgoTimeout());
}

}  // namespace

S3RE_METHOD(0x00470490, net::NetSession::OnCreatePlayer);

// A player has joined the network session. While the game is starting the host throws the newcomer out again; otherwise
// the client gives the player its slot, and the host adds the player to the game settings and sends it the game setup
// (map, options), or throws it out when the game is full.
void net::NetSession::OnCreatePlayer(const host::Player& player) {
    const std::uint32_t id = player.id;
    if (closed != 0) {
        if (static_cast<std::uint8_t>(g_gameSettings->IsHost()) != 0) {
            framework::CGameNetSession::OnCreatePlayer(player);
            DebugLog(texts::kNetKillPlayerDuringGameStart);
            KillJoiningPlayer(this, id, kKillReasonGameStart, texts::kNetGetPlayerFromIdOnAddPlayer1);
        }
    } else {
        DebugLog(texts::kNetOnAddPlayer, id);
        framework::CGameNetSession::OnCreatePlayer(player);
        if (sync_list.Remove(id)) {
            DebugLog(texts::kNetDeletingAddSync, id);
        }
        if (static_cast<std::uint8_t>(g_gameSettings->IsHost()) == 0) {
            AttachPlayerGuarded(this, id);
        } else if (AddPlayerGuarded(this, id) == 0) {
            DebugLog(texts::kNetKillPlayerGameFull);
            KillJoiningPlayer(this, id, kKillReasonGameFull, texts::kLobGetPlayerFromId4);
        } else {
            GameSetupPacket packet;
            BuildGameSetup(&packet);
            DebugLog(texts::kNetSendingGameSetup);
            SendSetupGuarded(this, id, &packet);
        }
    }
    DebugLog(texts::kNetLeavingOnAddPlayer);
}

}  // namespace s3re::game
