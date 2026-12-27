// WinMain (0x0045a120)
//
// Called by the C runtime startup code at the entry point (0x00621bc6) as
// WinMain(GetModuleHandleA(NULL), NULL, <command line>, <show command>); the
// return value is passed to exit(). stdcall, ret 10h.
//
// What it does (s5; a passthrough before):
//   - GetSystemTime; from the year 2038 on: MessageBoxA(NULL, "The Settlers
//     III cannot be started after the year 2038 for technical reasons.",
//     "The Settlers III", MB_OK) and exit(-1).
//   - setlocale(LC_ALL, ".ACP") (the CRT's, 0x620001).
//   - The application object, a CConsoleThread, lives in WinMain's frame
//     (0x10c bytes at entry ESP - 0x10c, under the SYSTEMTIME at entry ESP
//     - 0x11c): CConsoleThread::CConsoleThread(instance, cmdLine, showCmd,
//     mostDerived 1) 0x4043d0, then Win32::CThread::Execute through the
//     virtual base 0x60f000 on its +0x10 part (the thread runs in WinMain's
//     own thread: OnStart, Main, OnExit), whose result is WinMain's.
//   - No destructor call for the whole object: the destructors of its
//     parts, inline, in this order: ~CWin32Waitable 0x60bfe0 on +0xc4,
//     +0x7c and +0x68 (the mutex and the two events), ~CGameAppDraw
//     0x5b59d0 on +0x4c, the virtual bases ~CObject 0x610330 on +0x104 (the
//     CMessageQueue) and ~CThread 0x60dff0 on +0xdc. No EH frame.
//
// Why ours is written in assembly: CConsoleThread's constructor reads 200
// bytes of leftover stack below its own frame as the game folder
// (console_thread_construct.cpp; in practice they start with a zero, so
// the folder is empty). What lies there was written by the calls WinMain
// made before (GetSystemTime, setlocale), so our WinMain keeps the
// original's frame and the stack pointer of every call exactly; a C++
// function's frame would move them. The in-process test compares the
// callees' ECX and stack pointers and those leftover bytes.
//
// The hook stays installed in every mode (S3RE_HOOK_ALWAYS): in test mode
// (s3re_launcher --test) the game is not started and the test suite runs
// instead (the number of failed tests becomes the exit code); in original
// mode the original WinMain runs.

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "log.h"
#include "system/clock.h"
#include "system/windowing.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/same_stack.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <clocale>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <cstring>
#include <vector>

namespace s3re::host {
// Our replacement called here (S3RE_CALL, game/call.h).
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host
#if S3RE_64BIT()
namespace s3re::msvc6 {
const char* __cdecl HostCrt_Setlocale(std::int32_t category, const char* locale);  // msvc6/host_crt_locale.cpp
}  // namespace s3re::msvc6
#endif

namespace s3re::game {

#if !S3RE_64BIT()
namespace {

// The addresses the assembly calls through (read from memory, so that every
// register at each call is the original's).
const std::uintptr_t kGetSystemTimeImport = g_importGetSystemTime.address();
const std::uintptr_t kMessageBoxAImport = g_importMessageBoxA.address();
const std::uintptr_t kExit = S3RE_CODE(0x0061f097, HostExit);                    // exit (CRT)
const std::uintptr_t kSetlocale = S3RE_CODE(0x00620001, HostCrt_Setlocale);               // setlocale (CRT)
const std::uintptr_t kConsoleThreadConstruct = S3RE_CODE(0x004043d0, CConsoleThread_Construct);  // CConsoleThread::CConsoleThread (verified)
const std::uintptr_t kExecuteThroughVbase = S3RE_CODE(0x0060f000, CThread_ExecuteVbase);     // Win32::CThread::Execute via the vbase (verified)
const std::uintptr_t kWaitableDestroy = S3RE_CODE(0x0060bfe0, Win32_CWin32Waitable_Destroy);         // Win32::CWin32Waitable::~CWin32Waitable (verified)
const std::uintptr_t kGameAppDrawDestroy = S3RE_CODE(0x005b59d0, DirectX_CGameAppDraw_Destructor);      // DirectX::CGameAppDraw::~CGameAppDraw (verified)
const std::uintptr_t kObjectDestroy = S3RE_CODE(0x00610330, Win32_CObject_Destroy);           // Win32::CObject::~CObject (verified)
const std::uintptr_t kThreadDestroy = S3RE_CODE(0x0060dff0, Win32_CThread_Destroy);           // Win32::CThread::~CThread (verified)
const std::uintptr_t kRefusalText = texts::kYear2038Refusal.address();
const std::uintptr_t kRefusalCaption = texts::kTheSettlers3.address();
const std::uintptr_t kLocaleName = texts::kLocaleAnsiCodePage.address();

}  // namespace
#endif  // S3RE_64BIT()

// Purpose: The program's main function: refuses to run from the year 2038
// on, sets the C locale to the ANSI code page, then builds the application
// object and runs it until the game is left; returns its exit code.
// Frame (as the original's): [esp] SYSTEMTIME, [esp+0x10] the
// CConsoleThread; after `push esi` everything is 4 further away.
// In 64 bits (no leftover stack to keep in place) it is the C++ this was
// compiled from; leaving the block destroys the application's parts in the
// order given above.
#if S3RE_64BIT()
int __stdcall S3_WinMain(void* instance, void* /*previous*/, char* commandLine, int showCommand) {
    constexpr std::uint16_t kLastYearPlusOne = 2038;
    CalendarTime now;
    UniversalTime(&now);
    if (now.year >= kLastYearPlusOne) {
        AskUser(nullptr, texts::kYear2038Refusal.c_str(), texts::kTheSettlers3.c_str(), kBoxOk);
        s3re::host::HostExit(-1);
    }
    constexpr std::int32_t kAllCategories = 0;  // the game's C runtime's LC_ALL (another number on other systems)
    msvc6::HostCrt_Setlocale(kAllCategories, texts::kLocaleAnsiCodePage.c_str());
    CConsoleThread application(instance, commandLine, static_cast<std::uint32_t>(showCommand));
    return static_cast<int>(application.Execute());
}
#else
__declspec(naked) int __stdcall S3_WinMain(void* /*instance*/, void* /*previous*/, char* /*commandLine*/,
                                        int /*showCommand*/) {
    __asm {
        sub esp, 0x11c
        lea eax, [esp]
        push eax                      // GetSystemTime(&now)
        mov eax, kGetSystemTimeImport
        call dword ptr [eax]
        cmp word ptr [esp], 2038      // now.year
        jb started
        push 0                        // MB_OK
        push kRefusalCaption
        push kRefusalText
        push 0                        // no owner window
        mov eax, kMessageBoxAImport
        call dword ptr [eax]
        push -1
        call dword ptr [kExit]        // exit(-1), never returns
    started:
        push esi
        push kLocaleName
        push 0                        // LC_ALL
        call dword ptr [kSetlocale]
        mov ecx, [esp + 0x138]        // showCommand
        mov edx, [esp + 0x134]        // commandLine
        mov eax, [esp + 0x12c]        // instance
        add esp, 8
        push 1                        // the most derived object
        push ecx
        push edx
        push eax
        lea ecx, [esp + 0x24]         // the application
        call dword ptr [kConsoleThreadConstruct]
        lea ecx, [esp + 0x24]         // its part at +0x10
        call dword ptr [kExecuteThroughVbase]
        lea ecx, [esp + 0xd8]         // +0xc4: the mutex
        mov esi, eax                  // the exit code
        call dword ptr [kWaitableDestroy]
        lea ecx, [esp + 0x90]         // +0x7c: an event
        call dword ptr [kWaitableDestroy]
        lea ecx, [esp + 0x7c]         // +0x68: the other event
        call dword ptr [kWaitableDestroy]
        lea ecx, [esp + 0x60]         // +0x4c: the CGameAppDraw part
        call dword ptr [kGameAppDrawDestroy]
        lea ecx, [esp + 0x118]        // +0x104: the CMessageQueue virtual base's CObject
        call dword ptr [kObjectDestroy]
        lea ecx, [esp + 0xf0]         // +0xdc: the CThread virtual base
        call dword ptr [kThreadDestroy]
        mov eax, esi
        pop esi
        add esp, 0x11c
        ret 16
    }
}
#endif  // S3RE_64BIT()

namespace {

using WinMainFn = int(__stdcall*)(void*, void*, char*, int);

int __stdcall Hooked_WinMain(void* instance, void* previous, char* commandLine, int showCommand);

S3RE_HOOK_ALWAYS(0x0045a120, WinMain, WinMainFn, Original_WinMain, Hooked_WinMain);

int __stdcall Hooked_WinMain(void* instance, void* previous, char* commandLine, int showCommand) {
    S3RE_LOG("WinMain(instance=%p, previous=%p, commandLine=\"%s\", showCommand=%d)", instance, previous,
             commandLine != nullptr ? commandLine : "(null)", showCommand);

#if !S3RE_64BIT()  // (the tests are 32-bit)
    if (s3re::test::IsTestMode()) {
        return s3re::test::RunAll();
    }
#endif

    const int result = hooks::OriginalMode() ? Original_WinMain(instance, previous, commandLine, showCommand)
                                             : S3_WinMain(instance, previous, commandLine, showCommand);
    S3RE_LOG("WinMain returned %d", result);
    return result;
}

}  // namespace

#if S3RE_WITH_TESTS
namespace {

// ---------------------------------------------------------------------------
// Tests (s5)
//
// The original (its trampoline) and ours run with every callee replaced:
// GetSystemTime and MessageBoxA through fakes in S3.EXE's import table,
// setlocale and exit (which ends the run with an SEH exception) and the
// thiscall callees through recording stubs (test::CalleeStubs; ECX is
// recorded as an absolute address, and both runs start at the same stack
// pointer, so equal frames give equal values). The constructor's stub is
// naked: it records its entry ESP, ECX and arguments, and copies the 200
// bytes below its frame that the real constructor reads as the game
// folder. The stack below the harness is painted with the case's pattern
// first. Compared: EAX, the call log (with those bytes) and whether exit
// was reached.

constexpr std::uint32_t kExitException = 0xE0057001u;  // our fake exit's SEH code
constexpr std::uint32_t kLeftoverBytes = 200;

struct WinMainScript {
    std::uint16_t year = 0;
    std::uint32_t executeResult = 0;
    std::vector<std::uint32_t> log;
};
WinMainScript* g_winMainScript = nullptr;

// The fakes log into a fixed array, not the vector: a heap pointer that a
// vector's growth leaves on the stack would differ between the two runs
// and land in the bytes the constructor copies.
std::uint32_t g_winMainLog[256];
std::size_t g_winMainLogCount = 0;

void Append(std::initializer_list<std::uint32_t> values) {
    for (std::uint32_t value : values) {
        if (g_winMainLogCount < std::size(g_winMainLog)) {
            g_winMainLog[g_winMainLogCount++] = value;
        }
    }
}

std::uint8_t g_constructLeftover[kLeftoverBytes];

void __stdcall FakeGetSystemTime(void* systemTime) {
    auto* now = static_cast<CalendarTime*>(systemTime);
    std::memset(now, 0, sizeof(*now));
    now->year = g_winMainScript->year;
    now->month = 12;
    now->day = 9;
    Append({1, g_winMainScript->year});
}

std::int32_t __stdcall FakeMessageBoxA(void* owner, const char* text, const char* caption, std::uint32_t type) {
    Append(
        {2, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(owner)),
         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(text)),
         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(caption)), type});
    return IDOK;
}

char* __cdecl FakeSetlocale(int category, const char* locale) {
    Append({3, static_cast<std::uint32_t>(category),
                                 static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(locale))});
    return const_cast<char*>(texts::kLocaleAnsiCodePage.c_str());
}

void __cdecl FakeExit(int code) {
    Append({4, static_cast<std::uint32_t>(code)});
    RaiseException(kExitException, 0, 0, nullptr);
}

void __stdcall RecordConstruct(const std::uint32_t* entryStack, std::uint32_t self) {
    Append({5, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(entryStack)), self,
                           entryStack[1], entryStack[2], entryStack[3], entryStack[4]});
    for (std::uint32_t i = 0; i < kLeftoverBytes; i += 4) {
        std::uint32_t word = 0;
        std::memcpy(&word, g_constructLeftover + i, 4);
        Append({word});
    }
}

// CConsoleThread::CConsoleThread's stand-in: first copies the bytes the
// real one reads (entry ESP - 0xd4, 200 bytes; as its own entry thunk).
__declspec(naked) void FakeConsoleThreadConstruct() {
    __asm {
        push esi
        push edi
        push ecx
        lea esi, [esp - 0xc8]  // the entry ESP (esp + 12 after 3 pushes) - 0xd4
        mov edi, offset g_constructLeftover
        mov ecx, 50            // 200 bytes
        cld
        rep movsd
        pop ecx
        pop edi
        pop esi
        lea eax, [esp]
        push ecx
        push eax
        call RecordConstruct
        ret 16
    }
}

__declspec(noinline) void PaintStack(std::uint32_t pattern) {
    volatile std::uint32_t area[2048];
    for (std::uint32_t i = 0; i < 2048; ++i) {
        area[i] = pattern + i * 0x9e3779b9u;
    }
}

struct WinMainRun {
    std::uint32_t eax = 0;
    bool exited = false;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    bool operator==(const WinMainRun& o) const {
        return eax == o.eax && exited == o.exited && log == o.log && calls == o.calls;
    }
};

struct WinMainCase {
    std::uint16_t year;
    std::uint32_t executeResult;
    std::uint32_t args[4];
    std::uint32_t pattern;
};

__declspec(noinline) bool InvokeWinMain(WinMainFn fn, const WinMainCase& c, std::uint32_t* eax) {
    PaintStack(c.pattern);
    __try {
        *eax = static_cast<std::uint32_t>(fn(reinterpret_cast<void*>(c.args[0]),
                                             reinterpret_cast<void*>(c.args[1]),
                                             reinterpret_cast<char*>(c.args[2]), static_cast<int>(c.args[3])));
        return false;
    } __except (GetExceptionCode() == kExitException ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
}

WinMainRun RunWinMain(WinMainFn fn, const WinMainCase& c) {
    WinMainScript script;
    script.year = c.year;
    script.executeResult = c.executeResult;
    g_winMainScript = &script;
    g_winMainLogCount = 0;
    WinMainRun run;
    {
        test::CalleeStubs stubs;
        stubs.Install<0, kExecuteThroughVbase>(
            [](CGameData*, std::uint32_t, const std::uint32_t*) { return g_winMainScript->executeResult; });
        stubs.Install<0, kWaitableDestroy>();
        stubs.Install<0, kGameAppDrawDestroy>();
        stubs.Install<0, kObjectDestroy>();
        stubs.Install<0, kThreadDestroy>();
        test::PatchJump(kConsoleThreadConstruct, reinterpret_cast<const void*>(&FakeConsoleThreadConstruct));
        test::PatchJump(kSetlocale, reinterpret_cast<const void*>(&FakeSetlocale));
        test::PatchJump(kExit, reinterpret_cast<const void*>(&FakeExit));
        GetSystemTimeImport getSystemTime = &FakeGetSystemTime;
        MessageBoxAImport messageBox = reinterpret_cast<MessageBoxAImport>(&FakeMessageBoxA);
        test::PatchBytes(kGetSystemTimeImport, &getSystemTime, 4);
        test::PatchBytes(kMessageBoxAImport, &messageBox, 4);
        run.exited = InvokeWinMain(fn, c, &run.eax);
        test::UnpatchBytes(kMessageBoxAImport);
        test::UnpatchBytes(kGetSystemTimeImport);
        test::UnpatchJump(kExit);
        test::UnpatchJump(kSetlocale);
        test::UnpatchJump(kConsoleThreadConstruct);
        run.calls = stubs.Take();
    }
    g_winMainScript = nullptr;
    run.log.assign(g_winMainLog, g_winMainLog + g_winMainLogCount);
    if (run.exited) {
        run.eax = 0;  // not returned
    }
    return run;
}

int CompareWinMain(test::Context& ctx, WinMainFn ours, int cases) {
    static constexpr std::uint16_t kYears[] = {1998, 2026, 2037, 2038, 2039, 2100, 65535};
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        WinMainCase c{};
        c.year = ctx.rng().Chance(1, 2) ? kYears[ctx.rng().Below(7)]
                                        : static_cast<std::uint16_t>(ctx.rng().Below(65536));
        c.executeResult = ctx.rng().Next32();
        for (std::uint32_t& arg : c.args) {
            arg = ctx.rng().Next32();
        }
        c.pattern = ctx.rng().Next32();
        const auto [expected, actual] = test::RunBothOnSameStack<WinMainFn>(
            Original_WinMain, ours, [&](WinMainFn fn) { return RunWinMain(fn, c); });
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__,
                     "  case %d (year %u): eax %08x / %08x, exit %d / %d, log %zu / %zu, calls %zu / %zu", i, c.year,
                     expected.eax, actual.eax, expected.exited, actual.exited, expected.log.size(), actual.log.size(),
                     expected.calls.size(), actual.calls.size());
            for (std::size_t k = 0; k < expected.log.size() && k < actual.log.size(); ++k) {
                if (expected.log[k] != actual.log[k]) {
                    ctx.Fail(__FILE__, __LINE__, "    log[%zu]: %08x / %08x", k, expected.log[k], actual.log[k]);
                }
            }
            ++failures;
        }
    }
    return failures;
}

// Wrong: a C++ frame between the caller and ours (moves every stack
// address) and another show command.
int __stdcall WrongWinMain(void* instance, void* previous, char* commandLine, int showCommand) {
    return S3_WinMain(instance, previous, commandLine, showCommand ^ 1);
}

// Wrong: refuses from 2037 on.
int __stdcall WrongYearWinMain(void* instance, void* previous, char* commandLine, int showCommand) {
    CalendarTime now{};
    reinterpret_cast<GetSystemTimeImport>(*reinterpret_cast<void* const*>(kGetSystemTimeImport))(&now);
    if (now.year == 2037) {
        S3RE_CALL(kExit, host::HostExit)(-1);
    }
    return S3_WinMain(instance, previous, commandLine, showCommand);
}

}  // namespace

S3RE_TEST(WinMain_MatchOriginal) {
    CompareWinMain(ctx, &S3_WinMain, 300);
}

S3RE_TEST(WinMain_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareWinMain(probe, &WrongWinMain, 50) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareWinMain(probe2, &WrongYearWinMain, 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
