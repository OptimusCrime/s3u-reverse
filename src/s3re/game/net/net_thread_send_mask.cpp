// A message to some of the players (Dirk\Net.cpp).

#include "game/net/net_thread_send_mask.h"
#include "game/net/message_bytes.h"
#include "containers/vector.h"
#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr int kPlayers = 20;
constexpr std::size_t kFrameBuffer = 0x400;

using net::NetMessageHead;

using Member0 = std::uint32_t (*)(std::uint32_t);
using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);

}  // namespace

void CNetThread_SendToPlayerMask(net::NetThread* self, const NetMessageHead* message);

S3RE_FUNCTION(0x0046c6e0, CNetThread_SendToPlayerMask);

// Sends a message, with a checksum in front, to each player named in its player mask who is a network player of the
// game.
void CNetThread_SendToPlayerMask(net::NetThread* self, const NetMessageHead* message) {
    containers::SortedVector<int> ids;

    // the checksummed copy
    struct {
        std::uint32_t crc;
        std::uint8_t bytes[kFrameBuffer];
    } packet;
    const std::uint32_t size = message->size;
    std::memcpy(packet.bytes, message, size);
    packet.crc = self->Crc32(packet.bytes, size >> 2);

    ids = g_gameSettings->SortedPlayerIdsOfType1();

    // the players in the mask
    const net::NetThread* const thread = self;
    std::uint32_t bit = 1;
    for (int player = 0; player < kPlayers; ++player, bit <<= 1) {
        if ((message->players & bit) == 0) {
            continue;
        }
        if (!ids.Contains(player)) {
            continue;
        }
        DirkPlayer* const setup = g_gameSettings->PlayerSetupById(static_cast<std::uint32_t>(player));
        framework::CPlayer* const netPlayer = setup->NetPlayer();
        thread->local_player->Send(netPlayer, AsBytes(&packet, size + 4));
    }
}

}  // namespace s3re::game
