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
// The host's blocks and lock are the C++ library's: a thread_local pointer
// and a std::recursive_mutex (the original's is recursive too).

#include "game/tables.h"
#include "host/host_mode.h"
#include "msvc6/crt_api_idioms.h"
#include "msvc6/host_crt.h"
#include "msvc6/lockit.h"
#include "system/c_library.h"

#include <cstdint>
#include <cstring>
#include <mutex>

namespace s3re::msvc6 {

namespace {

constexpr std::uint32_t kUnknownHandle = 0xffffffffu;
constexpr std::uint32_t kInitialHoldrand = 1;
constexpr std::uint32_t kNoThreadError = 0;

thread_local ThreadData* t_threadData = nullptr;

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
// signal actions leaves the decision to the system (UnhandledExceptionFilter); a fault
// ends the process with its code.
void EndByFault(std::uint32_t code) {
    host_crt::QuickExit(static_cast<std::int32_t>(code));
}

// _threadstartex 0x622805 and _endthreadex 0x6228a1.
std::uint32_t __stdcall ThreadStart(void* parameter) {
    auto* data = static_cast<ThreadData*>(parameter);
    t_threadData = data;
    data->threadId = ThisThreadNumber();
    // The per-thread FP hook (0x7a577c -> 0x61cb23) is a bare `ret`.
    const std::uint32_t result = RunThreadBody(data->startAddress, data->startArgument, &EndByFault);
    FreeThreadData(data);
    t_threadData = nullptr;
    return result;
}

std::recursive_mutex& Lockit() {
    static std::recursive_mutex lock;
    return lock;
}

}  // namespace

// Purpose: The C runtime's per-thread data (rand's seed, errno, the
// time functions' buffers, the SE translator), made on a thread's first use.
ThreadData* __cdecl HostCrt_GetPtd() {
    const std::uint32_t lastError = LastSystemError();
    ThreadData* data = t_threadData;
    if (data == nullptr) {
        data = static_cast<ThreadData*>(host_crt::AllocateZeroed(1, sizeof(ThreadData)));
        if (data == nullptr) {
            host_crt::RuntimeErrorExit(host_crt::kRuntimeErrorThread);
        }
        t_threadData = data;
        InitThreadData(data);
        data->threadId = ThisThreadNumber();
        data->threadHandle = kUnknownHandle;
    }
    SetLastSystemError(lastError);
    return data;
}

// Purpose: Starts a thread with its own C runtime data (Win32::CThread's
// threads: logic, drawing, network).
std::uintptr_t __cdecl HostCrt_BeginThreadEx(void* security, std::uint32_t stackSize, ThreadFunction start, void* argument,
                                             std::uint32_t flags, std::uint32_t* threadId) {
    std::uint32_t error = kNoThreadError;
    auto* data = static_cast<ThreadData*>(host_crt::AllocateZeroed(1, sizeof(ThreadData)));
    if (data != nullptr) {
        InitThreadData(data);
        data->threadHandle = kUnknownHandle;
        data->startAddress = start;
        data->startArgument = argument;
        // (a started thread may run before its number is told: the game's start suspended)
        void* const thread = StartThread(security, stackSize, &ThreadStart, data, flags, threadId);
        if (thread != nullptr) {
            return static_cast<std::uintptr_t>(CrtHandleNumber(thread));
        }
        error = LastSystemError();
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
    Lockit().lock();
    return self;
}

// Purpose: std::_Lockit's destructor: gives the library lock back.
void __fastcall HostCrt_LockitLeave(void* /*self*/, void* /*edx*/) {
    Lockit().unlock();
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

}  // namespace s3re::msvc6
