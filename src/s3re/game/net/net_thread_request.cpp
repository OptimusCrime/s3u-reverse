// The handler of net message 0x21: another player's command (Dirk\Net.cpp).

#include "game/framework/win32_errors.h"
#include "game/net/net_thread_request.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::NetThread;

constexpr std::uint8_t kMessageAnnounce = 0x12;
constexpr std::uint32_t kAnnounceExtra = 4;    // the announce is 4 bytes longer (the step)
constexpr std::uint32_t kAnnounceHeader = 12;  // bytes before the copied payload
constexpr std::uint32_t kRequestPayload = 8;   // the request's payload offset

std::uint32_t AheadStep(NetThread* self) {
    return self->MinActivePlayerStep() + static_cast<std::uint32_t>(self->ping_steps22c);
}

// The request turned into a pending announce (0x46ca47).
void Announce(NetThread* self, net::NetThread* view, const std::uint8_t* message) {
    auto packet = std::make_unique<std::uint8_t[]>(message[2] + kAnnounceExtra);
    std::uint8_t* const bytes = packet.get();
    std::memcpy(bytes, message, 4);
    const std::uint8_t size = static_cast<std::uint8_t>(bytes[2] + kAnnounceExtra);
    bytes[0] = kMessageAnnounce;
    bytes[2] = size;
    bytes[3] = 0;
    bytes[4] = message[4];
    bytes[5] = message[5];
    const std::uint32_t next = self->last_step + 1;
    const std::uint32_t step = AheadStep(self) > next ? AheadStep(self) : next;
    std::memcpy(bytes + 6, &step, 4);
    if (self->debug_log != 0) {
        const std::uint32_t lastPlusOne = self->last_step + 1;
        DebugLog(texts::kNetAnnounce, AheadStep(self), lastPlusOne);
    }
    const std::int32_t payload = static_cast<std::int32_t>(bytes[2]) - static_cast<std::int32_t>(kAnnounceHeader);
    std::memcpy(bytes + kAnnounceHeader, message + kRequestPayload, static_cast<std::size_t>(payload));
    view->pending.Insert(net::CAnnounceType(std::move(packet), self->now, self->player_active));
    Hooked_CNetThread_OnNetAnnounce(self, bytes);
    self->step_changed = 1;
}

}  // namespace

std::uint32_t CNetThread_OnNetRequest(NetThread* self, const std::uint8_t* message, std::uint32_t player);

// (With --net-fixed-delay the tooling goes around it: tooling/net_schedule.cpp.)

// Another player asks us to announce its command: unless it is already pending, the request is stamped with the step it
// may execute at, queued for resending until everyone acknowledges it, and handled like an announce.
std::uint32_t CNetThread_OnNetRequest(NetThread* self, const std::uint8_t* message, std::uint32_t player) {
    net::NetThread* const view = self;
    if (self->debug_log != 0) {
        DebugLog(texts::kNetOnNetRequest, player, static_cast<std::uint32_t>(message[1]),
                 static_cast<std::uint32_t>(message[2]));
    }
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            DebugLog(texts::kNetRequestRefused);
        }
        return 0;
    }
    ++view->requests;
    std::uint32_t i = 0;
    for (; i < view->pending.size(); ++i) {
        const net::PacketBytes& data = view->pending[i].data;
        if (data[4] == message[4] && data[5] == message[5]) {
            break;
        }
    }
    if (i != view->pending.size()) {
        ++view->duplicates;
        return 0;
    }
    Announce(self, view, message);
    return 0;
}

}  // namespace s3re::game
