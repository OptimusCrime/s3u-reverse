// A client's packet to the host (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <tuple>

namespace s3re::game {

namespace {

constexpr std::uint32_t kFirstPacketsAlways = 3;
constexpr std::uint32_t kBundleDwords = 125;
constexpr std::uint8_t kClientMessageType = 0x20;
constexpr int kSendTimes = 2;

using Member4 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);

// acknowledge_vector[index]'s packet: byte 2 its size, byte 3 counts how often it was sent.
std::uint8_t* RepeatedPacket(const net::NetThread* thread, std::uint32_t index) {
    return thread->acknowledge_vector[index]->block;
}
// outgoing[index]'s packet.
std::uint8_t* OutgoingPacket(net::NetThread* thread, std::uint32_t index) { return thread->outgoing[index]->packet; }

}  // namespace

S3RE_METHOD(0x0046b940, net::NetThread::BundleNetDataClient);

// A client's packet to the host: its current step and the packets it still has to deliver or repeat, checksummed and
// sent twice.
void net::NetThread::BundleNetDataClient(std::uint32_t, const net::PingInfoMessage*) {
    if (ttp_refused != 0) {
        return;
    }
    net::BundlePacket packet;
    const std::uint8_t header[4] = {kClientMessageType, 0, 8, 1};
    std::memcpy(packet.bytes + 4, header, 4);
    packet.dwords[2] = player_steps[local_index];
    ++bundles_sent;
    std::uint32_t count = (header[2] >> 2) + 1;
    const std::uint32_t start = count;

    // the outgoing packets
    std::uint32_t index = 0;
    for (; index < outgoing.size(); ++index) {
        if (index >= kFirstPacketsAlways && count >= start + kBundleDwords) {
            break;
        }
        ++OutgoingPacket(this, index)[3];
        const std::uint8_t* const sizePacket = OutgoingPacket(this, index);
        const std::uint8_t* const source = OutgoingPacket(this, index);
        std::memcpy(packet.bytes + 4 * count, source, sizePacket[2]);
        count += OutgoingPacket(this, index)[2] >> 2;
    }
    if (debug_log != 0 && index < outgoing.size()) {
        DebugLog(texts::kNetUnsentAnnounces, outgoing.size() - index);
    }
    // the packets to repeat, all of them
    for (std::uint32_t i = 0; i < acknowledge_vector.size(); ++i) {
        ++RepeatedPacket(this, i)[3];
        const std::uint8_t* const repeated = RepeatedPacket(this, i);
        std::memcpy(packet.bytes + 4 * count, repeated, repeated[2]);
        count += RepeatedPacket(this, i)[2] >> 2;
    }
    // checksum and send
    packet.dwords[0] = Crc32(packet.bytes + 4, count - 1);
    const std::uint32_t size = count * 4;
    bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        local_player->Send(host_player, AsBytes(packet.dwords, size));
    }
    if (debug_log != 0) {
        DebugLog(texts::kNetBundleClientLog, player_steps[local_index], size);
    }
}

}  // namespace s3re::game
