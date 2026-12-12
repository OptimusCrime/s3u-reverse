// CNetThreadBase (vtable 0x65752c, its handle part at +4 0x657520; RTTI;
// Dirk\MenuShared.cpp's unit, wip/console-r13): the DirectX::CGameThread
// that CNetThread (0x46a0d0) and CNetBounceThread (0x46f4e0) derive from.
// Fields: +0x44 the net session, +0x48 the logic -> net queue, +0x4c the
// net -> logic queue, +0x50 the game counter (CConsoleThread +0xb8).
//
// CNetThreadBase::CNetThreadBase (0x0046a000): CGameThread's constructor
//   0x5b5f60, then the two vtables. EAX = this.
// CNetThreadBase::~CNetThreadBase (0x0046a050; ECX = the handle part at
//   +4): the two vtables, then (tail jump) CGameThread's destructor 0x5b60a0
//   on the same part. EAX: its.
// CNetThreadBase's scalar deleting destructor (0x0046a020; ECX = the handle
//   part): (flags) ret 4: the destructor, operator delete of the object
//   (part - 4) with bit 0 of flags. EAX = the object.
// CNetThreadBase::SetConnections (0x0046a070): (session, toNet, fromNet,
//   counter) ret 0x10: stores them at +0x44..+0x50. Called by
//   CConsoleThread::EnterGame.
// CNetThreadBase::OnStart (0x0046a090, Win32::CThread slot 4; was vf04):
//   CGameThread::OnStart 0x5b6160, SetPriority(2) 0x60e9d0, message 0x800
//   with +0x50 to the application's message thread (g_app + 0xc,
//   CMessagedThread::PostThreadMessage 0x60f480(0x800, +0x50, 0)), DebugLog
//   "CNetThread: Initialisierung abgeschlossen". EAX: PostThreadMessage's
//   (DebugLog keeps EAX in the original).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void* __fastcall DirectX_CGameThread_Construct(void* self, void*);  // game/framework/win32_thread_members.cpp
std::uint32_t __fastcall DirectX_CGameThread_Destroy(void* self,
                                                     void*);  // game/framework/win32_thread_destructors.cpp
std::uint32_t __fastcall DirectX_CGameThread_OnStart(void* self, void*);  // game/framework/directx_com_start.cpp
std::uint32_t __fastcall Win32_CThread_SetPriority(
    void* self, void*, std::uint32_t priority);  // game/framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(
    void* self, void*, std::uint32_t message, std::uint32_t wParam,
    std::uint32_t lParam);  // game/framework/win32_synchronize.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGameThreadConstruct = 0x005b5f60;  // DirectX::CGameThread::CGameThread (ours)
constexpr std::uintptr_t kGameThreadDestroy = 0x005b60a0;    // DirectX::CGameThread::~CGameThread (ours; +4 part)
constexpr std::uintptr_t kGameThreadOnStart = 0x005b6160;    // DirectX::CGameThread::OnStart (ours)
constexpr std::uintptr_t kSetPriority = 0x0060e9d0;          // Win32::CThread::SetPriority (ours)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;    // Win32::CMessagedThread::PostThreadMessage (ours)
constexpr std::uintptr_t kDestroyThunk = 0x0046a050;         // CNetThreadBase::~CNetThreadBase (ours, below)

constexpr std::uint32_t kNetThreadPriority = 2;            // THREAD_PRIORITY_HIGHEST
constexpr std::uint32_t kMessageThreadStarted = 0x800;     // to the application's message thread
constexpr std::uint32_t kAppMessageThread = 0x0c;          // g_app's CMessagedThread part
constexpr std::uint32_t kHandlePart = 4;                   // the CWin32Handle part (the virtual base)

#pragma pack(push, 1)
struct NetThreadBase {
    std::uint32_t vtable;          // +0x00
    std::uint32_t handle_vtable;   // +0x04
    std::uint8_t unk08[0x44 - 0x08];
    std::uint32_t session;         // +0x44 the net session (CConsoleThread +0x9c)
    std::uint32_t to_net_queue;    // +0x48 logic -> net messages
    std::uint32_t from_net_queue;  // +0x4c net -> logic messages
    std::uint32_t game_counter;    // +0x50 CConsoleThread +0xb8
};
#pragma pack(pop)
static_assert(offsetof(NetThreadBase, session) == 0x44);
static_assert(offsetof(NetThreadBase, game_counter) == 0x50);


std::uintptr_t Address(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

void SetVtables(NetThreadBase* self) {
    self->vtable = vtables::kCNetThreadBase;
    self->handle_vtable = vtables::kCNetThreadBase_sub4;
}

NetThreadBase* FromHandlePart(std::uintptr_t part) {
    return reinterpret_cast<NetThreadBase*>(part - kHandlePart);
}

}  // namespace

// Purpose: Builds the common part of the in-game network threads.
NetThreadBase* __fastcall CNetThreadBase_Construct(NetThreadBase* self, void*) {
    S3RE_CALL(kGameThreadConstruct, DirectX_CGameThread_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
    SetVtables(self);
    return self;
}

// Purpose: Tears down the common part of the in-game network threads.
std::uint32_t __fastcall CNetThreadBase_Destroy(std::uintptr_t part, void*) {
    SetVtables(FromHandlePart(part));
    return S3RE_CALL(kGameThreadDestroy, DirectX_CGameThread_Destroy)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(part)), nullptr);
}

// Purpose: Destroys a network thread and frees it if asked to.
NetThreadBase* __fastcall CNetThreadBase_ScalarDeletingDestructor(std::uintptr_t part, void*, std::uint32_t flags) {
    S3RE_CALL(kDestroyThunk, CNetThreadBase_Destroy)(part, nullptr);
    NetThreadBase* self = FromHandlePart(part);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Hands a network thread the session and the message queues it
// connects (set when a game starts).
void __fastcall CNetThreadBase_SetConnections(NetThreadBase* self, void*, std::uint32_t session,
                                              std::uint32_t toNetQueue, std::uint32_t fromNetQueue,
                                              std::uint32_t gameCounter) {
    self->session = session;
    self->to_net_queue = toNetQueue;
    self->from_net_queue = fromNetQueue;
    self->game_counter = gameCounter;
}

// Purpose: The network thread's start-up: raises its priority and tells the
// application's message thread that it runs.
std::uint32_t __fastcall CNetThreadBase_OnStart(NetThreadBase* self, void*) {
    S3RE_CALL(kGameThreadOnStart, DirectX_CGameThread_OnStart)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(self))), nullptr);
    S3RE_CALL(kSetPriority, Win32_CThread_SetPriority)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(self))), nullptr, kNetThreadPriority);
    const std::uint32_t result = S3RE_CALL(kPostThreadMessage, Win32_CMessagedThread_PostThreadMessage)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(g_app.get()) + kAppMessageThread)), nullptr,
        kMessageThreadStarted, self->game_counter, 0);
    GameDebugLog(texts::kNetThreadInitDone);
    return result;
}

using ConstructFn = NetThreadBase*(__fastcall*)(NetThreadBase* self, void* edx);
using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t part, void* edx);
using DeletingFn = NetThreadBase*(__fastcall*)(std::uintptr_t part, void* edx, std::uint32_t flags);
using SetConnectionsFn = void(__fastcall*)(NetThreadBase* self, void* edx, std::uint32_t session,
                                           std::uint32_t toNetQueue, std::uint32_t fromNetQueue,
                                           std::uint32_t gameCounter);
using OnStartFn = std::uint32_t(__fastcall*)(NetThreadBase* self, void* edx);
S3RE_HOOK(0x0046a000, CNetThreadBase_Construct, ConstructFn, Original_CNetThreadBase_Construct,
          CNetThreadBase_Construct);
S3RE_HOOK(0x0046a050, CNetThreadBase_Destroy, DestroyFn, Original_CNetThreadBase_Destroy, CNetThreadBase_Destroy);
S3RE_HOOK(0x0046a020, CNetThreadBase_ScalarDeletingDestructor, DeletingFn,
          Original_CNetThreadBase_ScalarDeletingDestructor, CNetThreadBase_ScalarDeletingDestructor);
S3RE_HOOK(0x0046a070, CNetThreadBase_SetConnections, SetConnectionsFn, Original_CNetThreadBase_SetConnections,
          CNetThreadBase_SetConnections);
S3RE_HOOK(0x0046a090, CNetThreadBase_OnStart, OnStartFn, Original_CNetThreadBase_OnStart, CNetThreadBase_OnStart);

// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random buffer;
// the CGameThread members, SetPriority, PostThreadMessage, operator delete,
// DebugLog and the destructor (in the deleting destructor) are recording
// stubs; g_app points into the buffer for OnStart. Compared: EAX, the calls,
// the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::size_t kFakeApp = 0x3000;

NetThreadBase* Thread(std::uintptr_t base) {
    return reinterpret_cast<NetThreadBase*>(base + kThis);
}

void NoSetup(test::Rng&, std::uint8_t*) {}

struct Members {
    ConstructFn construct = &CNetThreadBase_Construct;
    DestroyFn destroy = &CNetThreadBase_Destroy;
    DeletingFn deleting = &CNetThreadBase_ScalarDeletingDestructor;
    SetConnectionsFn setConnections = &CNetThreadBase_SetConnections;
    OnStartFn onStart = &CNetThreadBase_OnStart;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    const Members original{Original_CNetThreadBase_Construct, Original_CNetThreadBase_Destroy,
                           Original_CNetThreadBase_ScalarDeletingDestructor, Original_CNetThreadBase_SetConnections,
                           Original_CNetThreadBase_OnStart};
    std::uint8_t* const savedApp = g_app.get();
    {
        kit::Stubs stubs;
        stubs.This<kGameThreadConstruct, 0>()
            .This<kGameThreadDestroy, 0>()
            .This<kGameThreadOnStart, 0>()
            .This<kSetPriority, 1>()
            .This<kPostThreadMessage, 3>()
            .Cdecl<msvc6::kOperatorDelete, 1>()
            .Cdecl<kDebugLog, 1>();
        kit::Compare(
            ctx, "Construct", cases, NoSetup,
            [&](std::uintptr_t base, test::Rng&) {
                return static_cast<std::uint32_t>(Address(original.construct(Thread(base), nullptr)));
            },
            [&](std::uintptr_t base, test::Rng&) {
                return static_cast<std::uint32_t>(Address(ours.construct(Thread(base), nullptr)));
            });
        kit::Compare(
            ctx, "Destroy", cases, NoSetup,
            [&](std::uintptr_t base, test::Rng&) { return original.destroy(base + kThis + kHandlePart, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return ours.destroy(base + kThis + kHandlePart, nullptr); });
        kit::Compare(
            ctx, "SetConnections", cases, NoSetup,
            [&](std::uintptr_t base, test::Rng& r) {
                original.setConnections(Thread(base), nullptr, r.Next32(), r.Next32(), r.Next32(), r.Next32());
                return 0u;
            },
            [&](std::uintptr_t base, test::Rng& r) {
                ours.setConnections(Thread(base), nullptr, r.Next32(), r.Next32(), r.Next32(), r.Next32());
                return 0u;
            });
        kit::Compare(
            ctx, "OnStart", cases, NoSetup,
            [&](std::uintptr_t base, test::Rng&) {
                g_app.get() = reinterpret_cast<std::uint8_t*>(base + kFakeApp);
                return original.onStart(Thread(base), nullptr);
            },
            [&](std::uintptr_t base, test::Rng&) {
                g_app.get() = reinterpret_cast<std::uint8_t*>(base + kFakeApp);
                return ours.onStart(Thread(base), nullptr);
            },
            0);  // EAX: the DebugLog stub's in the original (the game's DebugLog keeps EAX; the emulator compares it)
        g_app.get() = savedApp;
    }
    kit::Stubs stubs;
    stubs.This<kDestroyThunk, 0>().Cdecl<msvc6::kOperatorDelete, 1>();
    kit::Compare(
        ctx, "ScalarDeletingDestructor", cases, NoSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            return static_cast<std::uint32_t>(Address(original.deleting(base + kThis + kHandlePart, nullptr, r.Next32())));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return static_cast<std::uint32_t>(Address(ours.deleting(base + kThis + kHandlePart, nullptr, r.Next32())));
        });
}

// Wrong: the handle part's vtable not stored.
NetThreadBase* __fastcall WrongConstruct(NetThreadBase* self, void* edx) {
    const std::uint32_t handle = self->handle_vtable;
    CNetThreadBase_Construct(self, edx);
    self->handle_vtable = handle;
    return self;
}
// Wrong: the queues swapped.
void __fastcall WrongSetConnections(NetThreadBase* self, void* edx, std::uint32_t session, std::uint32_t toNetQueue,
                                    std::uint32_t fromNetQueue, std::uint32_t gameCounter) {
    CNetThreadBase_SetConnections(self, edx, session, fromNetQueue, toNetQueue, gameCounter);
}

}  // namespace

S3RE_TEST(NetThreadBase_MatchOriginal) {
    CompareAll(ctx, Members{}, 300);
}

S3RE_TEST(NetThreadBase_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.construct = &WrongConstruct;
        } else {
            wrong.setConnections = &WrongSetConnections;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

}  // namespace s3re::game
