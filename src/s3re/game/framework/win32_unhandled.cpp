// The framework's handlers of an exception that nobody caught in a thread (Win32\Classes.cpp): CThread::Execute
// passes it on as a kind (UnhandledKind, exceptions.h) and, for a CException, the object.
//
// Win32::CThread::HandleUnhandledException (0x0060e5e0), Win32::CApplication::HandleUnhandledException (0x0060f010).

#include "game/strings.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/win32_api_idioms.h"
#include "system/compiler.h"
#include "system/windowing.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>
#include <memory>

namespace s3re::host {
void HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageUnhandledException = 0x600;             // posted to the parent thread
constexpr std::uint32_t kErrorBoxStyle = kBoxError | kBoxInFrontOfAll;  // 0x1010
constexpr int kExitCode = -1;

[[noreturn]] void ExitProcessNow() {
    host::HostExit(kExitCode);
    S3RE_UNREACHABLE();
}

void ShowErrorBox(const char* text) { AskUser(nullptr, text, texts::kErrorTitle.c_str(), kErrorBoxStyle); }

// The thread to tell about the exception (0x60e6a1): the parent if it is a
// messaged thread, else the application's messaged-thread part, else none.
framework::CMessagedThread* FindMessagedThread(const framework::CThread* thread) {
    auto* const parent = thread->unk24;
    if (parent != nullptr && parent->IsMessagedThread() != 0) {
        auto* const messaged = dynamic_cast<framework::CMessagedThread*>(parent);
        if (messaged != nullptr) {
            return messaged;
        }
    }
    // The application's CThread part: its virtual base (vbtable at +4).
    framework::CApplication* const app = g_app;
    auto* const appThread = static_cast<framework::CThread*>(app);
    if (appThread->IsMessagedThread() == 0) {
        return nullptr;
    }
    // (The conversion to the part at +0xc keeps a null application null.)
    return static_cast<framework::CWindowedApp*>(g_app.get());
}

// The message for an exception nobody is told about (0x60e765 / 0x60f055):
// the exception's description (the exception is deleted), or the text of the other kinds.
void DescribeForReport(std::string* message, std::uint32_t kind, void* exception) {
    switch (kind) {
    case framework::kUnhandledException: {
        const std::unique_ptr<framework::CException> thrown(static_cast<framework::CException*>(exception));
        *message = thrown->Describe();
        break;
    }
    case framework::kUnhandledOutOfMemory:
    case framework::kUnhandledUnknown: {
        const char* const text = kind == framework::kUnhandledOutOfMemory ? texts::kNoMemoryForExceptionHandling.c_str()
                                                                          : texts::kUnknownExceptionShouldnt.c_str();
        *message = text;
        break;
    }
    default: break;
    }
}

}  // namespace

S3RE_METHOD(0x0060e5e0, framework::CThread::HandleUnhandledException);
S3RE_METHOD(0x0060f010, framework::CApplication::HandleUnhandledException);

// Purpose: reports an exception that ended a framework thread: tells the
// parent (or the application) thread by a message so that it can react;
// without one, writes the description to the error stream.
void framework::CThread::HandleUnhandledException(std::uint32_t kind, void* exception) {
    std::string message;
    if (kind != framework::kUnhandledException) {
        DebugLog(texts::kThreadUnknownException);
    }

    if (framework::CMessagedThread* const target = FindMessagedThread(this); target != nullptr) {
        target->Post(kMessageUnhandledException, kind,
                     static_cast<std::uintptr_t>(framework::MessageParameterOf(exception)));
        return;
    }

    DescribeForReport(&message, kind, exception);
    std::cerr << message.c_str() << std::endl;
}

// Purpose: the application's last resort for an exception nobody caught:
// shows its description in an error box and ends the process.
void framework::CApplication::HandleUnhandledException(std::uint32_t kind, void* exception) {
    std::string message;
    DebugLog(texts::kApplicationTerminating);
    DescribeForReport(&message, kind, exception);
    ShowErrorBox(message.c_str());
    ExitProcessNow();
}

}  // namespace s3re::game
