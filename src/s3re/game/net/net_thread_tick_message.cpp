// CNetThread::OnLogicCurrentStep (0x0046c170, Dirk\Net.cpp; was
// Net_sub_46c170; r18-part3). thiscall (const message*) ret 4; message
// type 0x20 of CNetThread::Step (net_thread_step.cpp). Named from its DebugLog.
//
//   tick = message dword +4; +0x84 counted up; +0x1d4[+0x9c] = tick; with
//   the byte +0x88 a DebugLog 0x428720 (0x69cb80, tick, +0x224). When tick
//   < +0x224 and the skip map +0xc8 finds tick + 1 (key at +0x140,
//   base_find 0x60bab0): each pointer of that entry's vector (the map's
//   "find, else insert" 0x60bab0 / 0x60bbe0 looked up again for every
//   access; node - 0x1c is the vector) passed on: MessageQueue::Push
//   0x4309c0 on +0x4c (*element, size byte of **element / 4, 0); then the
//   entry's pointers deleted (0x49d980 and operator delete), the vector
//   resized to 0 (0x429a00), its length 0 and the key removed (base_remove
//   0x60be20). Then when tick >= +0x224, +0x80 counted up; with the byte
//   +0x8a and tick + 1 == +0x8c a local message {4, 0, 4, 1} pushed (1
//   dword, 0); finally a local message {2, 0, 8, 1, +0x224} pushed (2
//   dwords, 1). EAX: the last Push's.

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

// Our replacements called here.
namespace s3re::game {
std::uint32_t CExecuteType_Destroy(net::OwnedBlock* self);  // game/net/net_help_types.cpp
}  // namespace s3re::game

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

// Purpose: Probably the net thread's handling of a "tick" message: passes
// the commands stored for the next tick on to the logic and acknowledges.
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
            // 0x46c21d: pass each stored message on.
            for (const net::CExecuteType* const type : *types) {
                const std::uint32_t dwords = static_cast<std::uint32_t>(type->block[kBlockSize]) >> 2;
                Push(self->from_net_queue, type->block, dwords, 0);
            }
            // 0x46c2e7: delete them and forget the tick.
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
