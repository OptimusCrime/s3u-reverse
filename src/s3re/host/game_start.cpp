// The start and the end of the program as S3.EXE's C runtime does them, our
// way (host mode, host/host_mode.h).
//
// The startup of S3.EXE's C runtime (WinMainCRTStartup 0x621bc6), for
// reference: GetVersion into _osver/_winver/_winmajor/_winminor; _heap_init
// 0x628496; _mtinit 0x6228d3 (TLS); _ioinit 0x6232b1; GetCommandLineA into
// _acmdln 0x7eaaa4; the environment block 0x7e93d4; _setargv, _setenvp;
// _cinit 0x61f06a (_FPinit through the pointer at 0x7a5778, then _initterm
// 0x61f170 over the C initializers 0x695974..0x695988 and the C++
// initializers 0x692000..0x695970); GetStartupInfoA; _wincmdln 0x629c3a
// (the command line after the program name); WinMain 0x45a120 with
// GetModuleHandleA(NULL); exit 0x61f097. doexit 0x61f0b9 runs the _onexit
// table (0x7eaac4 begin, 0x7eaac0 end) backwards, then _initterm over the
// pre-terminators 0x69598c..0x695994 and the terminators
// 0x695998..0x6959a0, then ExitProcess.

#include "host/host_mode.h"

#include "game/debug_log.h"
#include "game/call.h"
#include "game/globals.h"
#include "log.h"
#include "msvc6/host_crt.h"
#include "msvc6/static_stubs.h"
#include "tooling/simulate.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <vector>

#ifdef _WIN64
namespace s3re::host {

std::uintptr_t CodeTarget(std::uintptr_t address) {
    std::size_t count = 0;
    const CodeAddress* const targets = CodeTargets(&count);
    const CodeAddress* const end = targets + count;
    const CodeAddress* const found = std::lower_bound(
        targets, end, address, [](const CodeAddress& target, std::uintptr_t a) { return target.original < a; });
    return found != end && found->original == address ? *found->ours : 0;
}

}  // namespace s3re::host
#endif

namespace {

using InitFn = void(__cdecl*)();
using WinMainFn = int(__stdcall*)(HINSTANCE, HINSTANCE, LPSTR, int);
using s3re::game::g_crtCInitializers;
using s3re::game::g_crtFpInit;
using s3re::game::g_crtPreTerminators;
using s3re::game::g_crtTerminators;
using s3re::host::Provided;

S3RE_CODE_CONSTANT std::uintptr_t kWinMain = S3RE_CODE(0x0045a120, Hooked_WinMain);

// One run of _initterm 0x61f170 over a table: calls each non-null entry
// the host provides.
struct InitTermRun {
    const char* what;
    unsigned called = 0;
    unsigned skipped = 0;

    void Call(std::uintptr_t address) {
        if (address == 0) {
            return;
        }
        if (!Provided(address)) {
            S3RE_LOG("host: %s: skipped 0x%08x (S3.EXE's C runtime, not provided)", what,
                     static_cast<unsigned>(address));
            ++skipped;
            return;
        }
        reinterpret_cast<InitFn>(address)();
        ++called;
    }
    ~InitTermRun() { S3RE_LOG("host: %s: %u called, %u skipped", what, called, skipped); }
};

template <std::size_t N>
void InitTerm(InitFn (&table)[N], const char* what) {
    InitTermRun run{what};
    for (InitFn entry : table) {
        run.Call(reinterpret_cast<std::uintptr_t>(entry));
    }
}

// The C++ initializers __xc_a..__xc_z as our functions in the table's order
// (msvc6/static_init_table.cpp, generated; standalone stage 3 step 2): the
// direct-call build runs them without the table in S3.EXE's data.
InitTermRun* g_cppInitializers = nullptr;

void RunCppInitializer(std::uintptr_t function) {
    g_cppInitializers->Call(function);
}

void RunCppInitializers() {
    InitTermRun run{"C++ initializers"};
    g_cppInitializers = &run;
    s3re::msvc6::ForEachCppInitializer(&RunCppInitializer);
    g_cppInitializers = nullptr;
}

std::mutex g_onexitLock;
std::vector<std::uintptr_t> g_onexit;
bool g_exiting = false;

}  // namespace

// Outside the anonymous namespace: msvc6/crt_support.cpp calls it (S3RE_CALL).
namespace s3re::msvc6 {

// _onexit 0x61e794: appends to the table doexit runs backwards; returns
// the function, or null when the table can't grow.
std::uintptr_t __cdecl HostOnexit(std::uintptr_t function) {
    std::lock_guard<std::mutex> lock(g_onexitLock);
    g_onexit.push_back(function);
    return function;
}

}  // namespace s3re::msvc6

// Outside the anonymous namespace: game code calls it (S3RE_CALL, game/call.h).
namespace s3re::host {

// exit 0x61f097 (doexit(code, 0, 0)): the _onexit table backwards, the
// pre-terminators and terminators, then ExitProcess.
void __cdecl HostExit(int code) {
    {
        std::lock_guard<std::mutex> lock(g_onexitLock);
        if (g_exiting) {
            ExitProcess(code);
        }
        g_exiting = true;
    }
    S3RE_LOG("host: exit(%d): %u onexit functions", code, static_cast<unsigned>(g_onexit.size()));
    for (auto it = g_onexit.rbegin(); it != g_onexit.rend(); ++it) {
#ifdef S3RE_DIRECT_CALLS
        // An empty exit function, folded with the debug log by the original's linker: called
        // like this, the log would take whatever is there for its text.
        if (reinterpret_cast<InitFn>(*it) == reinterpret_cast<InitFn>(&s3re::game::Hooked_DebugLog)) {
            continue;
        }
#endif
        reinterpret_cast<InitFn>(*it)();
    }
    InitTerm(g_crtPreTerminators.get(), "pre-terminators");
    InitTerm(g_crtTerminators.get(), "terminators");
    ExitProcess(code);
}

}  // namespace s3re::host

namespace {

using s3re::msvc6::HostOnexit;

// __exit 0x61f0a8 (doexit(code, 1, 0)): no _onexit table and no
// pre-terminators, only the terminators, then ExitProcess.
[[noreturn]] void __cdecl HostQuickExit(int code) {
    S3RE_LOG("host: _exit(%d)", code);
    InitTerm(g_crtTerminators.get(), "terminators");
    ExitProcess(code);
}

// The bare `ret` at 0x61e6e2 (no inventory row: it sits right after
// AtexitReg_61e6d6, which registers it with atexit as the destructor of a
// function-local static of the C runtime); exit calls it.
void __cdecl HostEmptyDestructor() {}

S3RE_HOST_CRT(0x0061e794, _onexit, HostOnexit);
S3RE_HOST_CRT(0x0061e6e2, EmptyDestructor_61e6e2, HostEmptyDestructor);
S3RE_HOST_CRT(0x0061f097, exit, s3re::host::HostExit);
S3RE_HOST_CRT(0x0061f0a8, __exit, HostQuickExit);

// _wincmdln 0x629c3a: the command line after the program name.
char* CommandLineAfterProgram() {
    char* p = GetCommandLineA();
    if (*p == '"') {
        ++p;
        while (*p != '\0' && *p != '"') {
            p = CharNextA(p);  // the original steps over double-byte characters (_ismbblead)
        }
        if (*p == '"') {
            ++p;
        }
    } else {
        while (static_cast<unsigned char>(*p) > ' ') {
            ++p;
        }
    }
    while (*p != '\0' && static_cast<unsigned char>(*p) <= ' ') {
        ++p;
    }
    return p;
}

}  // namespace

namespace s3re::msvc6::host_crt {

void QuickExit(std::int32_t code) {
    HostQuickExit(code);
}

}  // namespace s3re::msvc6::host_crt

extern "C" int __cdecl HostRun() {
    const auto fpInit = reinterpret_cast<std::uintptr_t>(g_crtFpInit.get());
    if (fpInit != 0) {
        if (Provided(fpInit)) {
            g_crtFpInit.get()();
        } else {
            S3RE_LOG("host: _FPinit 0x%08x skipped (S3.EXE's C runtime, not provided)",
                     static_cast<unsigned>(fpInit));
        }
    }
    InitTerm(g_crtCInitializers.get(), "C initializers");
    RunCppInitializers();

#ifdef S3RE_PORTABLE
    const int show = SW_SHOWDEFAULT;
#else
    STARTUPINFOA startup{};
    GetStartupInfoA(&startup);
    const int show = (startup.dwFlags & STARTF_USESHOWWINDOW) != 0 ? startup.wShowWindow : SW_SHOWDEFAULT;
#endif
    char* commandLine = CommandLineAfterProgram();
    if (s3re::tooling::SimulationOnly()) {
        return s3re::tooling::RunSimulation(s3re::game::g_importGetModuleHandleA.get()(nullptr), commandLine);
    }
    S3RE_LOG("host: WinMain('%s', %d)", commandLine, show);
    const int code = reinterpret_cast<WinMainFn>(kWinMain)(
        reinterpret_cast<HINSTANCE>(s3re::game::g_importGetModuleHandleA.get()(nullptr)), nullptr, commandLine, show);
    s3re::host::HostExit(code);
    return code;
}
