// The lockstep set back to a step (Dirk\Net.cpp).

#include "tooling/net_schedule.h"
#include "containers/vector.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::tooling {}  // namespace s3re::tooling

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageExecuteTo = 0x11;
constexpr std::uint8_t kMessageBytes = 8;

using net::ExecuteToMessage;

// Deletes the entry's execute types (in a copy of its vector; the dictionary's own vector is left as it is).
void DeleteExecuteTypes(const net::ExecuteTypes& types) {
    for (const net::CExecuteType* const type : types) {
        delete type;
    }
}

}  // namespace

S3RE_METHOD(0x0046d820, net::NetThread::CorrectExecuteTo);

// In a network game, resets the lockstep to a step the host sends (probably after a player joined late or the host
// changed): executes up to it, forgets the pending packets and every planned execution after it, and sends the queued
// requests again.
std::uint32_t net::NetThread::CorrectExecuteTo(const ExecuteToMessage* message) {
    ExecuteToMessage executeTo{{kMessageExecuteTo, 0, kMessageBytes, 0}, 0};
    if (debug_log != 0) {
        DebugLog(texts::kNetCorrectExecuteTo, message->step);
    }
    last_step = message->step;
    ttp_refused = 0;
    DebugLog(texts::kNetTtpDeactivated);
    executeTo.step = message->step;
    OnNetExecuteTo(&executeTo);
    pending.Clear();
    acknowledge_vector.Clear();

    // The steps after the corrected one are dropped; the host announces them anew.
    containers::SortedVector<std::uint32_t> later_steps;
    for (const auto& [step, types] : execute_types) {
        if (step > message->step) {
            DeleteExecuteTypes(types);
            later_steps.Insert(step);
        }
    }
    for (const std::uint32_t step : later_steps) {
        execute_types.Remove(step);
    }
    DebugLog(texts::kNetRequestsRetransmitted, requests_sorted.size());
    // the queued requests, handled here or sent again
    if (is_host != 0) {
        for (std::uint32_t i = 0; i < requests_sorted.size(); ++i) {
            const net::CRequestType* const request = requests_sorted[i];
            tooling::OnNetRequestWithTooling(this, request->packet, local_index);
        }
    } else {
        for (net::CRequestType* const request : requests_sorted) {
            outgoing.Append(request);
        }
    }
    requests_sorted.Clear();
    return 0;
}

}  // namespace s3re::game
