// The logic's message 0x21: a command of the local player on its way out (Dirk\Net.cpp).

#include "game/framework/win32_errors.h"
#include "game/net/net_thread_command_message.h"
#include "tooling/net_schedule.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>

namespace s3re::game {}     // namespace s3re::game
namespace s3re::tooling {}  // namespace s3re::tooling

namespace s3re::game {

std::uint32_t CNetThread_OnLogicRequest(net::NetThread* self, const std::uint8_t* message);

// (With --net-fixed-delay the tooling goes around it: tooling/net_schedule.cpp.)

// Stamps the command with the player's slot and a sequence number and queues it for sending (or sends it at once).
std::uint32_t CNetThread_OnLogicRequest(net::NetThread* self, const std::uint8_t* message) {
    if (self->debug_log != 0) {
        DebugLog(texts::kNetOnLogicRequest.c_str(), static_cast<std::uint32_t>(message[1]),
                 static_cast<std::uint32_t>(message[2]));
    }
    auto copy = std::make_unique<std::uint8_t[]>(message[2] + 4u);
    std::memcpy(copy.get(), message, 4);
    copy[2] = static_cast<std::uint8_t>(copy[2] + 4);
    copy[3] = 0;
    copy[4] = static_cast<std::uint8_t>(self->local_index);
    copy[5] = self->sequence;
    ++self->sequence;
    std::memcpy(copy.get() + 8, message + 4, static_cast<std::uint32_t>(message[2]) - 4);
    if (self->is_host == 0) {
        self->outgoing.Append(net::CRequestType(std::move(copy), self->now));
        self->step_changed = 1;
        return 0;
    }
    if (self->ttp_refused != 0) {
        DebugLog(texts::kNetLogicRequestBuffered.c_str());
        self->requests_sorted.Append(net::CRequestType(std::move(copy), self->now));
        return 0;
    }
    tooling::OnNetRequestWithTooling(self, copy.get(), self->local_index);
    return 0;
}

}  // namespace s3re::game
