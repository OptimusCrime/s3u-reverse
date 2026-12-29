// The OnStart members of DirectX::CGameThread and DirectX::CApplication
// (COM initialization of each thread) and CApplication's active flag
// (DirectX\Gamebase.cpp, DirectX\Dxbase.cpp).
//
// DirectX::CGameThread::OnStart (0x005b6160, thread vtable slot 4): the
//   base Win32::CThread::OnStart (its jmp thunk 0x60e5d0 with ECX = this;
//   _set_se_translator), then InitializeCom with Gamebase.cpp line 369,
//   then ++iCoInitOpen (+0x40; ~CGameThread checks it). EAX = the new count.
// DirectX::CApplication::OnStart (0x005b8d40, slot 4 of the thread base
//   subobject, reached through the vtordisp thunk 0x5b90a0; ECX points 4
//   bytes into the application's Win32::CWindowedApp): CWindowedApp::OnStart
//   0x60f880 with ECX - 4, then InitializeCom with Dxbase.cpp line 75.
//   EAX = CoInitializeEx's / CoInitialize's HRESULT.
// InitializeCom (inline in both): VERIFY(hKernel != NULL) on
//   GetModuleHandleA("ole32"): on failure Win32::ThrowWin32Error 0x610de0
//   ("hKernel != NULL", file, line, GetLastError(), empty location, built
//   through two temporaries as in Win32::CEvent::Reset); the code after it
//   (as if the throw returned) destroys the location and goes on with the
//   null module. Then CoInitializeEx(0, 0) if GetProcAddress(module,
//   "CoInitializeEx") finds it, else CoInitialize(0).
// DirectX::CApplication::SetActive (0x005b8c30, primary vtable slot 2):
//   (bool) ret 4: byte +0x1c = the argument's low byte; AL = it, EAX's
//   upper bytes are the caller's (CGameApp::SetActive returns them to
//   OnActivateApp and the window procedure: WM_ACTIVATEAPP's result,
//   which Windows ignores); ours are 0.
// DirectX::CApplication::IsActive (0x005b8c40): AL = byte +0x1c; upper
//   bytes the caller's. Every caller uses AL only (test/cmp al, or push eax
//   into CGameThread::SetActive, which keeps the low byte); ours are 0.

#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_60e5d0();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);            // framework/win32_throwers.cpp
void __fastcall Win32_CWindowedApp_OnStart(framework::ThreadOverrideThis<framework::CWindowedApp>* self,
                                           void* /*edx*/);  // framework/win32_app_start.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kThreadOnStart = 0x0060e5d0;       // Win32::CThread::OnStart (jmp thunk)
constexpr std::uintptr_t kWindowedAppOnStart = 0x0060f880;  // Win32::CWindowedApp::OnStart
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uint32_t kLineGamebase = 369;  // DirectX\Gamebase.cpp
constexpr std::uint32_t kLineDxbase = 75;     // DirectX\Dxbase.cpp
constexpr std::uint32_t kWindowedAppOffset = 4;  // CApplication::OnStart's ECX minus the CWindowedApp

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);
using CoInitializeExFn = std::int32_t(__stdcall*)(void* reserved, std::uint32_t flags);

// VERIFY(hKernel != NULL), then CoInitializeEx or, without it, CoInitialize.
std::uint32_t InitializeCom(const char* file, std::uint32_t line) {
    void* const ole32 = LoadedLibrary(texts::kOle32.c_str());
    if (ole32 == nullptr) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        const std::uint32_t error = LastSystemError();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyKernelNotNull.c_str(), file, line, error, &location);
        });
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    const auto coInitializeEx =
        framework::ProcedureAs<CoInitializeExFn>(FunctionInLibrary(ole32, texts::kCoInitializeEx.c_str()));
    if (coInitializeEx != nullptr) {
        return static_cast<std::uint32_t>(coInitializeEx(nullptr, 0));
    }
    return static_cast<std::uint32_t>(StartComponents(nullptr));
}

}  // namespace

void __fastcall Win32_CThread_OnStart(framework::CThread* self, void* edx);  // framework/win32_app_start.cpp
void __fastcall DirectX_CGameThread_OnStart(framework::CGameThread* self, void* edx);
void __fastcall DirectX_CApplication_OnStart(framework::ThreadOverrideThis<framework::CDirectXApplication>* self, void* edx);
std::uint32_t __fastcall DirectX_CApplication_SetActive(s3re::game::framework::CDirectXApplication* self, void* edx, std::uint32_t active);
std::uint32_t __fastcall DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self, void* edx);

S3RE_HOOK(0x005b6160, DirectX_CGameThread_OnStart,decltype(&DirectX_CGameThread_OnStart), Original_DirectX_CGameThread_OnStart,
          DirectX_CGameThread_OnStart);

// Purpose: start-up of every game thread (logic, draw, network): the base
// thread's start-up, then COM for this thread (counted, so that the
// destructor can check it was undone).
void __fastcall DirectX_CGameThread_OnStart(framework::CGameThread* self, void* /*edx*/) {
    self->CGameThread::OnStart();
}

void framework::CGameThread::OnStart() {
    S3RE_CALL(kThreadOnStart, Win32_CThread_OnStart)(this, nullptr);
    InitializeCom(texts::kGamebaseFile.c_str(), kLineGamebase);
    ++com_count;
}

S3RE_HOOK(0x005b8d40, DirectX_CApplication_OnStart, decltype(&DirectX_CApplication_OnStart), Original_DirectX_CApplication_OnStart,
          DirectX_CApplication_OnStart);

// Purpose: start-up of the application's (main) thread: the windowed
// application's start-up (message queue), then COM for this thread.
void __fastcall DirectX_CApplication_OnStart(framework::ThreadOverrideThis<framework::CDirectXApplication>* self, void* /*edx*/) {
    S3RE_CALL(kWindowedAppOnStart, Win32_CWindowedApp_OnStart)(
        framework::ThreadOverridePlace<framework::CWindowedApp>(framework::ObjectFromThread(self)), nullptr);
    InitializeCom(texts::kDxbaseFile.c_str(), kLineDxbase);
}

void framework::CDirectXApplication::OnStart() { DirectX_CApplication_OnStart(ThreadOverridePlace(this), nullptr); }

using AppSetActiveFn = decltype(&DirectX_CApplication_SetActive);
S3RE_HOOK(0x005b8c30, DirectX_CApplication_SetActive, AppSetActiveFn, Original_DirectX_CApplication_SetActive,
          DirectX_CApplication_SetActive);

// Purpose: remembers whether the application window is active (the DirectX
// wrappers stop drawing and playing sound while it isn't).
std::uint32_t __fastcall DirectX_CApplication_SetActive(s3re::game::framework::CDirectXApplication* self, void* /*edx*/, std::uint32_t active) {
    const auto flag = static_cast<std::uint8_t>(active);
    self->active = flag;
    return flag;
}

std::uint32_t framework::CDirectXApplication::SetActive(std::uint32_t nowActive) {
    return DirectX_CApplication_SetActive(this, nullptr, nowActive);
}

using IsActiveFn = decltype(&DirectX_CApplication_IsActive);
S3RE_HOOK(0x005b8c40, DirectX_CApplication_IsActive, IsActiveFn, Original_DirectX_CApplication_IsActive,
          DirectX_CApplication_IsActive);

// Purpose: whether the application window is active (see SetActive).
std::uint32_t __fastcall DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self, void* /*edx*/) {
    return self->active;
}

}  // namespace s3re::game
