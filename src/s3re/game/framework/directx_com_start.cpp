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
#include "test/callee_stub.h"
#include "test/difftest.h"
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
    void* const ole32 = g_importGetModuleHandleA.get()(texts::kOle32.c_str());
    if (ole32 == nullptr) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        const std::uint32_t error = g_importGetLastError.get()();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyKernelNotNull.c_str(), file, line, error, &location);
        });
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    const auto coInitializeEx =
        framework::ProcedureAs<CoInitializeExFn>(g_importGetProcAddress.get()(ole32, texts::kCoInitializeEx.c_str()));
    if (coInitializeEx != nullptr) {
        return static_cast<std::uint32_t>(coInitializeEx(nullptr, 0));
    }
    return static_cast<std::uint32_t>(g_importCoInitialize.get()(nullptr));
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

#if S3RE_WITH_TESTS
// --- Differential tests ----------------------------------------------------
// GetModuleHandleA, GetProcAddress, CoInitialize and GetLastError are fake
// imports (their IAT slots patched), CoInitializeEx the fake GetProcAddress
// hands out; ThrowWin32Error is a recording fake that returns (so the code
// after it runs, as in the original's layout); CThread::OnStart's thunk and
// CWindowedApp::OnStart are recording stubs. Each case scripts which calls
// fail and what they return. Compared: the call log, the stub calls, the
// object and EAX (AL for SetActive / IsActive, see the header).

namespace {

std::vector<std::uint32_t>* g_comLog = nullptr;
std::uint32_t g_comScript = 0;  // bit 0: module found, bit 1: CoInitializeEx found
std::uint32_t g_comResult = 0;

void LogCom(std::initializer_list<std::uint32_t> values) { g_comLog->insert(g_comLog->end(), values); }
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::int32_t __stdcall FakeCoInitializeEx(void* reserved, std::uint32_t flags) {
    LogCom({3, Word(reserved), flags});
    return static_cast<std::int32_t>(g_comResult);
}
void* __stdcall FakeGetModuleHandleA(const char* name) {
    LogCom({1, Word(name)});
    return (g_comScript & 1) != 0 ? reinterpret_cast<void*>(std::uintptr_t{0x5ec10000}) : nullptr;
}
void* __stdcall FakeGetProcAddress(void* module, const char* name) {
    LogCom({2, Word(module), Word(name)});
    return (g_comScript & 2) != 0 ? reinterpret_cast<void*>(&FakeCoInitializeEx) : nullptr;
}
std::int32_t __stdcall FakeCoInitialize(void* reserved) {
    LogCom({4, Word(reserved)});
    return static_cast<std::int32_t>(g_comResult ^ 0x1111);
}
std::uint32_t __stdcall FakeGetLastError() {
    LogCom({5});
    return g_comResult ^ 0x2222;
}
void __fastcall FakeThrowWin32Error(const char* expression, const char* file, std::uint32_t line,
                                    std::uint32_t error, const String* location) {
    LogCom({6, Word(expression), Word(file), line, error, location->len,
            location->ptr == nullptr ? 0u : static_cast<std::uint32_t>(std::strlen(location->ptr))});
}

struct ComRun {
    std::uint32_t eax = 0;
    std::uint8_t object[0x48] = {};
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
};

// The test runs every function on the bytes of g_comObject.
using ComStartFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using ComSetActiveFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t active);

struct ComFunctions {
    ComStartFn threadStart, appStart;
    ComSetActiveFn setActive;
    ComStartFn isActive;
};

std::uint8_t g_comObject[0x48];

ComRun RunCom(const ComFunctions& f, std::uint32_t op, const std::uint8_t* start, std::uint32_t arg) {
    ComRun run;
    std::memcpy(g_comObject, start, sizeof(g_comObject));
    g_comLog = &run.log;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        stubs.Install<0, kThreadOnStart>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7e51u; });
        stubs.Install<0, kWindowedAppOnStart>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7e52u; });
        test::PatchJump(kThrowWin32Error, reinterpret_cast<const void*>(&FakeThrowWin32Error));
        const void* fakes[4] = {reinterpret_cast<const void*>(&FakeGetModuleHandleA),
                                reinterpret_cast<const void*>(&FakeGetProcAddress),
                                reinterpret_cast<const void*>(&FakeCoInitialize),
                                reinterpret_cast<const void*>(&FakeGetLastError)};
        test::PatchBytes(g_importGetModuleHandleA.address(), &fakes[0], 4);
        test::PatchBytes(g_importGetProcAddress.address(), &fakes[1], 4);
        test::PatchBytes(g_importCoInitialize.address(), &fakes[2], 4);
        test::PatchBytes(g_importGetLastError.address(), &fakes[3], 4);
        void* const subobject = g_comObject + kWindowedAppOffset;  // the application's thread subobject
        switch (op) {
            case 0: run.eax = f.threadStart(g_comObject, nullptr); break;
            case 1: run.eax = f.appStart(subobject, nullptr); break;
            case 2: run.eax = f.setActive(g_comObject, nullptr, arg) & 0xFF; break;
            default: run.eax = f.isActive(g_comObject, nullptr) & 0xFF; break;
        }
        test::UnpatchBytes(g_importGetLastError.address());
        test::UnpatchBytes(g_importCoInitialize.address());
        test::UnpatchBytes(g_importGetProcAddress.address());
        test::UnpatchBytes(g_importGetModuleHandleA.address());
        test::UnpatchJump(kThrowWin32Error);
        run.calls = stubs.Take();
    }
    std::memcpy(run.object, g_comObject, sizeof(run.object));
    g_comLog = nullptr;
    return run;
}

int CompareCom(test::Context& ctx, const ComFunctions& candidate, int cases) {
    const ComFunctions original{static_cast<ComStartFn>(test::AnyFunction(Original_DirectX_CGameThread_OnStart)), test::AnyFunction(Original_DirectX_CApplication_OnStart),
                                test::AnyFunction(Original_DirectX_CApplication_SetActive), test::AnyFunction(Original_DirectX_CApplication_IsActive)};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::uint8_t start[sizeof(g_comObject)];
        rng.Fill(start, sizeof(start));
        const std::uint32_t op = rng.Below(4);
        const std::uint32_t arg = rng.Next32();
        g_comScript = rng.Chance(1, 4) ? rng.Below(2) * 2 : 1 | rng.Below(2) * 2;
        g_comResult = rng.Next32();
        const ComRun expected = RunCom(original, op, start, arg);
        const ComRun actual = RunCom(candidate, op, start, arg);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(std::memcmp(expected.object, actual.object, sizeof(expected.object)) == 0) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u script %u", i, op, g_comScript);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: CWindowedApp::OnStart gets the subobject itself.
std::uint32_t __fastcall WrongAppStart(void* self, void*) {
    S3RE_CALL(kWindowedAppOnStart, Win32_CWindowedApp_OnStart)(test::AnyPointer(self), nullptr);
    return InitializeCom(texts::kDxbaseFile.c_str(), kLineDxbase);
}

}  // namespace

S3RE_TEST(DirectXComStart_MatchOriginal) {
    CompareCom(ctx,
               {static_cast<ComStartFn>(test::AnyFunction(&DirectX_CGameThread_OnStart)), test::AnyFunction(&DirectX_CApplication_OnStart), test::AnyFunction(&DirectX_CApplication_SetActive),
                test::AnyFunction(&DirectX_CApplication_IsActive)},
               2000);
}

S3RE_TEST(DirectXComStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareCom(probe,
                           {static_cast<ComStartFn>(test::AnyFunction(&DirectX_CGameThread_OnStart)), &WrongAppStart, test::AnyFunction(&DirectX_CApplication_SetActive),
                            test::AnyFunction(&DirectX_CApplication_IsActive)},
                           400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
