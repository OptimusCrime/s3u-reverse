// Thread and application members of the framework.

#include "game/framework/win32_app_members.h"
#include "game/framework/win32_detach_module.h"
#include "game/framework/win32_thread_members.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/game_new.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLineDetach = 290;    // Classes.cpp
constexpr std::uint32_t kTimeoutStart = 0;    // GetTimeout's kind for the thread start
constexpr std::uint32_t kDetachAll = 0x1f1f;  // DetachModule's flags
constexpr std::uint32_t kDetachSome = 0x1f09;

}  // namespace

void Win32_CApplication_DetachFromMedium(framework::CApplication* self, std::uint32_t all);
S3RE_METHOD(0x005b5f60, framework::CGameThread::CGameThread);
S3RE_METHOD(0x0060f390, framework::CMessagedThread::Start);
S3RE_FUNCTION(0x0060edb0, Win32_CApplication_DetachFromMedium);

namespace {

struct S3RE_NO_VTABLE GameThreadPart : framework::CGameThread {
    void Step() override {}
};

}  // namespace

// Constructor of the game's threads' base class (logic, draw, network): not active, no requests, the event it waits on
// while inactive and the critical section that guards the requests.
framework::CGameThread::CGameThread()
    : CThread(0, 0), active(0), wait_inactive(0), requests(0), stop_result(0), com_count(0) {
    event.Create(0, 1, 1, 0);
}

// Starts a thread that has a message queue and waits until the new thread has created it (so that messages can be
// posted to it at once).
std::uint32_t framework::CMessagedThread::Start(void* parent) {
    auto* const thread = this;
    thread->startedEvent.Create(nullptr, 0, 0, nullptr);
    framework::CThread* const threadPart = thread;
    threadPart->Start(static_cast<framework::CThread*>(parent));
    const std::uint32_t timeout = Win32_GetTimeout(kTimeoutStart);
    thread->startedEvent.Wait(timeout, 1);
    return thread->startedEvent.Close();
}

// Copies the game's executable into memory (all of it, or only some sections) so that the CD can be taken out while the
// game runs.
void Win32_CApplication_DetachFromMedium(framework::CApplication* self, std::uint32_t all) {
    const auto result = static_cast<std::int32_t>(
        Win32_DetachModule(self->instance, static_cast<std::uint8_t>(all) != 0 ? kDetachAll : kDetachSome));
    if (result < 0) {
        std::string message = texts::kEmpty.c_str();
        Win32_ThrowHResult(texts::kErrorCheck.c_str(), texts::kClassesFile.c_str(), kLineDetach, result, &message);
    }
}

}  // namespace s3re::game
