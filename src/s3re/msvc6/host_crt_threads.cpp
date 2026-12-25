// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's thread support: the per-thread
// data block (our verified rand, _set_se_translator, the game settings and
// the time functions read its fields), thread start, std::_Lockit.
//
//   0x0062293a _getptd(): the calling thread's _tiddata (0x74 bytes, layout
//              in msvc6/crt_thread_data.h); made on first use: calloc,
//              TlsSetValue, _initptd 0x622927 (+0x50 = _XcptActTab
//              0x7a6ae8, holdrand +0x14 = 1), thread id at +0, handle +4 =
//              -1; failure is runtime error R6016 (_amsg_exit). Keeps the
//              caller's GetLastError value. cdecl.
//   0x0062279a _beginthreadex(security, stack, start, argument, flags,
//              &id): a new block (calloc, _initptd, handle -1, start +0x48,
//              argument +0x4c), CreateThread with _threadstartex 0x622805;
//              on failure the block is freed, a CreateThread error goes
//              through _dosmaperr, and the result is 0. The new thread
//              stores its block in the TLS slot and its id, calls the
//              per-thread FP hook 0x7a577c (a bare `ret` at 0x61cb23),
//              runs start(argument) inside __except(_XcptFilter) (no signal
//              handlers are set: UnhandledExceptionFilter decides, and an
//              executed handler ends the process with _exit(code)), then
//              _endthreadex 0x6228a1: _freeptd 0x6229a1 frees the block's
//              buffers and the block, ExitThread(result). cdecl.
//   0x0061e6e3 std::_Lockit::_Lockit (thiscall): enters the library's one
//              critical section (made on first use, 0x7e9328 / state
//              0x7e9340); EAX = this.
//   0x0061e77f std::_Lockit::~_Lockit (thiscall): leaves it.
//
// The host keeps its blocks in a TLS slot of its own; the lock is a
// critical section of its own (recursive, as the original's).

#include "game/tables.h"
#include "host/host_mode.h"
#include "msvc6/crt_api_idioms.h"
#include "msvc6/host_crt.h"
#include "msvc6/lockit.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

namespace {

constexpr std::uint32_t kUnknownHandle = 0xffffffffu;
constexpr std::uint32_t kInitialHoldrand = 1;
constexpr DWORD kNoThreadError = 0;

DWORD TlsSlot() {
    static const DWORD slot = TlsAlloc();
    return slot;
}

// _initptd 0x622927.
void InitThreadData(ThreadData* data) {
    data->exceptionActions = &game::g_crtExceptionActions;
    data->holdrand = kInitialHoldrand;
}

// _freeptd 0x6229a1 for a block of the host: its buffers, then the block.
void FreeThreadData(ThreadData* data) {
    host_crt::Release(data->errorMessage);
    host_crt::Release(data->nameBuffer0);
    host_crt::Release(data->nameBuffer1);
    host_crt::Release(data->asctimeBuffer);
    host_crt::Release(data->gmtimeBuffer);
    host_crt::Release(data->convertBuffer);
    if (data->exceptionActions != &game::g_crtExceptionActions) {
        host_crt::Release(const_cast<void*>(data->exceptionActions));
    }
    host_crt::Release(data);
}

// _threadstartex 0x622805's guarded call: _XcptFilter with the default
// signal actions leaves the decision to UnhandledExceptionFilter; an
// executed handler ends the process with the exception code.
std::uint32_t RunThreadBody(ThreadData* data) {
#ifdef S3RE_PORTABLE  // (a fault ends the program by itself there)
    return data->startAddress(data->startArgument);
#else
    __try {
        return data->startAddress(data->startArgument);
    } __except (UnhandledExceptionFilter(GetExceptionInformation())) {
        host_crt::QuickExit(static_cast<std::int32_t>(GetExceptionCode()));
    }
#endif
}

// _threadstartex 0x622805 and _endthreadex 0x6228a1.
DWORD WINAPI ThreadStart(void* parameter) {
    auto* data = static_cast<ThreadData*>(parameter);
    if (!TlsSetValue(TlsSlot(), data)) {
        host_crt::RuntimeErrorExit(host_crt::kRuntimeErrorThread);
    }
    data->threadId = GetCurrentThreadId();
    // The per-thread FP hook (0x7a577c -> 0x61cb23) is a bare `ret`.
    const std::uint32_t result = RunThreadBody(data);
    FreeThreadData(data);
    TlsSetValue(TlsSlot(), nullptr);
    ExitThread(result);
}

struct LockitSection {
    CRITICAL_SECTION section;
    LockitSection() { InitializeCriticalSection(&section); }
};

CRITICAL_SECTION& Lockit() {
    static LockitSection lock;
    return lock.section;
}

}  // namespace

// Purpose: The C runtime's per-thread data (rand's seed, errno, the
// time functions' buffers, the SE translator), made on a thread's first use.
ThreadData* __cdecl HostCrt_GetPtd() {
    const DWORD lastError = GetLastError();
    auto* data = static_cast<ThreadData*>(TlsGetValue(TlsSlot()));
    if (data == nullptr) {
        data = static_cast<ThreadData*>(host_crt::AllocateZeroed(1, sizeof(ThreadData)));
        if (data == nullptr || !TlsSetValue(TlsSlot(), data)) {
            host_crt::RuntimeErrorExit(host_crt::kRuntimeErrorThread);
        }
        InitThreadData(data);
        data->threadId = GetCurrentThreadId();
        data->threadHandle = kUnknownHandle;
    }
    SetLastError(lastError);
    return data;
}

// Purpose: Starts a thread with its own C runtime data (Win32::CThread's
// threads: logic, drawing, network).
std::uintptr_t __cdecl HostCrt_BeginThreadEx(void* security, std::uint32_t stackSize, ThreadFunction start, void* argument,
                                             std::uint32_t flags, std::uint32_t* threadId) {
    DWORD error = kNoThreadError;
    DWORD newThreadId = 0;
    auto* data = static_cast<ThreadData*>(host_crt::AllocateZeroed(1, sizeof(ThreadData)));
    if (data != nullptr) {
        InitThreadData(data);
        data->threadHandle = kUnknownHandle;
        data->startAddress = start;
        data->startArgument = argument;
        HANDLE thread = CreateThread(static_cast<SECURITY_ATTRIBUTES*>(security), stackSize, &ThreadStart, data,
                                     flags, &newThreadId);
        if (thread != nullptr) {
            if (threadId != nullptr) {
                *threadId = newThreadId;  // (a started thread may run before: the game's start suspended)
            }
            return static_cast<std::uintptr_t>(CrtHandleNumber(thread));
        }
        error = GetLastError();
    }
    host_crt::Release(data);
    if (error != kNoThreadError) {
        host_crt::MapOsError(error);
    }
    return 0;
}

// Purpose: std::_Lockit's constructor: takes the one lock of the C++
// library (the shared nodes of every std::map / std::set).
GameLockit* __fastcall HostCrt_LockitEnter(GameLockit* self, void* /*edx*/) {
    EnterCriticalSection(&Lockit());
    return self;
}

// Purpose: std::_Lockit's destructor: gives the library lock back.
void __fastcall HostCrt_LockitLeave(void* /*self*/, void* /*edx*/) {
    LeaveCriticalSection(&Lockit());
}

S3RE_HOST_CRT(0x0062293a, _getptd, HostCrt_GetPtd);
S3RE_HOST_CRT(0x0062279a, _beginthreadex, HostCrt_BeginThreadEx);
S3RE_HOST_CRT(0x0061e6e3, Lockit_Lockit, HostCrt_LockitEnter);
S3RE_HOST_CRT(0x0061e77f, Lockit_destructor, HostCrt_LockitLeave);

namespace host_crt {

ThreadData* CurrentThreadData() {
    return HostCrt_GetPtd();
}

void SetErrno(std::int32_t value) {
    CurrentThreadData()->errnoValue = value;
}

// _dosmaperr 0x6254ba.
void MapOsError(std::uint32_t osError) {
    constexpr std::uint32_t kFirstAccessError = 19;     // ERROR_WRITE_PROTECT
    constexpr std::uint32_t kLastAccessError = 36;      // ERROR_SHARING_BUFFER_EXCEEDED
    constexpr std::uint32_t kFirstExecError = 188;      // ERROR_INVALID_STARTING_CODESEG
    constexpr std::uint32_t kLastExecError = 202;       // ERROR_INFLOOP_IN_RELOC_CHAIN
    constexpr std::int32_t kErrnoExecFormat = 8;        // ENOEXEC
    ThreadData* data = CurrentThreadData();
    data->osErrno = osError;
    for (const game::CrtOsErrorEntry& entry : game::g_crtOsErrors.get()) {
        if (entry.osError == osError) {
            data->errnoValue = entry.errnoValue;
            return;
        }
    }
    if (osError >= kFirstAccessError && osError <= kLastAccessError) {
        data->errnoValue = kErrnoAccess;
    } else if (osError >= kFirstExecError && osError <= kLastExecError) {
        data->errnoValue = kErrnoExecFormat;
    } else {
        data->errnoValue = kErrnoInvalid;
    }
}

}  // namespace host_crt

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (injected build: the original functions run at their addresses,
// with the original C runtime's own TLS slot and heap).
//
// _getptd: in fresh threads, the original's block and the host's block
// (each made on that thread's first call) are compared byte by byte, then
// a second call returns the same block, and the caller's last error is
// kept. _beginthreadex: threads started by each, with and without
// CREATE_SUSPENDED, report their block's fields (start, argument, handle,
// holdrand, the action table, thread id) and their exit code; an
// impossible stack size fails in both with the same errno / _doserrno.
// _Lockit: a second thread must wait while the first holds the lock
// (nested twice), and gets it after; EAX of the constructor.
// _dosmaperr: every Win32 error 0..1000 plus a few large ones.

namespace {

using GetPtdFn = ThreadData*(__cdecl*)();
using BeginThreadExFn = std::uintptr_t(__cdecl*)(void* security, std::uint32_t stackSize, ThreadFunction start, void* argument,
                                                 std::uint32_t flags, std::uint32_t* threadId);
using LockitFn = void*(__fastcall*)(void* self, void* edx);
using DosMapErrFn = void(__cdecl*)(std::uint32_t osError);

const auto OriginalGetPtd = reinterpret_cast<GetPtdFn>(0x0062293a);
const auto OriginalBeginThreadEx = reinterpret_cast<BeginThreadExFn>(0x0062279a);
const auto OriginalLockitEnter = reinterpret_cast<LockitFn>(0x0061e6e3);
const auto OriginalLockitLeave = reinterpret_cast<LockitFn>(0x0061e77f);
const auto OriginalDosMapErr = reinterpret_cast<DosMapErrFn>(0x006254ba);

constexpr DWORD kTestLastError = 0x1234;

struct FreshBlocks {
    std::uint8_t original[sizeof(ThreadData)];
    std::uint8_t host[sizeof(ThreadData)];
    bool sameOriginal;
    bool sameHost;
    DWORD lastErrorOriginal;
    DWORD lastErrorHost;
    DWORD threadId;
    GetPtdFn hostGetPtd;
};

DWORD WINAPI ReadFreshBlocks(void* parameter) {
    auto* out = static_cast<FreshBlocks*>(parameter);
    out->threadId = GetCurrentThreadId();
    SetLastError(kTestLastError);
    ThreadData* a = OriginalGetPtd();
    out->lastErrorOriginal = GetLastError();
    SetLastError(kTestLastError);
    ThreadData* b = out->hostGetPtd();
    out->lastErrorHost = GetLastError();
    std::memcpy(out->original, a, sizeof(ThreadData));
    std::memcpy(out->host, b, sizeof(ThreadData));
    out->sameOriginal = OriginalGetPtd() == a;
    out->sameHost = out->hostGetPtd() == b;
    return 0;
}

void CompareGetPtd(test::Context& ctx, GetPtdFn hostGetPtd) {
    for (int i = 0; i < 8; ++i) {
        FreshBlocks blocks{};
        blocks.hostGetPtd = hostGetPtd;
        HANDLE thread = CreateThread(nullptr, 0, &ReadFreshBlocks, &blocks, 0, nullptr);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        S3RE_EXPECT_MEM_EQ(blocks.original, blocks.host, sizeof(ThreadData));
        S3RE_EXPECT_EQ(reinterpret_cast<ThreadData*>(blocks.host)->threadId, static_cast<std::uint32_t>(blocks.threadId));
        S3RE_EXPECT(blocks.sameOriginal);
        S3RE_EXPECT(blocks.sameHost);
        S3RE_EXPECT_EQ(blocks.lastErrorOriginal, kTestLastError);
        S3RE_EXPECT_EQ(blocks.lastErrorHost, kTestLastError);
    }
}

// What a started thread saw of its block.
struct StartReport {
    ThreadData copy;
    DWORD threadId;
    GetPtdFn getPtd;
    std::uint32_t result;
};

std::uint32_t __stdcall ReportStart(void* parameter) {
    auto* report = static_cast<StartReport*>(parameter);
    report->threadId = GetCurrentThreadId();
    std::memcpy(&report->copy, report->getPtd(), sizeof(ThreadData));
    return report->result;
}

struct StartOutcome {
    bool started;
    DWORD exitCode;
    bool idMatches;
    StartReport report;
    std::int32_t errnoValue;
    std::uint32_t osErrno;
};

StartOutcome StartAndWait(BeginThreadExFn begin, GetPtdFn getPtd, std::uint32_t stackSize, std::uint32_t flags,
                          std::uint32_t result) {
    StartOutcome outcome{};
    outcome.report.getPtd = getPtd;
    outcome.report.result = result;
    std::uint32_t id = 0;
    getPtd()->errnoValue = 0;
    getPtd()->osErrno = 0;
    const std::uintptr_t handle = begin(nullptr, stackSize, &ReportStart, &outcome.report,
                                        flags, &id);
    outcome.started = handle != 0;
    outcome.errnoValue = getPtd()->errnoValue;
    outcome.osErrno = getPtd()->osErrno;
    if (handle != 0) {
        HANDLE thread = reinterpret_cast<HANDLE>(handle);
        if ((flags & CREATE_SUSPENDED) != 0) {
            ResumeThread(thread);
        }
        WaitForSingleObject(thread, INFINITE);
        GetExitCodeThread(thread, &outcome.exitCode);
        CloseHandle(thread);
        outcome.idMatches = id == outcome.report.threadId && outcome.report.copy.threadId == id &&
                            outcome.report.copy.startArgument == &outcome.report;
        outcome.report.copy.threadId = 0;          // differs between the threads
        outcome.report.copy.startArgument = nullptr;  // each call's own report
    }
    return outcome;
}

void CompareBeginThreadEx(test::Context& ctx, BeginThreadExFn hostBegin) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 10; ++i) {
        const std::uint32_t flags = rng.Chance(1, 2) ? CREATE_SUSPENDED : 0;
        const std::uint32_t stack = i == 9 ? 0x7ff00000u : rng.Below(3) * 0x10000;  // the last one fails
        const std::uint32_t result = rng.Next32();
        const StartOutcome a = StartAndWait(OriginalBeginThreadEx, OriginalGetPtd, stack, flags, result);
        const StartOutcome b = StartAndWait(hostBegin, &HostCrt_GetPtd, stack, flags, result);
        if (!S3RE_EXPECT_EQ(a.started, b.started)) {
            continue;
        }
        if (!a.started) {
            S3RE_EXPECT_EQ(a.errnoValue, b.errnoValue);
            S3RE_EXPECT_EQ(a.osErrno, b.osErrno);
            continue;
        }
        S3RE_EXPECT_EQ(a.exitCode, b.exitCode);
        S3RE_EXPECT(a.idMatches);
        S3RE_EXPECT(b.idMatches);
        S3RE_EXPECT_MEM_EQ(&a.report.copy, &b.report.copy, sizeof(ThreadData));
    }
}

// _Lockit: does a second thread wait for the lock held (twice) by this one?
struct LockitProbe {
    LockitFn enter;
    LockitFn leave;
    volatile LONG entered;
    HANDLE ready;
};

DWORD WINAPI TakeLockit(void* parameter) {
    auto* probe = static_cast<LockitProbe*>(parameter);
    std::uint8_t lockit = 0;
    SetEvent(probe->ready);
    probe->enter(&lockit, nullptr);
    InterlockedExchange(&probe->entered, 1);
    probe->leave(&lockit, nullptr);
    return 0;
}

struct LockitOutcome {
    bool returnsThis;
    LONG enteredWhileHeld;
    LONG enteredAfter;
};

LockitOutcome ProbeLockit(LockitFn enter, LockitFn leave) {
    LockitOutcome outcome{};
    LockitProbe probe{enter, leave, 0, CreateEventA(nullptr, TRUE, FALSE, nullptr)};
    std::uint8_t outer = 0;
    std::uint8_t inner = 0;
    outcome.returnsThis = enter(&outer, nullptr) == &outer;
    enter(&inner, nullptr);  // nested, as <xtree> does
    HANDLE thread = CreateThread(nullptr, 0, &TakeLockit, &probe, 0, nullptr);
    WaitForSingleObject(probe.ready, INFINITE);
    Sleep(60);
    outcome.enteredWhileHeld = probe.entered;
    leave(&inner, nullptr);
    leave(&outer, nullptr);
    WaitForSingleObject(thread, 5000);
    outcome.enteredAfter = probe.entered;
    CloseHandle(thread);
    CloseHandle(probe.ready);
    return outcome;
}

void CompareLockit(test::Context& ctx, LockitFn hostEnter, LockitFn hostLeave) {
    const LockitOutcome a = ProbeLockit(OriginalLockitEnter, OriginalLockitLeave);
    const LockitOutcome b = ProbeLockit(hostEnter, hostLeave);
    S3RE_EXPECT_EQ(a.returnsThis, b.returnsThis);
    S3RE_EXPECT_EQ(a.enteredWhileHeld, b.enteredWhileHeld);
    S3RE_EXPECT_EQ(a.enteredAfter, b.enteredAfter);
}

void CompareDosMapErr(test::Context& ctx, void (*hostMap)(std::uint32_t)) {
    ThreadData* original = OriginalGetPtd();
    ThreadData* host = HostCrt_GetPtd();
    for (std::uint32_t error = 0; error < 1100; ++error) {
        const std::uint32_t value = error < 1000 ? error : 0x10000u * (error - 999) + error;
        OriginalDosMapErr(value);
        hostMap(value);
        if (!S3RE_EXPECT_EQ(original->errnoValue, host->errnoValue) ||
            !S3RE_EXPECT_EQ(original->osErrno, host->osErrno)) {
            ctx.Fail(__FILE__, __LINE__, "  _dosmaperr(%u)", value);
            return;
        }
    }
}

// Deliberately wrong versions.
ThreadData* __cdecl WrongGetPtd() {
    ThreadData* data = HostCrt_GetPtd();
    data->holdrand = 0;  // as if _initptd were skipped
    return data;
}

void* __fastcall WrongLockitEnter(void* self, void*) {
    return self;  // no lock at all
}

void __fastcall WrongLockitLeave(void*, void*) {}

void WrongMapOsError(std::uint32_t osError) {
    host_crt::MapOsError(osError == 5 ? 6 : osError);
}

}  // namespace

S3RE_TEST(HostCrtThreads_MatchOriginal) {
    CompareGetPtd(ctx, &HostCrt_GetPtd);
    CompareBeginThreadEx(ctx, &HostCrt_BeginThreadEx);
    CompareLockit(ctx, static_cast<LockitFn>(test::AnyFunction(&HostCrt_LockitEnter)), static_cast<LockitFn>(test::AnyFunction(&HostCrt_LockitLeave)));
    CompareDosMapErr(ctx, &host_crt::MapOsError);
}

S3RE_TEST(HostCrtThreads_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x7D3A0001, true);
    CompareGetPtd(probe, &WrongGetPtd);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 0x7D3A0002, true);
    CompareLockit(probe2, &WrongLockitEnter, static_cast<LockitFn>(test::AnyFunction(&WrongLockitLeave)));
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 0x7D3A0003, true);
    CompareDosMapErr(probe3, &WrongMapOsError);
    S3RE_EXPECT(probe3.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
