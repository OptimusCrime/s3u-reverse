// Small members of the framework's application, window and waitable
// classes (Win32\Classes.cpp, Win32\Synchronize.cpp, DirectX\Gamebase.cpp;
// RTTI names). All thiscall unless said otherwise.
//
// Window constructors, each the base's constructor and then its own vtable;
// EAX = this:
//   Win32::CWindow::CWindow (0x0060fe50): CWindowBase 0x60f960, 0x65d85c.
//   Win32::CMainWindow::CMainWindow (0x006100a0): CWindow, 0x65d870.
//   DirectX::CDirectXMainWindow (0x005b8fc0): CMainWindow, 0x65cc30.
//   DirectX::CGameMainWindow (0x005b5cf0): CDirectXMainWindow, 0x65c9c8,
//     and the game's main window pointer 0x7e8be8 = this.
// Win32::CSemaphore::CSemaphore (0x0060c770) / CMutex::CMutex (0x0060c9e0):
//   CWin32Waitable(0, 0) 0x60bf50, then the vtables (0x65d6ac / +4 0x65d6a0;
//   0x65d6c8 / +4 0x65d6bc). EAX = this.
// Win32::CWin32Waitable::IsSame (0x0060c500): (other) ret 4: EAX = this ==
//   other.
// Win32::GetTimeout (0x0060df50) / DirectX::GetTimeout (0x005b8c10):
//   __fastcall (ECX = kind): the framework's / the DirectX layer's wait
//   time of a kind from a table of {normal, -debug} pairs (0x7a42b4: 5000 /
//   INFINITE, 30000 / INFINITE; 0x79e6f0: 25000 / INFINITE, 1000 / 1000),
//   the second column with the -debug switch (0x7e916c). Kinds past the two
//   entries read the data behind the tables (callers pass 0 and 1).
// Win32::CApplication::~CApplication (0x0060ed50, this = the object + 0x14):
//   the object's vtable 0x65d78c (this-0x14), the virtual base's two vtables
//   0x65d764 / 0x65d758 (through the vbptr this-0x10, displacement re-read
//   for each store) and its vtordisp (displacement - 0xc, just before it);
//   then the application pointer 0x7e9168 = 0. EAX = the displacement.
// Win32::CMessageQueue::OnIdle (0x0060d720), Win32::CApplication::Start
//   (0x0060ed90), Win32::CWindowedApp::Start (0x0060f860): only an assert
//   (Win32::ThrowAssertmentFailed 0x6119b0): "A nearly pure virtual
//   function" (synchronize.ipp line 550) / "Applications are created by
//   running them. This one is running. So what?" (Classes.cpp lines 274,
//   432).

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(s3re::game::framework::CWin32Waitable* self, void* /*edx*/, void* handle,
                                           std::uint32_t b);  // framework/win32_classes.cpp

namespace {

constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (ours)

constexpr std::uint32_t kLineMessageQueueOnIdle = 550;  // Win32\synchronize.ipp
constexpr std::uint32_t kLineApplicationStart = 274;    // Win32\Classes.cpp
constexpr std::uint32_t kLineWindowedAppStart = 432;

// The timeout tables: kind k's {normal, debug} pair at table + 8k.
std::uint32_t Timeout(const std::uint32_t (&table)[2][2], std::uint32_t kind) {
    const std::uint32_t column = g_debugSwitch != 0 ? 1 : 0;
    return table[kind][column];  // (the original reads past the table for kinds > 1)
}

void Assert(const GameText& expression, const GameText& file, std::uint32_t line) {
    S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(expression, file,
                                                                                static_cast<std::int32_t>(line));
}

}  // namespace

using IsSameFn = std::uint32_t(__fastcall*)(framework::CWin32Waitable* self, void* edx, void* other);
using TimeoutFn = std::uint32_t(__fastcall*)(std::uint32_t kind);
using DisplacementFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using VoidMemberFn = void(__fastcall*)(void* self, void* edx);

s3re::game::framework::CWindow* __fastcall Win32_CWindow_Construct(s3re::game::framework::CWindow* self, void* edx);
s3re::game::framework::CMainWindow* __fastcall Win32_CMainWindow_Construct(s3re::game::framework::CMainWindow* self, void* edx);
s3re::game::framework::CDirectXMainWindow* __fastcall DirectX_CDirectXMainWindow_Construct(s3re::game::framework::CDirectXMainWindow* self, void* edx);
s3re::game::framework::CGameMainWindow* __fastcall DirectX_CGameMainWindow_Construct(s3re::game::framework::CGameMainWindow* self, void* edx);
s3re::game::framework::CSemaphore* __fastcall Win32_CSemaphore_Construct(s3re::game::framework::CSemaphore* self, void* edx);
s3re::game::framework::CMutex* __fastcall Win32_CMutex_Construct(s3re::game::framework::CMutex* self, void* edx);
std::uint32_t __fastcall Win32_CWin32Waitable_IsSame(framework::CWin32Waitable* self, void* edx, void* other);
std::uint32_t __fastcall Win32_GetTimeout(std::uint32_t kind);
std::uint32_t __fastcall DirectX_GetTimeout(std::uint32_t kind);
void __fastcall Win32_CApplication_Destroy(s3re::game::framework::ThreadThis<s3re::game::framework::CApplication>* self, void* edx);
void __fastcall Win32_CMessageQueue_OnIdle(framework::CMessageQueue* self, void* edx);
void __fastcall Win32_CApplication_Start(framework::CApplication* self, void* edx);
void __fastcall Win32_CWindowedApp_Start(framework::CWindowedApp* self, void* edx);

S3RE_HOOK(0x0060fe50, Win32_CWindow_Construct, decltype(&Win32_CWindow_Construct), Original_Win32_CWindow_Construct, Win32_CWindow_Construct);
S3RE_HOOK(0x006100a0, Win32_CMainWindow_Construct, decltype(&Win32_CMainWindow_Construct), Original_Win32_CMainWindow_Construct,
          Win32_CMainWindow_Construct);
S3RE_HOOK(0x005b8fc0, DirectX_CDirectXMainWindow_Construct, decltype(&DirectX_CDirectXMainWindow_Construct), Original_DirectX_CDirectXMainWindow_Construct,
          DirectX_CDirectXMainWindow_Construct);
S3RE_HOOK(0x005b5cf0, DirectX_CGameMainWindow_Construct, decltype(&DirectX_CGameMainWindow_Construct), Original_DirectX_CGameMainWindow_Construct,
          DirectX_CGameMainWindow_Construct);
S3RE_HOOK(0x0060c770, Win32_CSemaphore_Construct, decltype(&Win32_CSemaphore_Construct), Original_Win32_CSemaphore_Construct,
          Win32_CSemaphore_Construct);
S3RE_HOOK(0x0060c9e0, Win32_CMutex_Construct, decltype(&Win32_CMutex_Construct), Original_Win32_CMutex_Construct, Win32_CMutex_Construct);
S3RE_HOOK(0x0060c500, Win32_CWin32Waitable_IsSame, decltype(&Win32_CWin32Waitable_IsSame), Original_Win32_CWin32Waitable_IsSame,
          Win32_CWin32Waitable_IsSame);
S3RE_HOOK(0x0060df50, Win32_GetTimeout, decltype(&Win32_GetTimeout), Original_Win32_GetTimeout, Win32_GetTimeout);
S3RE_HOOK(0x005b8c10, DirectX_GetTimeout, decltype(&DirectX_GetTimeout), Original_DirectX_GetTimeout, DirectX_GetTimeout);
S3RE_HOOK(0x0060ed50, Win32_CApplication_Destroy, decltype(&Win32_CApplication_Destroy), Original_Win32_CApplication_Destroy,
          Win32_CApplication_Destroy);
S3RE_HOOK(0x0060d720, Win32_CMessageQueue_OnIdle, decltype(&Win32_CMessageQueue_OnIdle), Original_Win32_CMessageQueue_OnIdle,
          Win32_CMessageQueue_OnIdle);
S3RE_HOOK(0x0060ed90, Win32_CApplication_Start, decltype(&Win32_CApplication_Start), Original_Win32_CApplication_Start,
          Win32_CApplication_Start);
S3RE_HOOK(0x0060f860, Win32_CWindowedApp_Start, decltype(&Win32_CWindowedApp_Start), Original_Win32_CWindowedApp_Start,
          Win32_CWindowedApp_Start);

// Purpose: Constructor of a framework window (no window handle yet).
s3re::game::framework::CWindow* __fastcall Win32_CWindow_Construct(s3re::game::framework::CWindow* self, void* /*edx*/) {
    return ::new (self) framework::CWindow();
}

framework::CWindow::CWindow() { S3RE_ORIGINAL_VTABLE(this, kCWindow); }

// Purpose: Constructor of the framework's main window class.
s3re::game::framework::CMainWindow* __fastcall Win32_CMainWindow_Construct(s3re::game::framework::CMainWindow* self, void* /*edx*/) {
    return ::new (self) framework::CMainWindow();
}

framework::CMainWindow::CMainWindow() { S3RE_ORIGINAL_VTABLE(this, kCMainWindow); }

// Purpose: Constructor of the DirectX layer's main window class.
s3re::game::framework::CDirectXMainWindow* __fastcall DirectX_CDirectXMainWindow_Construct(s3re::game::framework::CDirectXMainWindow* self, void* /*edx*/) {
    return ::new (self) framework::CDirectXMainWindow();
}

framework::CDirectXMainWindow::CDirectXMainWindow() { S3RE_ORIGINAL_VTABLE(this, kCDirectXMainWindow); }

// Purpose: Constructor of the game's main window; remembers it globally.
s3re::game::framework::CGameMainWindow* __fastcall DirectX_CGameMainWindow_Construct(s3re::game::framework::CGameMainWindow* self, void* /*edx*/) {
    return ::new (self) framework::CGameMainWindow();
}

framework::CGameMainWindow::CGameMainWindow() {
    S3RE_ORIGINAL_VTABLE(this, kCGameMainWindow);
    g_gameMainWindow = this;
}

// Purpose: Constructor of a semaphore wrapper (no Windows object yet).
s3re::game::framework::CSemaphore* __fastcall Win32_CSemaphore_Construct(s3re::game::framework::CSemaphore* waitable, void* /*edx*/) {
    return ::new (waitable) framework::CSemaphore();
}

framework::CSemaphore::CSemaphore() : CWin32Waitable(nullptr, 0) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCSemaphore);
    S3RE_ORIGINAL_VTABLE(handlePart, kCSemaphore_sub4);
}

// Purpose: Constructor of a mutex wrapper (no Windows object yet).
s3re::game::framework::CMutex* __fastcall Win32_CMutex_Construct(s3re::game::framework::CMutex* waitable, void* /*edx*/) {
    return ::new (waitable) framework::CMutex();
}

framework::CMutex::CMutex() : CWin32Waitable(nullptr, 0) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCMutex);
    S3RE_ORIGINAL_VTABLE(handlePart, kCMutex_sub4);
}

// Purpose: Whether two waitable objects are the same object (used when
// waiting for one of several).
std::uint32_t __fastcall Win32_CWin32Waitable_IsSame(framework::CWin32Waitable* self, void* /*edx*/, void* other) {
    return self == other ? 1 : 0;
}

// Purpose: The framework's wait times (ms) for its thread waits.
std::uint32_t __fastcall Win32_GetTimeout(std::uint32_t kind) {
    return Timeout(g_win32Timeouts.get(), kind);
}

// Purpose: The DirectX layer's wait times (ms) for its thread waits.
std::uint32_t __fastcall DirectX_GetTimeout(std::uint32_t kind) {
    return Timeout(g_directXTimeouts.get(), kind);
}

// ~CApplication under its second name (S3RE_PART_FUNCTION): it gets the
// CThread, the hooked function its CWin32Handle part.
S3RE_DESTROY_PART(framework::CThread, Application_DestroyPart);

// Purpose: Destructor of the framework's application object: restores the
// base vtables and forgets the global application pointer.
void __fastcall Win32_CApplication_Destroy(s3re::game::framework::ThreadThis<s3re::game::framework::CApplication>* self,
                                           void* /*edx*/) {
    Application_DestroyPart(framework::ObjectOfHandle<framework::CThread>(self));
}

framework::CApplication::~CApplication() noexcept(false) {
    S3RE_PART_FUNCTION(Application_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kCApplication);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCApplication_vbase);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCApplication_vbase4);
    g_app = nullptr;
}

// Purpose: A message queue's idle handler that derived classes must
// replace (asserts).
void __fastcall Win32_CMessageQueue_OnIdle(framework::CMessageQueue* /*self*/, void* /*edx*/) {
    Assert(texts::kNearlyPureVirtual, texts::kSynchronizeFile, kLineMessageQueueOnIdle);
}

// Purpose: Asserts: an application starts by running it, not by Start.
void __fastcall Win32_CApplication_Start(framework::CApplication* self, void* /*edx*/) {
    self->CApplication::Start();
}

void framework::CApplication::Start() {
    Assert(texts::kApplicationsAreRun, texts::kClassesFile, kLineApplicationStart);
}

// Purpose: Asserts (the windowed application's copy of the above).
void __fastcall Win32_CWindowedApp_Start(framework::CWindowedApp* self, void* /*edx*/) {
    self->CWindowedApp::Start();
}

void framework::CWindowedApp::Start() {
    Assert(texts::kApplicationsAreRun, texts::kClassesFile, kLineWindowedAppStart);
}

}  // namespace s3re::game
