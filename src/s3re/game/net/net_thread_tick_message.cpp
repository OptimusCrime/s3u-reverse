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
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

namespace s3re::game {

namespace {

constexpr std::size_t kBlockSize = 2;  // a command block's size byte (bytes)

using net::TickMessage;

void Push(MessageQueue* queue, const void* data, std::uint32_t dwords, std::uint32_t flag) {
    replay::Hooked_MessageQueue_Push(queue, data, static_cast<int>(dwords), static_cast<int>(flag));
}

}  // namespace

S3RE_METHOD(0x0046c170, net::NetThread::OnLogicCurrentStep);

// Passes the commands stored for the next step on to the logic and acknowledges.
void net::NetThread::OnLogicCurrentStep(const TickMessage* message) {
    TickMessage ack{4, 0, 4, 1, 0};
    TickMessage done{2, 0, 8, 1, 0};
    const std::uint32_t tick = message->value;
    ack.value = tick;
    ++tick_count;
    player_steps[local_index] = tick;
    if (debug_log != 0) {
        DebugLog(texts::kNetOnLogicCurrentStep.c_str(), tick, last_step);
    }
    if (tick < last_step) {
        if (const net::ExecuteTypes* const types = execute_types.Find(tick + 1); types != nullptr) {
            // pass each stored message on
            for (const net::CExecuteType& type : *types) {
                const std::uint32_t dwords = static_cast<std::uint32_t>(type.command[kBlockSize]) >> 2;
                Push(from_net_queue, type.command.get(), dwords, 0);
            }
            execute_types.Remove(tick + 1);
        }
    }
    if (tick >= last_step) {
        ++late_ticks;
    }
    if (playing != 0 && tick + 1 == play_last_step) {
        Push(from_net_queue, &ack, 1, 0);
    }
    done.value = last_step;
    Push(from_net_queue, &done, done.size >> 2, 1);
}

}  // namespace s3re::game
