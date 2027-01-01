// The handler of net message 0x13: a player acknowledged a packet (Dirk\Net.cpp).

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

// The pending packet `message` is for, or -1.
std::int32_t FindPending(const net::AnnounceVector& pending, const std::uint8_t* message) {
    for (std::uint32_t i = 0; i < pending.size(); ++i) {
        const net::PacketBytes& data = pending[i].data;
        if (data[4] == message[4] && data[5] == message[5]) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

}  // namespace

S3RE_METHOD(0x0046d190, net::NetThread::OnNetAcknowledge);

// A player acknowledged one of our guaranteed packets: records its ping and, once every player has acknowledged it,
// drops the packet from the resend list.
void net::NetThread::OnNetAcknowledge(const std::uint8_t* message, std::uint32_t player) {
    net::NetThread* const view = this;
    if (ttp_refused != 0) {
        if (debug_log != 0) {
            DebugLog(texts::kNetAcknowledgeRefused);
        }
        return;
    }
    if (debug_log != 0) {
        DebugLog(texts::kNetOnNetAcknowledge, player, static_cast<std::uint32_t>(message[4]),
                 static_cast<std::uint32_t>(message[5]));
    }
    ++view->acknowledges;
    const std::int32_t at = FindPending(view->pending, message);
    if (at < 0) {
        ++view->unmatched;
        return;
    }
    net::CAnnounceType& packet = view->pending[static_cast<std::uint32_t>(at)];
    if (!packet.IsAcknowledged(player)) {
        OnPingTimeReceived(player, now - packet.GetSentTime());
    }
    if (packet.Acknowledge(player)) {
        view->pending.RemoveAt(at);
    }
}

}  // namespace s3re::game
