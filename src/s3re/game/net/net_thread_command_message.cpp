// The logic's message 0x21: a command of the local player on its way out (Dirk\Net.cpp).

#include "game/framework/win32_errors.h"
#include "tooling/net_schedule.h"
#include "game/net/net_help_layout.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>

namespace s3re::game {

// (With --net-fixed-delay the tooling goes around it: tooling/net_schedule.cpp.)

// Stamps the command with the player's slot and a sequence number and queues it for sending (or sends it at once).
void net::NetThread::OnLogicRequest(const std::uint8_t* message) {
    if (debug_log != 0) {
        DebugLog(texts::kNetOnLogicRequest.c_str(), static_cast<std::uint32_t>(message[1]),
                 static_cast<std::uint32_t>(message[2]));
    }
    auto copy = std::make_unique<std::uint8_t[]>(message[2] + 4u);
    std::memcpy(copy.get(), message, 4);
    copy[2] = static_cast<std::uint8_t>(copy[2] + 4);
    copy[3] = 0;
    copy[4] = static_cast<std::uint8_t>(local_index);
    copy[5] = sequence;
    ++sequence;
    std::memcpy(copy.get() + 8, message + 4, static_cast<std::uint32_t>(message[2]) - 4);
    if (is_host == 0) {
        outgoing.Append(net::CRequestType(std::move(copy), now));
        step_changed = 1;
        return;
    }
    if (ttp_refused != 0) {
        DebugLog(texts::kNetLogicRequestBuffered.c_str());
        requests_sorted.Append(net::CRequestType(std::move(copy), now));
        return;
    }
    tooling::OnNetRequestWithTooling(this, copy.get(), local_index);
}

}  // namespace s3re::game
