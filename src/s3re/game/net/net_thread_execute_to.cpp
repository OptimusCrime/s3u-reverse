// The handler of net message 0x11: the step the simulation may run to (Dirk\Net.cpp).

#include "game/net/net_help_types.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/virtuals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

// Drops the local player's request for this entry.
void DropRequest(net::NetThread* view, const net::CAcknowledgeType* entry) {
    auto* const key = new net::CRequestType(entry->block[4], entry->block[5]);
    bool dropped = false;
    net::RequestVector& requests = view->requests_sorted;
    if (const std::int32_t pos = requests.IndexOf(key); pos >= 0) {
        net::CRequestType* const request = requests[static_cast<std::uint32_t>(pos)];
        requests.RemoveAt(pos);
        if (request != nullptr) {
            delete request;
            dropped = true;
        }
    }
    if (!dropped) {
        DebugLog(texts::kNetReq2Null);
    }
    delete key;
}

}  // namespace

S3RE_METHOD(0x0046d370, net::NetThread::OnNetExecuteTo);

// Another player announced how far the game may execute: raises the step the simulation may run to and drops the queued
// execute entries (and the local player's matching requests) that step covers.
void net::NetThread::OnNetExecuteTo(const net::ExecuteToMessage* message) {
    net::NetThread* const view = this;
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
    net::AcknowledgeVector* const executes = &view->acknowledge_vector;
    std::uint32_t i = 0;
    while (i < executes->size()) {
        net::CAcknowledgeType* const entry = (*executes)[i];
        if (entry->step > last_step) {
            ++i;
            continue;
        }
        if (entry->block[4] == local_index) {
            DropRequest(view, entry);
        }
        executes->RemoveAt(static_cast<std::int32_t>(i));
        if (entry != nullptr) {
            CExecuteType_Destroy(entry);
            msvc6::GameOperatorDelete(entry);
        }
    }
}

}  // namespace s3re::game
