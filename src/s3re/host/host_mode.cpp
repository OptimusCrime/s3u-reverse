// Host mode (host_mode.h): the code section filled with `int 3` and jumps
// to our code, and the C runtime's startup and exit our way.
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
//
// The host keeps none of the original C runtime's state: its heap, TLS
// data, I/O and locale tables are never set up, and every C runtime
// function the game reaches has a host version (S3RE_HOST_CRT) on top of
// today's C runtime.

#include "host/host_mode.h"

#include "game/globals.h"
#include "msvc6/host_crt.h"
#include "log.h"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>

namespace s3re::host {
namespace {

constexpr std::uintptr_t kCodeStart = 0x00401000;
constexpr std::uintptr_t kCodeEnd = 0x00655000;  // raw-ok: end of .text (VirtualSize 0x2537f6 rounded up)
constexpr std::size_t kJumpSize = 5;
constexpr std::uint8_t kJumpRel32Opcode = 0xE9;
constexpr std::uint8_t kBreakpointOpcode = 0xCC;

struct Crt {
    const char* name;
    std::uintptr_t address;
    void* function;
};

std::vector<Crt>& CrtRegistry() {
    static std::vector<Crt> functions;
    return functions;
}

// Starts that keep their `int 3` (too close to the next start for a jump),
// sorted by address, and where they go.
std::vector<Jump> g_dispatch;

bool InCode(std::uintptr_t address) {
    return address >= kCodeStart && address < kCodeEnd;
}

LONG CALLBACK OnBreakpoint(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != EXCEPTION_BREAKPOINT) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto address = reinterpret_cast<std::uintptr_t>(record->ExceptionAddress);
    if (!InCode(address)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto it = std::lower_bound(g_dispatch.begin(), g_dispatch.end(), address,
                                     [](const Jump& jump, std::uintptr_t a) { return jump.address < a; });
    if (it != g_dispatch.end() && it->address == address) {
        info->ContextRecord->Eip = reinterpret_cast<DWORD>(it->target);
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    const auto* stack = reinterpret_cast<const std::uint32_t*>(info->ContextRecord->Esp);
    S3RE_LOG("host: S3.EXE code reached at 0x%08x (not provided; [esp] 0x%08x, thread %lu)",
             static_cast<unsigned>(address), stack[0], GetCurrentThreadId());
    s3re::log::Close();
    TerminateProcess(GetCurrentProcess(), 0xC3);
    return EXCEPTION_CONTINUE_SEARCH;
}

// ---------------------------------------------------------------------------
// S3.EXE's module in the host. Code that reads the image (the code
// checksum, the PE headers) gets 0x400000 from GetModuleHandleA(NULL) as in
// the original; the program's path is S3.EXE's (CConsoleThread::OnStart
// takes the game folder from it); resources asked of 0x400000 come from
// S3.EXE loaded as a resource-only module. These replace S3.EXE's import
// slots, which our code calls through.

constexpr std::uintptr_t kImageBase = 0x00400000;  // raw-ok: S3.EXE's image base, not a world offset

std::string& ImagePath() {
    static std::string path;
    return path;
}

void* ResourceModule() {
    static void* const module = LoadLibraryExA(ImagePath().c_str(), nullptr,
                                               LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    return module;
}

bool IsImage(const void* module) {
    return module == nullptr || reinterpret_cast<std::uintptr_t>(module) == kImageBase;
}

void* __stdcall HostGetModuleHandleA(const char* name) {
    return name == nullptr ? reinterpret_cast<void*>(kImageBase) : GetModuleHandleA(name);
}

// GetModuleFileNameA's contract: the path truncated to size - 1 characters
// and terminated, size and ERROR_INSUFFICIENT_BUFFER when it didn't fit,
// otherwise its length.
std::uint32_t __stdcall HostGetModuleFileNameA(const void* module, char* buffer, std::uint32_t size) {
    if (!IsImage(module)) {
        return GetModuleFileNameA(static_cast<HMODULE>(const_cast<void*>(module)), buffer, size);
    }
    const std::string& path = ImagePath();
    if (size == 0) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    if (path.size() >= size) {
        std::memcpy(buffer, path.data(), size - 1);
        buffer[size - 1] = '\0';
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return size;
    }
    std::memcpy(buffer, path.c_str(), path.size() + 1);
    return static_cast<std::uint32_t>(path.size());
}

void* __stdcall HostLoadIconA(void* instance, std::uintptr_t name) {
    const bool image = instance != nullptr && IsImage(instance);
    return LoadIconA(static_cast<HINSTANCE>(image ? ResourceModule() : instance), reinterpret_cast<LPCSTR>(name));
}

void* __stdcall HostLoadCursorA(void* instance, const char* name) {
    const bool image = instance != nullptr && IsImage(instance);
    return LoadCursorA(static_cast<HINSTANCE>(image ? ResourceModule() : instance), name);
}

void PatchImports() {
    char path[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_HOST_IMAGE", path, MAX_PATH);
    ImagePath().assign(path, length < MAX_PATH ? length : 0);
    game::g_importGetModuleHandleA = &HostGetModuleHandleA;
    game::g_importGetModuleFileNameA = &HostGetModuleFileNameA;
    game::g_importLoadIconA = &HostLoadIconA;
    game::g_importLoadCursorA = &HostLoadCursorA;
    S3RE_LOG("host: S3.EXE is %s; its resources %s", ImagePath().c_str(),
             ResourceModule() != nullptr ? "loaded" : "NOT loaded");
}

}  // namespace

bool Active() {
    static const bool value = GetEnvironmentVariableA("S3RE_HOST", nullptr, 0) > 0;
    return value;
}

CrtRegistrar::CrtRegistrar(const char* name, std::uintptr_t address, void* function) {
    CrtRegistry().push_back({name, address, function});
}

bool InstallJumps(std::vector<Jump> jumps) {
    for (const Crt& crt : CrtRegistry()) {
        jumps.push_back({crt.name, crt.address, crt.function});
    }
    std::sort(jumps.begin(), jumps.end(), [](const Jump& a, const Jump& b) { return a.address < b.address; });
    for (std::size_t k = 1; k < jumps.size(); ++k) {
        if (jumps[k].address == jumps[k - 1].address) {
            S3RE_LOG("host: two functions at 0x%08x (%s, %s)", static_cast<unsigned>(jumps[k].address),
                     jumps[k - 1].name, jumps[k].name);
            return false;
        }
    }
    auto* code = reinterpret_cast<std::uint8_t*>(kCodeStart);
    DWORD old = 0;
    VirtualProtect(code, kCodeEnd - kCodeStart, PAGE_EXECUTE_READWRITE, &old);
    std::memset(code, kBreakpointOpcode, kCodeEnd - kCodeStart);
    unsigned written = 0;
    g_dispatch.clear();
    for (std::size_t k = 0; k < jumps.size(); ++k) {
        const Jump& jump = jumps[k];
        if (!InCode(jump.address)) {
            S3RE_LOG("host: %s at 0x%08x is outside the code section", jump.name,
                     static_cast<unsigned>(jump.address));
            return false;
        }
        const std::uintptr_t next = k + 1 < jumps.size() ? jumps[k + 1].address : kCodeEnd;
        if (next - jump.address < kJumpSize) {
            g_dispatch.push_back(jump);  // keeps its int 3
            continue;
        }
        code[jump.address - kCodeStart] = kJumpRel32Opcode;
        const std::uint32_t rel =
            reinterpret_cast<std::uint32_t>(jump.target) - static_cast<std::uint32_t>(jump.address + kJumpSize);
        std::memcpy(code + (jump.address - kCodeStart) + 1, &rel, 4);
        ++written;
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    AddVectoredExceptionHandler(1, OnBreakpoint);
    PatchImports();
    S3RE_LOG("host: code section filled with int 3; %u jumps, %u starts sent on by the breakpoint handler "
             "(%u host C runtime functions)",
             written, static_cast<unsigned>(g_dispatch.size()), static_cast<unsigned>(CrtRegistry().size()));
    return true;
}

}  // namespace s3re::host

// ---------------------------------------------------------------------------
// Startup and exit.

namespace {

using InitFn = void(__cdecl*)();
using WinMainFn = int(__stdcall*)(HINSTANCE, HINSTANCE, LPSTR, int);
using s3re::game::g_crtCInitializers;
using s3re::game::g_crtCppInitializers;
using s3re::game::g_crtFpInit;
using s3re::game::g_crtPreTerminators;
using s3re::game::g_crtTerminators;

constexpr std::uint8_t kJumpOpcode = 0xE9;  // jmp rel32

constexpr std::uintptr_t kWinMain = 0x0045a120;

// Whether the host runs something at this address: a jump or a dispatched
// start (otherwise the code there is S3.EXE's, which the host doesn't run).
bool Provided(std::uintptr_t address) {
    const auto* code = reinterpret_cast<const std::uint8_t*>(address);
    if (*code == kJumpOpcode) {
        return true;
    }
    for (const s3re::host::Jump& jump : s3re::host::g_dispatch) {
        if (jump.address == address) {
            return true;
        }
    }
    return false;
}

// _initterm 0x61f170: calls each non-null entry of the table.
template <std::size_t N>
void InitTerm(InitFn (&table)[N], const char* what) {
    unsigned called = 0, skipped = 0;
    for (InitFn entry : table) {
        const auto address = reinterpret_cast<std::uintptr_t>(entry);
        if (address == 0) {
            continue;
        }
        if (!Provided(address)) {
            S3RE_LOG("host: %s: skipped 0x%08x (S3.EXE's C runtime, not provided)", what,
                     static_cast<unsigned>(address));
            ++skipped;
            continue;
        }
        entry();
        ++called;
    }
    S3RE_LOG("host: %s: %u called, %u skipped", what, called, skipped);
}

std::mutex g_onexitLock;
std::vector<std::uintptr_t> g_onexit;
bool g_exiting = false;

// _onexit 0x61e794: appends to the table doexit runs backwards; returns
// the function, or null when the table can't grow.
std::uintptr_t __cdecl HostOnexit(std::uintptr_t function) {
    std::lock_guard<std::mutex> lock(g_onexitLock);
    g_onexit.push_back(function);
    return function;
}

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
        reinterpret_cast<InitFn>(*it)();
    }
    InitTerm(g_crtPreTerminators.get(), "pre-terminators");
    InitTerm(g_crtTerminators.get(), "terminators");
    ExitProcess(code);
}

// __exit 0x61f0a8 (doexit(code, 1, 0)): no _onexit table and no
// pre-terminators, only the terminators, then ExitProcess.
[[noreturn]] void __cdecl HostQuickExit(int code) {
    S3RE_LOG("host: _exit(%d)", code);
    InitTerm(g_crtTerminators.get(), "terminators");
    ExitProcess(code);
}

S3RE_HOST_CRT(0x0061e794, _onexit, HostOnexit);
S3RE_HOST_CRT(0x0061f097, exit, HostExit);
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
    InitTerm(g_crtCppInitializers.get(), "C++ initializers");

    STARTUPINFOA startup{};
    GetStartupInfoA(&startup);
    const int show = (startup.dwFlags & STARTF_USESHOWWINDOW) != 0 ? startup.wShowWindow : SW_SHOWDEFAULT;
    char* commandLine = CommandLineAfterProgram();
    S3RE_LOG("host: WinMain('%s', %d)", commandLine, show);
    const int code = reinterpret_cast<WinMainFn>(kWinMain)(
        reinterpret_cast<HINSTANCE>(s3re::game::g_importGetModuleHandleA.get()(nullptr)), nullptr, commandLine, show);
    HostExit(code);
    return code;
}
