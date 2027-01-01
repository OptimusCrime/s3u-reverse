// The destructors of the framework's threads, waitables and handles.

#include "system/threads.h"
#include "game/framework/thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/replacements.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint8_t kThreadRunning = 4;  // in CThread::state
constexpr std::uint32_t kThreadVerifyLine = 63;

template <typename Object>
Object* ObjectOf(framework::CWin32Handle* self) {
    return framework::ObjectOfHandle<Object>(self);
}

}  // namespace

framework::CWin32Handle::~CWin32Handle() noexcept(false) { framework::CWin32Handle::Close(); }

framework::CWin32Waitable::~CWin32Waitable() noexcept(false) {
    if (bag != nullptr) {
        bag->Clear();  // (the waitable itself is in it)
    }
}

framework::CThread::~CThread() noexcept(false) {
    if ((state & kThreadRunning) != 0) {
        Win32_ThrowAssertmentFailed(texts::kThreadDestroyedRunning.c_str(), texts::kClassesFile.c_str(),
                                    kThreadVerifyLine);
    }
}

// Frees a Windows critical section.
framework::CCriticalSection::~CCriticalSection() { DropLock(this); }

framework::CGameThread::~CGameThread() noexcept(false) {
    if (com_count != 0) {
        DebugLog(texts::kGameThreadCoInitOpen);
    }
}

S3RE_METHOD(0x0060d660, framework::CCriticalSection::~CCriticalSection);

}  // namespace s3re::game
