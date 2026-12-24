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
// EAX = this. All of that is what a C++ compiler makes of these classes
// (thread_layout.h); below only their own parts are written out.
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
#include <new>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void ImportThunk_622a41();  // ../msvc6/import_thunks.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kHandleSet = 0x0060bf00;          // Win32::CWin32Handle::Set(handle, owned)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::int32_t kLineSecondApplication = 245;

using framework::CApplication;
using framework::CDirectXApplication;
using framework::CGameApp;
using framework::CGameAppDraw;
using framework::CMessagedThread;
using framework::CMessageQueue;
using framework::CThread;
using framework::CWin32Handle;
using framework::CWindowedApp;

}  // namespace

// ---------------------------------------------------------------------------
// The constructors
// ---------------------------------------------------------------------------

namespace framework {

CMessagedThread::CMessagedThread(std::uint32_t a, std::uint32_t b)
    : CThread(a, b, S3RE_ORIGINAL_VBTABLE(this, 0, kCMessagedThread)), CMessageQueue(nullptr), startedEvent(nullptr) {
    S3RE_PART_FUNCTION(MessagedThread_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCMessagedThread_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCMessagedThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCMessagedThread_queue);
}

CApplication::CApplication(void* programInstance)
    : CThread(0, 0, S3RE_ORIGINAL_VBTABLE(this, 4, kWin32CApplication)), instance(programInstance) {
    S3RE_PART_FUNCTION(Application_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCApplication);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCApplication_vbase);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCApplication_vbase4);
    if (g_app.get() != nullptr) {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kOnlyOneApplication.c_str(), texts::kClassesFile.c_str(), kLineSecondApplication);
        return;  // (not reached: the assertion throws)
    }
    g_app = this;
    Set(g_importGetCurrentThread.get()(), 0);
    threadId = g_importGetCurrentThreadId.get()();
}

// (Each class below: its two vbptrs are its CApplication's and its
// CMessagedThread's; what CMessagedThread passes to the virtual bases counts
// only when it is the whole object.)
CWindowedApp::CWindowedApp(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0,
              (S3RE_ORIGINAL_VBTABLE(this, 4, kCWindowedApp),
               S3RE_ORIGINAL_VBTABLE(static_cast<CMessagedThread*>(this), 0, kCWindowedApp_messaged))),
      CMessageQueue(nullptr),
      CApplication(programInstance),
      CMessagedThread(0, 0),
      commandLine(programCommandLine),
      showCommand(show) {
    S3RE_PART_FUNCTION(WindowedApp_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(this, kCWindowedApp);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCWindowedApp_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCWindowedApp_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCWindowedApp_queue);
}

CDirectXApplication::CDirectXApplication(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0,
              (S3RE_ORIGINAL_VBTABLE(this, 4, kDirectXCApplication),
               S3RE_ORIGINAL_VBTABLE(static_cast<CMessagedThread*>(this), 0, kDirectXCApplication_messaged))),
      CMessageQueue(nullptr),
      CWindowedApp(programInstance, programCommandLine, show),
      active(0) {
    S3RE_PART_FUNCTION(DirectXApplication_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(this, kDirectXCApplication);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kDirectXCApplication_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kDirectXCApplication_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kDirectXCApplication_queue);
}

CGameApp::CGameApp(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0,
              (S3RE_ORIGINAL_VBTABLE(this, 4, kCGameApp),
               S3RE_ORIGINAL_VBTABLE(static_cast<CMessagedThread*>(this), 0, kCGameApp_messaged))),
      CMessageQueue(nullptr),
      CDirectXApplication(programInstance, programCommandLine, show) {
    S3RE_PART_FUNCTION(GameApp_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(this, kCGameApp);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCGameApp_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCGameApp_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCGameApp_queue);
}

CGameAppDraw::CGameAppDraw(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CGameApp(programInstance, programCommandLine, show),
      mainWindow(nullptr),
      ownsWindow(1) {
    S3RE_PART_FUNCTION(GameAppDraw_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(this, kCGameAppDraw);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCGameAppDraw_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCGameAppDraw_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCGameAppDraw_queue);
}

// A complete CGameAppDraw. C++ has no such object, the class is abstract, and
// its compiled constructor ignores the hidden "most derived" argument; the
// original's also constructs the virtual bases (nobody in the game asks for it).
struct CGameAppDrawAlone final : CGameAppDraw {
    CGameAppDrawAlone(void* programInstance, const char* programCommandLine, std::uint32_t show)
        : CThread(0, 0,
                  (S3RE_ORIGINAL_VBTABLE(this, 4, kCGameAppDraw),
                   S3RE_ORIGINAL_VBTABLE(static_cast<CMessagedThread*>(this), 0, kCGameAppDraw_messaged))),
          CMessageQueue(nullptr),
          CGameAppDraw(programInstance, programCommandLine, show) {
        S3RE_ORIGINAL_VTABLE(this, kCGameAppDraw);
        S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCGameAppDraw_thread);
        S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCGameAppDraw_handle);
        S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCGameAppDraw_queue);
    }
    CWindow* CreateMainWindow(std::uint8_t*) override { return nullptr; }  // (pure in CGameAppDraw)
    CGameDrawThread* GetDrawThread() override { return nullptr; }          // (pure in CGameAppDraw)
};
static_assert(sizeof(CGameAppDrawAlone) == sizeof(CGameAppDraw));

}  // namespace framework

// The constructors under their second names (S3RE_PART_FUNCTION): with the
// hidden last argument, which C++ can't write.
extern "C" {
CMessagedThread* __fastcall MessagedThread_ConstructPart(CMessagedThread* self, S3RE_PART_EDX(void* edx) std::uint32_t a,
                                                         std::uint32_t b, std::uint32_t mostDerived) noexcept(false);
CApplication* __fastcall Application_ConstructPart(CApplication* self, S3RE_PART_EDX(void* edx) void* instance,
                                                   std::uint32_t mostDerived) noexcept(false);
CWindowedApp* __fastcall WindowedApp_ConstructPart(CWindowedApp* self, S3RE_PART_EDX(void* edx) void* instance,
                                                   const char* commandLine, std::uint32_t showCommand,
                                                   std::uint32_t mostDerived) noexcept(false);
CDirectXApplication* __fastcall DirectXApplication_ConstructPart(CDirectXApplication* self, S3RE_PART_EDX(void* edx) void* instance,
                                                                 const char* commandLine, std::uint32_t showCommand,
                                                                 std::uint32_t mostDerived) noexcept(false);
CGameApp* __fastcall GameApp_ConstructPart(CGameApp* self, S3RE_PART_EDX(void* edx) void* instance, const char* commandLine,
                                           std::uint32_t showCommand, std::uint32_t mostDerived) noexcept(false);
CGameAppDraw* __fastcall GameAppDraw_ConstructPart(CGameAppDraw* self, S3RE_PART_EDX(void* edx) void* instance,
                                                   const char* commandLine, std::uint32_t showCommand,
                                                   std::uint32_t mostDerived) noexcept(false);
}

CMessagedThread* __fastcall Win32_CMessagedThread_Construct(CMessagedThread* self, void* edx, std::uint32_t a,
                                                            std::uint32_t b, std::uint32_t mostDerived);
CApplication* __fastcall Win32_CApplication_Construct(CApplication* self, void* edx, void* instance,
                                                      std::uint32_t mostDerived);
CWindowedApp* __fastcall Win32_CWindowedApp_Construct(CWindowedApp* self, void* edx, void* instance,
                                                      const char* commandLine, std::uint32_t showCommand,
                                                      std::uint32_t mostDerived);
CDirectXApplication* __fastcall DirectX_CApplication_Construct(CDirectXApplication* self, void* edx, void* instance,
                                                               const char* commandLine, std::uint32_t showCommand,
                                                               std::uint32_t mostDerived);
CGameApp* __fastcall DirectX_CGameApp_Construct(CGameApp* self, void* edx, void* instance, const char* commandLine,
                                                std::uint32_t showCommand, std::uint32_t mostDerived);
CGameAppDraw* __fastcall DirectX_CGameAppDraw_Construct(CGameAppDraw* self, void* edx, void* instance,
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
CMessagedThread* __fastcall Win32_CMessagedThread_Construct(CMessagedThread* self, void* /*edx*/, std::uint32_t a,
                                                            std::uint32_t b, std::uint32_t mostDerived) {
    return MessagedThread_ConstructPart(self, S3RE_PART_EDX(nullptr) a, b, mostDerived);
}

// Purpose: constructor of the (one) application object: remembers it in
// the application pointer and makes the current thread its thread.
CApplication* __fastcall Win32_CApplication_Construct(CApplication* self, void* /*edx*/, void* instance,
                                                      std::uint32_t mostDerived) {
    return Application_ConstructPart(self, S3RE_PART_EDX(nullptr) instance, mostDerived);
}

// Purpose: constructor of a windowed application.
CWindowedApp* __fastcall Win32_CWindowedApp_Construct(CWindowedApp* self, void* /*edx*/, void* instance,
                                                      const char* commandLine, std::uint32_t showCommand,
                                                      std::uint32_t mostDerived) {
    return WindowedApp_ConstructPart(self, S3RE_PART_EDX(nullptr) instance, commandLine, showCommand, mostDerived);
}

// Purpose: constructor of the DirectX application (inactive at first).
CDirectXApplication* __fastcall DirectX_CApplication_Construct(CDirectXApplication* self, void* /*edx*/,
                                                               void* instance, const char* commandLine,
                                                               std::uint32_t showCommand, std::uint32_t mostDerived) {
    return DirectXApplication_ConstructPart(self, S3RE_PART_EDX(nullptr) instance, commandLine, showCommand, mostDerived);
}

// Purpose: constructor of the game application (an empty thread list).
CGameApp* __fastcall DirectX_CGameApp_Construct(CGameApp* self, void* /*edx*/, void* instance,
                                                const char* commandLine, std::uint32_t showCommand,
                                                std::uint32_t mostDerived) {
    return GameApp_ConstructPart(self, S3RE_PART_EDX(nullptr) instance, commandLine, showCommand, mostDerived);
}

// Purpose: constructor of the drawing game application (its main window
// not made yet, counted as its own).
CGameAppDraw* __fastcall DirectX_CGameAppDraw_Construct(CGameAppDraw* self, void* /*edx*/, void* instance,
                                                        const char* commandLine, std::uint32_t showCommand,
                                                        std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        return ::new (static_cast<void*>(self)) framework::CGameAppDrawAlone(instance, commandLine, showCommand);
    }
    return GameAppDraw_ConstructPart(self, S3RE_PART_EDX(nullptr) instance, commandLine, showCommand, mostDerived);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// One static arena (the same addresses for both runs) holds the object and,
// for a part of a larger object (mostDerived 0), the derived object's two
// virtual-base tables, which put the virtual bases somewhere behind the
// object's own part. The base classes' constructors run (the compiler's
// call them itself). Stubbed (recorded, ECX relative to the arena):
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
    // The vbptrs (CMessagedThread's at +0, else CApplication's at +4 and the
    // CMessagedThread part's at +0xc): both tables lead to the same bases.
    const std::uint32_t threadAt = 0x4c + 4 * rng.Below(8);  // from the object; the largest own part ends at +0x44
    const std::uint32_t queueAt = threadAt + 0x2c + 4 * rng.Below(8);
    const std::uint32_t vbptrs[2] = {op == 0 ? 0u : 4u, 0xcu};
    for (std::uint32_t k = 0; k < (op < 2 ? 1u : 2u); ++k) {
        const std::uint32_t table = kVbtableAt + 0x10 * k;
        put(kObjectAt + vbptrs[k], base + table);
        put(table, 0u - vbptrs[k]);
        put(table + 4, threadAt - vbptrs[k]);
        put(table + 8, queueAt - vbptrs[k]);
    }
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
            stubs.Install<2, kHandleSet>();
            stubs.Install<1, kThrowAssertmentFailed>();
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
    CGameApp* const r = DirectX_CGameApp_Construct(app, edx, reinterpret_cast<void*>(instance), reinterpret_cast<const char*>(b), c,
                                                   mostDerived);
    app->threads.exceptions = 0;  // wrong: the list's +4 not 0x7f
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
