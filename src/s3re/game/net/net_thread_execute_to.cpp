// The handler of net message 0x11: the step the simulation may run to (Dirk\Net.cpp).

#include "game/net/net_help_types.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/virtuals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

// Drops the local player's request for this entry.
void DropRequest(net::NetThread* thread, const net::CAcknowledgeType& entry) {
    net::RequestVector& requests = thread->requests_sorted;
    const std::int32_t at = requests.IndexOf(net::CRequestType(entry.packet[4], entry.packet[5]));
    if (at < 0) {
        DebugLog(texts::kNetReq2Null);
        return;
    }
    requests.RemoveAt(at);
}

}  // namespace

S3RE_METHOD(0x0046d370, net::NetThread::OnNetExecuteTo);

// Another player announced how far the game may execute: raises the step the simulation may run to and drops the queued
// execute entries (and the local player's matching requests) that step covers.
void net::NetThread::OnNetExecuteTo(const net::ExecuteToMessage* message) {
    if (ttp_refused != 0) {
        if (debug_log != 0) {
            DebugLog(texts::kNetExecuteToRefused);
        }
        return;
    }
    const std::uint32_t step = message->step;
    if (last_step <= step) {
        last_step = step;
    }
    if (debug_log != 0) {
        DebugLog(texts::kNetExecuteTo, message->step);
    }
    std::uint32_t i = 0;
    while (i < acknowledge_vector.size()) {
        const net::CAcknowledgeType& entry = acknowledge_vector[i];
        if (entry.step > last_step) {
            ++i;
            continue;
        }
        if (entry.packet[4] == local_index) {
            DropRequest(this, entry);
        }
        acknowledge_vector.RemoveAt(static_cast<std::int32_t>(i));
    }
}

}  // namespace s3re::game
