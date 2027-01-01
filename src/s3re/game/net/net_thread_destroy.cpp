// The in-game network thread's destructor (Dirk\Net.cpp).

#include "game/net/net_help_types.h"
#include "game/net/event_file_layout.h"
#include "game/framework/virtuals.h"
#include "game/framework/thread_layout.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatCounters = 13;

using net::NetThread;

const GameText* const kStatTexts[kStatCounters] = {
    &texts::kNetStatPacketsReceived,   &texts::kNetStatBytesReceived,        &texts::kNetStatBytesSent,
    &texts::kNetStatChecksumFailures,  &texts::kNetStatCurrentStepsSent,     &texts::kNetStatRequestsReceived,
    &texts::kNetStatAnnouncesReceived, &texts::kNetStatAcknowledgesReceived, &texts::kNetStatMultipleRequests,
    &texts::kNetStatMultipleAnnounces, &texts::kNetStatMultipleAcknowledges, &texts::kNetStatLogicPaused,
    &texts::kNetStatLogicCurrentSteps,
};

}  // namespace

net::NetThread::~NetThread() noexcept(false) {
    // (the counters follow each other in the order of the texts)
    DebugLog(texts::kNetStatistics);
    for (std::uint32_t i = 0; i < kStatCounters; ++i) {
        DebugLog(kStatTexts[i]->c_str(), (&packets_received)[i]);
    }
}

}  // namespace s3re::game
