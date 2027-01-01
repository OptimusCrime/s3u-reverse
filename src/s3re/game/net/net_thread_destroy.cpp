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
#include "msvc6/game_heap.h"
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

using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);

// The execute types of every step.
void DeleteExecuteTypes(NetThread* thread) {
    for (const auto& [step, types] : thread->execute_types) {
        for (const net::CExecuteType* const type : types) {
            delete type;
        }
    }
}

}  // namespace

net::NetThread::~NetThread() noexcept(false) {
    DeleteExecuteTypes(this);
    execute_types.Clear();
    for (const net::CRequestType* const request : outgoing) {
        delete request;
    }
    outgoing.Clear();
    for (net::CAnnounceType* const announce : pending) {
        if (announce != nullptr) {
            announce->FreeData();
            msvc6::GameOperatorDelete(announce);
        }
    }
    pending.Clear();
    for (net::CAcknowledgeType* const acknowledge : acknowledge_vector) {
        if (acknowledge != nullptr) {
            CExecuteType_Destroy(acknowledge);
            msvc6::GameOperatorDelete(acknowledge);
        }
    }
    acknowledge_vector.Clear();
    waits.Clear();
    delete event_file;
    event_file = nullptr;
    // (the counters follow each other in the order of the texts)
    DebugLog(texts::kNetStatistics);
    for (std::uint32_t i = 0; i < kStatCounters; ++i) {
        DebugLog(kStatTexts[i]->c_str(), (&packets_received)[i]);
    }
}

}  // namespace s3re::game
