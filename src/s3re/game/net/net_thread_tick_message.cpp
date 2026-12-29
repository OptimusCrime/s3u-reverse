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
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall CExecuteType_Destroy(net::OwnedBlock* self, void*);  // game/net/net_help_types.cpp
}  // namespace s3re::game

namespace s3re::replay {
void __fastcall Hooked_MessageQueue_Push(s3re::game::MessageQueue* self, void* edx, const void* dwords, int count, int signal);  // 0x4309c0
}  // namespace s3re::replay

// The values of the dictionary of execute types (watcom/dictionary_values.h).
namespace s3re::watcom {
template <>
void ClassValue<game::net::ExecuteTypes>::Construct(game::net::ExecuteTypes* value) {
    ::new (static_cast<void*>(value)) game::net::ExecuteTypes(10, 5);
}
template <>
void ClassValue<game::net::ExecuteTypes>::CopyIntoNode(game::net::ExecuteTypes* to,
                                                       const game::net::ExecuteTypes& from, const void* /*node*/) {
    ::new (static_cast<void*>(to)) game::net::ExecuteTypes(from);
}
template <>
void ClassValue<game::net::ExecuteTypes>::Destroy(game::net::ExecuteTypes* value) {
    DestroyInPlace(value);
}
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;       // DebugLog (cdecl)
constexpr std::uintptr_t kMapFind = 0x0060bab0;        // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kMapInsert = 0x0060bbe0;      // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kMapRemove = 0x0060be20;      // WCSkipNonTempBase::base_remove
constexpr std::uintptr_t kQueuePush = 0x004309c0;      // MessageQueue::Push(data, dwords, flag)
constexpr std::uintptr_t kDeletePointee = 0x0049d980;  // ~CExecuteType
constexpr std::uint32_t kNodeValue = 0x1c;             // a map node's value lies 0x1c before the returned pointer
constexpr std::size_t kBlockSize = 2;  // a command block's size byte (bytes)

using net::TickMessage;

void Push(MessageQueue* queue, const void* data, std::uint32_t dwords, std::uint32_t flag) {
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&replay::Hooked_MessageQueue_Push))(
        queue, nullptr, data, static_cast<int>(dwords), static_cast<int>(flag));
}

using net::ExecuteTypes;

// The map entry of `key` (find, else insert); null when both fail.
ExecuteTypes* Entry(net::NetThread* thread, std::uint32_t key) {
    return thread->execute_types.ValueOf(key);
}

// vector[index] through the bounds check.
net::CExecuteType* Element(ExecuteTypes* v, std::uint32_t index) {
    const std::uint32_t at = v->Plain()->Index(index);
    return v->At(at);
}

}  // namespace

using OnLogicCurrentStepFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, const TickMessage* message);

void __fastcall CNetThread_OnLogicCurrentStep(net::NetThread* self, void* edx, const TickMessage* message);

S3RE_HOOK(0x0046c170, CNetThread_OnLogicCurrentStep,decltype(&CNetThread_OnLogicCurrentStep), Original_CNetThread_OnLogicCurrentStep,
          CNetThread_OnLogicCurrentStep);

// Purpose: Probably the net thread's handling of a "tick" message: passes
// the commands stored for the next tick on to the logic and acknowledges.
void __fastcall CNetThread_OnLogicCurrentStep(net::NetThread* self, void*, const TickMessage* message) {
    TickMessage ack{4, 0, 4, 1, 0};
    TickMessage done{2, 0, 8, 1, 0};
    const std::uint32_t tick = message->value;
    ack.value = tick;
    ++self->tick_count;
    self->player_steps[self->local_index] = tick;
    if (self->debug_log != 0) {
        S3RE_CALL(kDebugLog, Hooked_DebugLog)(texts::kNetOnLogicCurrentStep.c_str(), tick, self->last_step);
    }
    if (tick < self->last_step) {
        self->execute_types.last.key = tick + 1;
        if (self->execute_types.Plain()->BaseFind(&self->execute_types.last.key) != nullptr) {
            // 0x46c21d: pass each stored message on.
            for (std::uint32_t j = 0;; ++j) {
                ExecuteTypes* const v = Entry(self, tick + 1);
                if (j >= v->length) {
                    break;
                }
                const net::CExecuteType* const first = Element(Entry(self, tick + 1), j);
                const net::CExecuteType* const second = Element(Entry(self, tick + 1), j);
                const std::uint32_t dwords = static_cast<std::uint32_t>(first->block[kBlockSize]) >> 2;
                Push(self->from_net_queue, second->block, dwords, 0);
            }
            // 0x46c2e7: delete them and forget the tick.
            ExecuteTypes* const v = Entry(self, tick + 1);
            for (std::uint32_t k = 0; k < v->length; ++k) {
                net::CExecuteType* const object = v->At(k);
                if (object != nullptr) {
                    S3RE_CALL(kDeletePointee, CExecuteType_Destroy)(object, nullptr);
                    msvc6::GameOperatorDelete(object);
                }
            }
            v->Plain()->Resize(0);
            v->length = 0;
            self->execute_types.last.key = tick + 1;
            self->execute_types.Plain()->BaseRemove(&self->execute_types.last.key);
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
