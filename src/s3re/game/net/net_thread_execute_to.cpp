// CNetThread::OnNetExecuteTo (0x0046d370; was Net_sub_46d370; Dirk\Net.cpp,
// wip/r18-part4). thiscall (message) ret 4: the handler of net message 0x11
// (CNetThread::Step 0x46b9b0 ignores EAX).
//
//   ttp_refused (+0x30c) set: with debug logging DebugLog "NET: ExecuteTo
//     due to TTP not accepted"; nothing else.
//   Otherwise: last_step (+0x224) = max(it, message +4) (unsigned); with
//     debug logging DebugLog "NET: ExecuteTo: %u" (message +4). Then the
//     execute list (+0x1b4, CExecuteType pointers {data, step}; the length
//     +0x1c8 re-read; inlined operator[]) is walked: an entry whose step is
//     above last_step is kept (next index); otherwise, when its data's
//     byte +4 is the local index (+0x9c), the matching request is dropped:
//     a CRequestType key (new 0x14, 0x49d7b0(data +4, data +5); none:
//     Win32::ThrowOutOfMemory("req", Net.cpp, 1420)) is looked up in the
//     request list (+0x17c; find, slot 3 with mode 1, on a non-empty list);
//     found: the request removed (the later pointers moved down, signed
//     compare with length - 1; length and filled - 1) and, if not null,
//     deleted (slot 0 with 1); not found or null: DebugLog "NET: req2 ==
//     NULL"; the key deleted (slot 0 with 1). Either way the entry is
//     removed (0x4730c0 at the index; nothing on an empty list) and, if
//     not null, its data freed (0x49d980) and the entry deleted (operator
//     delete); the index stays.
// Known difference (as elsewhere in net/): an exception from a callee is
// not unwound the same way (the key's constructor runs in an EH state that
// frees the block; ours leaks it). Out of memory only.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CRequestType_ConstructKey(std::uintptr_t self, void*, std::uint32_t a,
                                                   std::uint32_t b);  // game/net/net_help_types.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall Net_PtrVectorRemoveAt(std::uintptr_t self, void*,
                                               std::int32_t index);    // game/net/net_small.cpp
std::uint32_t __fastcall Net_DeletePointee_49d980(void* self, void*);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kRequestConstruct = 0x0049d7b0;  // CRequestType::CRequestType(player, number)
constexpr std::uintptr_t kRemoveAt = 0x004730c0;          // Net_PtrVectorRemoveAt(index)
constexpr std::uintptr_t kFreeEntry = 0x0049d980;         // Net::DeletePointee_49d980
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory(expression, file, line)
constexpr std::uint32_t kRequestBytes = 0x14;
constexpr std::uint32_t kLineRequest = 1420;
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kFindExact = 1;
constexpr std::uint32_t kDeleting = 1;  // slot 0's flag

#pragma pack(push, 1)
// The members of CNetThread used here besides net_thread_layout.h's.
struct ExecuteView {
    std::uint8_t unk000[0x17c];
    VectorBase requests;  // +0x17c WCPtrSortedVector<CRequestType>
    std::uint8_t unk198[0x1b4 - 0x198];
    VectorBase executes;  // +0x1b4 WCPtrOrderedVector<CExecuteType>
};
struct ExecuteEntry {
    std::uint32_t data;  // the packet data (+4 player index, +5 number)
    std::uint32_t step;
};
#pragma pack(pop)
static_assert(offsetof(ExecuteView, requests) == 0x17c);
static_assert(offsetof(ExecuteView, executes) == 0x1b4);

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Words(std::uint32_t address) { return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address)); }
const std::uint8_t* Bytes(std::uint32_t address) {
    return reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(address));
}
void DeleteObject(std::uint32_t object) {
    reinterpret_cast<Member1>(Words(Words(object)[0])[0])(object, nullptr, kDeleting);
}

// 0x46d482..0x46d56c: the local player's request for this entry dropped.
void DropRequest(ExecuteView* view, const ExecuteEntry* entry) {
    const std::uint32_t block = Word(msvc6::GameOperatorNew(kRequestBytes));
    const std::uint32_t key = block == 0 ? 0
                                         : S3RE_CALL(kRequestConstruct, CRequestType_ConstructKey)(
                                               block, nullptr, Bytes(entry->data)[4], Bytes(entry->data)[5]);
    if (key == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kReq.c_str(), texts::kNetCppFile.c_str(),
                                                             kLineRequest);
    }
    bool dropped = false;
    VectorBase* const requests = &view->requests;
    std::int32_t pos = 0;
    std::uint32_t value = key;
    if (requests->length != 0 &&
        reinterpret_cast<Member3>(Words(requests->vtable)[kFindSlot])(Word(requests), nullptr, Word(&value), kFindExact,
                                                                      Word(&pos)) != 0) {
        const std::uint32_t request = Words(requests->data)[pos];
        for (; pos < static_cast<std::int32_t>(requests->length - 1); ++pos) {
            Words(requests->data)[pos] = Words(requests->data)[pos + 1];
        }
        --requests->length;
        --requests->filled;
        if (request != 0) {
            DeleteObject(request);
            dropped = true;
        }
    }
    if (!dropped) {
        GameDebugLog(texts::kNetReq2Null);
    }
    if (key != 0) {
        DeleteObject(key);
    }
}

}  // namespace

std::uint32_t __fastcall CNetThread_OnNetExecuteTo(NetThread* self, void* edx, const std::uint8_t* message);
using OnNetExecuteToFn = decltype(&CNetThread_OnNetExecuteTo);

S3RE_HOOK(0x0046d370, CNetThread_OnNetExecuteTo, OnNetExecuteToFn, Original_CNetThread_OnNetExecuteTo,
          CNetThread_OnNetExecuteTo);

// Purpose: Another player announced how far the game may execute: raises
// the step the simulation may run to and drops the queued execute entries
// (and the local player's matching requests) that step covers.
std::uint32_t __fastcall CNetThread_OnNetExecuteTo(NetThread* self, void*, const std::uint8_t* message) {
    auto* const view = reinterpret_cast<ExecuteView*>(self);
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetExecuteToRefused);
        }
        return 0;
    }
    const std::uint32_t step = *reinterpret_cast<const std::uint32_t*>(message + 4);
    if (self->last_step <= step) {
        self->last_step = step;
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetExecuteTo, *reinterpret_cast<const std::uint32_t*>(message + 4));
    }
    VectorBase* const executes = &view->executes;
    std::uint32_t i = 0;
    while (i < executes->length) {
        const std::uint32_t entryAddress = Words(executes->data)[i];
        const auto* const entry = reinterpret_cast<const ExecuteEntry*>(static_cast<std::uintptr_t>(entryAddress));
        if (entry->step > self->last_step) {
            ++i;
            continue;
        }
        if (Bytes(entry->data)[4] == self->local_index) {
            DropRequest(view, entry);
        }
        if (executes->length != 0) {
            S3RE_CALL(kRemoveAt, Net_PtrVectorRemoveAt)(Word(executes), nullptr, i);
        }
        if (entryAddress != 0) {
            S3RE_CALL(kFreeEntry, Net_DeletePointee_49d980)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(entryAddress)), nullptr);
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(entryAddress)));
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random
// buffer; 0..6 execute entries (steps around last_step, data with the
// local index now and then) and 0..6 requests (fake objects, some null);
// real: the key's constructor and deleting destructor, the remove-at;
// recording stubs: operator new (a block in the buffer) and delete,
// the entries' free, the request list's find (looks the key's bytes up
// among the requests' or fails), DebugLog (format and, for "ExecuteTo",
// its value). EAX not compared (the dispatcher ignores it).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kMessage = 0x0100;
constexpr std::size_t kExecuteBlock = 0x0200;  // up to 8 pointers
constexpr std::size_t kEntries = 0x0300;       // entries (8 bytes each)
constexpr std::size_t kEntryData = 0x0400;     // their data (8 bytes each)
constexpr std::size_t kRequestBlock = 0x0500;  // up to 8 pointers
constexpr std::size_t kRequests = 0x0600;      // fake request objects (0x10 bytes each)
constexpr std::size_t kNewBlock = 0x0800;
constexpr std::size_t kVectorVtable = 0x3b00;

bool g_findFails;

std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t a) {
    const bool two = format == texts::kNetExecuteTo.address();
    const std::uint32_t args[2] = {format, two ? a : 0};
    return kit::Record(kDebugLog, 0, args, 2, false);
}

// The request list's find: request i matches the key when the key's
// player byte (+4 of the CRequestType) equals i % 3.
std::uint32_t __fastcall FindStub(std::uint32_t self, void*, std::uint32_t value, std::uint32_t mode,
                                  std::uint32_t pos) {
    const auto* const vector = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t key = Words(value)[0];
    const std::uint32_t player = Words(key)[1] & 0xff;
    std::uint32_t found = 0;
    if (!g_findFails) {
        for (std::uint32_t i = 0; i < vector->length; ++i) {
            if (i % 3 == player) {
                Words(pos)[0] = i;
                found = 1;
                break;
            }
        }
    }
    const std::uint32_t args[4] = {Words(key)[1], Words(key)[2], mode, Words(pos)[0]};
    kit::Record(0xf3000000u, self, args, 4, false);
    return found;
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (call.callee == msvc6::kOperatorNew) {
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    }
    return call.callee ^ call.self;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const auto base = reinterpret_cast<std::uintptr_t>(b);
    auto* const self = reinterpret_cast<NetThread*>(b + kThis);
    auto* const view = reinterpret_cast<ExecuteView*>(b + kThis);
    self->ttp_refused = r.Chance(1, 6) ? 1 : 0;
    self->debug_log = r.Chance(1, 2) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    self->last_step = 100 + r.Below(10);
    self->local_index = r.Below(3);
    kit::Put(b, kMessage + 4, 95 + r.Below(20));
    const std::uint32_t entries = r.Chance(1, 6) ? 0 : r.Below(7);
    view->executes.data = static_cast<std::uint32_t>(base + kExecuteBlock);
    view->executes.length = entries;
    view->executes.filled = static_cast<std::int32_t>(entries);
    view->executes.capacity = 8;
    for (std::uint32_t i = 0; i < 8; ++i) {
        kit::Link(b, kExecuteBlock + 4 * i, kEntries + 8 * i);
        kit::Link(b, kEntries + 8 * i, kEntryData + 8 * i);
        kit::Put(b, kEntries + 8 * i + 4, 98 + r.Below(14));
        b[kEntryData + 8 * i + 4] = static_cast<std::uint8_t>(r.Below(3));
        b[kEntryData + 8 * i + 5] = static_cast<std::uint8_t>(r.Below(256));
    }
    const std::uint32_t requests = r.Chance(1, 5) ? 0 : r.Below(7);
    view->requests.vtable = static_cast<std::uint32_t>(base + kVectorVtable);
    kit::Put(b, kVectorVtable + 4 * kFindSlot, Word(reinterpret_cast<const void*>(&FindStub)));
    view->requests.data = static_cast<std::uint32_t>(base + kRequestBlock);
    view->requests.length = requests;
    view->requests.filled = static_cast<std::int32_t>(requests + r.Below(2));
    for (std::uint32_t i = 0; i < 8; ++i) {
        if (r.Chance(1, 6)) {
            kit::Put(b, kRequestBlock + 4 * i, 0);
        } else {
            kit::FakeObject(b, kRequests + 0x10 * i);
            kit::Link(b, kRequestBlock + 4 * i, kRequests + 0x10 * i);
        }
    }
    g_findFails = r.Chance(1, 6);
}

void CompareAll(test::Context& ctx, OnNetExecuteToFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kFreeEntry, 0>().Cdecl<msvc6::kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
    kit::Compare(
        ctx, "CNetThread::OnNetExecuteTo", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_OnNetExecuteTo(reinterpret_cast<NetThread*>(base + kThis), nullptr,
                                                      reinterpret_cast<const std::uint8_t*>(base + kMessage));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr,
                        reinterpret_cast<const std::uint8_t*>(base + kMessage));
        },
        0, Effect);
}

// Wrong: last_step not raised by the message.
std::uint32_t __fastcall WrongExecuteTo(NetThread* self, void* edx, const std::uint8_t* message) {
    std::uint8_t copy[8];
    std::memcpy(copy, message, sizeof(copy));
    const std::uint32_t lower = self->last_step > 0 ? self->last_step - 1 : 0;
    std::memcpy(copy + 4, &lower, 4);
    return CNetThread_OnNetExecuteTo(self, edx, copy);
}

}  // namespace

S3RE_TEST(NetThreadExecuteTo_MatchOriginal) {
    CompareAll(ctx, &CNetThread_OnNetExecuteTo, 400);
}

S3RE_TEST(NetThreadExecuteTo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongExecuteTo, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
