// The logic's message 0x20: the step it has reached (Dirk\Net.cpp).

#include "game/net/net_help_types.h"
#include "game/net/net_thread_tick_message.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/logic/message_queue.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::size_t kBlockSize = 2;  // a command block's size byte (bytes)

using net::TickMessage;

void Push(MessageQueue* queue, const void* data, std::uint32_t dwords, std::uint32_t flag) {
    replay::Hooked_MessageQueue_Push(queue, data, static_cast<int>(dwords), static_cast<int>(flag));
}

}  // namespace

void CNetThread_OnLogicCurrentStep(net::NetThread* self, const TickMessage* message);

S3RE_FUNCTION(0x0046c170, CNetThread_OnLogicCurrentStep);

// Passes the commands stored for the next step on to the logic and acknowledges.
void CNetThread_OnLogicCurrentStep(net::NetThread* self, const TickMessage* message) {
    TickMessage ack{4, 0, 4, 1, 0};
    TickMessage done{2, 0, 8, 1, 0};
    const std::uint32_t tick = message->value;
    ack.value = tick;
    ++self->tick_count;
    self->player_steps[self->local_index] = tick;
    if (self->debug_log != 0) {
        DebugLog(texts::kNetOnLogicCurrentStep.c_str(), tick, self->last_step);
    }
    if (tick < self->last_step) {
        if (const net::ExecuteTypes* const types = self->execute_types.Find(tick + 1); types != nullptr) {
            // pass each stored message on
            for (const net::CExecuteType* const type : *types) {
                const std::uint32_t dwords = static_cast<std::uint32_t>(type->block[kBlockSize]) >> 2;
                Push(self->from_net_queue, type->block, dwords, 0);
            }
            // delete them and forget the step
            for (net::CExecuteType* const object : *types) {
                if (object != nullptr) {
                    CExecuteType_Destroy(object);
                    msvc6::GameOperatorDelete(object);
                }
            }
            self->execute_types.Remove(tick + 1);
        }
    }
    if (tick >= self->last_step) {
        ++self->late_ticks;
    }
    if (self->playing != 0 && tick + 1 == self->play_last_step) {
        Push(self->from_net_queue, &ack, 1, 0);
    }
    done.value = self->last_step;
    Push(self->from_net_queue, &done, done.size >> 2, 1);
}

}  // namespace s3re::game
