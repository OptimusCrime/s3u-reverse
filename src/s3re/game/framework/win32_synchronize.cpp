// Thin wrappers of the system's synchronization objects, threads and windows. Each makes one call and throws the
// system's last error when it fails.

#include "game/framework/win32_app_start.h"
#include "game/framework/win32_synchronize.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"

#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "system/c_library.h"
#include "system/handles.h"
#include "system/program.h"
#include "system/threads.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kWaitTimeout = 0x102;  // WAIT_TIMEOUT
constexpr std::uint32_t kOwned = 1;            // CWin32Handle::Set's second argument

// Source lines of the VERIFY checks.
constexpr std::uint32_t kLineSetEvent = 271;  // Win32\synchronize.ipp
constexpr std::uint32_t kLineResetEvent = 280;
constexpr std::uint32_t kLinePulseEvent = 289;
constexpr std::uint32_t kLineReleaseSemaphore = 299;
constexpr std::uint32_t kLineWaitTimeout = 110;  // Win32\Synchronize.cpp
constexpr std::uint32_t kLineWaitError = 116;
constexpr std::uint32_t kLineCreateEvent = 178;
constexpr std::uint32_t kLineCreateSemaphore = 207;
constexpr std::uint32_t kLineCreateMutex = 236;
constexpr std::uint32_t kLineSetPriority = 210;  // Win32\Classes.cpp
constexpr std::uint32_t kLinePostThreadMessage = 410;
constexpr std::uint32_t kLinePostMessage = 504;
constexpr std::uint32_t kLineDestroyWindow = 526;

// The handle of a waitable object.
void* HandleOf(const framework::CWin32Waitable* self) { return self->handle; }

// The window of a CWindowBase.
void* WindowOf(framework::CWindowBase* self) { return self->window; }

// A failed VERIFY: throws the system's last error.
void ThrowLastError(const char* expression, const char* file, std::uint32_t line) {
    std::string location = texts::kEmpty.c_str();
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression, file, line, error, &location);
}

// The VERIFY of a call that returns its success.
std::uint32_t Verify(std::uint32_t result, const char* expression, const char* file, std::uint32_t line) {
    if (result == 0) {
        ThrowLastError(expression, file, line);
    }
    return result;
}

// The Create members: VERIFY(handle != NULL), then the handle is kept.
void* KeepHandle(framework::CWin32Waitable* self, void* handle, const GameText& expression, std::uint32_t line) {
    if (handle == nullptr) {
        ThrowLastError(expression.c_str(), texts::kSynchronizeFile.c_str(), line);
    }
    return self->Set(handle, kOwned);
}

}  // namespace

std::uint32_t Win32_CSemaphore_Release(framework::CWin32Waitable* self, std::uint32_t count);
void* Win32_CSemaphore_Create(framework::CWin32Waitable* self, SecurityAttributes* security, std::uint32_t initial,
                              std::uint32_t maximum, const char* name);
void Win32_CMutex_Create(framework::CWin32Waitable* self, SecurityAttributes* security, std::uint32_t initialOwner,
                         const char* name);

S3RE_METHOD(0x0042cf80, framework::CEvent::Set);

// Signals an event (wakes the threads waiting for it).
std::uint32_t framework::CEvent::Set() {
    const auto result = static_cast<std::uint32_t>(RaiseSignal(HandleOf(this)));
    return Verify(result, texts::kVerifySetEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLineSetEvent);
}

S3RE_METHOD(0x00523110, framework::CEvent::Reset);

// Clears an event's signal.
std::uint32_t framework::CEvent::Reset() {
    const auto result = static_cast<std::uint32_t>(LowerSignal(HandleOf(this)));
    return Verify(result, texts::kVerifyResetEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLineResetEvent);
}

S3RE_METHOD(0x0047fc80, framework::CEvent::Pulse);

// Signals an event once (releases the threads waiting right now).
void framework::CEvent::Pulse() {
    const auto result = static_cast<std::uint32_t>(PulseSignal(HandleOf(this)));
    Verify(result, texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLinePulseEvent);
}

S3RE_FUNCTION(0x0053e830, Win32_CSemaphore_Release);

// Releases a semaphore `count` times.
std::uint32_t Win32_CSemaphore_Release(framework::CWin32Waitable* self, std::uint32_t count) {
    const auto result =
        static_cast<std::uint32_t>(AddToSemaphore(HandleOf(self), static_cast<std::int32_t>(count), nullptr));
    return Verify(result, texts::kVerifyReleaseSemaphore.c_str(), texts::kSynchronizeIpp.c_str(),
                  kLineReleaseSemaphore);
}

S3RE_METHOD(0x0060c530, framework::CEvent::Create);

// Creates the Windows event of a CEvent.
void framework::CEvent::Create(SecurityAttributes* security, std::uint32_t manualReset, std::uint32_t initialState,
                               const char* name) {
    void* const handle = NewSignal(security, manualReset, initialState, name);
    KeepHandle(this, handle, texts::kVerifyEvent, kLineCreateEvent);
}

S3RE_FUNCTION(0x0060c7a0, Win32_CSemaphore_Create);

// Creates the Windows semaphore of a CSemaphore.
void* Win32_CSemaphore_Create(framework::CWin32Waitable* self, SecurityAttributes* security, std::uint32_t initial,
                              std::uint32_t maximum, const char* name) {
    void* const handle =
        NewSemaphore(security, static_cast<std::int32_t>(initial), static_cast<std::int32_t>(maximum), name);
    return KeepHandle(self, handle, texts::kVerifySemaphore, kLineCreateSemaphore);
}

S3RE_FUNCTION(0x0060ca30, Win32_CMutex_Create);

// Creates the Windows mutex of a CMutex.
void Win32_CMutex_Create(framework::CWin32Waitable* self, SecurityAttributes* security, std::uint32_t initialOwner,
                         const char* name) {
    void* const handle = NewMutex(security, initialOwner, name);
    KeepHandle(self, handle, texts::kVerifyMutex, kLineCreateMutex);
}

S3RE_METHOD(0x0060c060, framework::CWin32Waitable::Wait);

// Waits for an event, thread or other handle; a timeout either throws CTimeout or returns false.
std::uint32_t framework::CWin32Waitable::Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) {
    const std::uint32_t result = WaitForObject(handle, timeout);
    if (result == kWaitTimeout) {
        if ((throwOnTimeout & 0xFF) == 0) {
            return result & 0xFFFFFF00u;
        }
        Win32_ThrowTimeout(texts::kWaitForTimeout.c_str(), texts::kSynchronizeFile.c_str(), kLineWaitTimeout);
        return 1;  // not reached (the original returns true after the throw call)
    }
    std::uint32_t eax = result;
    if (result != 0) {
        eax = LastSystemError();
        if (eax != 0) {
            ThrowLastError(texts::kErrorCheck.c_str(), texts::kSynchronizeFile.c_str(), kLineWaitError);
        }
    }
    return (eax & 0xFFFFFF00u) | 1;
}

S3RE_METHOD(0x0060e9d0, framework::CThread::SetPriority);

// Sets a thread's scheduling priority.
std::uint32_t framework::CThread::SetPriority(std::uint32_t priority) {
    const auto result = static_cast<std::uint32_t>(PreferThread(HandleOf(this), static_cast<std::int32_t>(priority)));
    return Verify(result, texts::kVerifyResult.c_str(), texts::kClassesFile.c_str(), kLineSetPriority);
}

S3RE_METHOD(0x0060f480, framework::CMessagedThread::Post);

// Posts a message to a framework thread's message queue (e.g. the unhandled-exception report to the parent thread).
std::uint32_t framework::CMessagedThread::Post(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    const int result = PostToThread(threadId, message, wParam, lParam);
    if (result == 0 && LastSystemError() != 0) {
        ThrowLastError(texts::kVerifySuccess.c_str(), texts::kClassesFile.c_str(), kLinePostThreadMessage);
    }
    return result != 0 ? 1 : 0;
}

S3RE_METHOD(0x0060f9b0, framework::CWindowBase::QueueMessage);

// Posts a message to a framework window.
std::uint32_t framework::CWindowBase::QueueMessage(std::uint32_t message, std::uintptr_t wParam,
                                                   std::uintptr_t lParam) {
    const auto result = static_cast<std::uint32_t>(PostToWindow(WindowOf(this), message, wParam, lParam));
    return Verify(result, texts::kVerifyRes.c_str(), texts::kClassesFile.c_str(), kLinePostMessage);
}

S3RE_METHOD(0x0060fbf0, framework::CWindowBase::Destroy);

// Destroys a framework window and forgets its handle.
void framework::CWindowBase::Destroy() {
    const auto result = static_cast<std::uint32_t>(DropWindow(WindowOf(this)));
    Verify(result, texts::kVerifyDestroyWindow.c_str(), texts::kClassesFile.c_str(), kLineDestroyWindow);
    window = nullptr;
}

// --- Threads, windows and the critical section

namespace {

constexpr std::uint32_t kThreadStackSize = 0x1000;
constexpr std::uint32_t kCreateSuspended = 4;   // CREATE_SUSPENDED
constexpr std::int32_t kShowWindow = 5;         // SW_SHOW
constexpr std::uint32_t kLineThreadStart = 85;  // Win32\Classes.cpp

}  // namespace

S3RE_METHOD(0x0060e060, framework::CThread::Start);
S3RE_METHOD(0x0060fe40, framework::CWindowBase::Show);
S3RE_METHOD(0x0060d9e0, framework::CMessageQueue::HasPendingMessage);
S3RE_METHOD(0x0060d650, framework::CCriticalSection::CCriticalSection);
S3RE_METHOD(0x005b6470, framework::CGameThread::OnExit);

// Starts a framework thread (the game's logic, draw and network threads): creates it suspended, keeps its handle, then
// lets it run.
std::uint32_t framework::CThread::Start(framework::CThread* parameter) {
    auto* thread = this;
    thread->unk24 = parameter;
    void* const handle = StartThread(nullptr, kThreadStackSize, &Win32_CThread_ThreadProcedure, this, kCreateSuspended,
                                     &thread->threadId);
    if (handle == nullptr) {
        ThrowLastError(texts::kThreadNotNull.c_str(), texts::kClassesFile.c_str(), kLineThreadStart);
    }
    thread->Set(handle, kOwned);
    return ResumeThreadOnce(handle);
}

// Shows a framework window.
void framework::CWindowBase::Show() { static_cast<std::uint32_t>(ChangeWindowShow(WindowOf(this), kShowWindow)); }

// Whether the calling thread has a Windows message waiting (the message stays in the queue).
std::uint32_t framework::CMessageQueue::HasPendingMessage() const {
    QueuedMessage message;
    const auto result = static_cast<std::uint32_t>(LookForMessage(&message, nullptr, 0, 0, kLeaveInQueue));
    return (result & 0xFFFFFF00u) | (result != 0 ? 1u : 0u);
}

// Constructor of the framework's critical section wrapper.
framework::CCriticalSection::CCriticalSection() { MakeLock(this); }

// End of a DirectX game thread: undoes its COM initialization.
void framework::CGameThread::OnExit() {
    StopComponents();
    --com_count;
}

}  // namespace s3re::game
