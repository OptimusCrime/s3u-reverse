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
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();                                                              // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall Net_IsvListFirst20(std::uintptr_t self, void*);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetThread_OnNetExecuteTo(
    ::s3re::game::net::NetThread* self, void*, const std::uint8_t* message);  // game/net/net_thread_execute_to.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct SkipListIterBase;
std::uint32_t __fastcall SkipIterValue_472ef0(std::uint32_t self, void*,
                                              std::uint32_t result);  // watcom/skiplist_nodes2.cpp
std::uint32_t __fastcall VectorDestructor_4721c0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_472c10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
SkipListIterBase* __fastcall SkipListIterConstructor_4726e0(
    SkipListIterBase* self, void*, std::uint32_t dictionary);  // watcom/list_iterators.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_472700(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);       // watcom/list_iterators.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall VectorDestructor_472440(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_473000(::s3re::watcom::VectorBase* self,
                                                 void*);           // watcom/bare_vectors.cpp
void __fastcall WCIterExcept_Destroy(std::uint32_t* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
std::uintptr_t __fastcall ScalarDeletingDestructor_46db20(std::uintptr_t self, void*,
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

constexpr std::uintptr_t kIterConstruct = 0x004726e0;    // WCSkipListIterBase<..., CExecuteType>(dict)
constexpr std::uintptr_t kStepsConstruct = 0x00472700;   // WCSortedVectorBase<unsigned long>(capacity, grow)
constexpr std::uintptr_t kOnNetExecuteTo = 0x0046d370;   // CNetThread::OnNetExecuteTo(message)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;  // watcom::PtrVector::resize
constexpr std::uintptr_t kIterIncrement = 0x00499df0;    // WCSkipListIterBase::operator++
constexpr std::uintptr_t kIterKey = 0x00473100;          // Net_IsvListFirst20: the current node's key (pointer)
constexpr std::uintptr_t kIterValue = 0x00472ef0;        // WCValSkipListDictIter<...>::value(result)
constexpr std::uintptr_t kExecuteTypeDelete = 0x0046db20;  // the CExecuteType's scalar deleting destructor
constexpr std::uintptr_t kTypesDestroy = 0x00472c10;     // ~WCBareVectorBase<void*> (the copied value)
constexpr std::uintptr_t kInsertAt = 0x00428d10;         // watcom::PtrVector::insertAt(index, &value)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;       // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kDictRemove = 0x0060be20;       // WCSkipNonTempBase::base_remove(&key slot)
constexpr std::uintptr_t kOnNetRequest = 0x0046c8d0;     // CNetThread::OnNetRequest(request, player)
constexpr std::uintptr_t kStepsDestroy = 0x00473000;     // ~WCBareVectorBase<unsigned long>
constexpr std::uintptr_t kStepsSortedDestroy = 0x00472440;  // ~WCValSortedVector<unsigned long> (unwinding)
constexpr std::uintptr_t kTypesSortedDestroy = 0x004721c0;  // ~WCPtrSortedVector<CExecuteType> (unwinding)
constexpr std::uintptr_t kIterDestroy = 0x00499620;         // ~WCIterExcept (unwinding)
constexpr std::uintptr_t kEmptyErrorHook = 0x0059f200;   // the library's (empty) error hook

constexpr std::uint32_t kIterVtable = vtables::kWCValSkipListDictIter_ULongExecuteTypes;
constexpr std::uint32_t kStepsVtable = vtables::kWCValSortedVector_ulong;
constexpr std::uint32_t kStepsDestroyVtable = vtables::kWCVectorBase_ulong;
constexpr std::uint32_t kTypesDestroyVtable = vtables::kWCPtrSortedVector_CExecuteType;
constexpr std::uint32_t kStepsCapacity = 10;
constexpr std::uint32_t kStepsGrow = 5;
constexpr std::uint32_t kFindSlot = 3;   // WCValSortedVector's find(&value, mode, &index)
constexpr std::uint32_t kFindInsert = 3;  // the mode: the insertion index
constexpr std::uint8_t kMessageExecuteTo = 0x11;
constexpr std::uint8_t kMessageBytes = 8;

#pragma pack(push, 1)
// The skip list iterator (WCSkipListIterBase; 0x14 bytes as far as used).
struct DictIterator {
    std::uint32_t vtable;
    std::uint32_t unk04[2];
    std::uint32_t node;  // +0x0c the current node (0: none)
    std::uint32_t unk10;
};
// The CNetThread members used here.
struct CorrectView {
    std::uint8_t unk000[0x88];
    std::uint8_t debug_log;            // +0x88
    std::uint8_t unk089[0x9c - 0x89];
    std::uint32_t local_index;         // +0x9c
    std::uint8_t unk0a0[4];
    std::uint8_t status_zero;          // +0xa4 (net_thread_layout.h; here: requests are handled locally)
    std::uint8_t unk0a5[0xc8 - 0xa5];
    std::uint8_t execute_types[0x78];  // +0xc8 WCValSkipListDict<unsigned long, WCPtrSortedVector<CExecuteType>>
    std::uint32_t execute_key;         // +0x140 the dictionary's key slot
    std::uint8_t unk144[0x160 - 0x144];
    VectorBase outgoing;               // +0x160 requests to send
    VectorBase queued;                 // +0x17c requests waiting (length +0x190)
    VectorBase announced;              // +0x198 pending packets
    VectorBase acknowledges;           // +0x1b4
    std::uint8_t unk1d0[0x224 - 0x1d0];
    std::uint32_t last_step;           // +0x224
    std::uint8_t unk228[0x30c - 0x228];
    std::uint8_t ttp_refused;          // +0x30c
};
struct ExecuteToMessage {
    std::uint8_t header[4];
    std::uint32_t step;  // +4
};
#pragma pack(pop)
static_assert(sizeof(DictIterator) == 0x14);
static_assert(offsetof(CorrectView, debug_log) == 0x88);
static_assert(offsetof(CorrectView, local_index) == 0x9c);
static_assert(offsetof(CorrectView, status_zero) == 0xa4);
static_assert(offsetof(CorrectView, execute_types) == 0xc8);
static_assert(offsetof(CorrectView, execute_key) == 0x140);
static_assert(offsetof(CorrectView, outgoing) == 0x160);
static_assert(offsetof(CorrectView, queued) == 0x17c);
static_assert(offsetof(CorrectView, announced) == 0x198);
static_assert(offsetof(CorrectView, acknowledges) == 0x1b4);
static_assert(offsetof(CorrectView, last_step) == 0x224);
static_assert(offsetof(CorrectView, ttp_refused) == 0x30c);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call3(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Member3>(fn)(self, nullptr, a, b, c);
}
std::uint32_t* Words(std::uint32_t address) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address));
}

// The current entry's key: 0 (after the empty error hook) without a node.
std::uint32_t CurrentKey(DictIterator* iterator) {
    if (iterator->node == 0) {
        S3RE_CALL_AS(kEmptyErrorHook, NoOp, Member0)(Word(iterator), nullptr);
        return 0;
    }
    return *Words(S3RE_CALL(kIterKey, Net_IsvListFirst20)(Word(iterator), nullptr));
}

// The element `i` of a pointer vector through the checked operator[].
std::uint32_t At(VectorBase* vector, std::uint32_t i) {
    return Words(vector->data)[static_cast<std::uint32_t>(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
        reinterpret_cast<watcom::PtrVector*>(vector), nullptr, i))];
}

// 0x46d935..0x46d988: the entry's execute types deleted (in a copy of its
// vector; the dictionary's own vector is left as it is).
void DeleteExecuteTypes(DictIterator* iterator) {
    VectorBase types;
    auto* const copy = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(
        S3RE_CALL(kIterValue, watcom::SkipIterValue_472ef0)(Word(iterator), nullptr, Word(&types))));
    framework::UndoOnUnwind(  // state 2
        [&] {
            for (std::uint32_t i = 0; i < copy->length; ++i) {
                const std::uint32_t type = Words(copy->data)[i];
                if (type != 0) {
                    S3RE_CALL(kExecuteTypeDelete, msvc6::ScalarDeletingDestructor_46db20)(type, nullptr, 1);
                }
            }
            S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(copy),
                                                                  nullptr, 0);
            copy->length = 0;
        },
        [&] {
            S3RE_CALL(kTypesSortedDestroy, watcom::VectorDestructor_4721c0)(
                reinterpret_cast<watcom::VectorBase*>(&types), nullptr);
        });
    types.vtable = kTypesDestroyVtable;
    S3RE_CALL(kTypesDestroy, watcom::VectorDestructor_472c10)(reinterpret_cast<watcom::VectorBase*>(&types),
                                                              nullptr);
}

}  // namespace

using CorrectExecuteToFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const ExecuteToMessage* message);
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(std::uint32_t self, void* edx, const ExecuteToMessage* message);

S3RE_HOOK(0x0046d820, CNetThread_CorrectExecuteTo, CorrectExecuteToFn, Original_CNetThread_CorrectExecuteTo,
          CNetThread_CorrectExecuteTo);

// Purpose: In a network game, resets the lockstep to a step the host sends
// (probably after a player joined late or the host changed): executes up to
// it, forgets the pending packets and every planned execution after it,
// and sends the queued requests again.
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(std::uint32_t self, void*, const ExecuteToMessage* message) {
    auto* const thread = reinterpret_cast<CorrectView*>(static_cast<std::uintptr_t>(self));
    ExecuteToMessage executeTo{{kMessageExecuteTo, 0, kMessageBytes, 0}, 0};
    DictIterator iterator;
    S3RE_CALL(kIterConstruct, watcom::SkipListIterConstructor_4726e0)(
        reinterpret_cast<watcom::SkipListIterBase*>(&iterator), nullptr, Word(thread->execute_types));
    iterator.vtable = kIterVtable;
    std::uint32_t eax = 0;
    framework::UndoOnUnwind(  // state 0
        [&] {
            VectorBase steps;
            S3RE_CALL(kStepsConstruct, watcom::VectorConstructor_472700)(
                reinterpret_cast<watcom::VectorBase*>(&steps), nullptr, kStepsCapacity, kStepsGrow);
            steps.vtable = kStepsVtable;
            framework::UndoOnUnwind(  // state 1
                [&] {
                    if (thread->debug_log != 0) {
                        GameDebugLog(texts::kNetCorrectExecuteTo, message->step);
                    }
                    thread->last_step = message->step;
                    thread->ttp_refused = 0;
                    GameDebugLog(texts::kNetTtpDeactivated);
                    executeTo.step = message->step;
                    S3RE_CALL(kOnNetExecuteTo, CNetThread_OnNetExecuteTo)(
                        reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                        reinterpret_cast<const std::uint8_t*>(&executeTo));
                    S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                        reinterpret_cast<watcom::PtrVector*>(&thread->announced), nullptr, 0);
                    thread->announced.length = 0;
                    S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                        reinterpret_cast<watcom::PtrVector*>(&thread->acknowledges), nullptr, 0);
                    thread->acknowledges.length = 0;
                    // 0x46d903: the entries after the step.
                    while (S3RE_CALL(kIterIncrement, watcom::SkipListIter_Increment)(
                               reinterpret_cast<watcom::SkipListIterBase*>(&iterator), nullptr) != 0) {
                        if (CurrentKey(&iterator) <= message->step) {
                            continue;
                        }
                        DeleteExecuteTypes(&iterator);
                        std::uint32_t key = CurrentKey(&iterator);
                        std::uint32_t index = 0;
                        if (steps.length != 0) {
                            const std::uint32_t find = Words(steps.vtable)[kFindSlot];
                            Call3(find, Word(&steps), Word(&key), kFindInsert, Word(&index));
                        }
                        S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(
                            reinterpret_cast<watcom::VectorBase*>(&steps), nullptr, index, Word(&key));
                    }
                    // 0x46d9f8: their dictionary entries removed.
                    for (std::uint32_t i = 0; i < steps.length; ++i) {
                        thread->execute_key = At(&steps, i);
                        S3RE_CALL(kDictRemove, watcom::WCSkipNonTempBase_BaseRemove)(
                            thread->execute_types, nullptr, Word(&thread->execute_key));
                    }
                    GameDebugLog(texts::kNetRequestsRetransmitted, thread->queued.length);
                    // 0x46da44: the queued requests handled here or sent again.
                    if (thread->status_zero != 0) {
                        for (std::uint32_t i = 0; i < thread->queued.length; ++i) {
                            const std::uint32_t request = At(&thread->queued, i);
                            S3RE_CALL(kOnNetRequest, tooling::OnNetRequestWithTooling)(
                                reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                                reinterpret_cast<const std::uint8_t*>(
                                    static_cast<std::uintptr_t>(Words(request)[1])),
                                thread->local_index);
                        }
                    } else {
                        for (std::uint32_t i = 0; i < thread->queued.length; ++i) {
                            std::uint32_t request = At(&thread->queued, i);
                            S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(
                                reinterpret_cast<watcom::VectorBase*>(&thread->outgoing), nullptr,
                                thread->outgoing.length, Word(&request));
                        }
                    }
                    S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                        reinterpret_cast<watcom::PtrVector*>(&thread->queued), nullptr, 0);
                    thread->queued.length = 0;
                },
                [&] {
                    S3RE_CALL(kStepsSortedDestroy, watcom::VectorDestructor_472440)(
                        reinterpret_cast<watcom::VectorBase*>(&steps), nullptr);
                });
            steps.vtable = kStepsDestroyVtable;
            eax = S3RE_CALL(kStepsDestroy, watcom::VectorDestructor_473000)(
                reinterpret_cast<watcom::VectorBase*>(&steps), nullptr);
        },
        [&] {
            S3RE_CALL(kIterDestroy, watcom::WCIterExcept_Destroy)(reinterpret_cast<std::uint32_t*>(&iterator),
                                                                  nullptr);
        });
    return eax;
}

// ---------------------------------------------------------------------------
// Tests: the scene kit (operator new / delete on its heap). The thread at
// kThis; the dictionary iterator's members are stubs walking a planned list
// of 0..8 entries (keys near the step, some without a node), whose values
// are vectors of 0..5 execute types (some null) at kTypes; the vector code
// (resize, insertAt, the steps' find, the checked operator[], the
// destructors) runs. OnNetExecuteTo logs the message, base_remove the key,
// OnNetRequest and the execute types' deletion are recorded.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kMessage = 0x80;
constexpr std::size_t kKeys = 0x100;      // the planned keys (8)
constexpr std::size_t kTypes = 0x1000;    // 8 value vectors' blocks of 8 pointers
constexpr std::size_t kTypeObjects = 0x1200;
constexpr std::size_t kRequests = 0x1400;  // the queued vector's block (8)
constexpr std::size_t kRequestObjects = 0x1500;
constexpr std::size_t kVectorBlocks = 0x1800;  // the other vectors' blocks
constexpr std::uint32_t kEntries = 8;

struct Plan {
    std::uint32_t count;
    std::uint32_t nodes;   // bit per entry: a node
    std::uint32_t lengths[kEntries];
    std::uint32_t position;
};
Plan g_plan{};

std::uint32_t Raw(game::CGameData* world, std::uint32_t self) {
    return self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
}

void InstallStubs(test::CalleeStubs& stubs) {
    stubs.Install<1, kIterConstruct>([](game::CGameData* world, std::uint32_t self, const std::uint32_t*) {
        auto* const it = reinterpret_cast<DictIterator*>(static_cast<std::uintptr_t>(Raw(world, self)));
        std::memset(it, 0, sizeof(*it));
        g_plan.position = 0;
        return Raw(world, self);
    });
    stubs.Install<0, kIterIncrement>([](game::CGameData* world, std::uint32_t self, const std::uint32_t*) {
        auto* const it = reinterpret_cast<DictIterator*>(static_cast<std::uintptr_t>(Raw(world, self)));
        if (g_plan.position >= g_plan.count) {
            it->node = 0;
            return 0u;
        }
        const std::uint32_t entry = g_plan.position++;
        it->node = (g_plan.nodes >> entry) & 1 ? SceneAt(kKeys + 0x40 + 4 * entry) : 0;
        return 1u + entry;
    });
    stubs.Install<0, kIterKey>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return SceneAt(kKeys + 4 * (g_plan.position - 1));
    });
    stubs.Install<1, kIterValue>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        const std::uint32_t entry = g_plan.position - 1;
        auto* const out = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(args[0]));
        std::memset(out, 0, sizeof(*out));
        out->data = SceneAt(kTypes + 0x20 * entry);
        out->capacity = 8;
        out->filled = static_cast<std::int32_t>(g_plan.lengths[entry]);
        out->length = g_plan.lengths[entry];
        out->grow = 5;
        return args[0];
    });
    stubs.Install<1, kExecuteTypeDelete>();
    stubs.Install<1, kOnNetExecuteTo>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        std::uint32_t words[2];
        std::memcpy(words, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[0])), 8);
        test::scene::Log({0xe7e70000u, words[0], words[1]});
        return 0u;
    });
    stubs.Install<1, kDictRemove>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        test::scene::Log({0x4e300000u, *Words(args[0])});
        return 1u;
    });
    stubs.Install<2, kOnNetRequest>();
}

void PutVector(test::Rng& rng, std::size_t at, std::size_t block, std::uint32_t length) {
    Put32(at + 8, SceneAt(block));
    Put32(at + 0xc, 8);
    Put32(at + 0x10, length);
    Put32(at + 0x14, length);
    Put32(at + 0x18, rng.Below(6));
}

void Setup(test::Rng& rng) {
    auto* const thread = reinterpret_cast<CorrectView*>(ScenePtr(kThis));
    thread->debug_log = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
    thread->status_zero = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(255));
    thread->local_index = rng.Below(20);
    const std::uint32_t step = rng.Chance(1, 8) ? rng.Next32() : 100 + rng.Below(100);
    Put32(kMessage + 4, step);
    for (std::uint32_t e = 0; e < kEntries; ++e) {
        Put32(kKeys + 4 * e, rng.Chance(1, 8) ? rng.Next32() : step + rng.Below(7) - 3);
        g_plan.lengths[e] = rng.Below(6);
        for (std::uint32_t k = 0; k < 8; ++k) {
            Put32(kTypes + 0x20 * e + 4 * k, rng.Chance(1, 4) ? 0 : SceneAt(kTypeObjects + 0x10 * k));
        }
    }
    g_plan.count = rng.Below(kEntries + 1);
    g_plan.nodes = rng.Chance(1, 2) ? 0xff : rng.Next32();
    const std::uint32_t queued = rng.Below(6);
    PutVector(rng, kThis + offsetof(CorrectView, queued), kRequests, queued);
    for (std::uint32_t k = 0; k < 8; ++k) {
        Put32(kRequests + 4 * k, SceneAt(kRequestObjects + 0x10 * k));
    }
    // The outgoing vector: room for the appended requests or not (insertAt grows it).
    PutVector(rng, kThis + offsetof(CorrectView, outgoing), kVectorBlocks, rng.Below(4));
    Put32(kThis + offsetof(CorrectView, outgoing) + 0xc, rng.Chance(1, 2) ? 16 : 3);
    PutVector(rng, kThis + offsetof(CorrectView, announced), kVectorBlocks + 0x100, rng.Below(5));
    PutVector(rng, kThis + offsetof(CorrectView, acknowledges), kVectorBlocks + 0x200, rng.Below(5));
}

int Compare(test::Context& ctx, CorrectExecuteToFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng);
        const Plan plan = g_plan;
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](CorrectExecuteToFn fn) {
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            g_plan = plan;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    return fn(SceneAt(kThis), nullptr,
                              reinterpret_cast<const ExecuteToMessage*>(ScenePtr(kMessage)));
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_CNetThread_CorrectExecuteTo);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "CorrectExecuteTo", i)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: entries at the step itself are dropped too.
std::uint32_t __fastcall WrongCorrect(std::uint32_t self, void* edx, const ExecuteToMessage* message) {
    ExecuteToMessage earlier = *message;
    --earlier.step;
    auto* const thread = reinterpret_cast<CorrectView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t eax = CNetThread_CorrectExecuteTo(self, edx, &earlier);
    thread->last_step = message->step;
    return eax;
}

}  // namespace

S3RE_TEST(NetThreadCorrectExecuteTo_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetThread_CorrectExecuteTo, 3000), 0);
}

S3RE_TEST(NetThreadCorrectExecuteTo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongCorrect, 1000) > 0);
}

}  // namespace s3re::game
