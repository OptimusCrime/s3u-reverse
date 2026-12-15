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
std::uint32_t __fastcall CNetThread_SetTimesFromPing(::s3re::game::net::NetThread* self,
                                                     void*);  // game/net/net_thread_timing.cpp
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
constexpr std::uintptr_t kSetTimesFromPing = 0x0046f100;        // CNetThread::SetTimesFromPing (ours)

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
constexpr std::uint32_t kPlayers = 20;
constexpr std::uint32_t kPlayerTableDwords = 30;
constexpr std::uint32_t kNone = 0xffffffffu;

// The constructor's view of CNetThread (offsets checked below).
#pragma pack(push, 1)
struct NetThreadInit {
    std::uint32_t vtable;                    // +0x000
    std::uint32_t handle_vtable;             // +0x004
    std::uint8_t unk008[0x88 - 0x08];
    std::uint8_t flag88;                     // +0x088
    std::uint8_t record;                     // +0x089 -record
    std::uint8_t play;                       // +0x08a -play
    std::uint8_t unk08b;
    std::uint32_t dword8c[4];                // +0x08c..+0x098 (+0x94: the event file)
    std::uint32_t dword9c;                   // +0x09c
    std::uint32_t dwordA0;                   // +0x0a0
    std::uint8_t flagA4;                     // +0x0a4
    std::uint8_t unk0a5[3];
    std::uint32_t dwordA8;                   // +0x0a8
    std::uint32_t bag_vtable;                // +0x0ac Win32::CWin32WaitableBag
    std::uint32_t bag_list_vtable;           // +0x0b0 its WCPtrSList
    std::uint32_t bag_list_limit;            // +0x0b4
    std::uint8_t unk0b8[0xc8 - 0xb8];
    std::uint32_t execute_types_vtable;      // +0x0c8 WCValSkipListDict<ulong, WCPtrSortedVector<CExecuteType>>
    std::uint32_t execute_types_4;           // +0x0cc
    std::uint8_t unk0d0[0x160 - 0xd0];
    std::uint32_t requests_vtable;           // +0x160
    std::uint32_t requests_4;                // +0x164
    std::uint8_t unk168[0x17c - 0x168];
    std::uint32_t requests2_vtable;          // +0x17c
    std::uint8_t unk180[0x198 - 0x180];
    std::uint32_t announces_vtable;          // +0x198
    std::uint32_t announces_4;               // +0x19c
    std::uint8_t unk1a0[0x1b4 - 0x1a0];
    std::uint32_t acknowledges_vtable;       // +0x1b4
    std::uint32_t acknowledges_4;            // +0x1b8
    std::uint8_t unk1bc[0x1d0 - 0x1bc];
    std::uint8_t flag1d0;                    // +0x1d0
    std::uint8_t unk1d1[3];
    std::uint32_t player1d4[kPlayers];       // +0x1d4
    std::uint32_t dword224;                  // +0x224
    std::uint8_t unk228[0x230 - 0x228];
    std::uint32_t dword230;                  // +0x230
    std::uint32_t dword234;                  // +0x234
    std::uint8_t unk238[4];
    std::uint8_t flag23c;                    // +0x23c
    std::uint8_t unk23d[0x308 - 0x23d];
    std::uint32_t dword308;                  // +0x308
    std::uint8_t flag30c;                    // +0x30c
    std::uint8_t unk30d[3];
    std::uint32_t dword310;                  // +0x310
    std::uint8_t unk314[0x37c - 0x314];
    std::uint32_t dword37c;                  // +0x37c
    std::uint32_t player380[kPlayers];       // +0x380
    std::uint32_t player3d0[kPlayers];       // +0x3d0
    std::uint32_t player420[kPlayers];       // +0x420
    std::uint32_t player470[kPlayers][kPlayerTableDwords];  // +0x470
    std::uint32_t playerDd0[kPlayers];       // +0xdd0
    std::uint8_t unke20[0xe70 - 0xe20];
    std::uint32_t start_time;                // +0xe70
    std::uint32_t dwordE74;                  // +0xe74
};
#pragma pack(pop)
static_assert(offsetof(NetThreadInit, flag88) == 0x88);
static_assert(offsetof(NetThreadInit, dword8c) == 0x8c);
static_assert(offsetof(NetThreadInit, dwordA8) == 0xa8);
static_assert(offsetof(NetThreadInit, execute_types_vtable) == 0xc8);
static_assert(offsetof(NetThreadInit, requests_vtable) == 0x160);
static_assert(offsetof(NetThreadInit, requests2_vtable) == 0x17c);
static_assert(offsetof(NetThreadInit, announces_vtable) == 0x198);
static_assert(offsetof(NetThreadInit, acknowledges_vtable) == 0x1b4);
static_assert(offsetof(NetThreadInit, player1d4) == 0x1d4);
static_assert(offsetof(NetThreadInit, dword224) == 0x224);
static_assert(offsetof(NetThreadInit, dword234) == 0x234);
static_assert(offsetof(NetThreadInit, flag23c) == 0x23c);
static_assert(offsetof(NetThreadInit, dword308) == 0x308);
static_assert(offsetof(NetThreadInit, dword37c) == 0x37c);
static_assert(offsetof(NetThreadInit, player470) == 0x470);
static_assert(offsetof(NetThreadInit, playerDd0) == 0xdd0);
static_assert(offsetof(NetThreadInit, start_time) == 0xe70);
constexpr std::size_t kEventFileSlot = 2;  // dword8c[2] = +0x94

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

template <typename T>
std::uintptr_t At(T& field) {
    return reinterpret_cast<std::uintptr_t>(&field);
}
std::uint32_t Now() {
    return g_importTimeGetTime.get()();
}

}  // namespace

using NetThreadConstructFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
std::uint32_t __fastcall CNetThread_Construct(std::uintptr_t self, void* edx);

S3RE_HOOK(0x0046a0d0, CNetThread_Construct, NetThreadConstructFn, Original_CNetThread_Construct, CNetThread_Construct);

// Purpose: builds the network thread object (the lockstep command queues,
// the per-player timing tables and, with -record / -play, the event file).
std::uint32_t __fastcall CNetThread_Construct(std::uintptr_t self, void*) {
    S3RE_CALL_AS(kNetThreadBaseConstruct, CNetThreadBase_Construct, Member0)(self, nullptr);
    auto* const thread = reinterpret_cast<NetThreadInit*>(self);
    thread->flag88 = 0;
    thread->record = 0;
    thread->play = 0;
    std::memset(thread->dword8c, 0, sizeof(thread->dword8c));
    thread->dword9c = kNone;
    thread->dwordA0 = 0;
    thread->flagA4 = 0;
    thread->dwordA8 = kNone;
    // The waitable bag.
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(At(thread->bag_vtable))), nullptr);
    S3RE_CALL(kPtrListConstruct, watcom::SListConstructor_4639e0)(
        reinterpret_cast<watcom::AllocatingSList*>(static_cast<std::uintptr_t>(At(thread->bag_list_vtable))),
        nullptr, 0, 0);
    thread->bag_list_vtable = vtables::kWaitablePtrSListBase;
    thread->bag_vtable = vtables::kCWin32WaitableBag;
    thread->bag_list_vtable = vtables::kWaitablePtrSList;
    thread->bag_list_limit = kListLimit;
    // The execute-type dictionary and the vectors.
    S3RE_CALL(kSkipNonTempConstruct, watcom::WCSkipNonTempBase_Construct)(
        reinterpret_cast<watcom::SkipNonTempBase*>(static_cast<std::uintptr_t>(At(thread->execute_types_vtable))),
        nullptr, kSkipListProbability, kSkipListLevels, 0);
    thread->execute_types_vtable = vtables::kWCSkipListBase_ULongExecuteTypes;
    S3RE_CALL(kExecuteVectorConstruct, watcom::VectorConstructor_4728a0)(
        reinterpret_cast<watcom::VectorBase*>(
            static_cast<std::uintptr_t>(At(thread->execute_types_vtable) + 0x7c)),
        nullptr, kVectorLength, kVectorStep);
    thread->execute_types_vtable = vtables::kWCValSkipListDict_ULongExecuteTypes;
    S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_468330)(
        reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(At(thread->requests_vtable))), nullptr,
        kVectorLength, kVectorStep);
    thread->requests_vtable = vtables::kWCPtrOrderedVector_CRequestType;
    S3RE_CALL(kOrderedVectorConstruct, watcom::VectorConstructor_4727a0)(
        reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(At(thread->requests2_vtable))), nullptr,
        kVectorLength, kVectorStep);
    thread->requests2_vtable = vtables::kWCPtrOrderedVector_CRequestType;
    S3RE_CALL(kSortedVectorConstruct, watcom::VectorConstructor_462c70)(
        reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(At(thread->announces_vtable))), nullptr,
        kVectorLength, kVectorStep);
    thread->announces_vtable = vtables::kWCPtrSortedVector_CAnnounceType;
    S3RE_CALL(kOrderedVectorConstruct, watcom::VectorConstructor_4727a0)(
        reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(At(thread->acknowledges_vtable))),
        nullptr, kVectorLength, kVectorStep);
    thread->acknowledges_vtable = vtables::kWCPtrOrderedVector_CAcknowledgeType;
    thread->flag1d0 = 0;
    thread->dword224 = 1;
    thread->dword234 = 0;
    thread->flag23c = 0;
    thread->dword308 = kSlot308Initial;
    thread->flag30c = 0;
    thread->dword310 = 0;
    thread->start_time = Now();
    thread->dwordE74 = 0;
    thread->vtable = vtables::kCNetThread;
    thread->handle_vtable = vtables::kCNetThread_sub4;
    thread->execute_types_4 = kVectorGrow;
    thread->requests_4 = kVectorGrow;
    thread->announces_4 = kVectorGrow;
    thread->acknowledges_4 = kVectorGrow;
    std::memset(thread->player1d4, 0, sizeof(thread->player1d4));
    // The event file of -record / -play.
    thread->record = g_optionRecord.get();
    thread->play = g_optionPlay.get();
    if (thread->record != 0 || thread->play != 0) {
        std::uint32_t file = static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventFileBytes)));
        if (file != 0) {
            file = S3RE_CALL(kEventFileConstruct, CEventFile_Construct)(file, nullptr);
        }
        thread->dword8c[kEventFileSlot] = file;
        if (file == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEventFile, texts::kNetCppFile,
                                                                 kLineEventFile);
        }
    }
    thread->dword37c = kSlot37cInitial;
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        thread->player380[player] = 0;
        thread->player3d0[player] = 0;
        thread->player420[player] = 0;
        thread->playerDd0[player] = 0;
        for (std::uint32_t& entry : thread->player470[player]) {
            entry = kNone;
        }
    }
    S3RE_CALL(kSetTimesFromPing, CNetThread_SetTimesFromPing)(
        reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr);
    thread->dword234 = Now() - thread->dword230;
    return static_cast<std::uint32_t>(self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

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
            [&](std::uintptr_t base, test::Rng&) { return Original_CNetThread_Construct(base + kThis, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours(base + kThis, nullptr); }, 0xffffffffu, &Effects);
    }
    test::UnpatchBytes(g_importTimeGetTime.address());
    *reinterpret_cast<std::uint8_t*>(g_optionRecord.address()) = record;
    *reinterpret_cast<std::uint8_t*>(g_optionPlay.address()) = play;
    return ctx.failures() - before;
}

// Wrong: sets +0x180 like the other vectors' +4.
std::uint32_t __fastcall WrongConstruct(std::uintptr_t self, void* edx) {
    const std::uint32_t eax = CNetThread_Construct(self, edx);
    reinterpret_cast<NetThreadInit*>(self)->unk180[0] ^= 1;
    return eax;
}

}  // namespace

S3RE_TEST(NetThreadConstruct_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetThread_Construct, 1000), 0);
}

S3RE_TEST(NetThreadConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongConstruct, 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
