// The waits of Win32::CWin32WaitableBag<CWin32Waitable> (Win32\
// synchronize.ipp; wip/console-r13), the bag a CWin32Waitable builds for
// its message-dispatching waits (win32_waitable_wait.cpp). The bag
// holds the objects in the order they came.
//
// Both first collect the waitables' handles (+8).
//
// CWin32WaitableBag::WaitForDispatchingMessages (0x0060da30):
//   (CMessageQueue* queue, timeout, wakeMask) ret 0Ch -> the signalled
//   waitable. Until one is found: MsgWaitForMultipleObjects(count, handles,
//   FALSE, timeout, wakeMask) = r. r == count (a message): DebugLog
//   "MsgWaitFor: Message detected" and queue->ProcessMessage(&code)
//   (0x60d740); when it returns 1 (WM_QUIT) the code is kept and
//   PostQuitMessage(code) is called after the loop (the wait goes on).
//   r == WAIT_TIMEOUT: throws a CTimeout. r > count: if GetLastError() is
//   not 0, ThrowWin32Error("error check", synchronize.ipp, 260,
//   GetLastError(), "") (GetLastError called twice). Then the result is the
//   bag's element r (the last one when r is beyond it; null in an empty
//   bag, which waits again). The array is deleted at the end; the original's
//   catch(...) deletes it and rethrows when anything throws in the loop.
// CWin32WaitableBag::MsgWaitFor (0x0060dcd0): (timeout, wakeMask) ret 8 ->
//   0 when a message arrived (r == count), else the same checks and the
//   element r (one wait only).
// The CTimeout: new 0x18 bytes; when that works, a message string
//   assigned from two temporaries
//   (string("CWin32Waitable::WaitForXYZ") 0x407a50 and string(that, 0,
//   npos) 0x4078a0; allocators: timeout's and queue's high bytes, in
//   MsgWaitFor timeout's and an uninitialized byte of the frame, ours 0),
//   CTimeout(message, 1) 0x615120; thrown (ThrowInfo 0x674f38) and the
//   message destroyed by the unwind. The original's unwind map also
//   deletes the new block if a string constructor throws (only out of
//   memory); ours doesn't.
//
// CWin32WaitableBag::WaitFor (0x00463100, Win32\synchronize.ipp; was the
//   passthrough of --fast until s5): (timeout, throwOnTimeout) ret 8 ->
//   the signalled waitable. WaitForMultipleObjects(count, handles, FALSE,
//   timeout) = r (no message case). r == WAIT_TIMEOUT: when the low byte of
//   throwOnTimeout is set, throws the CTimeout,
// else returns null. Otherwise the same checks as MsgWaitFor: r >=
//   count checks the last error, then the element r (this copy names the
//   file "Win32\synchronize.ipp", 0x698fa0, not the full path). The array is deleted
//   at the end (catch(...): deleted, rethrown). CLogicThread::Step waits
//   for its tick with it; the --fast tooling (tooling/fast.cpp) owns the
//   hook and calls this.
//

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

// Our replacements called here.
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const std::string* location);  // framework/win32_throwers.cpp

using framework::CWaitableBag;
using framework::CWin32Waitable;
using framework::Win32Handle;

namespace {

constexpr std::uint32_t kWaitTimeout = 0x102;  // WAIT_TIMEOUT
constexpr std::uint32_t kLineErrorCheck = 260;
constexpr std::uint32_t kProcessMessageQuit = 1;  // ProcessMessage: WM_QUIT came

// 0x60da61..0x60daf8: the array of the waitables' handles.
// `file`: the source file name the inlined copy names (two copies).
std::vector<Win32Handle> CollectHandles(CWaitableBag* bag) {
    std::vector<Win32Handle> handles;
    for (const CWin32Waitable* const waitable : *bag) {
        handles.push_back(waitable->GetHandle());
    }
    return handles;
}

// 0x60db66..0x60dc0e
[[noreturn]] void ThrowWaitTimeout() { throw new framework::CTimeout(texts::kWaitForXYZ.c_str()); }

// 0x60dc13..0x60dc79: a failed wait (r beyond the handles) throws the last
// error, if there is one.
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

// Purpose: Waits until one of the waitables in the bag is signalled while
// handing the window messages that arrive meanwhile to the message queue;
// returns that waitable.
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

// Purpose: Waits once until one of the waitables in the bag is signalled
// (returns it) or a window message arrives (returns 0).
CWin32Waitable* Win32_CWin32WaitableBag_MsgWaitFor(CWaitableBag* self, std::uint32_t timeout, std::uint32_t wakeMask) {
    const std::vector<Win32Handle> handles = CollectHandles(self);
    CWin32Waitable* result = nullptr;
    const std::uint32_t r = WaitForAny(self, handles.data(), timeout, wakeMask);
    if (r != self->size()) {
        result = WaitableAt(self, r);
    }
    return result;
}

// Purpose: Waits until one of the waitables in the bag is signalled and
// returns it; on a timeout throws a CTimeout or returns null. The logic
// thread waits for its next tick with it.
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
