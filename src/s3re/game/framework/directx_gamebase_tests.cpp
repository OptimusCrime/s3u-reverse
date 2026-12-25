// Differential tests of directx_gamebase.cpp: the game threads' requests and
// loop, the main window's handlers and GetApplication.
//
// Threads: a fake thread object (its vtable's Step / OnActivate and the
// event's wait slot log and, from the case's script, set request bits so
// that the loop ends); Enter / Leave of the section and CEvent::Set / Reset
// are recording stubs (Enter / Leave record the request flags at the call).
// Window handlers: DefWindowProcA, BeginPaint and EndPaint are fake imports
// (their IAT slots patched), g_app a fake object whose slot 3 logs.
// Compared: the logs, the object, EAX.

#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using GameThreadFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using GameThreadArgFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using WindowHandlerFn = std::uint32_t(__fastcall*)(void* self, void* edx, SystemWindow* window);
using WindowHandler4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, SystemWindow* window, std::uint32_t a,
                                                    std::uint32_t b, std::uint32_t c);
using GetApplicationFn = s3re::game::framework::CApplication*(__cdecl*)();

void __fastcall DirectX_CGameThread_RequestQuit(framework::CGameThread* self, void* edx);
std::uint32_t __fastcall DirectX_CGameThread_SetActive(framework::CGameThread* self, void* edx, std::uint32_t active);
void __fastcall DirectX_CGameThread_RequestStop(framework::CGameThread* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall DirectX_CGameThread_Main(framework::CGameThread* self, void* edx);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnClose(s3re::game::framework::CGameMainWindow* self, void* edx, SystemWindow* window);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnPaint(s3re::game::framework::CGameMainWindow* self, void* edx, SystemWindow* window);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnSetCursor(s3re::game::framework::CGameMainWindow* self, void* edx, SystemWindow* window,
                                                             std::uint32_t cursorWindow, std::uint32_t hitTest,
                                                             std::uint32_t message);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnSysCommand(s3re::game::framework::CGameMainWindow* self, void* edx, SystemWindow* window,
                                                              std::uint32_t command, std::uint32_t x, std::uint32_t y);
s3re::game::framework::CApplication* __cdecl DirectX_GetApplication();

extern decltype(&DirectX_CGameThread_RequestQuit) Original_DirectX_CGameThread_RequestQuit;
extern decltype(&DirectX_CGameThread_SetActive) Original_DirectX_CGameThread_SetActive;
extern decltype(&DirectX_CGameThread_RequestStop) Original_DirectX_CGameThread_RequestStop;
extern decltype(&DirectX_CGameThread_Main) Original_DirectX_CGameThread_Main;
extern decltype(&DirectX_CGameMainWindow_OnClose) Original_DirectX_CGameMainWindow_OnClose;
extern decltype(&DirectX_CGameMainWindow_OnPaint) Original_DirectX_CGameMainWindow_OnPaint;
extern decltype(&DirectX_CGameMainWindow_OnSetCursor) Original_DirectX_CGameMainWindow_OnSetCursor;
extern decltype(&DirectX_CGameMainWindow_OnSysCommand) Original_DirectX_CGameMainWindow_OnSysCommand;
extern GetApplicationFn Original_DirectX_GetApplication;

namespace {

constexpr std::uint32_t kThreadBytes = 0x40;
constexpr std::uint32_t kRequestsWord = 0x2c / 4;  // the request flags (GameThreadView::requests)

std::vector<std::uint32_t>* g_log = nullptr;
std::vector<std::uint32_t> g_script;  // per virtual call: the request bits it sets
std::size_t g_next = 0;
std::uint32_t* g_thread = nullptr;    // the thread object under test

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void SetRequest() {
    const std::uint32_t bits = g_next < g_script.size() ? g_script[g_next++] : 1;  // ends the loop at last
    g_thread[kRequestsWord] |= bits;
}

std::uint32_t __fastcall FakeStep(void* self, void*) {
    g_log->insert(g_log->end(), {9, Word(self) == Word(g_thread) ? 0u : 1u});
    SetRequest();
    return 0x5e9;
}
std::uint32_t __fastcall FakeOnActivate(void* self, void*, std::uint32_t active) {
    g_log->insert(g_log->end(), {10, Word(self) == Word(g_thread) ? 0u : 1u, active});
    SetRequest();
    return 0x5ea;
}
std::uint32_t __fastcall FakeWait(void* self, void*, std::uint32_t timeout, std::uint32_t flag) {
    g_log->insert(g_log->end(), {0x3a17, Word(self), timeout, flag});
    SetRequest();
    return 0x5eb;
}
std::uint32_t __fastcall FakeAppClose(void* self, void*) {
    g_log->insert(g_log->end(), {0xc105e, Word(self)});
    return 0x5ec;
}

void* g_threadVtable[11] = {};
void* g_eventVtable[1] = {reinterpret_cast<void*>(&FakeWait)};
void* g_appVtable[4] = {nullptr, nullptr, nullptr, reinterpret_cast<void*>(&FakeAppClose)};
struct FakeObject {
    void* const* vtable;
} g_event{g_eventVtable}, g_appObject{g_appVtable};

std::uint32_t __stdcall FakeDefWindowProc(void* window, std::uint32_t message, std::uintptr_t wParam,
                                          std::uintptr_t lParam) {
    g_log->insert(g_log->end(), {0xdef, Word(window), message, wParam, lParam});
    return 0xd0d0 + message;
}
std::uint32_t __stdcall FakeBeginPaint(void* window, void*) {
    g_log->insert(g_log->end(), {0xb9, Word(window)});
    return 0xbb;
}
std::uint32_t __stdcall FakeEndPaint(void* window, void*) {
    g_log->insert(g_log->end(), {0xe9, Word(window)});
    return 0xee;
}

struct Run {
    std::vector<std::uint32_t> log;
    std::uint32_t object[kThreadBytes / 4];
    std::uint32_t eax = 0;
};

struct Functions {
    GameThreadFn quit;
    GameThreadArgFn setActive, stop;
    GameThreadFn main;
    WindowHandlerFn close, paint;
    WindowHandler4Fn setCursor, sysCommand;
    GetApplicationFn application;
};

Functions Originals() {
    return {test::AnyFunction(Original_DirectX_CGameThread_RequestQuit), test::AnyFunction(Original_DirectX_CGameThread_SetActive),
            test::AnyFunction(Original_DirectX_CGameThread_RequestStop), test::AnyFunction(Original_DirectX_CGameThread_Main),
            test::AnyFunction(Original_DirectX_CGameMainWindow_OnClose), test::AnyFunction(Original_DirectX_CGameMainWindow_OnPaint),
            test::AnyFunction(Original_DirectX_CGameMainWindow_OnSetCursor), test::AnyFunction(Original_DirectX_CGameMainWindow_OnSysCommand),
            Original_DirectX_GetApplication};
}

Functions Ours() {
    return {test::AnyFunction(&DirectX_CGameThread_RequestQuit), test::AnyFunction(&DirectX_CGameThread_SetActive), test::AnyFunction(&DirectX_CGameThread_RequestStop),
            test::AnyFunction(&DirectX_CGameThread_Main), test::AnyFunction(&DirectX_CGameMainWindow_OnClose), test::AnyFunction(&DirectX_CGameMainWindow_OnPaint),
            test::AnyFunction(&DirectX_CGameMainWindow_OnSetCursor), test::AnyFunction(&DirectX_CGameMainWindow_OnSysCommand), &DirectX_GetApplication};
}

constexpr std::uint32_t kOps = 9;

// The original Main's loop jumps back to 0x5b63d4, inside the five bytes the
// hook overwrote, so its trampoline can't run it: the original prologue is
// put back for the call (push esi; push edi; mov esi, ecx; mov ecx,
// [esi+34h]) and the function called at its own address.
constexpr std::uintptr_t kMain = 0x005b63d0;
std::uint32_t RunOriginalMain(void* self) {
    static const std::uint8_t kPrologue[7] = {0x56, 0x57, 0x8b, 0xf1, 0x8b, 0x4e, 0x34};
    test::PatchBytes(kMain, kPrologue, 5);
    test::PatchBytes(kMain + 5, kPrologue + 5, 2);
    const std::uint32_t eax = reinterpret_cast<GameThreadFn>(kMain)(self, nullptr);
    test::UnpatchBytes(kMain + 5);
    test::UnpatchBytes(kMain);
    return eax;
}

Run RunOp(const Functions& f, std::uint32_t op, const std::uint32_t* start, const std::vector<std::uint32_t>& script,
          const std::uint32_t args[4]) {
    Run run;
    std::memcpy(run.object, start, sizeof(run.object));
    g_threadVtable[9] = reinterpret_cast<void*>(&FakeStep);
    g_threadVtable[10] = reinterpret_cast<void*>(&FakeOnActivate);
    run.object[0] = Word(g_threadVtable);
    run.object[0x34 / 4] = 0x5ec70000;  // the section (the stubs only record it)
    run.object[0x38 / 4] = Word(&g_event);
    g_log = &run.log;
    g_script = script;
    g_next = 0;
    g_thread = run.object;
    framework::CApplication* const savedApp = g_app.get();
    g_app.get() = test::AnyPointer(&g_appObject);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        auto record = [&run](std::uint32_t tag) {
            return [&run, tag](CGameData*, std::uint32_t self, const std::uint32_t*) {
                run.log.insert(run.log.end(), {tag, self, run.object[kRequestsWord], run.object[0x30 / 4]});
                return tag ^ 0x4000;
            };
        };
        stubs.Install<0, 0x0060d670>(record(1));  // CCriticalSection::Enter
        stubs.Install<0, 0x0060d680>(record(2));  // CCriticalSection::Leave
        stubs.Install<0, 0x0042cf80>(record(3));  // CEvent::Set
        stubs.Install<0, 0x00523110>(record(4));  // CEvent::Reset
        const void* fakes[3] = {reinterpret_cast<const void*>(&FakeDefWindowProc),
                                reinterpret_cast<const void*>(&FakeBeginPaint),
                                reinterpret_cast<const void*>(&FakeEndPaint)};
        test::PatchBytes(g_importDefWindowProcA.address(), &fakes[0], 4);
        test::PatchBytes(g_importBeginPaint.address(), &fakes[1], 4);
        test::PatchBytes(g_importEndPaint.address(), &fakes[2], 4);
        SystemWindow* const window = reinterpret_cast<SystemWindow*>(static_cast<std::uintptr_t>(args[3] | 1));
        switch (op) {
            case 0: run.eax = f.quit(run.object, nullptr); break;
            case 1: run.eax = f.setActive(run.object, nullptr, args[0]); break;
            case 2: run.eax = f.stop(run.object, nullptr, args[0]); break;
            case 3:
                if (f.main == reinterpret_cast<GameThreadFn>(Original_DirectX_CGameThread_Main)) {
                    run.eax = RunOriginalMain(run.object);
                } else {
                    run.eax = f.main(run.object, nullptr);
                }
                break;
            case 4: run.eax = f.close(nullptr, nullptr, window); break;
            case 5: run.eax = f.paint(nullptr, nullptr, window); break;
            case 6: run.eax = f.setCursor(nullptr, nullptr, window, args[0], args[1], args[2]); break;
            case 7: run.eax = f.sysCommand(nullptr, nullptr, window, args[0], args[1], args[2]); break;
            default: run.eax = Word(f.application()); break;
        }
        test::UnpatchBytes(g_importEndPaint.address());
        test::UnpatchBytes(g_importBeginPaint.address());
        test::UnpatchBytes(g_importDefWindowProcA.address());
    }
    g_app.get() = savedApp;
    run.object[0] = 0;
    g_log = nullptr;
    g_thread = nullptr;
    return run;
}

void Compare(test::Context& ctx, const Functions& candidate, int cases) {
    const Functions original = Originals();
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        std::uint32_t start[kThreadBytes / 4];
        rng.Fill(start, sizeof(start));
        static const std::uint32_t kStartRequests[] = {0, 0, 0, 1, 2, 4, 6};
        start[kRequestsWord] = (rng.Next32() & ~7u) | kStartRequests[rng.Below(7)];
        std::vector<std::uint32_t> script(rng.Below(8));
        static const std::uint32_t kBits[] = {0, 0, 0, 2, 4, 1};
        for (std::uint32_t& s : script) {
            s = kBits[rng.Below(6)];
        }
        std::uint32_t args[4];
        for (std::uint32_t& a : args) {
            a = rng.Next32();
        }
        if (rng.Chance(1, 3)) {
            args[0] = 0xf100 | rng.Below(16);  // SC_KEYMENU
        }
        const std::uint32_t op = rng.Below(kOps);
        const Run a = RunOp(original, op, start, script, args);
        const Run b = RunOp(candidate, op, start, script, args);
        bool same = S3RE_EXPECT(a.log == b.log);
        same = S3RE_EXPECT(std::memcmp(a.object, b.object, sizeof(a.object)) == 0) && same;
        same = S3RE_EXPECT(a.eax == b.eax) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u", n, op);
            break;
        }
    }
}

// Wrong: a stop request is not cleared.
std::uint32_t __fastcall WrongMain(void* self, void* edx) {
    const std::uint32_t eax = DirectX_CGameThread_Main(reinterpret_cast<framework::CGameThread*>(self), edx);
    static_cast<std::uint32_t*>(self)[kRequestsWord] |= 4;
    return eax;
}

}  // namespace

S3RE_TEST(DirectXGameBase_MatchOriginal) {
    Compare(ctx, Ours(), 5000);
}

S3RE_TEST(DirectXGameBase_ComparisonDetectsWrongImplementation) {
    Functions wrong = Ours();
    wrong.main = &WrongMain;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
