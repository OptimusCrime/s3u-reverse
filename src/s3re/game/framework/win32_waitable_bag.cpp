// The waits for several objects at once.

#include "game/framework/win32_throwers.h"
#include "game/framework/win32_waitable_bag.h"
#include "game/framework/exceptions.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/strings.h"
#include "system/program.h"
#include "system/threads.h"
#include "system/windowing.h"
#include "game/framework/thread_layout.h"
#include "system/compiler.h"

#include <cstdint>
#include <string>
#include <vector>

namespace s3re::game {

using framework::CWaitableBag;
using framework::CWin32Waitable;
using framework::Win32Handle;

namespace {

constexpr std::uint32_t kWaitTimeout = 0x102;  // WAIT_TIMEOUT
constexpr std::uint32_t kLineErrorCheck = 260;
constexpr std::uint32_t kProcessMessageQuit = 1;  // ProcessMessage: WM_QUIT came

// The waitables' handles.
std::vector<Win32Handle> CollectHandles(CWaitableBag* bag) {
    std::vector<Win32Handle> handles;
    for (const CWin32Waitable* const waitable : *bag) {
        handles.push_back(waitable->GetHandle());
    }
    return handles;
}

[[noreturn]] void ThrowWaitTimeout() { throw new framework::CTimeout(texts::kWaitForXYZ.c_str()); }

// A failed wait (a result beyond the handles) throws the last error, if there is one.
void CheckLastError(const char* file) {
    if (LastSystemError() == 0) {
        return;
    }
    std::string location(texts::kEmpty.c_str());
    Win32_ThrowWin32Error(texts::kErrorCheck.c_str(), file, kLineErrorCheck, LastSystemError(), &location);
}

// The checks after a wait that was not a message: the element r (the last
// one for a result beyond them), or null in an empty bag.
CWin32Waitable* WaitableAt(CWaitableBag* bag, std::uint32_t r, const char* file = texts::kSynchronizeIppFile.c_str()) {
    if (r == kWaitTimeout) {
        ThrowWaitTimeout();
    }
    if (r >= bag->size()) {
        CheckLastError(file);
    }
    return bag->ValueAt(static_cast<std::int32_t>(r));
}

std::uint32_t WaitForAny(CWaitableBag* bag, const Win32Handle* handles, std::uint32_t timeout, std::uint32_t wakeMask) {
    return WaitForSeveralOrInput(bag->size(), handles, 0, timeout, wakeMask);
}

}  // namespace

// Waits until one of the waitables in the bag is signalled while handing the window messages that arrive meanwhile to
// the message queue; returns that waitable.
CWin32Waitable* Win32_CWin32WaitableBag_WaitForDispatchingMessages(CWaitableBag* self, framework::CMessageQueue* queue,
                                                                   std::uint32_t timeout, std::uint32_t wakeMask) {
    const std::vector<Win32Handle> handles = CollectHandles(self);
    CWin32Waitable* result = nullptr;
    bool quit = false;
    std::int32_t exitCode = 0;  // (only read after a WM_QUIT)
    while (result == nullptr) {
        const std::uint32_t r = WaitForAny(self, handles.data(), timeout, wakeMask);
        if (r == self->size()) {
            DebugLog(texts::kMsgWaitForMessageDetected);
            std::uint32_t code = 0;
            if (queue->ProcessMessage(&code) == kProcessMessageQuit) {
                quit = true;
                exitCode = static_cast<std::int32_t>(code);
            }
            continue;
        }
        result = WaitableAt(self, r);
    }
    if (quit) {
        PostQuit(exitCode);
    }
    return result;
}

// Waits once until one of the waitables in the bag is signalled (returns it) or a window message arrives (returns
// null).
CWin32Waitable* Win32_CWin32WaitableBag_MsgWaitFor(CWaitableBag* self, std::uint32_t timeout, std::uint32_t wakeMask) {
    const std::vector<Win32Handle> handles = CollectHandles(self);
    CWin32Waitable* result = nullptr;
    const std::uint32_t r = WaitForAny(self, handles.data(), timeout, wakeMask);
    if (r != self->size()) {
        result = WaitableAt(self, r);
    }
    return result;
}

// Waits until one of the waitables in the bag is signalled and returns it; on a timeout throws a CTimeout or returns
// null. The logic thread waits for its next tick with it.
CWin32Waitable* Win32_CWin32WaitableBag_WaitFor(CWaitableBag* self, std::uint32_t timeout,
                                                std::uint32_t throwOnTimeout) {
    const std::vector<Win32Handle> handles = CollectHandles(self);
    CWin32Waitable* result = nullptr;
    const std::uint32_t r = WaitForSeveral(self->size(), handles.data(), 0, timeout);
    if (r == kWaitTimeout) {
        if (static_cast<std::uint8_t>(throwOnTimeout) != 0) {
            ThrowWaitTimeout();
        }
    } else {
        result = WaitableAt(self, r, texts::kSynchronizeIpp.c_str());
    }
    return result;
}

S3RE_FUNCTION(0x00463100, Win32_CWin32WaitableBag_WaitFor);
S3RE_FUNCTION(0x0060da30, Win32_CWin32WaitableBag_WaitForDispatchingMessages);
S3RE_FUNCTION(0x0060dcd0, Win32_CWin32WaitableBag_MsgWaitFor);

}  // namespace s3re::game
