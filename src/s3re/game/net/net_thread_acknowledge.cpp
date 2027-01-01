// The handler of net message 0x13: a player acknowledged a packet (Dirk\Net.cpp).

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using Member3 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// Takes `packet` out of the vector.
void RemovePending(net::AnnounceVector* pending, net::CAnnounceType* packet) {
    if (const std::int32_t at = pending->IndexOf(packet); at >= 0) {
        pending->RemoveAt(at);
    }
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
    net::CAnnounceType* packet = nullptr;
    for (std::uint32_t i = 0; i < view->pending.size() && packet == nullptr; ++i) {
        packet = view->pending[i];
        const std::uint8_t* const data = packet->data;
        if (data[4] != message[4] || data[5] != message[5]) {
            packet = nullptr;
        }
    }
    if (packet == nullptr) {
        ++view->unmatched;
        return;
    }
    if ((packet->IsAcknowledged(player) & 0xff) == 0) {
        const std::uint32_t sent = packet->GetSentTime();
        OnPingTimeReceived(player, now - sent);
    }
    if ((packet->Acknowledge(player) & 0xff) == 0) {
        return;
    }
    RemovePending(&view->pending, packet);
    packet->FreeData();
    msvc6::GameOperatorDelete(packet);
}

}  // namespace s3re::game
