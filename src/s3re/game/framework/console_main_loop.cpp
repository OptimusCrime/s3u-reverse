// CConsoleThread::Main (0x00404860, Dirk\Console.cpp; its body 0x404889 is
// the false start App_sub_404889, which Ghidra split off because Main's
// loop jumps back to it): thiscall, ECX = the thread + 0xd8 (its
// Win32::CThread part; vtable slot 5 of that part, reached through the
// thunk 0x40a7a0), no arguments, EAX = the exit code. The UI thread's
// loop: it feeds the mouse and pumps the window messages until WM_QUIT:
//
//   for (;;) {
//     if (window +0x54 ->Byte30 (0x4120d0, the window is active)) {
//       mouse +0x5c: slot 2 of the vtable at its +4 (-1, 0xff) (probably
//         the wait for its event);
//       try {                                             (EH state 0)
//         while (mouse->HasBufferedData() (0x5ba260)) {
//           n = mouse->ReadBufferedData(events, 2, 0) (0x5ba290);
//           for i < n: window->OnMouseData(&events[i]) (0x45ce10);
//           window->FlushMouseDelta() (0x45ce90);
//         }
//       } catch (DirectX::CDirectInputException* e) { HandleInputError }
//       window->FlushMouseDelta();
//       while (Win32::CMessageQueue::HasPendingMessage(queue) (0x60d9e0))
//         if (queue->ProcessMessage(&code) (0x60d740) == 1) {
//           window->ReleaseCursorClip() (0x45d2a0); PostQuitMessage(code);
//         }
//     } else {
//       if (DirectX::CApplication::IsActive(thread) (0x5b8c40))
//         try { while (mouse->HasBufferedData()) mouse->ReadBufferedData(events, 2, 0); }
//         catch (DirectX::CDirectInputException* e) { HandleInputError }  (states 4..7)
//       if (queue->ProcessMessage(&code) == 1) return code;
//     }
//   }
//
//   HandleInputError: e's code (GetMemberDword18 0x613900) 0x8007001E
//   (DIERR_INPUTLOST): e deleted (slot 0 with 1, when not null),
//   window->ReleaseCursorClip(); else (the code read again) 0x8007000C
//   (DIERR_NOTACQUIRED): e deleted, then try { mouse->DIAcquire()
//   (0x5b9f90) } catch (CDirectInputException* e2) { e2 deleted }; any
//   other code: rethrown.
//
// `queue` is the thread's virtual base Win32::CMessageQueue (the vbptr at
// the thread's +4, displacement entry [2]). The fields are re-read from
// the thread every time, as in the original. `events` is 16
// DIDEVICEOBJECTDATA entries of the original's frame (uninitialized; only
// 2 are ever asked for); `code` is uninitialized until ProcessMessage
// writes it (it does when it returns 1).
//
// The catches are SEH __except handlers (they run after the inner frames
// are unwound, as the original's catch blocks do). The rethrow raises the
// same pointer with the same throw info again (_CxxThrowException), which
// is what the original's `throw;` does.

#include "game/framework/directx_input_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/main_window_layout.h"
#include "msvc6/throw.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(CSiedlerMainWindow* self,
                                                     void*);  // framework/main_window_input.cpp
void __fastcall CSiedlerMainWindow_OnMouseData(CSiedlerMainWindow* self, void*,
                                               const framework::DirectInputEvent* data);  // framework/main_window.cpp
std::uint32_t __fastcall DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self, void* /*edx*/);  // framework/directx_com_start.cpp

namespace {

constexpr std::uintptr_t kWindowActive = 0x004120d0;       // GameConfig::HasDirectDraw (folded: the byte +0x30)
constexpr std::uintptr_t kHasBufferedData = 0x005ba260;    // DirectX::CDIMouse::HasBufferedData
constexpr std::uintptr_t kReadBufferedData = 0x005ba290;   // DirectX::CDIMouse::ReadBufferedData
constexpr std::uintptr_t kOnMouseData = 0x0045ce10;        // CSiedlerMainWindow::OnMouseData
constexpr std::uintptr_t kFlushMouseDelta = 0x0045ce90;    // CSiedlerMainWindow::FlushMouseDelta
constexpr std::uintptr_t kReleaseCursorClip = 0x0045d2a0;  // CSiedlerMainWindow::ReleaseCursorClip
constexpr std::uintptr_t kDIAcquire = 0x005b9f90;          // DirectX::CDirectInputDevice::DIAcquire
constexpr std::uintptr_t kIsActive = 0x005b8c40;           // DirectX::CApplication::IsActive
constexpr std::uintptr_t kHasPendingMessage = 0x0060d9e0;  // Win32::CMessageQueue::HasPendingMessage
constexpr std::uintptr_t kProcessMessage = 0x0060d740;     // Win32::CMessageQueue::ProcessMessage

constexpr std::uint32_t kInputLost = 0x8007001Eu;    // DIERR_INPUTLOST
constexpr std::uint32_t kNotAcquired = 0x8007000Cu;  // DIERR_NOTACQUIRED
constexpr std::uint32_t kQuitMessage = 1;            // ProcessMessage: WM_QUIT was read
constexpr std::uint32_t kEventsAsked = 2;            // events read per call
constexpr std::size_t kEventSlots = 16;              // the original's buffer
constexpr std::uint32_t kWaitForever = 0xffffffffu;
constexpr std::uint32_t kWaitArgument = 0xff;

constexpr char kCDirectInputExceptionPointerName[] = ".PAVCDirectInputException@DirectX@@";

// One buffered mouse event (16 bytes in DirectInput 3, direct_input.h).
using MouseEvent = framework::DirectInputEvent;

// The virtual base Win32::CMessageQueue: the vbptr at the thread's +4,
// its entry [2] the displacement from there.
framework::CMessageQueue* QueueOf(CConsoleThread* thread) {
    return thread;
}

bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

// A caught CDirectInputException*: the adjusted pointer for the handler,
// and the thrown pointer and throw info for the rethrow.
struct CaughtInput {
    framework::CException* object = nullptr;
    void* thrown = nullptr;
    const msvc6::ThrowInfo* info = nullptr;
};

int CatchInputException(msvc6::Thrown record, CaughtInput* caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCDirectInputExceptionPointer,
                                                             kCDirectInputExceptionPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    caught->object = match.object;
    caught->thrown = match.thrown;
    caught->info = match.info;
    return msvc6::kCaught;
}

[[noreturn]] void Rethrow(const CaughtInput& caught) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    void* thrown = caught.thrown;
    msvc6::ThrowObject(&thrown, caught.info);
    S3RE_UNREACHABLE();
}

// 0x40495b..0x404982 (and 0x404a9c..): the mouse acquired again; its own
// CDirectInputException is deleted and forgotten.
void TryAcquire(CConsoleThread* thread) {
    CaughtInput caught;
    S3RE_TRY_CATCH {
        thread->mouse->DIAcquire();
    } S3RE_CATCH(CatchInputException(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught.object);
    } S3RE_CATCH_END
}

// The catch blocks 0x404909 / 0x404a4e.
void HandleInputError(CConsoleThread* thread, const CaughtInput& caught) {
    auto* const exception = caught.object;
    if (exception->GetCode() == kInputLost) {
        msvc6::DeleteCaughtException(caught.object);
        S3RE_CALL(kReleaseCursorClip, CSiedlerMainWindow_ReleaseCursorClip)(thread->main_window, nullptr);
        return;
    }
    if (exception->GetCode() == kNotAcquired) {
        msvc6::DeleteCaughtException(caught.object);
        TryAcquire(thread);
        return;
    }
    Rethrow(caught);
}

// 0x4048b6..0x404907: the buffered mouse events to the window.
void FeedMouseEvents(CConsoleThread* thread, MouseEvent* events) {
    while (AlOf(thread->mouse->HasBufferedData())) {
        const std::int32_t count =
            static_cast<std::int32_t>(thread->mouse->ReadBufferedData(events, kEventsAsked, 0));
        for (std::int32_t i = 0; i < count; ++i) {
            thread->main_window->OnMouseData(&events[i]);
        }
        thread->main_window->FlushMouseDelta();
    }
}

// 0x404a29..0x404a4c: the buffered mouse events read and dropped (the
// window is not active).
void DropMouseEvents(CConsoleThread* thread, MouseEvent* events) {
    while (AlOf(thread->mouse->HasBufferedData())) {
        thread->mouse->ReadBufferedData(events, kEventsAsked, 0);
    }
}

void GuardedMouseEvents(CConsoleThread* thread, MouseEvent* events, bool feed) {
    CaughtInput caught;
    S3RE_TRY_CATCH {
        if (feed) {
            FeedMouseEvents(thread, events);
        } else {
            DropMouseEvents(thread, events);
        }
    } S3RE_CATCH(CatchInputException(S3RE_THROWN, &caught)) {
        HandleInputError(thread, caught);
    } S3RE_CATCH_END
}

// 0x40489c..0x4048ac: until the mouse has new data or the thread a message.
void WaitForMouse(CConsoleThread* thread) {
    thread->mouse->MsgWaitFor(kWaitForever, kWaitArgument);
}

}  // namespace

// Purpose: The main (UI) thread's loop: while the game window is active it
// passes the buffered DirectInput mouse events to the window and handles
// the window messages; otherwise it empties the mouse buffer and waits for
// the next message. Returns the WM_QUIT exit code.
std::uint32_t __fastcall CConsoleThread_Main(framework::ThreadOverrideThis<CConsoleThread>* part, void*) {
    CConsoleThread* const thread = framework::ObjectFromThread(part);
    MouseEvent events[kEventSlots];  // uninitialized, as in the original
    std::uint32_t code;              // written by ProcessMessage when it returns 1
    for (;;) {
        if (AlOf(thread->main_window->IsRightButtonHeld())) {
            WaitForMouse(thread);
            GuardedMouseEvents(thread, events, true);
            thread->main_window->FlushMouseDelta();
            while (AlOf(QueueOf(thread)->HasPendingMessage())) {
                if (QueueOf(thread)->ProcessMessage(&code) == kQuitMessage) {
                    S3RE_CALL(kReleaseCursorClip, CSiedlerMainWindow_ReleaseCursorClip)(thread->main_window, nullptr);
                    PostQuit(static_cast<std::int32_t>(code));
                }
            }
            continue;
        }
        if (AlOf(S3RE_CALL(kIsActive, DirectX_CApplication_IsActive)(thread, nullptr))) {
            GuardedMouseEvents(thread, events, false);
        }
        if (QueueOf(thread)->ProcessMessage(&code) ==
            kQuitMessage) {
            return code;
        }
    }
}

using MainFn = decltype(&CConsoleThread_Main);
S3RE_HOOK(0x00404860, CConsoleThread_Main, MainFn, Original_CConsoleThread_Main, CConsoleThread_Main);

std::uint32_t CConsoleThread::Main() {
    return CConsoleThread_Main(framework::ThreadOverridePlace(this), nullptr);
}

}  // namespace s3re::game
