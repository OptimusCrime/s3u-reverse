// The host's packet to a client (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "game/net/net_help_layout.h"
#include "game/framework/local_player.h"
#include "game/net/net_session_layout.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kFirstPacketsAlways = 3;  // the first three pending packets always go
constexpr std::uint32_t kBundleDwords = 125;      // then only while the bundle is below this
constexpr int kSendTimes = 2;

net::CAnnounceType* Pending(net::NetThread* thread, std::uint32_t index) { return &thread->pending[index]; }
// The packet of pending[index].
std::uint8_t* PendingData(const net::NetThread* thread, std::uint32_t index) {
    return thread->pending[index].data.get();
}

}  // namespace

S3RE_METHOD(0x0046b5d0, net::NetThread::BundleNetDataServer);

// The host's packet to one player: the step message, ping information when needed and the packets that player has not
// acknowledged yet, checksummed and sent twice.
void net::NetThread::BundleNetDataServer(std::uint32_t id, const net::ExecuteToMessage* message,
                                         std::uint32_t withStatus, const net::PingInfoMessage* status) {
    net::BundlePacket packet;
    const bool queueMode = ttp_refused != 0;
    std::uint32_t count = 1;
    if (!queueMode) {
        std::memcpy(packet.bytes + 4, message, message->header[2]);
        count = (message->header[2] >> 2) + 1;
    }
    if ((withStatus & 0xff) != 0) {
        std::memcpy(packet.bytes + 4 * count, status, status->header[2]);
        count += status->header[2] >> 2;
    }
    if (!queueMode) {
        // the pending packets
        const std::uint32_t start = count;
        std::uint32_t index = 0;
        for (; index < pending.size(); ++index) {
            if (index >= kFirstPacketsAlways && count >= start + kBundleDwords) {
                break;
            }
            if ((Pending(this, index)->IsAcknowledged(id) & 0xff) != 0) {
                continue;
            }
            Pending(this, index)->CountResend(id);
            net::CAnnounceType* const first = Pending(this, index);
            const std::uint32_t resends = first->Resends(id);
            PendingData(this, index)[3] = static_cast<std::uint8_t>(resends);
            const std::uint8_t* const record = PendingData(this, index);
            std::memcpy(packet.bytes + 4 * count, record, record[2]);
            count += PendingData(this, index)[2] >> 2;
        }
        if (debug_log != 0 && index < pending.size()) {
            DebugLog(texts::kNetUnsentAnnounces, pending.size() - index);
        }
    }
    // checksum and send
    packet.dwords[0] = Crc32(packet.bytes + 4, count - 1);
    const std::uint32_t size = count * 4;
    bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        framework::CPlayer* const player = session->PlayerOfId(id);
        local_player->Send(player, AsBytes(packet.dwords, size));
    }
    if (debug_log != 0) {
        DebugLog(texts::kNetBundleServerLog, player_steps[local_index], size, static_cast<std::uint32_t>(ttp_refused));
    }
}

}  // namespace s3re::game
