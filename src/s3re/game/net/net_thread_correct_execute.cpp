// CNetThread::CorrectExecuteTo (0x0046d820; Dirk\Net.cpp, r20-part3):
// thiscall (const message*) ret 4; callers CNetThread::Step 0x46ada0 (via
// the net message handlers) and 0x46f250. The message's dword +4 is the
// step to correct to.
//
//   A local iterator over the execute-type dictionary (+0xc8;
//   WCSkipListIterBase 0x4726e0, vtable 0x657654), a local
//   WCValSortedVector<unsigned long> of steps (0x472700(10, 5), vtable
//   0x657688) and a message {0x11, 0, 8, 0, step}.
//   With debug logging (+0x88): DebugLog "NET: CorrectExecuteTo: %u".
//   last_step (+0x224) = step, ttp_refused (+0x30c) = 0, DebugLog "NET: TTP
//   deactivated"; the message handled as an ExecuteTo (OnNetExecuteTo
//   0x46d370). The announce (+0x198) and acknowledge (+0x1b4) vectors
//   resized to 0 (0x429a00) and their lengths 0 (the elements are not
//   freed). Then for each dictionary entry (++ 0x499df0) whose key (the
//   current node's, 0x473100, or 0 with the empty error hook 0x59f200 when
//   the iterator has no node) is above the step: a copy of its
//   WCPtrSortedVector<CExecuteType> (value 0x472ef0 into a local), each
//   non-null element deleted (0x46db20 with 1), the copy resized to 0 and
//   its length 0, destroyed (vtable 0x657670, 0x472c10); the key read again
//   and inserted into the steps (its slot 3 find(&key, 3, &index), with
//   index 0 when the steps are empty; insertAt 0x428d10(index, &key)).
//   Each collected step is then removed from the dictionary (the key slot
//   +0x140 = steps[checked index] (0x428ee0), base_remove 0x60be20(&slot)).
//   DebugLog "NET: %u Requests retransmitted" (the request count, +0x190).
//   The queued requests (+0x17c): when +0xa4 is set, each request's +4
//   passed to OnNetRequest 0x46c8d0(request +4, local index +0x9c);
//   otherwise each request appended to the outgoing vector (+0x160,
//   insertAt(its length, &request); the original keeps the request in its
//   own argument slot). +0x17c resized to 0 and its length 0. The steps
//   destroyed (vtable 0x65765c, 0x473000). EAX: that destructor's.
//
// Unwinding (EH map 0x675fd8, handler 0x63b018; only out of memory): the
// iterator (state 0, ~WCIterExcept 0x499620), the steps (1,
// ~WCValSortedVector<unsigned long> 0x472440) and an entry's copied
// execute-type vector (2, ~WCPtrSortedVector<CExecuteType> 0x4721c0); ours:
// framework::UndoOnUnwind per state (c5).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"
#include "watcom/except.h"
#include "watcom/value_skip_list.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();                                                              // game/ai/ai_constant_slots.cpp
net::ExecuteTypesPair* __fastcall Net_IsvListFirst20(const s3re::watcom::SkipListIterBase* self, void*);  // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct SkipListIterBase;
s3re::watcom::VectorBase* __fastcall SkipIterValue_472ef0(const s3re::watcom::SkipListIterBase* self, void*,
                                              s3re::watcom::VectorBase* result);  // watcom/skiplist_nodes2.cpp
std::uint32_t __fastcall VectorDestructor_4721c0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_net_thread.cpp
std::uint32_t __fastcall VectorDestructor_472c10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_net_thread.cpp
SkipListIterBase* __fastcall SkipListIterConstructor_4726e0(
    SkipListIterBase* self, void*, s3re::watcom::SkipNonTempBase* dictionary);  // watcom/list_iterators.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_472700(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_net_thread.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);       // watcom/list_iterators.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
std::uint32_t __fastcall VectorDestructor_472440(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_net_thread.cpp
std::uint32_t __fastcall VectorDestructor_473000(::s3re::watcom::VectorBase* self,
                                                 void*);           // watcom/vectors_net_thread.cpp
void __fastcall WCIterExcept_Destroy(::s3re::watcom::WCIterExcept* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
s3re::game::net::OwnedBlock* __fastcall ScalarDeletingDestructor_46db20(s3re::game::net::OwnedBlock* self, void*,
                                                                       std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6
namespace s3re::tooling {
std::uint32_t __fastcall OnNetRequestWithTooling(::s3re::game::net::NetThread* self, void* edx,
                                                 const std::uint8_t* message,
                                                 std::uint32_t player);  // tooling/net_schedule.cpp
}  // namespace s3re::tooling

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kOnNetExecuteTo = 0x0046d370;   // CNetThread::OnNetExecuteTo(message)
constexpr std::uintptr_t kIterIncrement = 0x00499df0;    // WCSkipListIterBase::operator++
constexpr std::uintptr_t kIterKey = 0x00473100;          // Net_IsvListFirst20: the current node's key (pointer)
constexpr std::uintptr_t kIterValue = 0x00472ef0;        // WCValSkipListDictIter<...>::value(result)
constexpr std::uintptr_t kExecuteTypeDelete = 0x0046db20;  // CExecuteType's scalar deleting destructor (folded)
constexpr std::uintptr_t kDictRemove = 0x0060be20;       // WCSkipNonTempBase::base_remove(&key slot)
constexpr std::uintptr_t kOnNetRequest = 0x0046c8d0;     // CNetThread::OnNetRequest(request, player)
constexpr std::uintptr_t kTypesSortedDestroy = 0x004721c0;  // ~WCPtrSortedVector<CExecuteType> (unwinding)

constexpr std::uint32_t kStepsCapacity = 10;
constexpr std::uint32_t kStepsGrow = 5;
constexpr std::uint32_t kFindInsert = 3;  // the mode: the insertion index
constexpr std::uint8_t kMessageExecuteTo = 0x11;
constexpr std::uint8_t kMessageBytes = 8;

// The CNetThread members used here.
using net::ExecuteToMessage;

// The current entry's key: 0 (after the empty error hook) without a node.
std::uint32_t CurrentKey(watcom::SkipListIterBase* iterator) {
    if (iterator->current == nullptr) {
        watcom::ErrorHook(iterator);
        return 0;
    }
    return S3RE_CALL(kIterKey, Net_IsvListFirst20)(iterator, nullptr)->key;
}

// The element `i` of a vector of steps through the checked operator[].
std::uint32_t At(VectorBase* vector, std::uint32_t i) {
    return vector->Words()[static_cast<std::uint32_t>(vector->Index(i))];
}

// The same for the requests.
net::CRequestType* RequestAt(net::RequestVector* vector, std::uint32_t i) {
    return vector->At(vector->Plain()->Index(i));
}

// 0x46d935..0x46d988: the entry's execute types deleted (in a copy of its
// vector; the dictionary's own vector is left as it is).
void DeleteExecuteTypes(watcom::SkipListIterBase* iterator) {
    VectorBase types;
    auto* const copy = static_cast<watcom::PointerVector<net::CExecuteType>*>(
        S3RE_CALL(kIterValue, watcom::SkipIterValue_472ef0)(iterator, nullptr, &types));
    framework::UndoOnUnwind(  // state 2
        [&] {
            for (std::uint32_t i = 0; i < copy->length; ++i) {
                net::CExecuteType* const type = (*copy)[i];
                if (type != nullptr) {
                    S3RE_CALL(kExecuteTypeDelete, msvc6::ScalarDeletingDestructor_46db20)(type, nullptr, 1);
                }
            }
            copy->Resize(0);
            copy->length = 0;
        },
        [&] {
            S3RE_CALL(kTypesSortedDestroy, watcom::VectorDestructor_4721c0)(
                &types, nullptr);
        });
    watcom::DestroyVectorOf<net::ExecuteTypes>(&types);
}

}  // namespace

using CorrectExecuteToFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, const ExecuteToMessage* message);
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(net::NetThread* self, void* edx, const ExecuteToMessage* message);

S3RE_HOOK(0x0046d820, CNetThread_CorrectExecuteTo, decltype(&CNetThread_CorrectExecuteTo), Original_CNetThread_CorrectExecuteTo,
          CNetThread_CorrectExecuteTo);

// Purpose: In a network game, resets the lockstep to a step the host sends
// (probably after a player joined late or the host changed): executes up to
// it, forgets the pending packets and every planned execution after it,
// and sends the queued requests again.
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(net::NetThread* self, void*, const ExecuteToMessage* message) {
    ExecuteToMessage executeTo{{kMessageExecuteTo, 0, kMessageBytes, 0}, 0};
    watcom::WCValSkipListDictIter<watcom::UnsignedLong, net::ExecuteTypes> walk(self->execute_types);
    watcom::SkipListIterBase& iterator = *walk.Plain();
    watcom::WCValSortedVector<watcom::UnsignedLong> later_steps(kStepsCapacity, kStepsGrow);
    watcom::IntVector& steps = *watcom::IntVectorOf(&later_steps);
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetCorrectExecuteTo, message->step);
    }
    self->last_step = message->step;
    self->ttp_refused = 0;
    GameDebugLog(texts::kNetTtpDeactivated);
    executeTo.step = message->step;
    self->OnNetExecuteTo(&executeTo);
    self->pending.Plain()->Resize(0);
    self->pending.length = 0;
    self->acknowledge_vector.Plain()->Resize(0);
    self->acknowledge_vector.length = 0;
    // 0x46d903: the entries after the step.
    while (S3RE_CALL(kIterIncrement, watcom::SkipListIter_Increment)(
               &iterator, nullptr) != 0) {
        if (CurrentKey(&iterator) <= message->step) {
            continue;
        }
        DeleteExecuteTypes(&iterator);
        std::uint32_t key = CurrentKey(&iterator);
        std::uint32_t index = 0;
        if (steps.length != 0) {
            steps.Find(&key, kFindInsert, &index);
        }
        steps.InsertAt(index, &key);
    }
    // 0x46d9f8: their dictionary entries removed.
    for (std::uint32_t i = 0; i < steps.length; ++i) {
        self->execute_types.last.key = At(&steps, i);
        self->execute_types.Plain()->BaseRemove(&self->execute_types.last.key);
    }
    GameDebugLog(texts::kNetRequestsRetransmitted, self->requests_sorted.length);
    // 0x46da44: the queued requests handled here or sent again.
    if (self->is_host != 0) {
        for (std::uint32_t i = 0; i < self->requests_sorted.length; ++i) {
            const net::CRequestType* const request = RequestAt(&self->requests_sorted, i);
            S3RE_CALL(kOnNetRequest, tooling::OnNetRequestWithTooling)(
                self, nullptr,
                request->packet,
                self->local_index);
        }
    } else {
        for (std::uint32_t i = 0; i < self->requests_sorted.length; ++i) {
            net::CRequestType* const request = RequestAt(&self->requests_sorted, i);
            self->outgoing.Plain()->InsertAt(self->outgoing.length, &request);
        }
    }
    self->requests_sorted.Plain()->Resize(0);
    self->requests_sorted.length = 0;
    return 0;  // (the original: what the destructor of the steps left; no caller reads it)
}

}  // namespace s3re::game
