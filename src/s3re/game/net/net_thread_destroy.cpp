// CNetThread::~CNetThread (0x0046a3c0; Dirk\Net.cpp, netb-r17): thiscall with
// ECX = the handle part (the object + 4; offsets below are the object's).
// Called by the scalar deleting destructor 0x46a390.
//
//   The vtables (0x657568 at +0, 0x65755c at +4). The execute-type
//   dictionary (+0xc8): for each entry (a local iterator 0x4726e0, ++
//   0x499df0) a copy of its WCPtrSortedVector<CExecuteType> (value 0x472ef0
//   into a local): each non-null element destroyed (~CExecuteType
//   0x49d980) and freed (operator delete), the copy resized to 0 (0x429a00),
//   its length 0, the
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

#include "game/framework/virtuals.h"
#include "game/framework/thread_layout.h"
#include "game/net/net_help_layout.h"
#include "watcom/isv_slist.h"
#include "game/net/net_thread_layout.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::uint32_t __cdecl Crt_OperatorDelete(void* block);  // msvc6/crt_heap.cpp
s3re::game::net::OwnedBlock* __fastcall ScalarDeletingDestructor_46db20(s3re::game::net::OwnedBlock* self, void*,
                                                                       std::uint32_t flags);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct IsvSList;
struct SkipListIterBase;
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);  // watcom/list_iterators.cpp
s3re::watcom::VectorBase* __fastcall SkipIterValue_472ef0(const s3re::watcom::SkipListIterBase* self, void*,
                                              s3re::watcom::VectorBase* result);  // watcom/skiplist_nodes2.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall CExecuteType_Destroy(net::OwnedBlock* self, void*);  // game/net/net_help_types.cpp
void __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(
    s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CWin32Waitable>* self, void*);  // game/framework/win32_app_destructors.cpp
void __fastcall CNetThreadBase_Destroy(s3re::game::framework::CWin32Handle* part, void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kIterIncrement = 0x00499df0;      // WCSkipListIterBase::operator++ (ours)
constexpr std::uintptr_t kIterValue = 0x00472ef0;          // WCValSkipListDictIter<...>::value(result) (ours)
constexpr std::uintptr_t kExecuteTypeDestroy = 0x0049d980; // ~CExecuteType (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;      // WCSkipNonTempBase::clear (ours)
constexpr std::uintptr_t kPacketFreeData = 0x0049d870;     // CAnnounceType::FreeData (ours)
constexpr std::uintptr_t kAcknowledgeDelete = 0x0046db20;  // the acknowledge record's scalar deleting destructor (ours)
constexpr std::uintptr_t kSListClear = 0x0060b560;         // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::uintptr_t kBagDestroy = 0x00463020;        // ~CWin32WaitableBag<CWin32Waitable> (ours)

constexpr std::uint32_t kHandlePart = 4;
constexpr std::uint32_t kDeleteFlag = 1;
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

using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

// resize(0), then the length 0 (after every element loop).
template <typename Vector>
void Empty(Vector* vector) {
    vector->Plain()->Resize(0);
    vector->length = 0;
}

// The dictionary's entries: each one's vector of execute types (a copy)
// has its pointees destroyed and freed.
void DeleteExecuteTypes(NetThread* thread) {
    net::ExecuteTypesIterator iterator(thread->execute_types);
    while (++iterator != 0) {
        msvc6::ObjectBytes<net::ExecuteTypes> copy;
        auto* const types = watcom::VectorOf<net::ExecuteTypes>(
            S3RE_CALL(kIterValue, watcom::SkipIterValue_472ef0)(iterator.Plain(), nullptr, copy->Plain()));
        for (std::uint32_t i = 0; i < types->length; ++i) {
            net::CExecuteType* const type = types->At(i);
            if (type != nullptr) {
                S3RE_CALL(kExecuteTypeDestroy, CExecuteType_Destroy)(type, nullptr);
                msvc6::GameOperatorDelete(type);
            }
        }
        Empty(types);
        watcom::DestroyInPlace(copy.get());
    }
}

}  // namespace

using NetThreadDestroyFn = std::uint32_t(__fastcall*)(framework::CWin32Handle* handle, void* edx);
void __fastcall CNetThread_Destroy(s3re::game::framework::CWin32Handle* handle, void* edx);

S3RE_HOOK(0x0046a3c0, CNetThread_Destroy, decltype(&CNetThread_Destroy), Original_CNetThread_Destroy, CNetThread_Destroy);

// Purpose: destroys the network thread object: frees the queued commands
// and records, closes the event file and logs the network statistics.
void __fastcall CNetThread_Destroy(s3re::game::framework::CWin32Handle* handle, void*) {
    framework::ObjectOfHandle<NetThread>(handle)->NetThread::~NetThread();
}

net::ThreadWaits::~ThreadWaits() noexcept(false) {
    S3RE_CALL(0x00463020, Win32_CWin32WaitableBag_Waitable_Destructor)(bag.get(), nullptr);
}

net::NetThread::~NetThread() noexcept(false) {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCNetThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCNetThread_sub4);
    DeleteExecuteTypes(this);
    execute_types.Clear();
    for (std::uint32_t i = 0; i < outgoing.length; ++i) {
        delete outgoing.At(i);  // slot 0, the deleting destructor, with flags 1
    }
    Empty(&outgoing);
    for (std::uint32_t i = 0; i < pending.length; ++i) {
        if (net::CAnnounceType* const announce = pending.At(i); announce != nullptr) {
            announce->FreeData();
            msvc6::GameOperatorDelete(announce);
        }
    }
    Empty(&pending);
    for (std::uint32_t i = 0; i < acknowledge_vector.length; ++i) {
        if (net::CAcknowledgeType* const acknowledge = acknowledge_vector.At(i); acknowledge != nullptr) {
            S3RE_CALL(kAcknowledgeDelete, msvc6::ScalarDeletingDestructor_46db20)(acknowledge, nullptr,
                                                                                  kDeleteFlag);
        }
    }
    Empty(&acknowledge_vector);
    waits->ClearAndDestroy();
    if (event_file != 0) {
        framework::DestructorOf(event_file).DeletingDestructor(kDeleteFlag);
    }
    event_file = 0;
    // (the counters follow each other in the order of the texts)
    GameDebugLog(texts::kNetStatistics);
    for (std::uint32_t i = 0; i < kStatCounters; ++i) {
        S3RE_CALL(kDebugLog, Hooked_DebugLog)(kStatTexts[i]->c_str(), (&packets_received)[i]);
    }
}

}  // namespace s3re::game
