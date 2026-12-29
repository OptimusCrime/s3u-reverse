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
#include "system/threads.h"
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
    Set(ThisThread(), 0);
    threadId = ThisThreadNumber();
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
S3RE_CONSTRUCT_PART(CMessagedThread, MessagedThread_ConstructPart, std::uint32_t a, std::uint32_t b,
                    std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(CApplication, Application_ConstructPart, void* instance, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(CWindowedApp, WindowedApp_ConstructPart, void* instance, const char* commandLine,
                    std::uint32_t showCommand, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(CDirectXApplication, DirectXApplication_ConstructPart, void* instance, const char* commandLine,
                    std::uint32_t showCommand, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(CGameApp, GameApp_ConstructPart, void* instance, const char* commandLine,
                    std::uint32_t showCommand, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(CGameAppDraw, GameAppDraw_ConstructPart, void* instance, const char* commandLine,
                    std::uint32_t showCommand, std::uint32_t mostDerived);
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

}  // namespace s3re::game
