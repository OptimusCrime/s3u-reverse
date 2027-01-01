// The messages of the game setup phase (Dirk\Net.cpp).

#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/sound/sound_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "game/net/message_bytes.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kBufferBytes = 0x400;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kKillReasonGameFull = 2;

enum : std::uint8_t {
    kMessageKillPlayer = 5,
    kMessagePing = 0x10,
    kMessageFinalPlayerList = 0x14,
    kMessageGameSetup = 0x19,
    kMessagePlayerList = 0x1a,
    kMessageChatKeys = 0x1b,
    kMessageLoadGameInfo = 0x1c,
};

enum Status : std::uint32_t {
    kStatusOpponentKilled = 2,
    kStatusKilled = 3,
    kStatusSetupRefused = 4,
    kStatusKilledReason0 = 5,
    kStatusComplete = 6,
    kStatusKilledReason2 = 7,
    kStatusSaveRefused = 8,
};

// Message 0x19 (NetSession::OnCreatePlayer's GameSetupPacket).
#pragma pack(push, 1)
struct GameSetupView {
    std::uint8_t type;
    std::uint8_t unk01[3];
    std::uint8_t alliances;
    std::uint8_t team_count;
    char map_name[256];
    std::int8_t start_goods;
    std::uint32_t random_map[5];
    std::uint32_t player_count;  // (RemoteSetup's first argument)
    std::uint32_t map_checksum;
    std::uint32_t game_guid[4];
    std::uint32_t saved_tick;
    std::uint32_t saved_seed;  // (a word; read as a dword with the next two bytes)
};
#pragma pack(pop)
struct NetIdMessage {
    std::uint8_t header[4];
    std::uint32_t net_id;
};
static_assert(offsetof(GameSetupView, start_goods) == 0x106);
static_assert(offsetof(GameSetupView, player_count) == 0x11b);
static_assert(offsetof(GameSetupView, saved_seed) == 0x137);
static_assert(sizeof(GameSetupView) == 0x13b && sizeof(NetIdMessage) == 8);
constexpr std::size_t kSetupFlags = 0x139;  // bit 0 savegame, 1 amazons, 2 goods objective, 3.. ValueC8
constexpr std::size_t kSetupNgoTimeout = 0x13a;

// Does nothing.
void NetSession_EmptyHook(const net::NetSession* /*self*/) {}

bool Flag(std::uint32_t eax) { return (eax & 0xff) != 0; }
std::uint32_t PlayerIdOf(const framework::CPlayer* from) { return from->id; }

// Message 0x19.
void HandleGameSetup(net::NetSession* self, framework::CPlayer* from, const std::uint8_t* message) {
    DebugLog(texts::kNetReceivedGameSetup);
    self->RememberRemotePlayer(from);
    const auto* const setup = MessageAs<GameSetupView>(message);
    const std::string name = setup->map_name;
    const std::uint8_t flags = message[kSetupFlags];
    const std::uint8_t alliances = setup->alliances;
    // Three arguments keep the original's upper bytes: a bool in the low byte over the neighbouring value (the
    // checksum, the sign-extended start goods, the flags' dword with the bytes after it).
    std::uint32_t flagsDword = 0;
    std::memcpy(&flagsDword, message + kSetupFlags, 4);
    const std::uint32_t startGoods = static_cast<std::uint32_t>(static_cast<std::int32_t>(setup->start_goods));
    std::uint32_t accepted = 0;
    accepted = g_gameSettings->RemoteSetup(
        setup->player_count, (setup->map_checksum & 0xffffff00u) | (alliances != 0 ? 1u : 0u),
        (startGoods & 0xffffff00u) | (alliances == 2 ? 1u : 0u), &name, setup->map_checksum, startGoods,
        setup->random_map[4], setup->random_map[0], setup->random_map[1], setup->random_map[2], setup->random_map[3],
        flagsDword & 0xffffff01u, setup->game_guid, setup->saved_tick, setup->saved_seed,
        static_cast<std::uint32_t>(flags >> 3), (flags >> 1) & 1u, (flags >> 2) & 1u,
        static_cast<std::uint32_t>(message[kSetupNgoTimeout]));
    if (!Flag(accepted)) {
        if ((flags & 1) != 0) {
            self->save_refused = 1;
        } else {
            self->setup_refused = 1;
        }
        return;
    }
    if (!Flag(static_cast<std::uint32_t>(g_gameSettings->IsSavegame()))) {
        return;
    }
    DebugLog(texts::kNetRequestingNetId, g_gameSettings->LocalNetId());
    NetIdMessage request{{kMessageLoadGameInfo, 0, 8, 0}, 0};
    request.net_id = g_gameSettings->LocalNetId();
    self->local_player->Send(self->remote_player, AsBytes(&request, sizeof(request)));
}

// Message 0x10.
void HandlePing(const net::NetSession* session, framework::CPlayer* from, const std::uint8_t* message) {
    if (g_gameSettings->NetIdOfPlayer(PlayerIdOf(from)) == kNone) {
        return;
    }
    const std::uint32_t player = message[4];
    if (player == g_gameSettings->LocalPlayerId()) {
        const std::uint32_t index = g_gameSettings->NetIdOfPlayer(PlayerIdOf(from));
        std::uint32_t value = 0;
        std::memcpy(&value, message + 8, 4);
        g_gameSettings->PlayerSetupById(index)->AddPing(value);
        return;
    }
    if (g_gameSettings->PlayerSetupById(player)->IsLocal() == 0) {
        session->local_player->Send(from, AsBytes(message, message[2]));
    }
}

// Message 0x1b.
void HandleChatKeys(framework::CPlayer* from, const std::uint8_t* message, std::uint32_t size) {
    if (g_gameSettings->NetIdOfPlayer(PlayerIdOf(from)) == kNone) {
        return;
    }
    const std::uint32_t index = g_gameSettings->NetIdOfPlayer(PlayerIdOf(from));
    if (((size - 4) & ~1u) == 0) {
        return;
    }
    for (std::uint32_t k = 0; k < (size - 4) >> 1; ++k) {
        std::uint16_t key = 0;
        std::memcpy(&key, message + 4 + 2 * k, 2);
        g_gameSettings->PlayerSetupById(index)->TypeChatKey(key);
    }
}

// While joining is open.
void UpdateWhileOpen(net::NetSession* self) {
    if (self->closed != 0) {
        return;
    }
    if (Flag(g_gameSettings->IsHost()) && Flag(g_gameSettings->AreSlotInfosRequested())) {
        DebugLog(texts::kNetSendSlotinfos);
        self->SendPlayerSetups(0);
    }
    if (self->closed != 0 || g_gameSettings->LocalPlayerId() == kNone) {
        return;
    }
    const std::uint32_t flags = self->CombinedSyncFlags();
    g_gameSettings->PlayerSetupById(g_gameSettings->LocalPlayerId())->SetValue58(flags);
}

}  // namespace

S3RE_METHOD(0x00470e10, net::NetSession::ReceiveSetupMessage);

// In the network game lobby, takes one message of the game setup phase (setup, player lists, kicks, pings, chat keys)
// and reports to the menu whether the setup is complete, refused or the player was thrown out.
std::uint32_t net::NetSession::ReceiveSetupMessage() {
    std::uint32_t size = 0;
    std::uint32_t result = 0;
    std::uint8_t message[kBufferBytes];
    framework::CPlayer* const from =
        static_cast<framework::CGameLocalPlayer*>(local_player)->ReceiveFrom(message, &size);
    bool openUpdate = true;
    if (from != nullptr) {
        switch (message[0]) {
        case kMessageKillPlayer:
            DebugLog(texts::kNetKillPlayerReceived);
            killed = 1;
            killed_reason0 = message[1] == 0 ? 1 : 0;
            killed_reason2 = message[1] == 2 ? 1 : 0;
            break;
        case kMessagePing: HandlePing(this, from, message); break;
        case kMessageFinalPlayerList:
            RememberRemotePlayer(from);
            SyncPlayerList(message);
            result = 1;
            if ((CombinedSyncFlags() & 1) != 0) {
                complete = 1;
            } else {
                closed = 1;
                NetSession_EmptyHook(this);
            }
            break;
        case kMessageGameSetup: HandleGameSetup(this, from, message); break;
        case kMessagePlayerList:
            RememberRemotePlayer(from);
            if (closed != 0) {
                openUpdate = false;
            } else {
                SyncPlayerList(message);
            }
            break;
        case kMessageChatKeys: HandleChatKeys(from, message, size); break;
        case kMessageLoadGameInfo: {
            DebugLog(texts::kNetLoadGameInfoReceived);
            std::uint32_t slot = 0;
            std::memcpy(&slot, message + 4, 4);
            if (!Flag(g_gameSettings->AddNetPlayer(from, slot))) {
                SendKillPlayer(from, kNone, kKillReasonGameFull);
            }
            break;
        }
        default: break;
        }
    }
    if (openUpdate) {
        UpdateWhileOpen(this);
    }
    // the status
    if (complete != 0) {
        return kStatusComplete;
    }
    if (killed_reason2 != 0) {
        return kStatusKilledReason2;
    }
    if (killed_reason0 != 0) {
        return kStatusKilledReason0;
    }
    if (killed != 0) {
        return kStatusKilled;
    }
    if (became_host != 0) {
        return kStatusOpponentKilled;
    }
    if (setup_refused != 0) {
        return kStatusSetupRefused;
    }
    if (save_refused != 0) {
        return kStatusSaveRefused;
    }
    return result;
}

}  // namespace s3re::game
