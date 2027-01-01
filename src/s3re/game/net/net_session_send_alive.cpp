// The keep-alive of the game setup (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "containers/vector.h"
#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageAlive = 0x10;
constexpr std::uint32_t kMessageBytes = 12;
constexpr std::uint8_t kNoPlayerByte = 0xff;

struct AliveMessage {
    std::uint8_t type;     // +0
    std::uint8_t unk1;     // never written
    std::uint8_t size;     // +2
    std::uint8_t unk3;     // never written
    std::uint8_t player;   // +4 the local player id's low byte
    std::uint8_t unk5[3];  // never written
    std::uint32_t time;    // +8 timeGetTime()
};
static_assert(sizeof(AliveMessage) == kMessageBytes);

}  // namespace

S3RE_METHOD(0x004715b0, net::NetSession::SendAliveToPlayers);

// Sends every other player of the network game setup a ping with the time.
void net::NetSession::SendAliveToPlayers() {
    containers::SortedVector<int> ids;
    AliveMessage message{};
    message.type = kMessageAlive;
    message.size = static_cast<std::uint8_t>(kMessageBytes);
    message.player = static_cast<std::uint8_t>(g_gameSettings->LocalPlayerId());
    if (message.player != kNoPlayerByte) {
        ids = g_gameSettings->SortedPlayerIdsOfType1();
        for (std::uint32_t i = 0; i < ids.size(); ++i) {
            const std::uint32_t local = g_gameSettings->LocalPlayerId();
            if (static_cast<std::uint32_t>(ids[i]) == local) {
                continue;
            }
            message.time = Milliseconds();
            framework::CPlayer* const to = PlayerOfId(static_cast<std::uint32_t>(ids[i]));
            local_player->Send(to, AsBytes(&message, kMessageBytes));
        }
    }
}

}  // namespace s3re::game
