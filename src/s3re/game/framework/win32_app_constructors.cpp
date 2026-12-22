// Constructors of the application and messaged-thread classes
// (Win32\Classes.cpp, DirectX\Gamebase.cpp; RTTI names; framework-r11).
// Their virtual bases (Win32::CThread, Win32::CMessageQueue) are built by
// the most derived class only: with `mostDerived` (the hidden last
// argument) the constructor sets the virtual-base pointers, constructs the
// CThread part (CThread::CThread 0x60df70) and the CMessageQueue part
// (CMessageQueue::CMessageQueue 0x60d690, no window filter); then it calls
// its base's constructor with mostDerived 0, sets its own fields, and
// stores its vtables (the primary one, the CThread part's two, the
// CMessageQueue part's, at the offsets of the virtual-base table) and the
// vtordisps, as the destructors in win32_app_destructors.cpp do in reverse.
// EAX = this.
//
// Win32::CMessagedThread::CMessagedThread (0x0060f290): (a, b, mostDerived)
//   ret 0Ch: vbptr at +0 (0x65d7dc); CThread(+0xc)(a, b), CMessageQueue(+0x34);
//   always +4 (the started event) = 0; vtables 0x65d7b8 / 0x65d7ac /
//   0x65d79c, vtordisp entry - 0xc.
// Win32::CApplication::CApplication (0x0060ec50): (instance, mostDerived)
//   ret 8: vbptr at +4 (0x65d790), CThread(+0x10)(0, 0); +8 = instance; +0 =
//   0x65d78c, the CThread part's 0x65d764 / 0x65d758, vtordisp entry - 0xc.
//   A second application is an error: the assertion "Only one instance of
//   CApplication allowed" (Classes.cpp line 245, ThrowAssertmentFailed
//   0x6119b0). Otherwise the
//   application pointer 0x7e9168 = this, the CThread part's handle =
//   GetCurrentThread() (CWin32Handle::Set 0x60bf00, not owned) and its
//   thread id (+0x14 of the part) = GetCurrentThreadId() (0x622a41).
// Win32::CWindowedApp::CWindowedApp (0x0060f6b0): (instance, b, c,
//   mostDerived) ret 10h: vbptrs +4 (0x65d844) and +0xc (0x65d838),
//   CThread(+0x20), CMessageQueue(+0x4c); CApplication(instance, 0),
//   CMessagedThread(+0xc)(0, 0, 0); +0x14 = b, +0x18 = c; vtables 0x65d830 /
//   0x65d808 / 0x65d7fc / 0x65d7ec, vtordisps entry - 0x1c / entry - 0x48.
// DirectX::CApplication::CApplication (0x005b8c50): (instance, b, c,
//   mostDerived) ret 10h: vbptrs 0x65cc20 / 0x65cc14, CThread(+0x24),
//   CMessageQueue(+0x50); CWindowedApp(instance, b, c, 0); +0x1c (active) =
//   0; vtables 0x65cc08 / 0x65cbe0 / 0x65cbd4 / 0x65cbc4, vtordisps entry -
//   0x20 / entry - 0x4c.
// DirectX::CGameApp::CGameApp (0x005b52a0): (instance, b, c, mostDerived)
//   ret 10h: vbptrs 0x65c90c / 0x65c900, CThread(+0x40), CMessageQueue(+0x6c);
//   DirectX::CApplication(instance, b, c, 0); the thread bag at +0x20:
//   CObject() (0x610320), +0x28..+0x38 = 0, +0x24 = 0x65c8f4, +0x20 =
//   0x65c8ec, +0x24 = 0x65c8dc, +0x28 = 0x7f; vtables 0x65c8c0 / 0x65c898 /
//   0x65c88c / 0x65c87c, vtordisps entry - 0x3c / entry - 0x68.
// DirectX::CGameAppDraw::CGameAppDraw (0x005b58d0): (instance, b, c,
//   mostDerived) ret 10h: vbptrs 0x65c9b8 / 0x65c9ac, CThread(+0x48),
//   CMessageQueue(+0x74); CGameApp(instance, b, c, 0); +0x3c (main window) =
//   0, +0x40 (owns it) = 1; vtables 0x65c98c / 0x65c964 / 0x65c958 /
//   0x65c948, vtordisps entry - 0x44 / entry - 0x70.

#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/replacements.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void ImportThunk_622a41();  // ../msvc6/import_thunks.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void* /*edx*/);   // framework/win32_classes.cpp

namespace {

constexpr std::uintptr_t kThreadConstruct = 0x0060df70;   // Win32::CThread::CThread(a, b)
constexpr std::uintptr_t kQueueConstruct = 0x0060d690;    // Win32::CMessageQueue::CMessageQueue(window)
constexpr std::uintptr_t kObjectConstruct = 0x00610320;   // Win32::CObject::CObject
constexpr std::uintptr_t kApplicationConstruct = 0x0060ec50;
constexpr std::uintptr_t kMessagedThreadConstruct = 0x0060f290;
constexpr std::uintptr_t kWindowedAppConstruct = 0x0060f6b0;
constexpr std::uintptr_t kDirectXApplicationConstruct = 0x005b8c50;
constexpr std::uintptr_t kGameAppConstruct = 0x005b52a0;
constexpr std::uintptr_t kHandleSet = 0x0060bf00;          // Win32::CWin32Handle::Set(handle, owned)
constexpr std::uintptr_t kGetCurrentThreadId = 0x00622a41;  // jmp [GetCurrentThreadId]
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::int32_t kLineSecondApplication = 245;
constexpr std::uint32_t kListUnk04 = 0x7f;  // the bag list's +4 as the constructor leaves it


using framework::CApplication;
using framework::CDirectXApplication;
using framework::CGameApp;
using framework::CGameAppDraw;
using framework::CMessagedThread;
using framework::CWindowedApp;
using framework::VirtualBase;
using framework::Vtordisp;

// The virtual-base table at `address` (vbtables:: holds the addresses as
// numbers).
const std::int32_t* VbtableAt(std::uint32_t address) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(address));
}

// The most derived class's part: its two vbptrs (its CApplication's and its
// CMessagedThread's) and its two virtual bases.
template <typename Object>
void ConstructVirtualBases(Object* app, std::uint32_t vbtable, std::uint32_t messagedVbtable) {
    app->CApplication::vbtable = VbtableAt(vbtable);
    app->CMessagedThread::vbtable = VbtableAt(messagedVbtable);
    framework::ThreadPartOf(app)->Construct(0, 0);
    framework::QueuePartOf(app)->Construct(0);
}

// A class's vtables and the distances its vtordisps subtract.
struct ClassVtables {
    std::uint32_t primary, thread, handle, queue;
    std::int32_t threadDistance, queueDistance;
};

// The vtable and vtordisp stores (through the CApplication part's vbptr).
template <typename Object>
void StoreVtables(Object* app, const ClassVtables& shape) {
    const std::int32_t* const* const vbptr = &app->CApplication::vbtable;
    app->vtable = shape.primary;
    VirtualBase<framework::CThread>(vbptr, 1)->vtable = shape.thread;
    msvc6::StoreVtableWord(&VirtualBase<framework::CThread>(vbptr, 1)->handle, shape.handle);
    msvc6::StoreVtableWord(VirtualBase<framework::CMessageQueue>(vbptr, 2), shape.queue);
    Vtordisp(vbptr, 1) = (*vbptr)[1] - shape.threadDistance;
    Vtordisp(vbptr, 2) = (*vbptr)[2] - shape.queueDistance;
}

const ClassVtables kWindowedApp{vtables::kCWindowedApp, vtables::kCWindowedApp_thread, vtables::kCWindowedApp_handle,
                                vtables::kCWindowedApp_queue, 0x1c, 0x48};
const ClassVtables kDirectXApplication{vtables::kDirectXCApplication, vtables::kDirectXCApplication_thread,
                                       vtables::kDirectXCApplication_handle, vtables::kDirectXCApplication_queue,
                                       0x20, 0x4c};
const ClassVtables kGameApp{vtables::kCGameApp, vtables::kCGameApp_thread, vtables::kCGameApp_handle,
                            vtables::kCGameApp_queue, 0x3c, 0x68};
const ClassVtables kGameAppDraw{vtables::kCGameAppDraw, vtables::kCGameAppDraw_thread, vtables::kCGameAppDraw_handle,
                                vtables::kCGameAppDraw_queue, 0x44, 0x70};

}  // namespace

s3re::game::framework::CMessagedThread* __fastcall Win32_CMessagedThread_Construct(s3re::game::framework::CMessagedThread* self, void* edx, std::uint32_t a,
                                                            std::uint32_t b, std::uint32_t mostDerived);
s3re::game::framework::CApplication* __fastcall Win32_CApplication_Construct(s3re::game::framework::CApplication* self, void* edx, std::uint32_t instance,
                                                      std::uint32_t mostDerived);
s3re::game::framework::CWindowedApp* __fastcall Win32_CWindowedApp_Construct(s3re::game::framework::CWindowedApp* self, void* edx, std::uint32_t instance,
                                                      const char* commandLine, std::uint32_t showCommand,
                                                      std::uint32_t mostDerived);
s3re::game::framework::CDirectXApplication* __fastcall DirectX_CApplication_Construct(s3re::game::framework::CDirectXApplication* self, void* edx,
                                                               std::uint32_t instance, const char* commandLine,
                                                               std::uint32_t showCommand, std::uint32_t mostDerived);
s3re::game::framework::CGameApp* __fastcall DirectX_CGameApp_Construct(s3re::game::framework::CGameApp* self, void* edx, std::uint32_t instance,
                                                const char* commandLine, std::uint32_t showCommand,
                                                std::uint32_t mostDerived);
s3re::game::framework::CGameAppDraw* __fastcall DirectX_CGameAppDraw_Construct(s3re::game::framework::CGameAppDraw* self, void* edx, std::uint32_t instance,
                                                        const char* commandLine, std::uint32_t showCommand,
                                                        std::uint32_t mostDerived);

using MessagedThreadCtorFn = decltype(&Win32_CMessagedThread_Construct);
S3RE_HOOK(0x0060f290, Win32_CMessagedThread_Construct, MessagedThreadCtorFn, Original_Win32_CMessagedThread_Construct,
          Win32_CMessagedThread_Construct);
using ApplicationCtorFn = decltype(&Win32_CApplication_Construct);
S3RE_HOOK(0x0060ec50, Win32_CApplication_Construct, ApplicationCtorFn, Original_Win32_CApplication_Construct,
          Win32_CApplication_Construct);
S3RE_HOOK(0x0060f6b0, Win32_CWindowedApp_Construct, decltype(&Win32_CWindowedApp_Construct), Original_Win32_CWindowedApp_Construct,
          Win32_CWindowedApp_Construct);
S3RE_HOOK(0x005b8c50, DirectX_CApplication_Construct, decltype(&DirectX_CApplication_Construct), Original_DirectX_CApplication_Construct,
          DirectX_CApplication_Construct);
S3RE_HOOK(0x005b52a0, DirectX_CGameApp_Construct, decltype(&DirectX_CGameApp_Construct), Original_DirectX_CGameApp_Construct,
          DirectX_CGameApp_Construct);
S3RE_HOOK(0x005b58d0, DirectX_CGameAppDraw_Construct, decltype(&DirectX_CGameAppDraw_Construct), Original_DirectX_CGameAppDraw_Construct,
          DirectX_CGameAppDraw_Construct);

// Purpose: constructor of a thread with a message queue.
s3re::game::framework::CMessagedThread* __fastcall Win32_CMessagedThread_Construct(s3re::game::framework::CMessagedThread* self, void* /*edx*/, std::uint32_t a,
                                                            std::uint32_t b, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = VbtableAt(vbtables::kCMessagedThread);
        framework::ThreadPartOf(self)->Construct(a, b);
        framework::QueuePartOf(self)->Construct(0);
    }
    self->startedEvent = nullptr;
    const std::int32_t* const* const vbptr = &self->vbtable;
    VirtualBase<framework::CThread>(vbptr, 1)->vtable = vtables::kCMessagedThread_thread;
    msvc6::StoreVtableWord(&VirtualBase<framework::CThread>(vbptr, 1)->handle, vtables::kCMessagedThread_handle);
    msvc6::StoreVtableWord(VirtualBase<framework::CMessageQueue>(vbptr, 2), vtables::kCMessagedThread_queue);
    Vtordisp(vbptr, 1) = (*vbptr)[1] - 0xc;
    return self;
}

// Purpose: constructor of the (one) application object: remembers it in
// the application pointer and makes the current thread its thread.
s3re::game::framework::CApplication* __fastcall Win32_CApplication_Construct(s3re::game::framework::CApplication* self, void* /*edx*/, std::uint32_t instance,
                                                      std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbtable = VbtableAt(vbtables::kWin32CApplication);
        framework::ThreadPartOf(self)->Construct(0, 0);
    }
    self->instance = reinterpret_cast<void*>(static_cast<std::uintptr_t>(instance));
    const std::int32_t* const* const vbptr = &self->vbtable;
    self->vtable = vtables::kCApplication;
    VirtualBase<framework::CThread>(vbptr, 1)->vtable = vtables::kCApplication_vbase;
    msvc6::StoreVtableWord(&VirtualBase<framework::CThread>(vbptr, 1)->handle, vtables::kCApplication_vbase4);
    Vtordisp(vbptr, 1) = (*vbptr)[1] - 0xc;
    if (g_app.get() != nullptr) {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kOnlyOneApplication.c_str(), texts::kClassesFile.c_str(), kLineSecondApplication);
        return self;  // (not reached: the assertion throws)
    }
    g_app = self;

    void* const handle = g_importGetCurrentThread.get()();
    VirtualBase<framework::CThread>(vbptr, 1)->handle.Set(handle, 0);
    const std::uint32_t threadId =
        S3RE_CALL_AS(kGetCurrentThreadId, msvc6::ImportThunk_622a41, std::uint32_t(__stdcall*)())();
    VirtualBase<framework::CThread>(vbptr, 1)->threadId = threadId;
    return self;
}

// Purpose: constructor of a windowed application.
s3re::game::framework::CWindowedApp* __fastcall Win32_CWindowedApp_Construct(s3re::game::framework::CWindowedApp* self, void* /*edx*/, std::uint32_t instance,
                                                      const char* commandLine, std::uint32_t showCommand,
                                                      std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        ConstructVirtualBases(self, vbtables::kCWindowedApp, vbtables::kCWindowedApp_messaged);
    }
    S3RE_CALL(kApplicationConstruct, Win32_CApplication_Construct)(self, nullptr, instance, 0);
    // (the CMessagedThread base at +0xc, converted without a null check as the original does)
    CMessagedThread& messaged = *self;
    messaged.Construct(0, 0, 0);
    self->commandLine = commandLine;
    self->showCommand = showCommand;
    StoreVtables(self, kWindowedApp);
    return self;
}

// Purpose: constructor of the DirectX application (inactive at first).
s3re::game::framework::CDirectXApplication* __fastcall DirectX_CApplication_Construct(s3re::game::framework::CDirectXApplication* self, void* /*edx*/,
                                                               std::uint32_t instance, const char* commandLine,
                                                               std::uint32_t showCommand, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        ConstructVirtualBases(self, vbtables::kDirectXCApplication, vbtables::kDirectXCApplication_messaged);
    }
    S3RE_CALL(kWindowedAppConstruct, Win32_CWindowedApp_Construct)(self, nullptr, instance, commandLine, showCommand,
                                                                   0);
    self->active = 0;
    StoreVtables(self, kDirectXApplication);
    return self;
}

// Purpose: constructor of the game application (an empty thread list).
s3re::game::framework::CGameApp* __fastcall DirectX_CGameApp_Construct(s3re::game::framework::CGameApp* self, void* /*edx*/, std::uint32_t instance,
                                                const char* commandLine, std::uint32_t showCommand,
                                                std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        ConstructVirtualBases(self, vbtables::kCGameApp, vbtables::kCGameApp_messaged);
    }
    S3RE_CALL(kDirectXApplicationConstruct, DirectX_CApplication_Construct)(self, nullptr, instance, commandLine,
                                                                            showCommand, 0);
    framework::CWaitableBag* const bag = &self->threads;
    bag->Construct();
    framework::PtrSList& list = bag->waitables;
    list.unk04 = 0;
    list.last = nullptr;
    list.count = 0;
    list.allocator = nullptr;
    list.deallocator = nullptr;
    list.vtable = vtables::kGameThreadBagList;
    msvc6::StoreVtableWord(bag, vtables::kGameThreadBag);
    list.vtable = vtables::kGameThreadPtrSList;
    list.unk04 = kListUnk04;
    StoreVtables(self, kGameApp);
    return self;
}

// Purpose: constructor of the drawing game application (its main window
// not made yet, counted as its own).
s3re::game::framework::CGameAppDraw* __fastcall DirectX_CGameAppDraw_Construct(s3re::game::framework::CGameAppDraw* self, void* /*edx*/, std::uint32_t instance,
                                                        const char* commandLine, std::uint32_t showCommand,
                                                        std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        ConstructVirtualBases(self, vbtables::kCGameAppDraw, vbtables::kCGameAppDraw_messaged);
    }
    S3RE_CALL(kGameAppConstruct, DirectX_CGameApp_Construct)(self, nullptr, instance, commandLine, showCommand, 0);
    self->mainWindow = nullptr;
    self->ownsWindow = 1;
    StoreVtables(self, kGameAppDraw);
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// One static arena (the same addresses for both runs) holds the object,
// two virtual-base tables (entries near the real ones). Stubbed (recorded,
// ECX relative to the arena): the CThread / CMessageQueue / CObject
// constructors, the base constructors other than the one under test,
// ThrowAssertmentFailed and CWin32Handle::Set; GetCurrentThread and
// GetCurrentThreadId run (the test's own thread). g_app is set to null or
// to a value per case and restored. Compared: EAX, the calls, the arena
// and g_app.

namespace {

constexpr std::size_t kArenaBytes = 0x200;
alignas(16) std::uint8_t g_arena[kArenaBytes];
constexpr std::uint32_t kObjectAt = 0x40;
constexpr std::uint32_t kVbtableAt = 0x10;

using MessagedFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                      std::uint32_t mostDerived);
using ApplicationFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t instance, std::uint32_t mostDerived);
using AppCtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t instance, std::uint32_t b, std::uint32_t c,
                                     std::uint32_t mostDerived);

struct Functions {
    MessagedFn messaged;
    ApplicationFn application;
    AppCtorFn windowed, directx, game, draw;
};

Functions Originals() {
    return {test::AnyFunction(Original_Win32_CMessagedThread_Construct),
            test::AnyFunction(Original_Win32_CApplication_Construct),
            test::AnyFunction(Original_Win32_CWindowedApp_Construct),
            test::AnyFunction(Original_DirectX_CApplication_Construct),
            test::AnyFunction(Original_DirectX_CGameApp_Construct),
            test::AnyFunction(Original_DirectX_CGameAppDraw_Construct)};
}

Functions Ours() {
    return {test::AnyFunction(&Win32_CMessagedThread_Construct), test::AnyFunction(&Win32_CApplication_Construct),
            test::AnyFunction(&Win32_CWindowedApp_Construct),    test::AnyFunction(&DirectX_CApplication_Construct),
            test::AnyFunction(&DirectX_CGameApp_Construct),      test::AnyFunction(&DirectX_CGameAppDraw_Construct)};
}

struct Outcome {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::uint8_t arena[kArenaBytes];
    framework::CApplication* app = nullptr;
};

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    test::Rng& rng = ctx.rng();
    const std::uint32_t op = rng.Below(6);
    alignas(4) std::uint8_t input[kArenaBytes];
    rng.Fill(input, sizeof(input));
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena));
    auto put = [&](std::uint32_t at, std::uint32_t value) { std::memcpy(input + at, &value, 4); };
    // The vbptr the stores read (+0 for CMessagedThread, +4 otherwise).
    put(op == 0 ? kObjectAt : kObjectAt + 4, base + kVbtableAt);
    put(kVbtableAt, 0xFFFFFFFCu);
    put(kVbtableAt + 4, 0x3c + 4 * rng.Below(8));
    put(kVbtableAt + 8, 0x68 + 4 * rng.Below(8));
    const std::uint32_t a = rng.Next32(), b = rng.Next32(), c = rng.Next32();
    const std::uint32_t mostDerived = rng.Chance(1, 3) ? 0 : (rng.Chance(1, 2) ? 1 : rng.Next32());
    framework::CApplication* const appBefore =
        test::AnyPointer(static_cast<std::uintptr_t>(rng.Chance(1, 4) ? rng.Next32() | 1 : 0));
    framework::CApplication* const savedApp = g_app.get();
    Outcome out[2];
    for (int run = 0; run < 2; ++run) {
        const Functions f = run == 0 ? Originals() : ours;
        std::memcpy(g_arena, input, kArenaBytes);
        g_app = appBefore;
        {
            test::CalleeStubs stubs;
            stubs.SetWorld(reinterpret_cast<CGameData*>(g_arena));
            stubs.Install<2, kThreadConstruct>();
            stubs.Install<1, kQueueConstruct>();
            stubs.Install<0, kObjectConstruct>();
            stubs.Install<2, kHandleSet>();
            stubs.Install<1, kThrowAssertmentFailed>();
            if (op != 1) {
                stubs.Install<2, kApplicationConstruct>();
            }
            if (op != 0) {
                stubs.Install<3, kMessagedThreadConstruct>();
            }
            if (op != 2) {
                stubs.Install<4, kWindowedAppConstruct>();
            }
            if (op != 3) {
                stubs.Install<4, kDirectXApplicationConstruct>();
            }
            if (op != 4) {
                stubs.Install<4, kGameAppConstruct>();
            }
            void* const object = g_arena + kObjectAt;
            void* r = nullptr;
            switch (op) {
                case 0: r = f.messaged(object, nullptr, a, b, mostDerived); break;
                case 1: r = f.application(object, nullptr, a, mostDerived); break;
                case 2: r = f.windowed(object, nullptr, a, b, c, mostDerived); break;
                case 3: r = f.directx(object, nullptr, a, b, c, mostDerived); break;
                case 4: r = f.game(object, nullptr, a, b, c, mostDerived); break;
                default: r = f.draw(object, nullptr, a, b, c, mostDerived); break;
            }
            out[run].eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(r) - base);
            out[run].calls = stubs.Take();
        }
        out[run].app = g_app.get();
        std::memcpy(out[run].arena, g_arena, kArenaBytes);
    }
    g_app = savedApp;
    bool same = S3RE_EXPECT_EQ(out[0].eax, out[1].eax);
    same &= S3RE_EXPECT(out[0].calls == out[1].calls);
    same &= S3RE_EXPECT_MEM_EQ(out[0].arena, out[1].arena, kArenaBytes);
    same &= S3RE_EXPECT(out[0].app == out[1].app);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u, mostDerived 0x%x", index, op, mostDerived);
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

void* __fastcall WrongGameApp(void* self, void* edx, std::uint32_t instance, std::uint32_t b, std::uint32_t c,
                              std::uint32_t mostDerived) {
    auto* const app = static_cast<CGameApp*>(self);
    CGameApp* const r = DirectX_CGameApp_Construct(app, edx, instance, reinterpret_cast<const char*>(b), c, mostDerived);
    app->threads.waitables.unk04 = 0;  // wrong: the list's +4 not 0x7f
    return r;
}

}  // namespace

S3RE_TEST(Win32AppConstructors_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(Win32AppConstructors_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Functions wrong = Ours();
    wrong.game = &WrongGameApp;
    Compare(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
