// CNetThread::CNetThread (0x0046a0d0; Dirk\Net.cpp, netb-r17): thiscall ()
// -> this. CNetThread fields: net/net_thread_layout.h (only partly typed;
// the constructor's fields are listed here by offset).
//
//   CNetThreadBase() 0x46a000; bytes +0x88..+0x8a = 0, +0x8c..+0x98 = 0,
//   +0x9c = -1, +0xa0 = 0, byte +0xa4 = 0, +0xa8 = -1; the waitable bag at
//   +0xac: CObject() 0x610320, its list (+0xb0) WCPtrListBase(0, 0)
//   0x4639e0, vtables (list 0x657344, bag 0x65733c, list 0x65732c), +0xb4 =
//   0x7f; the execute-type dictionary +0xc8: WCSkipNonTempBase(3, 8, 0)
//   0x60b9f0, vtable 0x6575f4, its vector +0x144 (10, 5) 0x4728a0, vtable
//   0x6575d8; three vectors (10, 5): +0x160 (0x468330, vtable 0x6575c4),
//   +0x17c (0x4727a0, vtable 0x6575c4), +0x198 (0x462c70, vtable 0x6575ac);
//   +0x1b4 (0x4727a0, vtable 0x657598); byte +0x1d0 = 0, +0x224 = 1, +0x234
//   = 0, byte +0x23c = 0, +0x308 = 30000, byte +0x30c = 0, +0x310 = 0;
//   +0xe70 = timeGetTime(), +0xe74 = 0; the vtables 0x657568 (+0) and
//   0x65755c (+4); the vectors' +4 (+0xcc, +0x164, +0x19c, +0x1b8; not
//   +0x180) = 0x6f; +0x1d4..+0x223 (20 dwords) = 0; bytes +0x89 / +0x8a =
//   the -record / -play options (0x7a800a / 0x7a800b); with either: +0x94
//   = new (0x80) CEventFile 0x49da20 (none: ThrowOutOfMemory("lpEventFile",
//   Net.cpp, 244)); +0x37c = 500; per player (20): +0x380, +0x3d0, +0x420
//   and +0xdd0 (dwords) = 0, the 30 dwords at +0x470 + 0x78 * player = -1;
//   SetTimesFromPing 0x46f100; +0x234 = timeGetTime() - +0x230. EAX: this.

#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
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
net::NetThreadBase* __fastcall CNetThreadBase_Construct(net::NetThreadBase* self,
                                                        void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game
namespace s3re::game {
void* __fastcall Win32_CObject_Construct(void* self, void*);                // game/framework/win32_classes.cpp
std::uint32_t __fastcall CEventFile_Construct(std::uintptr_t self, void*);  // game/net/net_help_types.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct AllocatingSList;
struct SkipNonTempBase;
AllocatingSList* __fastcall SListConstructor_4639e0(AllocatingSList* self, void*, std::uint32_t allocate,
                                                    std::uint32_t deallocate);  // watcom/list_iterators.cpp
SkipNonTempBase* __fastcall WCSkipNonTempBase_Construct(SkipNonTempBase* self, void*, std::uint32_t probability,
                                                        std::uint32_t levels,
                                                        std::uint32_t allocatorArg);  // watcom/skiplist_base.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_4728a0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_468330(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_4727a0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_462c70(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kNetThreadBaseConstruct = 0x0046a000;  // CNetThreadBase::CNetThreadBase (ours)
constexpr std::uintptr_t kObjectConstruct = 0x00610320;         // Win32::CObject::CObject (ours)
constexpr std::uintptr_t kPtrListConstruct = 0x004639e0;        // WCPtrListBase<CWin32Waitable, ...>(0, 0) (ours)
constexpr std::uintptr_t kSkipNonTempConstruct = 0x0060b9f0;    // WCSkipNonTempBase(probability, levels, dups)
constexpr std::uintptr_t kExecuteVectorConstruct = 0x004728a0;  // WCPtrSortedVector<CExecuteType> base (ours)
constexpr std::uintptr_t kVectorConstruct = 0x00468330;         // WCVectorBase<void*> (ours)
constexpr std::uintptr_t kOrderedVectorConstruct = 0x004727a0;  // WCOrderedVectorBase<void*> (ours)
constexpr std::uintptr_t kSortedVectorConstruct = 0x00462c70;   // WCSortedVectorBase<void*> (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kEventFileConstruct = 0x0049da20;      // CEventFile::CEventFile (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;        // Win32::ThrowOutOfMemory (ours)

constexpr std::uint32_t kListLimit = 0x7f;
constexpr std::uint32_t kVectorGrow = 0x6f;  // the vectors' +4 after construction
constexpr std::uint32_t kVectorLength = 10;
constexpr std::uint32_t kVectorStep = 5;
constexpr std::uint32_t kSkipListProbability = 3;
constexpr std::uint32_t kSkipListLevels = 8;
constexpr std::uint32_t kSlot308Initial = 30000;
constexpr std::uint32_t kSlot37cInitial = 500;
constexpr std::uint32_t kEventFileBytes = 0x80;
constexpr std::uint32_t kLineEventFile = 244;
constexpr std::uint32_t kNone = 0xffffffffu;


using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Now() {
    return g_importTimeGetTime.get()();
}

}  // namespace

using NetThreadConstructFn = s3re::game::net::NetThread*(__fastcall*)(s3re::game::net::NetThread* self, void* edx);
s3re::game::net::NetThread* __fastcall CNetThread_Construct(s3re::game::net::NetThread* self, void* edx);

S3RE_HOOK(0x0046a0d0, CNetThread_Construct, NetThreadConstructFn, Original_CNetThread_Construct, CNetThread_Construct);

// Purpose: builds the network thread object (the lockstep command queues,
// the per-player timing tables and, with -record / -play, the event file).
s3re::game::net::NetThread* __fastcall CNetThread_Construct(net::NetThread* thread, void*) {
    S3RE_CALL(kNetThreadBaseConstruct, CNetThreadBase_Construct)(reinterpret_cast<net::NetThreadBase*>(thread), nullptr);
    thread->debug_log = 0;
    thread->recording = 0;
    thread->playing = 0;
    thread->play_last_step = 0;
    thread->play_next_step = 0;
    thread->event_file = 0;
    thread->local_player = nullptr;
    thread->local_index = kNone;
    thread->host_player = nullptr;
    thread->is_host = 0;
    thread->host_index = kNone;
    // The waitable bag.
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(
        &thread->waits, nullptr);
    S3RE_CALL(kPtrListConstruct, watcom::SListConstructor_4639e0)(
        reinterpret_cast<watcom::AllocatingSList*>(&thread->waits.waitables),
        nullptr, 0, 0);
    thread->waits.waitables.vtable = vtables::kWaitablePtrSListBase;
    thread->waits.vtable = vtables::kCWin32WaitableBag;
    thread->waits.waitables.vtable = vtables::kWaitablePtrSList;
    thread->waits.waitables.unk04 = kListLimit;
    // The execute-type dictionary and the vectors.
    S3RE_CALL(kSkipNonTempConstruct, watcom::WCSkipNonTempBase_Construct)(
        &thread->execute_types,
        nullptr, kSkipListProbability, kSkipListLevels, 0);
    thread->execute_types.vtable = vtables::kWCSkipListBase_ULongExecuteTypes;
    S3RE_CALL(kExecuteVectorConstruct, watcom::VectorConstructor_4728a0)(
        &thread->execute_types_vector,
        nullptr, kVectorLength, kVectorStep);
    thread->execute_types.vtable = vtables::kWCValSkipListDict_ULongExecuteTypes;
    S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_468330)(
        &thread->outgoing, nullptr,
        kVectorLength, kVectorStep);
    thread->outgoing.vtable = vtables::kWCPtrOrderedVector_CRequestType;
    S3RE_CALL(kOrderedVectorConstruct, watcom::VectorConstructor_4727a0)(
        &thread->requests_sorted, nullptr,
        kVectorLength, kVectorStep);
    thread->requests_sorted.vtable = vtables::kWCPtrOrderedVector_CRequestType;
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_462c70)(
        &thread->pending, nullptr,
        kVectorLength, kVectorStep);
    thread->pending.vtable = vtables::kWCPtrSortedVector_CAnnounceType;
    S3RE_CALL(kOrderedVectorConstruct, watcom::VectorConstructor_4727a0)(
        &thread->acknowledge_vector,
        nullptr, kVectorLength, kVectorStep);
    thread->acknowledge_vector.vtable = vtables::kWCPtrOrderedVector_CAcknowledgeType;
    thread->sequence = 0;
    thread->last_step = 1;
    thread->last_transfer = 0;
    thread->step_changed = 0;
    thread->silence_timeout = kSlot308Initial;
    thread->ttp_refused = 0;
    thread->new_host_time = 0;
    thread->last_overdue = Now();
    thread->last_status = 0;
    thread->waitable.vtable = vtables::kCNetThread;
    thread->waitable.handle.vtable = vtables::kCNetThread_sub4;
    thread->execute_types.unk04 = kVectorGrow;
    thread->outgoing.unk04 = kVectorGrow;
    thread->pending.unk04 = kVectorGrow;
    thread->acknowledge_vector.unk04 = kVectorGrow;
    std::memset(thread->player_steps, 0, sizeof(thread->player_steps));
    // The event file of -record / -play.
    thread->recording = g_optionRecord.get();
    thread->playing = g_optionPlay.get();
    if (thread->recording != 0 || thread->playing != 0) {
        std::uint32_t file = static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventFileBytes)));
        if (file != 0) {
            file = S3RE_CALL(kEventFileConstruct, CEventFile_Construct)(file, nullptr);
        }
        thread->event_file = file;
        if (file == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEventFile, texts::kNetCppFile,
                                                                 kLineEventFile);
        }
    }
    thread->ping = kSlot37cInitial;
    for (std::uint32_t player = 0; player < net::kNetPlayers; ++player) {
        thread->average_ping[player] = 0;
        thread->ping_sum[player] = 0;
        thread->ping_next[player] = 0;
        thread->ping_count[player] = 0;
        for (std::uint32_t& entry : thread->ping_ring[player]) {
            entry = kNone;
        }
    }
    thread->SetTimesFromPing();
    thread->last_transfer = Now() - thread->transfer_interval;
    return thread;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kSetTimesFromPing = 0x0046f100;        // CNetThread::SetTimesFromPing (ours)

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kNewBlock = 0x2800;  // operator new's block (past the object's 0xe78 bytes)
constexpr std::size_t kChoices = 0x2900;

std::uint32_t g_clock = 0;  // the fake timeGetTime
std::uint32_t __stdcall FakeTimeGetTime() {
    g_clock += 37;
    return g_clock;
}

std::uint32_t Effects(const kit::Call& call, const std::uint32_t*) {
    const std::uint8_t* const choices = reinterpret_cast<const std::uint8_t*>(kit::Current().base + kChoices);
    const std::uint32_t h = call.callee * 2654435761u ^ call.args[0] ^ call.self * 40503u;
    switch (call.callee) {
    case kOperatorNew:
        return choices[0] % 6 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    case kEventFileConstruct:
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    default:
        return h;
    }
}

int Compare(test::Context& ctx, NetThreadConstructFn ours, int cases) {
    const int before = ctx.failures();
    const std::uint8_t record = g_optionRecord.get();
    const std::uint8_t play = g_optionPlay.get();
    const auto fakeTime = &FakeTimeGetTime;
    test::PatchBytes(g_importTimeGetTime.address(), &fakeTime, 4);
    {
        kit::Stubs stubs;
        stubs.This<kNetThreadBaseConstruct, 0>()
            .This<kObjectConstruct, 0>()
            .This<kPtrListConstruct, 2>()
            .This<kSkipNonTempConstruct, 3>()
            .This<kExecuteVectorConstruct, 2>()
            .This<kVectorConstruct, 2>()
            .This<kOrderedVectorConstruct, 2>()
            .This<kSortedVectorConstruct, 2>()
            .Cdecl<kOperatorNew, 1>()
            .This<kEventFileConstruct, 0>()
            .Fast<kThrowOutOfMemory, 1>()
            .This<kSetTimesFromPing, 0>();
        const auto setup = [](test::Rng& r, std::uint8_t*) {
            g_clock = static_cast<std::uint32_t>(r.Next32());
            constexpr std::uint8_t kFlags[] = {0, 0, 1, 2};
            *reinterpret_cast<std::uint8_t*>(g_optionRecord.address()) = kFlags[r.Range(0, 3)];
            *reinterpret_cast<std::uint8_t*>(g_optionPlay.address()) = kFlags[r.Range(0, 3)];
        };
        kit::Compare(
            ctx, "CNetThread", cases, setup,
            [&](std::uintptr_t base, test::Rng&) { return Original_CNetThread_Construct(reinterpret_cast<s3re::game::net::NetThread*>(base + kThis), nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours(reinterpret_cast<s3re::game::net::NetThread*>(base + kThis), nullptr); }, 0xffffffffu, &Effects);
    }
    test::UnpatchBytes(g_importTimeGetTime.address());
    *reinterpret_cast<std::uint8_t*>(g_optionRecord.address()) = record;
    *reinterpret_cast<std::uint8_t*>(g_optionPlay.address()) = play;
    return ctx.failures() - before;
}

// Wrong: sets +0x180 like the other vectors' +4.
std::uint32_t __fastcall WrongConstruct(net::NetThread* self, void* edx) {
    const std::uint32_t eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(CNetThread_Construct(self, edx)));
    reinterpret_cast<net::NetThread*>(self)->requests_sorted.unk04 ^= 1;
    return eax;
}

}  // namespace

S3RE_TEST(NetThreadConstruct_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetThread_Construct, 1000), 0);
}

S3RE_TEST(NetThreadConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, test::AnyFunction(&WrongConstruct), 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
