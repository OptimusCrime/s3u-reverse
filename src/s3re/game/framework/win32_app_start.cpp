// Start-up and small members of the framework's thread and application classes.

#include "game/framework/win32_app_start.h"
#include "game/framework/win32_checksum.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/framework/framework_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kThreadExceptionMessage = 0x600;      // posted when a thread caught an exception
constexpr std::uint32_t kPeekNoRemove = 0;                    // PM_NOREMOVE
constexpr std::size_t kMessageBytes = sizeof(QueuedMessage);  // 0x1c
constexpr std::uint32_t kExceptionKindInt = 2;
constexpr std::uint32_t kExceptionKindChar = 3;
constexpr char kThrownChar = 'a';

std::uint32_t CreateMessageQueue() {
    alignas(void*) std::uint8_t message[kMessageBytes];
    return static_cast<std::uint32_t>(LookForMessage(message, nullptr, 0, 0, kPeekNoRemove));
}

}  // namespace

std::uint64_t Win32_CApplication_ChecksumCode(framework::CApplication* self);
std::uint32_t Win32_CThread_ThreadProcedure(void* parameter);

S3RE_METHOD(0x00610370, framework::CThread::OnStart);
S3RE_METHOD(0x0060f430, framework::CMessagedThread::OnStart);
S3RE_METHOD(0x0060f470, framework::CMessagedThread::Main);
S3RE_METHOD(0x0060f880, framework::CWindowedApp::OnStart);
S3RE_METHOD(0x0060f8b0, framework::CWindowedApp::OnException);
S3RE_METHOD(0x0060f940, framework::CWindowedApp::OnThreadMessage);
S3RE_METHOD(0x0060ec00, framework::CThread::Equal);
S3RE_FUNCTION(0x0060eff0, Win32_CApplication_ChecksumCode);
S3RE_FUNCTION(0x0060ec20, Win32_CThread_ThreadProcedure);

// Start-up of every framework thread. (The original turned Windows' exceptions in the thread, access violations and the
// like, into the framework's C++ exception here; with us such a fault ends the program.)
void framework::CThread::OnStart() {}

// Start-up of a thread with a message queue: the thread start-up, then its Windows message queue is created, then
// whoever started the thread is told that it runs.
void framework::CMessagedThread::OnStart() {
    framework::CThread::OnStart();
    CreateMessageQueue();
    if (startedEvent.handle == nullptr) {  // (not started by CMessagedThread::Start)
        return;
    }
    startedEvent.Set();
}

// The body of a thread with a message queue: its message loop.
std::uint32_t framework::CMessagedThread::Main() { return Run(); }

// Start-up of a windowed application's thread: its Windows message queue first, then the thread start-up.
void framework::CWindowedApp::OnStart() {
    CreateMessageQueue();
    framework::CThread::OnStart();
}

// An exception that another thread caught and posted to the application thread is thrown again here, so it reaches the
// application's error report.
std::uint32_t framework::CWindowedApp::OnException(std::uint32_t kind, std::uintptr_t exception) {
    DebugLog(texts::kWindowedAppOnException);
    switch (kind) {
    case 0:
    case 1: throw reinterpret_cast<framework::CException*>(exception);
    case kExceptionKindInt: throw 0;
    case kExceptionKindChar: throw kThrownChar;
    default: return kind;
    }
}

// The application thread's handling of thread messages: the "exception in a thread" message is passed to OnException.
std::uint32_t framework::CWindowedApp::OnThreadMessage(std::uint32_t message, std::uintptr_t wParam,
                                                       std::uintptr_t lParam) {
    if (message != kThreadExceptionMessage) {
        return 0;
    }
    // x64-ok: a number, no address
    return OnException(static_cast<std::uint32_t>(wParam), lParam);
}

// Two thread objects are the same thread (the same thread id).
std::uint32_t framework::CThread::Equal(const void* other) {
    return threadId == static_cast<const framework::CThread*>(other)->threadId ? 1 : 0;
}

// The entry point of every framework thread: runs the thread's Execute (start-up, body, end) and returns its exit code.
std::uint32_t Win32_CThread_ThreadProcedure(void* parameter) {
    auto* const thread = static_cast<framework::CThread*>(parameter);  // (what CThread::Start passes)
    DebugLog(texts::kThreadStarted);
    const std::uint32_t result = thread->Execute();
    DebugLog(texts::kThreadEnded);
    return result;
}

// A checksum of the game's own code (probably a tamper check; CConsoleThread::OnStart keeps it).
std::uint64_t Win32_CApplication_ChecksumCode(framework::CApplication* self) {
    return Win32_ChecksumModuleCode(self->instance);
}

}  // namespace s3re::game
