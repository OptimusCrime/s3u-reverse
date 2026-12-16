// CNetThread::~CNetThread (0x0046a3c0; Dirk\Net.cpp, netb-r17): thiscall with
// ECX = the handle part (the object + 4; offsets below are the object's).
// Called by the scalar deleting destructor 0x46a390.
//
//   The vtables (0x657568 at +0, 0x65755c at +4). The execute-type
//   dictionary (+0xc8): for each entry (a local iterator 0x4726e0, ++
//   0x499df0) a copy of its WCPtrSortedVector<CExecuteType> (value 0x472ef0
//   into a local): each non-null element destroyed (0x49d980) and freed
//   (operator delete), the copy resized to 0 (0x429a00), its length 0, the
//   copy destroyed (vtable 0x65763c, 0x472bb0); then the dictionary cleared
//   (0x60bd80). The request vector +0x160: each non-null element's slot 0
//   (1, the deleting destructor); resize(0), length 0. The announce vector
//   +0x198: each non-null element's data freed (0x49d870) and the element
//   freed; resize(0), length 0. The acknowledge vector +0x1b4: each
//   non-null element's scalar deleting destructor 0x46db20(1); resize(0),
//   length 0. The waitable bag's list cleared and destroyed (0x60b560 on
//   +0xb0). The event file (+0x94) deleted (slot 0 with 1), +0x94 = 0.
//   DebugLog "NET: Statistics" and the 13 counters +0x54..+0x84. Then the
//   members' destructors: +0x1b4 (vtable 0x657628, 0x472660), +0x198
//   (0x657610, 0x472bb0), +0x17c and +0x160 (0x6575c4, 0x472e00), the
//   dictionary (0x6575d8; its vector +0x144 0x4721c0, then 0x472120), the
//   bag (0x463020 on +0xac), ~CNetThreadBase 0x46a050 (the handle part).
//   EAX: ~CNetThreadBase's.

#include "game/net/net_thread_layout.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void Crt_OperatorDelete();  // msvc6/crt_heap.cpp
std::uintptr_t __fastcall ScalarDeletingDestructor_46db20(std::uintptr_t self, void*,
                                                          std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct IsvSList;
struct SkipListIterBase;
SkipListIterBase* __fastcall SkipListIterConstructor_4726e0(
    SkipListIterBase* self, void*, std::uint32_t dictionary);                    // watcom/list_iterators.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);  // watcom/list_iterators.cpp
std::uint32_t __fastcall SkipIterValue_472ef0(std::uint32_t self, void*,
                                              std::uint32_t result);  // watcom/skiplist_nodes2.cpp
std::uint32_t __fastcall VectorDestructor_472bb0(::s3re::watcom::VectorBase* self,
                                                 void*);                         // watcom/bare_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void*);             // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);  // watcom/isv_slist.cpp
std::uint32_t __fastcall VectorDestructor_472660(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_472e00(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4721c0(::s3re::watcom::VectorBase* self,
                                                 void*);                        // watcom/bare_vectors.cpp
std::uint32_t __fastcall SkipListDestructor_472120(std::uint32_t self, void*);  // watcom/skiplist_dicts.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall Net_DeletePointee_49d980(void* self, void*);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall NetPendingPacket_FreeData(std::uintptr_t self, void*);  // game/net/net_help_types.cpp
std::uint32_t __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(
    void* self, void*);  // game/framework/win32_app_destructors.cpp
std::uint32_t __fastcall CNetThreadBase_Destroy(std::uintptr_t part, void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kIterConstruct = 0x004726e0;      // WCSkipListIterBase<..., CExecuteType>(dict) (ours)
constexpr std::uintptr_t kIterIncrement = 0x00499df0;      // WCSkipListIterBase::operator++ (ours)
constexpr std::uintptr_t kIterValue = 0x00472ef0;          // WCValSkipListDictIter<...>::value(result) (ours)
constexpr std::uintptr_t kExecuteTypeDestroy = 0x0049d980; // Net::DeletePointee_49d980 (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;
constexpr std::uintptr_t kBareVectorDestroy = 0x00472bb0;  // ~WCBareVectorBase<void*> (ours)
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;      // WCSkipNonTempBase::clear (ours)
constexpr std::uintptr_t kPacketFreeData = 0x0049d870;     // NetPendingPacket::FreeData (ours)
constexpr std::uintptr_t kAcknowledgeDelete = 0x0046db20;  // the acknowledge record's scalar deleting destructor (ours)
constexpr std::uintptr_t kSListClear = 0x0060b560;         // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::uintptr_t kVectorDestroy660 = 0x00472660;   // ~WCBareVectorBase<void*> (ours)
constexpr std::uintptr_t kVectorDestroyE00 = 0x00472e00;   // ~WCBareVectorBase<void*> (ours)
constexpr std::uintptr_t kExecuteVectorDestroy = 0x004721c0;  // ~WCPtrSortedVector<CExecuteType> (ours)
constexpr std::uintptr_t kDictBaseDestroy = 0x00472120;   // ~WCSkipListBase<..., CExecuteType> (ours)
constexpr std::uintptr_t kBagDestroy = 0x00463020;        // ~CWin32WaitableBag<CWin32Waitable> (ours)
constexpr std::uintptr_t kNetThreadBaseDestroy = 0x0046a050;  // CNetThreadBase::~CNetThreadBase (ours)

constexpr std::uint32_t kHandlePart = 4;
constexpr std::uint32_t kDeleteFlag = 1;
const std::uint32_t kIteratorVtable = vtables::kWCValSkipListDictIter_ULongExecuteTypes;  // the local iterator's
const std::uint32_t kIteratorEndVtable = vtables::kWCIterExcept;  // stored into it at the end (its base's)
const std::uint32_t kExecuteCopyVtable = vtables::kWCPtrVectorBase_CExecuteType;  // the copy's before its destructor
const std::uint32_t kAcknowledgesVtable = vtables::kWCPtrVectorBase_CAcknowledgeType;  // before the base destructors
const std::uint32_t kAnnouncesVtable = vtables::kWCPtrVectorBase_CAnnounceType;
constexpr std::uint32_t kStatCounters = 13;

using net::NetThread;
using watcom::VectorBase;

const GameText* const kStatTexts[kStatCounters] = {
    &texts::kNetStatPacketsReceived,      &texts::kNetStatBytesReceived,
    &texts::kNetStatBytesSent,            &texts::kNetStatChecksumFailures,
    &texts::kNetStatCurrentStepsSent,     &texts::kNetStatRequestsReceived,
    &texts::kNetStatAnnouncesReceived,    &texts::kNetStatAcknowledgesReceived,
    &texts::kNetStatMultipleRequests,     &texts::kNetStatMultipleAnnounces,
    &texts::kNetStatMultipleAcknowledges, &texts::kNetStatLogicPaused,
    &texts::kNetStatLogicCurrentSteps,
};

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using DeleteFn = std::uint32_t(__cdecl*)(std::uint32_t block);
using Log0Fn = std::uint32_t(__cdecl*)(const char* format);
using Log1Fn = std::uint32_t(__cdecl*)(const char* format, std::uint32_t value);

void Delete(std::uint32_t block) {
    S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(block);
}
// An object's slot 0 (its scalar deleting destructor) with flag 1.
void DeleteVirtual(std::uint32_t object) {
    const auto* const vtable = *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(object));
    reinterpret_cast<Member1>(vtable[0])(object, nullptr, kDeleteFlag);
}
// The element at `index` of a vector of pointers.
std::uint32_t ElementAt(const VectorBase& vector, std::uint32_t index) {
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vector.data))[index];
}
// resize(0), then the length 0 (after every element loop).
void Empty(VectorBase* vector) {
    reinterpret_cast<watcom::PtrVector*>(vector)->Resize(0);
    vector->length = 0;
}

// The dictionary's entries: each one's vector of execute types (a copy)
// has its pointees destroyed and freed.
void DeleteExecuteTypes(NetThread* thread) {
    std::uint32_t iterator[5] = {};  // WCValSkipListDictIter (0x14 bytes)
    S3RE_CALL(kIterConstruct, watcom::SkipListIterConstructor_4726e0)(
        reinterpret_cast<watcom::SkipListIterBase*>(iterator),
        nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&thread->execute_types)));
    iterator[0] = kIteratorVtable;
    while (S3RE_CALL(kIterIncrement, watcom::SkipListIter_Increment)(
               reinterpret_cast<watcom::SkipListIterBase*>(iterator),
               nullptr) != 0) {
        VectorBase copy{};
        auto* const types = reinterpret_cast<VectorBase*>(
            static_cast<std::uintptr_t>(S3RE_CALL(kIterValue, watcom::SkipIterValue_472ef0)(
                reinterpret_cast<std::uintptr_t>(iterator), nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&copy)))));
        for (std::uint32_t i = 0; i < types->length; ++i) {
            const std::uint32_t type = ElementAt(*types, i);
            if (type != 0) {
                S3RE_CALL(kExecuteTypeDestroy, Net_DeletePointee_49d980)(
                    reinterpret_cast<void*>(static_cast<std::uintptr_t>(type)), nullptr);
                Delete(type);
            }
        }
        Empty(types);
        copy.vtable = kExecuteCopyVtable;
        S3RE_CALL(kBareVectorDestroy, watcom::VectorDestructor_472bb0)(
            &copy, nullptr);
    }
    iterator[0] = kIteratorEndVtable;
}

}  // namespace

using NetThreadDestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t handle, void* edx);
std::uint32_t __fastcall CNetThread_Destroy(std::uintptr_t handle, void* edx);

S3RE_HOOK(0x0046a3c0, CNetThread_Destroy, NetThreadDestroyFn, Original_CNetThread_Destroy, CNetThread_Destroy);

// Purpose: destroys the network thread object: frees the queued commands
// and records, closes the event file and logs the network statistics.
std::uint32_t __fastcall CNetThread_Destroy(std::uintptr_t handle, void*) {
    auto* const thread = reinterpret_cast<NetThread*>(handle - kHandlePart);
    thread->waitable.vtable = vtables::kCNetThread;
    thread->waitable.handle.vtable = vtables::kCNetThread_sub4;
    DeleteExecuteTypes(thread);
    S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear)(
        &thread->execute_types, nullptr);
    for (std::uint32_t i = 0; i < thread->outgoing.length; ++i) {
        if (const std::uint32_t request = ElementAt(thread->outgoing, i); request != 0) {
            DeleteVirtual(request);
        }
    }
    Empty(&thread->outgoing);
    for (std::uint32_t i = 0; i < thread->pending.length; ++i) {
        if (const std::uint32_t announce = ElementAt(thread->pending, i); announce != 0) {
            S3RE_CALL(kPacketFreeData, NetPendingPacket_FreeData)(announce, nullptr);
            Delete(announce);
        }
    }
    Empty(&thread->pending);
    for (std::uint32_t i = 0; i < thread->acknowledge_vector.length; ++i) {
        if (const std::uint32_t acknowledge = ElementAt(thread->acknowledge_vector, i); acknowledge != 0) {
            S3RE_CALL(kAcknowledgeDelete, msvc6::ScalarDeletingDestructor_46db20)(acknowledge, nullptr,
                                                                                  kDeleteFlag);
        }
    }
    Empty(&thread->acknowledge_vector);
    S3RE_CALL(kSListClear, watcom::WCIsvSListBase_ClearAndDestroy)(
        framework::AsIsvList(&thread->waits.waitables), nullptr);
    if (thread->event_file != 0) {
        DeleteVirtual(thread->event_file);
    }
    thread->event_file = 0;
    // (the counters follow each other in the order of the texts)
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, Log0Fn)(texts::kNetStatistics.c_str());
    for (std::uint32_t i = 0; i < kStatCounters; ++i) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, Log1Fn)(kStatTexts[i]->c_str(), (&thread->packets_received)[i]);
    }
    thread->acknowledge_vector.vtable = kAcknowledgesVtable;
    S3RE_CALL(kVectorDestroy660, watcom::VectorDestructor_472660)(
        &thread->acknowledge_vector, nullptr);
    thread->pending.vtable = kAnnouncesVtable;
    S3RE_CALL(kBareVectorDestroy, watcom::VectorDestructor_472bb0)(
        &thread->pending, nullptr);
    thread->requests_sorted.vtable = vtables::kWCPtrOrderedVector_CRequestType;
    S3RE_CALL(kVectorDestroyE00, watcom::VectorDestructor_472e00)(
        &thread->requests_sorted, nullptr);
    thread->outgoing.vtable = vtables::kWCPtrOrderedVector_CRequestType;
    S3RE_CALL(kVectorDestroyE00, watcom::VectorDestructor_472e00)(
        &thread->outgoing, nullptr);
    thread->execute_types.vtable = vtables::kWCValSkipListDict_ULongExecuteTypes;
    S3RE_CALL(kExecuteVectorDestroy, watcom::VectorDestructor_4721c0)(
        &thread->execute_types_vector,
        nullptr);
    S3RE_CALL(kDictBaseDestroy, watcom::SkipListDestructor_472120)(
        reinterpret_cast<std::uintptr_t>(&thread->execute_types), nullptr);
    S3RE_CALL(kBagDestroy, Win32_CWin32WaitableBag_Waitable_Destructor)(
        &thread->waits, nullptr);
    return S3RE_CALL(kNetThreadBaseDestroy, CNetThreadBase_Destroy)(handle, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;    // watcom::PtrVector::resize (ours)

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kArrays = 0x2800;    // element arrays (0x40 bytes each)
constexpr std::size_t kObjects = 0x2c00;   // elements with the fake vtable (0x10 apart)
constexpr std::size_t kEntries = 0x3a00;   // dictionary entries left (counted down by ++)
constexpr std::size_t kTypeArrays = 0x3000;  // the execute-type arrays (one per entry, 0x40 bytes)
constexpr std::size_t kLogMismatch = 0x3a10;  // set when the two runs logged differently

std::uint32_t Effects(const kit::Call& call, const std::uint32_t* raw) {
    const std::uintptr_t base = kit::Current().base;
    const std::uint32_t h = call.callee * 2654435761u ^ call.args[0] ^ call.self * 40503u;
    switch (call.callee) {
    case kIterIncrement: {
        auto* const left = reinterpret_cast<std::uint32_t*>(base + kEntries);
        if (*left == 0) {
            return 0;
        }
        --*left;
        return h | 1;
    }
    case kIterValue: {
        // The copy: one of the type arrays, 0..5 entries.
        auto* const copy = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(raw[0]));
        const std::uint32_t entry = *reinterpret_cast<const std::uint32_t*>(base + kEntries) % 4;
        copy->data = static_cast<std::uint32_t>(base + kTypeArrays + 0x40 * entry);
        copy->length = *reinterpret_cast<const std::uint8_t*>(base + kTypeArrays + 0x40 * entry + 0x3c) % 6;
        return raw[0];
    }
    default:
        return h;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::size_t thread = kThis - kHandlePart;
    kit::Put(b, kEntries, static_cast<std::uint32_t>(r.Range(0, 4)));
    for (int i = 0; i < 4; ++i) {
        for (int k = 0; k < 6; ++k) {
            const std::size_t slot = kTypeArrays + 0x40 * i + 4 * k;
            if (r.Chance(1, 4)) {
                kit::Put(b, slot, 0);
            } else {
                kit::Link(b, slot, kObjects + 0x100 * i + 0x10 * k);
            }
        }
    }
    const std::size_t vectors[] = {0x160, 0x198, 0x1b4};
    for (int v = 0; v < 3; ++v) {
        const std::size_t array = kArrays + 0x40 * v;
        kit::Link(b, thread + vectors[v] + 8, array);
        kit::Put(b, thread + vectors[v] + 0x14, static_cast<std::uint32_t>(r.Range(0, 8)));
        for (int k = 0; k < 8; ++k) {
            if (r.Chance(1, 4)) {
                kit::Put(b, array + 4 * k, 0);
            } else {
                const std::size_t object = kObjects + 0x800 + 0x100 * v + 0x10 * k;
                kit::Link(b, array + 4 * k, object);
                kit::FakeObject(b, object);
            }
        }
    }
    if (r.Chance(1, 3)) {
        kit::Put(b, thread + 0x94, 0);
    } else {
        kit::Link(b, thread + 0x94, 0x3b00);
        kit::FakeObject(b, 0x3b00);
    }
}

int Compare(test::Context& ctx, NetThreadDestroyFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kIterConstruct, 1>()
        .This<kIterIncrement, 0>()
        .ThisOut<kIterValue, 1>()
        .This<kExecuteTypeDestroy, 0>()
        .Cdecl<kOperatorDelete, 1>()
        .This<kPtrVectorResize, 1>()
        .This<kBareVectorDestroy, 0>()
        .This<kSkipListClear, 0>()
        .This<kPacketFreeData, 0>()
        .This<kAcknowledgeDelete, 1>()
        .This<kSListClear, 0>()
        .This<kVectorDestroy660, 0>()
        .This<kVectorDestroyE00, 0>()
        .This<kExecuteVectorDestroy, 0>()
        .This<kDictBaseDestroy, 0>()
        .This<kBagDestroy, 0>()
        .This<kNetThreadBaseDestroy, 0>();
    // DebugLog runs (its pass-through); its calls are captured per run and
    // a difference is written into the buffer (compared with it).
    static std::vector<DebugLogCall> logOriginal;
    static std::vector<DebugLogCall> logOurs;
    kit::Compare(
        ctx, "~CNetThread", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            logOriginal.clear();
            SetDebugLogCapture(&logOriginal);
            const std::uint32_t eax = Original_CNetThread_Destroy(base + kThis, nullptr);
            SetDebugLogCapture(nullptr);
            return eax;
        },
        [&](std::uintptr_t base, test::Rng&) {
            logOurs.clear();
            SetDebugLogCapture(&logOurs);
            const std::uint32_t eax = ours(base + kThis, nullptr);
            SetDebugLogCapture(nullptr);
            if (!(logOurs == logOriginal) || logOurs.size() != 1 + kStatCounters) {
                *reinterpret_cast<std::uint32_t*>(base + kLogMismatch) ^= 1;
            }
            return eax;
        },
        0xffffffffu, &Effects);
    return ctx.failures() - before;
}

// Wrong: logs the first counter twice (as the second).
std::uint32_t __fastcall WrongDestroyLog(std::uintptr_t handle, void* edx) {
    auto* const thread = reinterpret_cast<NetThread*>(handle - kHandlePart);
    const std::uint32_t second = thread->bytes_received;
    thread->bytes_received = thread->packets_received + 1;
    const std::uint32_t eax = CNetThread_Destroy(handle, edx);
    thread->bytes_received = second;
    return eax;
}

// Wrong: the announce vector's length is not reset.
std::uint32_t __fastcall WrongDestroy(std::uintptr_t handle, void* edx) {
    auto* const thread = reinterpret_cast<NetThread*>(handle - kHandlePart);
    const std::uint32_t length = thread->pending.length;
    const std::uint32_t eax = CNetThread_Destroy(handle, edx);
    thread->pending.length = length;
    return eax;
}

}  // namespace

S3RE_TEST(NetThreadDestroy_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetThread_Destroy, 2000), 0);
}

S3RE_TEST(NetThreadDestroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongDestroy, 500) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe2, &WrongDestroyLog, 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
