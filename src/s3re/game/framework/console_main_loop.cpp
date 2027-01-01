// The loop of the main (UI) thread (the original's Dirk\Console.cpp).

#include "game/framework/directx_com_start.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/main_window_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kInputLost = 0x8007001Eu;    // DIERR_INPUTLOST
constexpr std::uint32_t kNotAcquired = 0x8007000Cu;  // DIERR_NOTACQUIRED
constexpr std::uint32_t kQuitMessage = 1;            // ProcessMessage: WM_QUIT was read
constexpr std::uint32_t kEventsAsked = 2;            // events read per call
constexpr std::size_t kEventSlots = 16;
constexpr std::uint32_t kWaitForever = 0xffffffffu;
constexpr std::uint32_t kWaitArgument = 0xff;

using MouseEvent = framework::DirectInputEvent;

framework::CMessageQueue* QueueOf(CConsoleThread* thread) { return thread; }

bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

// Takes the mouse again; whether it worked shows at the next read.
void TryAcquire(CConsoleThread* thread) {
    try {
        thread->mouse->DIAcquire();
    } catch (framework::CDirectInputException* exception) {
        const std::unique_ptr<framework::CDirectInputException> owned(exception);
    }
}

// A lost mouse frees the pointer, one not taken yet is taken again; other errors go on.
void HandleInputError(CConsoleThread* thread, framework::CDirectInputException* exception) {
    if (exception->GetCode() == kInputLost) {
        const std::unique_ptr<framework::CDirectInputException> owned(exception);
        thread->main_window->ReleaseCursorClip();
        return;
    }
    if (exception->GetCode() == kNotAcquired) {
        const std::unique_ptr<framework::CDirectInputException> owned(exception);
        TryAcquire(thread);
        return;
    }
    throw;
}

// Gives the buffered mouse events to the window.
void FeedMouseEvents(CConsoleThread* thread, MouseEvent* events) {
    while (AlOf(thread->mouse->HasBufferedData())) {
        const std::int32_t count = static_cast<std::int32_t>(thread->mouse->ReadBufferedData(events, kEventsAsked, 0));
        for (std::int32_t i = 0; i < count; ++i) {
            thread->main_window->OnMouseData(&events[i]);
        }
        thread->main_window->FlushMouseDelta();
    }
}

// Reads the buffered mouse events and drops them (the window is not active).
void DropMouseEvents(CConsoleThread* thread, MouseEvent* events) {
    while (AlOf(thread->mouse->HasBufferedData())) {
        thread->mouse->ReadBufferedData(events, kEventsAsked, 0);
    }
}

void GuardedMouseEvents(CConsoleThread* thread, MouseEvent* events, bool feed) {
    try {
        if (feed) {
            FeedMouseEvents(thread, events);
        } else {
            DropMouseEvents(thread, events);
        }
    } catch (framework::CDirectInputException* exception) {
        HandleInputError(thread, exception);
    }
}

// Waits until the mouse has new data or the thread a message.
void WaitForMouse(CConsoleThread* thread) { thread->mouse->MsgWaitFor(kWaitForever, kWaitArgument); }

}  // namespace

// The main (UI) thread's loop: while the game window is active it passes the buffered mouse events to the window and
// handles the window messages; otherwise it empties the mouse buffer and waits for the next message. Returns the exit
// code of the message that ends the program.
std::uint32_t CConsoleThread::Main() {
    MouseEvent events[kEventSlots];
    std::uint32_t code;  // written by ProcessMessage when it returns 1
    for (;;) {
        if (AlOf(main_window->IsRightButtonHeld())) {
            WaitForMouse(this);
            GuardedMouseEvents(this, events, true);
            main_window->FlushMouseDelta();
            while (AlOf(QueueOf(this)->HasPendingMessage())) {
                if (QueueOf(this)->ProcessMessage(&code) == kQuitMessage) {
                    main_window->ReleaseCursorClip();
                    PostQuit(static_cast<std::int32_t>(code));
                }
            }
            continue;
        }
        if (AlOf(DirectX_CApplication_IsActive(this))) {
            GuardedMouseEvents(this, events, false);
        }
        if (QueueOf(this)->ProcessMessage(&code) == kQuitMessage) {
            return code;
        }
    }
}

S3RE_METHOD(0x00404860, CConsoleThread::Main);

}  // namespace s3re::game
