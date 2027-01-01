// The step all may run to (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "containers/vector.h"
#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageCorrectExecuteTo = 0x18;
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kMessageDwords = 2;
constexpr std::uint32_t kPacketBytes = 12;  // CRC + the message
constexpr framework::CPlayer* kSendToAll = nullptr;

}  // namespace

S3RE_METHOD(0x0046f250, net::NetThread::BroadcastCorrectExecuteTo);

// Once every network player has reported how far it may execute, fixes the step all may run to (the largest reported)
// and announces it to everyone.
void net::NetThread::BroadcastCorrectExecuteTo() {
    bool allReported = true;
    net::ExecuteToMessage message{{kMessageCorrectExecuteTo, 0, kMessageBytes, 0}, 0};
    containers::SortedVector<int> ids;
    ids = g_gameSettings->SortedPlayerIdsOfType1();
    std::uint32_t step = 0;
    for (std::uint32_t i = 0; i < ids.size() && allReported; ++i) {
        if (max_execute_received[ids[i]] == 0) {
            allReported = false;
            continue;
        }
        if (step <= max_execute_to[ids[i]]) {
            step = max_execute_to[ids[i]];
        }
    }
    if (allReported) {
        message.step = step;
        CorrectExecuteTo(&message);
        std::uint32_t packet[1 + kMessageDwords];
        std::memcpy(&packet[1], &message, sizeof(message));
        packet[0] = Crc32(&packet[1], kMessageDwords);
        local_player->Send(kSendToAll, AsBytes(packet, kPacketBytes));
    }
}

}  // namespace s3re::game
