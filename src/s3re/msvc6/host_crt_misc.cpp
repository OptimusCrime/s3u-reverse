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
#include "system/c_library.h"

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
constexpr std::int32_t kAbortExitCode = 3;
constexpr std::int32_t kRuntimeErrorExitCode = 255;

// __crtMessageBoxA 0x62c25f.
int __cdecl ShowMessageBox(const char* text, const char* caption, std::uint32_t style) {
    return ShowErrorBox(text, caption, style);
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
        WriteToErrorOutput(entry->text);
        return;
    }
    if (code == kNoMessageBoxCode) {
        return;
    }
    char program[kProgramBufferSize];
    if (!ProgramPath(program, kProgramBufferSize)) {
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
    g_messageBox(message, texts::kCrtRuntimeLibrary, kErrorBoxStyle);
}

void RuntimeErrorExit(std::int32_t code) {
    // __app_type is never _CONSOLE_APP here, so no _FF_MSGBANNER first.
    g_report(code);
    game::g_crtExitRoutine.get()(kRuntimeErrorExitCode);
    QuickExit(kRuntimeErrorExitCode);  // _aexit_rtn is _exit: not reached
}

}  // namespace host_crt

}  // namespace s3re::msvc6
