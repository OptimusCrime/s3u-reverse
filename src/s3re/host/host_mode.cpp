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

#include "tooling/simulate.h"
#include "game/call.h"
#include "host/host_mode.h"
#include "host/data_relocation.h"
#include "host/image_data.h"
#include "host/our_data.h"

#include "game/global_access.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/framework/direct_input.h"
#include "msvc6/host_crt.h"
#include "msvc6/static_stubs.h"
#include "log.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace s3re::game {
// game/framework/win32_checksum.cpp: one block of the code checksum.
std::uint64_t __fastcall Win32_ChecksumBlock(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                             std::uint32_t seedSum);
}  // namespace s3re::game

namespace s3re::host {
namespace {

constexpr std::uintptr_t kCodeStart = 0x00401000;  // raw-ok: the bounds of .text, not a function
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

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
constexpr bool kDirectBuild = true;
#else
constexpr bool kDirectBuild = false;
#endif

// Direct build: every function we provide, sorted by original address.
std::vector<Jump> g_functions;

// Our code's module: s3re.dll, or s3re.exe in the direct build.
HMODULE OwnModule() {
    return GetModuleHandleA(kDirectBuild ? nullptr : "s3re.dll");
}

bool InCode(std::uintptr_t address) {
    return address >= kCodeStart && address < kCodeEnd;
}

// Logs an exception as it is raised (before any handler runs): its code and
// address, and for a C++ exception of the game (0xe06d7363, MSVC 6 magic
// 0x19930520) the type name of the thrown object, so a host run that ends
// in CApplication::HandleUnhandledException says what was thrown.
void LogException(const EXCEPTION_RECORD* record) {
    constexpr DWORD kCppException = 0xE06D7363;
    constexpr std::size_t kThrowInfoTypes = 12;     // ThrowInfo: attributes, unwind, forward compat, types
    constexpr std::size_t kCatchableTypeDescriptor = 4;  // CatchableType: properties, type descriptor
    [[maybe_unused]] constexpr std::size_t kTypeDescriptorName = 8;  // TypeDescriptor: vtable, spare, name
    const char* type = "";
#ifdef _WIN64
    if (record->ExceptionCode == kCppException && record->NumberParameters >= 4 && record->ExceptionInformation[2] != 0) {
        // The records hold offsets from the module's base (the fourth parameter).
        const std::uintptr_t base = record->ExceptionInformation[3];
        const auto at = [base](std::uintptr_t offset) { return base + *reinterpret_cast<const std::uint32_t*>(offset); };
        const std::uintptr_t types = at(record->ExceptionInformation[2] + kThrowInfoTypes);
        const std::uintptr_t descriptor = at(at(types + 4) + kCatchableTypeDescriptor);
        type = reinterpret_cast<const char*>(descriptor + 2 * sizeof(void*));
    }
#else
    if (record->ExceptionCode == kCppException && record->NumberParameters >= 3 && record->ExceptionInformation[2] != 0) {
        const auto throwInfo = static_cast<std::uintptr_t>(record->ExceptionInformation[2]);
        const auto types = *reinterpret_cast<const std::uintptr_t*>(throwInfo + kThrowInfoTypes);
        const auto first = *reinterpret_cast<const std::uintptr_t*>(types + 4);  // after the count
        const auto descriptor = *reinterpret_cast<const std::uintptr_t*>(first + kCatchableTypeDescriptor);
        type = reinterpret_cast<const char*>(descriptor + kTypeDescriptorName);
    }
#endif
    S3RE_LOG("host: exception 0x%08lx at %p %s (thread %lu)", record->ExceptionCode, record->ExceptionAddress, type,
             GetCurrentThreadId());
    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2) {
        S3RE_LOG("host:   %s 0x%08llx (s3re.dll at %p)", record->ExceptionInformation[0] == 0 ? "reading" : "writing",
                 static_cast<unsigned long long>(record->ExceptionInformation[1]), OwnModule());
    }
#ifndef _WIN64  // (the objects' 32-bit layouts)
    if (*type != '\0') {
        const auto* object = reinterpret_cast<const std::uint32_t*>(record->ExceptionInformation[1]);
        S3RE_LOG("host:   thrown object %08x %08x %08x %08x (s3re.dll at %p)", object[0], object[1], object[2],
                 object[3], OwnModule());
        if (type[0] == '.' && type[1] == 'P') {  // a pointer: what it points at
            const auto* pointee = reinterpret_cast<const std::uint32_t*>(object[0]);
            S3RE_LOG("host:   *pointer %08x %08x %08x %08x %08x %08x %08x %08x", pointee[0], pointee[1], pointee[2],
                     pointee[3], pointee[4], pointee[5], pointee[6], pointee[7]);
            constexpr std::uint32_t kDataStart = 0x00655000;  // raw-ok: S3.EXE's .rdata, where its texts begin
            constexpr std::uint32_t kDataEnd = 0x007ed000;    // raw-ok: the end of its image
            for (int k = 0; k < 8; ++k) {
                const bool inData = (!kDirectBuild && pointee[k] >= kDataStart && pointee[k] < kDataEnd) ||
                                    game::InOurData(pointee[k]);
                if (inData && !IsBadStringPtrA(reinterpret_cast<const char*>(pointee[k]), 64)) {
                    S3RE_LOG("host:   +%02x -> \"%.60s\"", k * 4, reinterpret_cast<const char*>(pointee[k]));
                }
            }
            // Win32 exceptions (CHResult, CWin32Error, ...) hold an MSVC 6
            // std::string message at +0x08: allocator, text, length, capacity.
            if (pointee[3] != 0 && pointee[4] < 1024) {
                S3RE_LOG("host:   message \"%.*s\"", static_cast<int>(pointee[4]),
                         reinterpret_cast<const char*>(pointee[3]));
            }
        }
    }
#endif
}

#ifdef _WIN64
std::uintptr_t StackPointer(const CONTEXT& context) { return context.Rsp; }
void SetInstructionPointer(CONTEXT& context, void* target) { context.Rip = reinterpret_cast<std::uintptr_t>(target); }
#else
std::uintptr_t StackPointer(const CONTEXT& context) { return context.Esp; }
void SetInstructionPointer(CONTEXT& context, void* target) { context.Eip = reinterpret_cast<DWORD>(target); }
#endif

LONG CALLBACK OnBreakpoint(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    constexpr DWORD kDebugPrint = 0x40010006;  // DBG_PRINTEXCEPTION_C: OutputDebugString, not an error
    if (record->ExceptionCode == kDebugPrint) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (record->ExceptionCode != EXCEPTION_BREAKPOINT) {
        LogException(record);
        if (kDirectBuild && InCode(reinterpret_cast<std::uintptr_t>(record->ExceptionAddress))) {
            // An original function's address called: the direct build has none.
            const auto called = reinterpret_cast<std::uintptr_t>(record->ExceptionAddress);
            const auto it = std::lower_bound(g_functions.begin(), g_functions.end(), called,
                                             [](const Jump& jump, std::uintptr_t a) { return jump.address < a; });
            S3RE_LOG("host: S3.EXE code address called: 0x%08x %s", static_cast<unsigned>(called),
                     it != g_functions.end() && it->address == called ? it->name : "(not provided)");
            const auto* const stack = reinterpret_cast<const std::uintptr_t*>(StackPointer(*info->ContextRecord));
            S3RE_LOG("host:   the caller's return address: %p", reinterpret_cast<const void*>(stack[0]));
            TerminateProcess(GetCurrentProcess(), record->ExceptionCode);  // nothing can go on from here
        }
#ifdef _WIN64
        // The callers, as addresses in s3re.map.
        void* frames[40] = {};
        const unsigned count = CaptureStackBackTrace(0, 40, frames, nullptr);
        std::string line;
        for (unsigned k = 0; k < count; ++k) {
            char text[24];
            std::snprintf(text, sizeof(text), " %llx", reinterpret_cast<unsigned long long>(frames[k]));
            line += text;
        }
        S3RE_LOG("host:   callers%s", line.c_str());
        return EXCEPTION_CONTINUE_SEARCH;
#endif
        const auto* stack = reinterpret_cast<const std::uintptr_t*>(StackPointer(*info->ContextRecord));
        for (int k = 0; k < 64; ++k) {
            if (InCode(stack[k]) || (stack[k] >= 0x10000000 && stack[k] < 0x70000000)) {
                S3RE_LOG("host:   esp+%03x %p", static_cast<unsigned>(k * sizeof(void*)),
                         reinterpret_cast<const void*>(stack[k]));
            }
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto address = reinterpret_cast<std::uintptr_t>(record->ExceptionAddress);
    if (!InCode(address)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto it = std::lower_bound(g_dispatch.begin(), g_dispatch.end(), address,
                                     [](const Jump& jump, std::uintptr_t a) { return jump.address < a; });
    if (it != g_dispatch.end() && it->address == address) {
        SetInstructionPointer(*info->ContextRecord, it->target);
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    const auto* stack = reinterpret_cast<const std::uintptr_t*>(StackPointer(*info->ContextRecord));
    S3RE_LOG("host: S3.EXE code reached at 0x%08x (not provided; [esp] 0x%08x, thread %lu)",
             static_cast<unsigned>(address), static_cast<unsigned>(stack[0]), GetCurrentThreadId());
    s3re::log::Close();
    TerminateProcess(GetCurrentProcess(), 0xC3);
    return EXCEPTION_CONTINUE_SEARCH;
}

// ---------------------------------------------------------------------------
// S3.EXE's module in the host. Code that reads the image (the code
// checksum, the PE headers) gets the image's address from
// GetModuleHandleA(NULL): 0x400000 as in the original, or in the direct
// build the host's block (host/our_data.h); the program's path is S3.EXE's (CConsoleThread::OnStart
// takes the game folder from it); resources asked of it come from
// S3.EXE loaded as a resource-only module. These replace S3.EXE's import
// slots, which our code calls through.

constexpr std::uintptr_t kPreferredBase = 0x00400000;  // raw-ok: S3.EXE's image base, not a world offset
[[maybe_unused]] constexpr std::size_t kImageBytes = 0x003ed000;  // raw-ok: its SizeOfImage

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
    return module == nullptr || reinterpret_cast<std::uintptr_t>(module) == ImageBase();
}

void* __stdcall HostGetModuleHandleA(const char* name) {
    return name == nullptr ? reinterpret_cast<void*>(ImageBase()) : GetModuleHandleA(name);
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

// DirectInputCreateA checks that its instance is a loaded module, which
// S3.EXE's image isn't in the host: the game's DirectInput start (CDirectInput,
// framework/directx_input.cpp, through GetProcAddress) gets this wrapper,
// which passes the host's own module instead.
using DirectInputCreateFn = std::int32_t(__stdcall*)(void* instance, std::uint32_t version, void** out,
                                                     void* outer);
DirectInputCreateFn g_directInputCreate = nullptr;

std::int32_t __stdcall HostDirectInputCreateA(void* instance, std::uint32_t version, void** out, void* outer) {
    if (IsImage(instance)) {
        instance = GetModuleHandleA(nullptr);
    }
    return g_directInputCreate(instance, version, out, outer);
}

void* __stdcall HostGetProcAddress(void* module, const char* name) {
    void* const function = reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(module), name));
    if (function != nullptr && reinterpret_cast<std::uintptr_t>(name) > 0xFFFF &&
        std::strcmp(name, "DirectInputCreateA") == 0) {
        g_directInputCreate = reinterpret_cast<DirectInputCreateFn>(function);
        return reinterpret_cast<void*>(&HostDirectInputCreateA);
    }
    return function;
}

void PatchImports() {
    char path[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_HOST_IMAGE", path, MAX_PATH);
    ImagePath().assign(path, length < MAX_PATH ? length : 0);
    game::g_importGetModuleHandleA = &HostGetModuleHandleA;
    game::g_importGetModuleFileNameA = &HostGetModuleFileNameA;
    game::g_importLoadIconA = &HostLoadIconA;
    game::g_importLoadCursorA = &HostLoadCursorA;
    game::g_importGetProcAddress = &HostGetProcAddress;
    S3RE_LOG("host: S3.EXE is %s; its resources %s", ImagePath().c_str(),
             ResourceModule() != nullptr ? "loaded" : "NOT loaded");
}

}  // namespace

// Data of S3.EXE that lives in its code section (dinput.lib's mouse data
// format): kept when the code is filled with int 3, and in the image data
// file.
struct KeptRange {
    std::uintptr_t address;
    std::size_t bytes;
};

std::vector<KeptRange> KeptCodeRanges() {
    return {
        {game::g_mouseObjectFormats.original(), sizeof(game::g_mouseObjectFormats.get())},
        {game::g_mouseDataFormat.original(), sizeof(game::g_mouseDataFormat.get())},
    };
}

// `address` is S3.EXE's; its bytes are read from the mapped image.
void AppendRange(std::vector<std::uint8_t>& out, std::uintptr_t address, std::size_t bytes) {
    const auto* data = reinterpret_cast<const std::uint8_t*>(ImageBase() + (address - kPreferredBase));
    while (bytes > 0 && data[bytes - 1] == 0) {
        --bytes;  // the host zero-fills the range first
    }
    if (bytes == 0) {
        return;
    }
    ImageDataRange range{static_cast<std::uint32_t>(address), static_cast<std::uint32_t>(bytes)};
    const auto* header = reinterpret_cast<const std::uint8_t*>(&range);
    out.insert(out.end(), header, header + sizeof(range));
    out.insert(out.end(), data, data + bytes);
}

// The import run (S3RE_HOST_DATA_OUT names the file; the host has mapped
// the whole S3.EXE): writes the image data file (host/image_data.h) while
// the original code is still in place for its checksum.
void WriteImageDataIfAsked() {
    char path[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_HOST_DATA_OUT", path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return;
    }
    char sha[80] = {};
    const DWORD shaLength = GetEnvironmentVariableA("S3RE_HOST_SHA256", sha, sizeof(sha));
    const auto* base = reinterpret_cast<const std::uint8_t*>(ImageBase());
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    ImageDataHeader header = {};
    std::memcpy(header.magic, kImageDataMagic, sizeof(header.magic));
    header.version = kImageDataVersion;
    if (shaLength == sizeof(header.sha256)) {
        std::memcpy(header.sha256, sha, sizeof(header.sha256));
    }
    std::vector<std::uint8_t> ranges;
    AppendRange(ranges, kPreferredBase, nt->OptionalHeader.SizeOfHeaders);
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    header.contents = ContentsStamp();
    for (const OriginalRange& range : UsedRanges()) {
        AppendRange(ranges, range.address, range.bytes);
    }
#endif
    const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        const std::uintptr_t start = kPreferredBase + section->VirtualAddress;
        if (start == kCodeStart) {
            header.codeStart = static_cast<std::uint32_t>(start);
            header.codeSize = section->Misc.VirtualSize;
            header.codeChecksum = game::Win32_ChecksumBlock(reinterpret_cast<const std::uint32_t*>(base + section->VirtualAddress),
                                                            section->Misc.VirtualSize, 0, 0);
            continue;
        }
#if !(defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS)
        AppendRange(ranges, start, section->Misc.VirtualSize);
#endif
    }
#if !(defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS)
    for (const KeptRange& k : KeptCodeRanges()) {
        AppendRange(ranges, k.address, k.bytes);
    }
#endif
    for (std::size_t at = 0; at < ranges.size();) {
        ImageDataRange range;
        std::memcpy(&range, ranges.data() + at, sizeof(range));
        at += sizeof(range) + range.bytes;
        ++header.ranges;
    }
    // Written under a temporary name and renamed when complete, so that a
    // second instance starting meanwhile (the data file is shared in the
    // user profile) never maps a half-written file.
    char temporary[MAX_PATH + 32] = {};
    std::snprintf(temporary, sizeof(temporary), "%s.%lu.tmp", path, GetCurrentProcessId());
    FILE* file = nullptr;
    if (fopen_s(&file, temporary, "wb") != 0 || file == nullptr) {
        S3RE_LOG("host: cannot write the image data file %s", temporary);
        return;
    }
    bool ok = std::fwrite(&header, sizeof(header), 1, file) == 1 &&
              std::fwrite(ranges.data(), 1, ranges.size(), file) == ranges.size();
    ok = std::fclose(file) == 0 && ok;
    ok = ok && MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING) != 0;
    if (!ok) {
        DeleteFileA(temporary);
    }
    S3RE_LOG("host: image data file %s %s: %u ranges, %u bytes, code checksum %016llx", path,
             ok ? "written" : "NOT written", header.ranges, static_cast<unsigned>(sizeof(header) + ranges.size()),
             static_cast<unsigned long long>(header.codeChecksum));
}

bool Active() {
    static const bool value = GetEnvironmentVariableA("S3RE_HOST", nullptr, 0) > 0;
    return value;
}

CrtRegistrar::CrtRegistrar(const char* name, std::uintptr_t address, void* function) {
    CrtRegistry().push_back({name, address, function});
}

std::uintptr_t CodeTarget(std::uintptr_t address) {
#ifdef _WIN64
    std::size_t count = 0;
    const CodeAddress* const targets = CodeTargets(&count);
    const CodeAddress* const end = targets + count;
    const CodeAddress* const found = std::lower_bound(
        targets, end, address, [](const CodeAddress& target, std::uintptr_t a) { return target.original < a; });
    return found != end && found->original == address ? *found->ours : 0;
#else
    const auto it = std::lower_bound(g_functions.begin(), g_functions.end(), address,
                                     [](const Jump& jump, std::uintptr_t a) { return jump.address < a; });
    return it != g_functions.end() && it->address == address ? reinterpret_cast<std::uintptr_t>(it->target) : 0;
#endif
}

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
namespace {

// The direct build after its jump table is known: the pointers in our data,
// the data file if it is to be made, and the host's image block given back
// but for the headers, which the game reads as its module's.
void StartWithoutImage() {
    AddVectoredExceptionHandler(1, OnBreakpoint);
    PatchImports();
    if (!RelocateOurData()) {
        S3RE_LOG("host: the game's data does not fit our program; stopping");
        s3re::log::Close();
        TerminateProcess(GetCurrentProcess(), 0xC5);
    }
    WriteImageDataIfAsked();
    const bool closed = ImageBase() != kPreferredBase &&
                        VirtualFree(reinterpret_cast<void*>(ImageBase() + (kCodeStart - kPreferredBase)),
                                    kImageBytes - (kCodeStart - kPreferredBase), MEM_DECOMMIT) != 0;
    S3RE_LOG("host: direct build: %u functions, none at S3.EXE's addresses; its image block at %p %s",
             static_cast<unsigned>(g_functions.size()), reinterpret_cast<const void*>(ImageBase()),
             closed ? "freed (headers kept)" : "NOT freed");
}

}  // namespace
#endif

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
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    g_functions = std::move(jumps);
    StartWithoutImage();
    return true;
#else
    auto* code = reinterpret_cast<std::uint8_t*>(kCodeStart);
    DWORD old = 0;
    VirtualProtect(code, kCodeEnd - kCodeStart, PAGE_EXECUTE_READWRITE, &old);
    WriteImageDataIfAsked();
    // Data that lives in the code section (dinput.lib's mouse format)
    // survives the fill.
    const std::vector<KeptRange> kept = KeptCodeRanges();
    std::vector<std::vector<std::uint8_t>> saved;
    for (const KeptRange& k : kept) {
        const auto* bytes = reinterpret_cast<const std::uint8_t*>(k.address);
        saved.emplace_back(bytes, bytes + k.bytes);
    }
    std::memset(code, kBreakpointOpcode, kCodeEnd - kCodeStart);
    for (std::size_t k = 0; k < saved.size(); ++k) {
        std::memcpy(reinterpret_cast<void*>(kept[k].address), saved[k].data(), saved[k].size());
    }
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
            reinterpret_cast<std::uint32_t>(jump.target) - static_cast<std::uint32_t>(jump.address + kJumpSize);  // x64-ok: S3.EXE's code, 32-bit only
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
#endif
}

}  // namespace s3re::host

// ---------------------------------------------------------------------------
// Startup and exit.

namespace {

using InitFn = void(__cdecl*)();
using WinMainFn = int(__stdcall*)(HINSTANCE, HINSTANCE, LPSTR, int);
using s3re::game::g_crtCInitializers;
using s3re::game::g_crtFpInit;
using s3re::game::g_crtPreTerminators;
using s3re::game::g_crtTerminators;

constexpr std::uint8_t kJumpOpcode = 0xE9;  // jmp rel32

S3RE_CODE_CONSTANT std::uintptr_t kWinMain = S3RE_CODE(0x0045a120, Hooked_WinMain);

// Whether the host runs something at this address: one of our functions
// (the direct-call build's tables name them), a jump or a dispatched start
// (otherwise the code there is S3.EXE's, which the host doesn't run).
bool Provided(std::uintptr_t address) {
    if (!s3re::host::InCode(address)) {
        return true;
    }
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    return false;
#else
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
#endif
}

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

    STARTUPINFOA startup{};
    GetStartupInfoA(&startup);
    const int show = (startup.dwFlags & STARTF_USESHOWWINDOW) != 0 ? startup.wShowWindow : SW_SHOWDEFAULT;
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
