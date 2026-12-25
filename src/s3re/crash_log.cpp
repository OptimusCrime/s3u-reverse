// Crash logging: a vectored exception handler that writes the details of
// access violations in game code to s3re.log, before the game's own handler
// shows its "Structured Exception ... occurred" box (which tells only the
// address). It only observes; the exception continues to the game's
// handlers.
//
// Logged (32-bit): thread, EIP, registers, the faulting access, what the address
// belongs to (VirtualQuery), the bytes around ESI/EDI/EBX/EBP, the EBP frame
// chain and every dword on the stack that looks like a return address into
// S3.EXE (the callers). In 64 bits: the registers and the call stack of an
// access violation in our code. In a Debug build also the Debug CRT's run-time
// check failures, with the call stack, instead of the CRT's box.

#include "crash_log.h"

#include "common/word_size.h"
#include "log.h"

#include <windows.h>
#include <tlhelp32.h>

#include <rtcapi.h>

#include <atomic>
#include <cstdarg>
#include <cwchar>
#include <cstdint>

namespace s3re::crash {

namespace {

// The printf format of an address.
#if S3RE_64BIT()
#define S3RE_ADDRESS "%016llx"
#else
#define S3RE_ADDRESS "%08x"
#endif

#if !S3RE_64BIT()
constexpr std::uintptr_t kGameCodeBegin = 0x00401000;
constexpr std::uintptr_t kGameCodeEnd = 0x0063a000;  // end of .text (approx.); raw-ok: section bound
#endif
constexpr int kMaxLogged = 8;  // the game might use access violations on purpose
#if !S3RE_64BIT()
constexpr int kStackDwords = 256;
#endif

std::atomic<int> g_logged{0};
std::atomic<int> g_runtimeCheckFailures{0};

#if !S3RE_64BIT()
bool InGameCode(std::uintptr_t address) {
    return address >= kGameCodeBegin && address < kGameCodeEnd;
}
#endif

bool Readable(std::uintptr_t address, std::size_t size) {
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == 0) {
        return false;
    }
    const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                           PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    const auto end = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
    return info.State == MEM_COMMIT && (info.Protect & readable) != 0 &&
           (info.Protect & PAGE_GUARD) == 0 && address + size <= end;
}

#if !S3RE_64BIT()
void LogRegion(const char* what, std::uintptr_t address) {
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == 0) {
        S3RE_LOG("crash:   %s %08x: VirtualQuery failed", what, static_cast<unsigned>(address));
        return;
    }
    char module[MAX_PATH] = "-";
    if (info.Type == MEM_IMAGE) {
        GetModuleFileNameA(static_cast<HMODULE>(info.AllocationBase), module, MAX_PATH);
    }
    S3RE_LOG("crash:   %s %08x: allocation %p, region %p+%lx, state %lx, protect %lx, type %lx %s",
             what, static_cast<unsigned>(address), info.AllocationBase, info.BaseAddress,
             static_cast<unsigned long>(info.RegionSize), info.State, info.Protect, info.Type,
             module);
}

void LogBytes(const char* what, std::uintptr_t address) {
    const std::uintptr_t start = address - 0x10;
    if (!Readable(start, 0x40)) {
        S3RE_LOG("crash:   [%s=%08x] not readable", what, static_cast<unsigned>(address));
        return;
    }
    const auto* d = reinterpret_cast<const std::uint32_t*>(start);
    for (int row = 0; row < 4; ++row) {
        S3RE_LOG("crash:   [%s%+03x] %08x %08x %08x %08x", what, row * 16 - 0x10, d[row * 4],
                 d[row * 4 + 1], d[row * 4 + 2], d[row * 4 + 3]);
    }
}
#endif

// The module and offset an address belongs to ("S3.EXE+1234"), or "?".
void DescribeAddress(std::uintptr_t address, char* out, std::size_t size) {
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == 0 ||
        info.Type != MEM_IMAGE) {
        lstrcpynA(out, "?", static_cast<int>(size));
        return;
    }
    char path[MAX_PATH] = "";
    GetModuleFileNameA(static_cast<HMODULE>(info.AllocationBase), path, MAX_PATH);
    const char* name = path;
    for (const char* p = path; *p != 0; ++p) {
        if (*p == '\\' || *p == '/') {
            name = p + 1;
        }
    }
    wsprintfA(out, "%s+%lx", name,
              static_cast<unsigned long>(address -
                                         reinterpret_cast<std::uintptr_t>(info.AllocationBase)));
}

// Whether the code before `address` ends in a call (E8 rel32, FF /2).
bool AfterCall(std::uintptr_t address) {
    if (!Readable(address - 6, 6)) {
        return false;
    }
    const auto* b = reinterpret_cast<const std::uint8_t*>(address - 6);
    return b[1] == 0xE8 || (b[0] == 0xFF && (b[1] & 0x38) == 0x10) ||  // noqa-style: x86 opcode bytes
           (b[4] == 0xFF && (b[5] & 0x38) == 0x10) || (b[3] == 0xFF && (b[4] & 0x38) == 0x10);
}

#if S3RE_64BIT()
// The calls that led to `context`, innermost first, from the compiler's
// unwind tables.
void LogCallStack(CONTEXT context) {
    for (int i = 0; i < 32 && context.Rip != 0; ++i) {
        char where[MAX_PATH + 16];
        DescribeAddress(context.Rip, where, sizeof(where));
        S3RE_LOG("crash:   frame %016llx: %s", context.Rsp, where);
        DWORD64 base = 0;
        RUNTIME_FUNCTION* const function = RtlLookupFunctionEntry(context.Rip, &base, nullptr);
        if (function == nullptr) {  // a function without a frame: the return address is on top of the stack
            if (!Readable(context.Rsp, sizeof(DWORD64))) {
                return;
            }
            context.Rip = *reinterpret_cast<const DWORD64*>(context.Rsp);
            context.Rsp += sizeof(DWORD64);
            continue;
        }
        void* handlerData = nullptr;
        DWORD64 frame = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, function, &context, &handlerData, &frame, nullptr);
    }
}

// Whether an address lies in our program.
bool InOwnCode(std::uintptr_t address) {
    MEMORY_BASIC_INFORMATION info{};
    return VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) != 0 &&
           info.AllocationBase == GetModuleHandleA(nullptr);
}

// 64 bytes at `address` as text (a dot for what is not printable).
void LogText(const char* what, std::uintptr_t address) {
    constexpr int kBytes = 64;
    if (!Readable(address, kBytes)) {
        return;
    }
    char text[kBytes + 1];
    for (int i = 0; i < kBytes; ++i) {
        const char c = reinterpret_cast<const char*>(address)[i];
        text[i] = c >= ' ' && c <= '~' ? c : '.';
    }
    text[kBytes] = 0;
    S3RE_LOG("crash:   [%s] '%s'", what, text);
}

// The 64-bit program has no original code: the accesses of our own code are
// logged, and jumps to an address that isn't code.
LONG CALLBACK OnException(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    const CONTEXT* c = info->ContextRecord;
    if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || record->NumberParameters < 2) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto kind = record->ExceptionInformation[0];
    const auto target = record->ExceptionInformation[1];
    if ((!InOwnCode(c->Rip) && kind != 8) || g_logged.fetch_add(1) >= kMaxLogged) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    S3RE_LOG("crash: access violation (%s %016llx) at rip %016llx, thread %lu",
             kind == 0 ? "read" : kind == 1 ? "write" : kind == 8 ? "execute" : "?", target, c->Rip,
             GetCurrentThreadId());
    S3RE_LOG("crash:   rax %016llx rbx %016llx rcx %016llx rdx %016llx", c->Rax, c->Rbx, c->Rcx, c->Rdx);
    S3RE_LOG("crash:   rsi %016llx rdi %016llx rbp %016llx rsp %016llx", c->Rsi, c->Rdi, c->Rbp, c->Rsp);
    S3RE_LOG("crash:   r8 %016llx r9 %016llx r10 %016llx r11 %016llx", c->R8, c->R9, c->R10, c->R11);
    S3RE_LOG("crash:   r12 %016llx r13 %016llx r14 %016llx r15 %016llx", c->R12, c->R13, c->R14, c->R15);
    LogText("rsi", c->Rsi);
    LogText("rdi", c->Rdi);
    LogText("rbx", c->Rbx);
    LogText("r13", c->R13);
    LogText("r14", c->R14);
    LogText("r15", c->R15);
    if (kind == 1) {
        LogText("written", target - 128);  // what a copy that ran too far was copying
    }
    LogCallStack(*c);
    return EXCEPTION_CONTINUE_SEARCH;
}
#else
LONG CALLBACK OnException(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    const CONTEXT* c = info->ContextRecord;
    if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || !InGameCode(c->Eip) ||
        g_logged.fetch_add(1) >= kMaxLogged) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto kind = record->NumberParameters >= 2 ? record->ExceptionInformation[0] : 99;
    const auto target = record->NumberParameters >= 2 ? record->ExceptionInformation[1] : 0;
    S3RE_LOG("crash: access violation (%s %08x) at eip %08lx, thread %lu",
             kind == 0 ? "read" : kind == 1 ? "write" : kind == 8 ? "execute" : "?",
             static_cast<unsigned>(target), c->Eip, GetCurrentThreadId());
    S3RE_LOG("crash:   eax %08lx ebx %08lx ecx %08lx edx %08lx esi %08lx edi %08lx ebp %08lx "
             "esp %08lx",
             c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    LogRegion("target", target);
    LogBytes("esi", c->Esi);
    LogBytes("edi", c->Edi);
    LogBytes("ebx", c->Ebx);
    LogBytes("ebp", c->Ebp);

    // EBP chain (MSVC 6 code mostly keeps frame pointers in larger functions).
    std::uintptr_t frame = c->Ebp;
    for (int i = 0; i < 16 && Readable(frame, 8); ++i) {
        const auto* f = reinterpret_cast<const std::uint32_t*>(frame);
        S3RE_LOG("crash:   frame %08x: return %08x", static_cast<unsigned>(frame), f[1]);
        if (f[0] <= frame) {
            break;
        }
        frame = f[0];
    }
    // Stack scan: return-address candidates (the dword before them is a call).
    for (int i = 0; i < kStackDwords; ++i) {
        const std::uintptr_t slot = c->Esp + i * 4;
        if (!Readable(slot, 4)) {
            break;
        }
        const std::uint32_t value = *reinterpret_cast<const std::uint32_t*>(slot);
        if (InGameCode(value) && Readable(value - 5, 5) &&
            *reinterpret_cast<const std::uint8_t*>(value - 5) == 0xE8) {  // noqa-style: x86 opcode bytes
            S3RE_LOG("crash:   stack esp+%03x: %08x", i * 4, value);
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

}  // namespace

void LogAllThreadStacks(const char* why) {
    // While a thread is suspended only its registers and stack are copied:
    // logging or describing an address (GetModuleFileName takes the loader
    // lock) could wait for a lock the suspended thread holds.
    struct Stack {
        DWORD id = 0;
        std::uintptr_t eip = 0;
        std::uintptr_t esp = 0;
        int count = 0;
        std::uint32_t offsets[24] = {};
        std::uintptr_t returns[24] = {};
    };
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return;
    }
    Stack stacks[64];
    int stackCount = 0;
    THREADENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL ok = Thread32First(snapshot, &entry); ok && stackCount < 64; ok = Thread32Next(snapshot, &entry)) {
        if (entry.th32OwnerProcessID != GetCurrentProcessId() ||
            entry.th32ThreadID == GetCurrentThreadId()) {
            continue;
        }
        const HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT |
                                             THREAD_QUERY_INFORMATION,
                                         FALSE, entry.th32ThreadID);
        if (thread == nullptr) {
            continue;
        }
        if (SuspendThread(thread) != static_cast<DWORD>(-1)) {
            CONTEXT c{};
            c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
            if (GetThreadContext(thread, &c)) {
                Stack& stack = stacks[stackCount++];
                stack.id = entry.th32ThreadID;
#if S3RE_64BIT()
                stack.eip = c.Rip;
                stack.esp = c.Rsp;
#else
                stack.eip = c.Eip;
                stack.esp = c.Esp;
#endif
                for (int i = 0; i < 2048 && stack.count < 24; ++i) {
                    const std::uintptr_t slot = stack.esp + i * sizeof(void*);
                    if (!Readable(slot, sizeof(void*))) {
                        break;
                    }
                    const std::uintptr_t value = *reinterpret_cast<const std::uintptr_t*>(slot);
                    if (value >= 0x10000 && AfterCall(value)) {  // noqa-style: an address range
                        stack.offsets[stack.count] = static_cast<std::uint32_t>(i * sizeof(void*));
                        stack.returns[stack.count] = value;
                        ++stack.count;
                    }
                }
            }
            ResumeThread(thread);
        }
        CloseHandle(thread);
    }
    CloseHandle(snapshot);
    for (int t = 0; t < stackCount; ++t) {
        const Stack& stack = stacks[t];
        char where[MAX_PATH + 16];
        DescribeAddress(stack.eip, where, sizeof(where));
        S3RE_LOG("%s: thread %lu eip " S3RE_ADDRESS " %s esp " S3RE_ADDRESS, why, stack.id, stack.eip, where,
                 stack.esp);
        for (int i = 0; i < stack.count; ++i) {
            DescribeAddress(stack.returns[i], where, sizeof(where));
            if (where[0] != '?') {
                S3RE_LOG("%s:   esp+%03x: " S3RE_ADDRESS " %s", why, stack.offsets[i], stack.returns[i], where);
            }
        }
    }
}

#if defined(_DEBUG)
// The Debug CRT's run-time checks (e.g. "#0 - The value of ESP was not
// properly saved across a function call": a function pointer declared with
// the wrong argument count or calling convention): logged with the call
// stack (the first frame after the CRT's _RTC_CheckEsp is the function that
// made the bad call; look it up in s3re.map), instead of the CRT's box.
static int __cdecl OnRuntimeCheckFailure(int type, const wchar_t* file, int line, const wchar_t* module,
                                  const wchar_t* format, ...) {
    (void)file;
    (void)line;
    (void)module;
    wchar_t message[512] = L"";
    if (format != nullptr) {
        va_list args;
        va_start(args, format);
        _vsnwprintf_s(message, _TRUNCATE, format, args);
        va_end(args);
    }
    char text[512] = "";
    WideCharToMultiByte(CP_ACP, 0, message, -1, text, sizeof(text), nullptr, nullptr);
    ++g_runtimeCheckFailures;
    S3RE_LOG("rtc: run-time check failure %d: %s", type, text);
    void* frames[16] = {};
    const USHORT count = CaptureStackBackTrace(0, 16, frames, nullptr);
    char where[MAX_PATH + 16];
    for (USHORT i = 0; i < count; ++i) {
        DescribeAddress(reinterpret_cast<std::uintptr_t>(frames[i]), where, sizeof(where));
        S3RE_LOG("rtc:   frame %u: %p %s", static_cast<unsigned>(i), frames[i], where);
    }
    return 0;  // logged only, no box (and no break)
}
#endif

int RuntimeCheckFailures() {
    return g_runtimeCheckFailures;
}

void Install() {
    AddVectoredExceptionHandler(1, OnException);
#if defined(_DEBUG)
    _RTC_SetErrorFuncW(OnRuntimeCheckFailure);
#endif
}

}  // namespace s3re::crash
