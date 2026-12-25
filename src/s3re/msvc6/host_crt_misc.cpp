// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's fatal-error paths.
//
//   0x0061f061 _purecall(): _amsg_exit(25): the runtime error R6025 ("pure
//              virtual function call"), then _exit(255) through _aexit_rtn
//              0x7a5a30. 240 vtable slots of S3.EXE point here. cdecl.
//   0x006244ac terminate(): calls the thread's terminate handler (ptd
//              +0x60, set_terminate) if there is one, inside a __try that
//              swallows anything it raises, then abort 0x62af90: the
//              runtime error R6010 ("abnormal program termination"),
//              raise(SIGABRT), whose default action is _exit(3). cdecl.
//
// The report (_NMSG_WRITE 0x62a103): the text of the code from the table
// 0x7a6b70 (codes without one: nothing; code 0 makes the original read
// the word after the table, {0, 0x80000000}, and crash on that text: the
// host shows nothing, no caller passes 0). __app_type 1 (console), or 0 with
// __error_mode 1, writes it to the standard error handle; otherwise (the
// game: __app_type 0, __error_mode 2) a message box, except for code 252:
// "Runtime Error!\n\nProgram: " + the program's path (from
// GetModuleFileNameA, "<program name unknown>" if that fails; paths of 60
// characters or more shown as "..." + their last 56) + "\n\n" + the text,
// caption "Microsoft Visual C++ Runtime Library", MB_OK | MB_ICONHAND |
// MB_SETFOREGROUND | MB_TASKMODAL, owned by the active window's last popup
// (__crtMessageBoxA 0x62c25f).

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "host/host_mode.h"
#include "msvc6/catch_match.h"
#include "msvc6/host_crt.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

namespace {

namespace texts = game::texts;

constexpr std::int32_t kConsoleApp = 1;           // _CONSOLE_APP
constexpr std::int32_t kUnknownApp = 0;           // _UNKNOWN_APP
constexpr std::int32_t kErrorToStderr = 1;        // _OUT_TO_STDERR
constexpr std::int32_t kNoMessageBoxCode = 252;   // _RT_CRNL
constexpr std::size_t kProgramBufferSize = 260;   // MAX_PATH
constexpr std::size_t kMessageBufferSize = 160;
constexpr std::size_t kLongestShownPath = 60;     // with its terminator
constexpr std::size_t kShownPathTail = 59;        // "..." + the last 56 characters
constexpr std::size_t kEllipsisLength = 3;
constexpr UINT kMessageBoxStyle = MB_OK | MB_ICONHAND | MB_SETFOREGROUND | MB_TASKMODAL;  // 0x12010
constexpr std::int32_t kAbortExitCode = 3;
constexpr std::int32_t kRuntimeErrorExitCode = 255;

// __crtMessageBoxA 0x62c25f.
int __cdecl ShowMessageBox(const char* text, const char* caption, std::uint32_t style) {
    HWND owner = GetActiveWindow();
    if (owner != nullptr) {
        owner = GetLastActivePopup(owner);
    }
    return MessageBoxA(owner, text, caption, style);
}

// What the tests replace: the message box, the report of _amsg_exit and
// abort.
using MessageBoxFn = int(__cdecl*)(const char* text, const char* caption, std::uint32_t style);
using ReportFn = void (*)(std::int32_t code);
using AbortFn = void (*)();
MessageBoxFn g_messageBox = &ShowMessageBox;
ReportFn g_report = &host_crt::ReportRuntimeError;

// abort 0x62af90: the report, then raise(SIGABRT): its default action
// (no handler is ever set) is _exit(3).
void Abort() {
    g_report(host_crt::kRuntimeErrorAbort);
    host_crt::QuickExit(kAbortExitCode);
}
AbortFn g_abort = &Abort;

using TerminateHandlerFn = void(__cdecl*)();

// The handler call of terminate: whatever it raises is swallowed.
void CallTerminateHandler(TerminateHandlerFn handler) {
#ifdef S3RE_PORTABLE
    try {
        handler();
    } catch (...) {
    }
#else
    __try {
        handler();
    } __except (kCaught) {
    }
#endif
}

}  // namespace

// Purpose: What a call of a pure virtual function ends in: the runtime
// error R6025 and the end of the program.
void __cdecl HostCrt_Purecall() {
    host_crt::RuntimeErrorExit(host_crt::kRuntimeErrorPureVirtual);
}

// Purpose: std::terminate: the thread's terminate handler, if any, then
// abort (an unhandled C++ exception ends here).
void __cdecl HostCrt_Terminate() {
    ThreadData* data = host_crt::CurrentThreadData();
    if (data->terminateHandler != nullptr) {
        CallTerminateHandler(data->terminateHandler);
    }
    g_abort();
}

S3RE_HOST_CRT(0x0061f061, _purecall, HostCrt_Purecall);
S3RE_HOST_CRT(0x006244ac, terminate, HostCrt_Terminate);

namespace host_crt {

void ReportRuntimeError(std::int32_t code) {
    const game::CrtRuntimeErrorText* entry = nullptr;
    for (const game::CrtRuntimeErrorText& candidate : game::g_crtRuntimeErrorTexts.get()) {
        if (candidate.code == code) {
            entry = &candidate;
            break;
        }
    }
    if (entry == nullptr) {
        return;
    }
    const std::int32_t appType = game::g_crtAppType;
    if (appType == kConsoleApp || (appType == kUnknownApp && game::g_crtErrorMode == kErrorToStderr)) {
#ifdef S3RE_PORTABLE
        std::fputs(entry->text, stderr);
#else
        DWORD written = 0;
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), entry->text, static_cast<DWORD>(std::strlen(entry->text)), &written,
                  nullptr);
#endif
        return;
    }
    if (code == kNoMessageBoxCode) {
        return;
    }
    char program[kProgramBufferSize];
    if (GetModuleFileNameA(nullptr, program, static_cast<DWORD>(kProgramBufferSize)) == 0) {
        std::strcpy(program, texts::kCrtUnknownProgram);
    }
    char* shown = program;
    const std::size_t length = std::strlen(program);
    if (length + 1 > kLongestShownPath) {
        shown = program + length - kShownPathTail;
        std::memcpy(shown, texts::kCrtEllipsis.c_str(), kEllipsisLength);
    }
    char message[kMessageBufferSize];
    std::strcpy(message, texts::kCrtRuntimeError);
    std::strcat(message, shown);
    std::strcat(message, texts::kCrtBlankLine);
    std::strcat(message, entry->text);
    g_messageBox(message, texts::kCrtRuntimeLibrary, kMessageBoxStyle);
}

void RuntimeErrorExit(std::int32_t code) {
    // __app_type is never _CONSOLE_APP here, so no _FF_MSGBANNER first.
    g_report(code);
    game::g_crtExitRoutine.get()(kRuntimeErrorExitCode);
    QuickExit(kRuntimeErrorExitCode);  // _aexit_rtn is _exit: not reached
}

}  // namespace host_crt

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (injected build). The report: the original _NMSG_WRITE with its
// message box call (0x62c25f) sent to a recorder, against the host's with
// its message box replaced, for every code 0..300 and a few others.
// _purecall: the original with _NMSG_WRITE recorded and _aexit_rtn pointed
// at a fake exit that raises an exception, against the host's (same fake
// exit, its report recorded). terminate: a thread terminate handler that
// returns, one that raises (swallowed), none; abort replaced by a fake that
// raises an exception, recorded for both.

namespace {

using ReportCodeFn = void(__cdecl*)(std::int32_t code);
using VoidFn = void(__cdecl*)();

const auto OriginalReport = reinterpret_cast<ReportCodeFn>(0x0062a103);
const auto OriginalPurecall = reinterpret_cast<VoidFn>(0x0061f061);
const auto OriginalTerminate = reinterpret_cast<VoidFn>(0x006244ac);
constexpr std::uintptr_t kMessageBoxAddress = 0x0062c25f;  // __crtMessageBoxA
constexpr std::uintptr_t kReportAddress = 0x0062a103;      // _NMSG_WRITE
constexpr std::uintptr_t kAbortAddress = 0x0062af90;       // abort

constexpr DWORD kFakeExitException = 0xE0FA4E01;
constexpr DWORD kFakeAbortException = 0xE0FA4E02;
constexpr DWORD kHandlerException = 0xE0FA4E03;

struct Recorded {
    int calls;
    char text[kMessageBufferSize + 64];
    char caption[64];
    std::uint32_t style;
    std::int32_t reportCode;
    std::int32_t exitCode;
    int handlerCalls;
    int aborts;
};
Recorded g_recorded;

int __cdecl RecordMessageBox(const char* text, const char* caption, std::uint32_t style) {
    ++g_recorded.calls;
    std::strncpy(g_recorded.text, text, sizeof(g_recorded.text) - 1);
    std::strncpy(g_recorded.caption, caption, sizeof(g_recorded.caption) - 1);
    g_recorded.style = style;
    return IDOK;
}

void __cdecl RecordReport(std::int32_t code) {
    g_recorded.reportCode = code;
}

void __cdecl FakeExit(std::int32_t code) {
    g_recorded.exitCode = code;
    RaiseException(kFakeExitException, 0, 0, nullptr);
}

void __cdecl FakeAbort() {
    ++g_recorded.aborts;
    RaiseException(kFakeAbortException, 0, 0, nullptr);
}

void __cdecl ReturningHandler() {
    ++g_recorded.handlerCalls;
}

void __cdecl RaisingHandler() {
    ++g_recorded.handlerCalls;
    RaiseException(kHandlerException, 0, 0, nullptr);
}

DWORD CallCatching(VoidFn function) {
    __try {
        function();
    } __except (GetExceptionCode() == kFakeExitException || GetExceptionCode() == kFakeAbortException
                    ? EXCEPTION_EXECUTE_HANDLER
                    : EXCEPTION_CONTINUE_SEARCH) {
        return GetExceptionCode();
    }
    return 0;
}

void CompareReports(test::Context& ctx, ReportFn hostReport) {
    test::ScopedJump box(kMessageBoxAddress, reinterpret_cast<const void*>(&RecordMessageBox));
    const MessageBoxFn savedBox = g_messageBox;
    g_messageBox = &RecordMessageBox;
    for (std::int32_t code = -2; code < 1100; ++code) {
        // 0 matches the original's search end (the word after the table,
        // {0, 0x80000000}): the original then reads its text at 0x80000000.
        if ((code > 300 && code < 1000) || code == 0) {
            continue;
        }
        g_recorded = {};
        OriginalReport(code);
        const Recorded a = g_recorded;
        g_recorded = {};
        hostReport(code);
        const Recorded b = g_recorded;
        if (!S3RE_EXPECT_EQ(a.calls, b.calls) || !S3RE_EXPECT(std::strcmp(a.text, b.text) == 0) ||
            !S3RE_EXPECT(std::strcmp(a.caption, b.caption) == 0) || !S3RE_EXPECT_EQ(a.style, b.style)) {
            ctx.Fail(__FILE__, __LINE__, "  code %d: \"%s\" / \"%s\"", code, a.text, b.text);
            break;
        }
    }
    g_messageBox = savedBox;
}

void ComparePurecall(test::Context& ctx, VoidFn hostPurecall) {
    const game::CrtExitFn savedExit = game::g_crtExitRoutine;
    game::g_crtExitRoutine = &FakeExit;
    Recorded a{};
    {
        test::ScopedJump report(kReportAddress, reinterpret_cast<const void*>(&RecordReport));
        g_recorded = {};
        S3RE_EXPECT_EQ(CallCatching(OriginalPurecall), kFakeExitException);
        a = g_recorded;
    }
    const ReportFn savedReport = g_report;
    g_report = &RecordReport;
    g_recorded = {};
    S3RE_EXPECT_EQ(CallCatching(hostPurecall), kFakeExitException);
    const Recorded b = g_recorded;
    g_report = savedReport;
    game::g_crtExitRoutine = savedExit;
    S3RE_EXPECT_EQ(a.reportCode, b.reportCode);
    S3RE_EXPECT_EQ(a.exitCode, b.exitCode);
}

void CompareTerminate(test::Context& ctx, VoidFn hostTerminate) {
    ThreadData* original = CrtGetPtd();
    ThreadData* host = host_crt::CurrentThreadData();
    const TerminateHandlerFn savedOriginal = original->terminateHandler;
    const TerminateHandlerFn savedHost = host->terminateHandler;
    const AbortFn savedAbort = g_abort;
    const TerminateHandlerFn handlers[] = {nullptr, &ReturningHandler, &RaisingHandler};
    for (const TerminateHandlerFn handler : handlers) {
        original->terminateHandler = handler;
        host->terminateHandler = handler;
        Recorded a{};
        {
            test::ScopedJump abort(kAbortAddress, reinterpret_cast<const void*>(&FakeAbort));
            g_recorded = {};
            S3RE_EXPECT_EQ(CallCatching(OriginalTerminate), kFakeAbortException);
            a = g_recorded;
        }
        g_abort = static_cast<AbortFn>(test::AnyFunction(&FakeAbort));
        g_recorded = {};
        S3RE_EXPECT_EQ(CallCatching(hostTerminate), kFakeAbortException);
        const Recorded b = g_recorded;
        g_abort = savedAbort;
        S3RE_EXPECT_EQ(a.handlerCalls, b.handlerCalls);
        S3RE_EXPECT_EQ(a.aborts, b.aborts);
    }
    original->terminateHandler = savedOriginal;
    host->terminateHandler = savedHost;
}

// Deliberately wrong versions.
void WrongReport(std::int32_t code) {
    if (code == host_crt::kRuntimeErrorPureVirtual) {
        g_messageBox(texts::kCrtRuntimeError, texts::kCrtRuntimeLibrary, kMessageBoxStyle);
        return;
    }
    host_crt::ReportRuntimeError(code);
}

void __cdecl WrongTerminate() {
    g_abort();  // never calls the handler
}

}  // namespace

S3RE_TEST(HostCrtMisc_MatchOriginal) {
    CompareReports(ctx, &host_crt::ReportRuntimeError);
    ComparePurecall(ctx, &HostCrt_Purecall);
    CompareTerminate(ctx, &HostCrt_Terminate);
}

S3RE_TEST(HostCrtMisc_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x3B5C0001, true);
    CompareReports(probe, &WrongReport);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 0x3B5C0002, true);
    CompareTerminate(probe2, &WrongTerminate);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
