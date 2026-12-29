// Start-up and small members of the framework's thread and application
// classes (Win32\Classes.cpp; RTTI names): Win32::CThread,
// Win32::CMessagedThread, Win32::CWindowedApp, Win32::CApplication.
//
// The classes use virtual inheritance: a CMessagedThread's members reached
// through its thunks get `this` 0xc bytes into the object, whose first
// dword is the virtual-base table pointer (entry 1: the offset of the
// CThread part, entry 2: of the CMessageQueue part).
//
// Win32::CThread::OnStart (0x00610370, thread slot 4, via the jmp thunk
//   0x60e5d0): _set_se_translator(0x610380) (the CRT at 0x622a47), so that
//   Windows exceptions in the thread become C++ exceptions
//   (Win32::CStructuredException). EAX: the previous translator.
// Win32::CMessagedThread::OnStart (0x0060f430, thread slot 4 via thunk
//   0x6101e0): CThread::OnStart on the CThread part, then
//   PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE) (makes the thread's message
//   queue), then sets the thread's "started" event (+4 of the object, a
//   Win32::CEvent; CEvent::Set 0x42cf80) if there is one. EAX: Set's, or
//   PeekMessageA's without an event.
// Win32::CMessagedThread::Main (0x0060f470, thread slot 5 via thunk
//   0x6101f0): runs the CMessageQueue part's message loop
//   (CMessageQueue::Run 0x60d6b0, a tail jump). EAX: Run's.
// Win32::CWindowedApp::OnStart (0x0060f880, thread slot 4 via thunk
//   0x610260; `this` 0x10 bytes past the CThread part): PeekMessageA(&msg, 0,
//   0, 0, PM_NOREMOVE), then CThread::OnStart (through 0x60e5d0) on this -
//   0x10. EAX: OnStart's.
// Win32::CWindowedApp::OnException (0x0060f8b0, slot 1): (kind, exception)
//   ret 8: DebugLog "CWindowedApp::OnException", then throws again what a
//   thread posted: kind 0 and 1 the CException* (ThrowInfo 0x68e728), kind
//   2 the int 0 (0x68e718), kind 3 the char 'a' (0x68e708; the thrown
//   dword is the exception argument's slot with its low byte replaced).
//   Other kinds return (EAX = the kind).
// Win32::CWindowedApp::OnThreadMessage (0x0060f940, the CMessageQueue
//   part's slot 2 via thunk 0x610300; `this` 0x4c into the object): message
//   0x600 (the framework's "exception in a thread") goes to the object's
//   slot 1 (OnException) with (wParam, lParam). ret 0Ch. EAX: OnException's,
//   or the caller's for other messages (ProcessMessage ignores it).
// Win32::CThread::operator== (0x0060ec00): (const CThread& other) ret 4:
//   EAX = 1 when both have the same +0x14 (probably the thread id), else 0.
// Win32::CThread::ThreadProcedure (0x0060ec20, our name; a function start
//   Ghidra merged into 0x60ec00): the _beginthreadex procedure of every
//   framework thread (stdcall, the CThread*): DebugLog "Thread gestartet",
//   the thread's slot 7 (Execute), DebugLog "Thread beendet". EAX:
//   Execute's (the thread's exit code).
// Win32::CApplication::ChecksumCode (0x0060eff0, was Win32_sub_60eff0):
//   Win32::ChecksumModuleCode (0x61b6e0) of the application's module
//   (+8, its HINSTANCE), a tail jump: the 64-bit checksum in EDX:EAX
//   (CConsoleThread::OnStart keeps it).

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "system/exceptions.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/framework/framework_layout.h"
#include "msvc6/crt_thread_data.h"
#include "msvc6/throw.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
SeTranslatorFn __cdecl Crt_set_se_translator(SeTranslatorFn translator);  // ../msvc6/crt_misc.cpp
void __cdecl JmpThunk_60e5d0();                         // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint64_t __fastcall Win32_ChecksumModuleCode(const void* module);  // framework/win32_checksum.cpp
void __cdecl Win32_TranslateStructuredException(std::uint32_t code, ExceptionPointers* pointers);  // framework/win32_structured_exception.cpp

namespace {

constexpr std::uintptr_t kSetSeTranslator = 0x00622a47;   // the CRT's _set_se_translator
S3RE_CODE_CONSTANT std::uintptr_t kSeTranslator = S3RE_CODE(0x00610380, Win32_TranslateStructuredException);      // throws Win32::CStructuredException
constexpr std::uintptr_t kThreadOnStartThunk = 0x0060e5d0;  // jmp CThread::OnStart
constexpr std::uintptr_t kEventSet = 0x0042cf80;          // Win32::CEvent::Set
constexpr std::uintptr_t kMessageQueueRun = 0x0060d6b0;   // Win32::CMessageQueue::Run
constexpr std::uintptr_t kChecksumModuleCode = 0x0061b6e0;  // Win32::ChecksumModuleCode (ECX = HMODULE)

// ThrowInfo of the rethrown objects.
const msvc6::ThrowInfo* const& kThrowExceptionPointer = throw_info::kCExceptionPointer;
const msvc6::ThrowInfo* const& kThrowInt = throw_info::kInt;
const msvc6::ThrowInfo* const& kThrowChar = throw_info::kChar;

constexpr std::uint32_t kThreadExceptionMessage = 0x600;  // posted when a thread caught an exception
constexpr std::uint32_t kPeekNoRemove = 0;  // PM_NOREMOVE
constexpr std::size_t kMessageBytes = sizeof(QueuedMessage);  // 0x1c
constexpr std::uint32_t kExceptionKindInt = 2;
constexpr std::uint32_t kExceptionKindChar = 3;
constexpr char kThrownChar = 'a';

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t CreateMessageQueue() {
    alignas(void*) std::uint8_t message[kMessageBytes];
    return static_cast<std::uint32_t>(LookForMessage(message, nullptr, 0, 0, kPeekNoRemove));
}

// Throws the value `thrown` points at.
template <typename Value>
[[noreturn]] void Throw(Value* thrown, const msvc6::ThrowInfo* info) {
    msvc6::ThrowObject(thrown, info);
    S3RE_UNREACHABLE();
}

}  // namespace

using ThreadEqualFn = std::uint32_t(__fastcall*)(framework::CThread* self, void* edx, const void* other);

void __fastcall Win32_CThread_OnStart(framework::CThread* self, void* edx);
void __fastcall Win32_CMessagedThread_OnStart(framework::ThreadOverrideThis<framework::CMessagedThread>* self, void* edx);
std::uint32_t __fastcall Win32_CMessagedThread_Main(framework::ThreadOverrideThis<framework::CMessagedThread>* self, void* edx);
void __fastcall Win32_CWindowedApp_OnStart(framework::ThreadOverrideThis<framework::CWindowedApp>* self, void* edx);
std::uint32_t __fastcall Win32_CWindowedApp_OnException(framework::CWindowedApp* self, void* edx, std::uint32_t kind,
                                                        std::uintptr_t exception);
std::uint32_t __fastcall Win32_CWindowedApp_OnThreadMessage(framework::QueueOverrideThis<framework::CWindowedApp>* self, void* edx,
                                                            std::uint32_t message, std::uintptr_t wParam,
                                                            std::uintptr_t lParam);
std::uint32_t __fastcall Win32_CThread_Equal(framework::CThread* self, void* edx, const void* other);
std::uint64_t __fastcall Win32_CApplication_ChecksumCode(framework::CApplication* self, void* edx);
std::uint32_t __stdcall Win32_CThread_ThreadProcedure(void* parameter);

S3RE_HOOK(0x00610370, Win32_CThread_OnStart, decltype(&Win32_CThread_OnStart), Original_Win32_CThread_OnStart, Win32_CThread_OnStart);
S3RE_HOOK(0x0060f430, Win32_CMessagedThread_OnStart, decltype(&Win32_CMessagedThread_OnStart), Original_Win32_CMessagedThread_OnStart,
          Win32_CMessagedThread_OnStart);
using ThreadOnStartFn = decltype(&Win32_CMessagedThread_Main);
S3RE_HOOK(0x0060f470, Win32_CMessagedThread_Main, ThreadOnStartFn, Original_Win32_CMessagedThread_Main,
          Win32_CMessagedThread_Main);
S3RE_HOOK(0x0060f880, Win32_CWindowedApp_OnStart, decltype(&Win32_CWindowedApp_OnStart), Original_Win32_CWindowedApp_OnStart,
          Win32_CWindowedApp_OnStart);
using OnExceptionFn = decltype(&Win32_CWindowedApp_OnException);
S3RE_HOOK(0x0060f8b0, Win32_CWindowedApp_OnException, OnExceptionFn, Original_Win32_CWindowedApp_OnException,
          Win32_CWindowedApp_OnException);
using ThreadMessageFn = decltype(&Win32_CWindowedApp_OnThreadMessage);
S3RE_HOOK(0x0060f940, Win32_CWindowedApp_OnThreadMessage, ThreadMessageFn,
          Original_Win32_CWindowedApp_OnThreadMessage, Win32_CWindowedApp_OnThreadMessage);
S3RE_HOOK(0x0060ec00, Win32_CThread_Equal, decltype(&Win32_CThread_Equal), Original_Win32_CThread_Equal, Win32_CThread_Equal);
using ChecksumFn = decltype(&Win32_CApplication_ChecksumCode);
S3RE_HOOK(0x0060eff0, Win32_CApplication_ChecksumCode, ChecksumFn, Original_Win32_CApplication_ChecksumCode,
          Win32_CApplication_ChecksumCode);
using ThreadProcedureFn = decltype(&Win32_CThread_ThreadProcedure);
S3RE_HOOK(0x0060ec20, Win32_CThread_ThreadProcedure, ThreadProcedureFn, Original_Win32_CThread_ThreadProcedure,
          Win32_CThread_ThreadProcedure);

// Purpose: start-up of every framework thread: Windows exceptions (access
// violations...) in the thread are turned into the framework's C++
// exception, so the thread's error handling sees them.
void __fastcall Win32_CThread_OnStart(framework::CThread* self, void* /*edx*/) {
    self->CThread::OnStart();
}

void framework::CThread::OnStart() {
    S3RE_CALL(kSetSeTranslator, msvc6::Crt_set_se_translator)(S3RE_CALL(0x00610380, Win32_TranslateStructuredException));
}

// Purpose: start-up of a thread with a message queue: the thread start-up,
// then its Windows message queue is created, then whoever started the
// thread is told that it runs.
void __fastcall Win32_CMessagedThread_OnStart(framework::ThreadOverrideThis<framework::CMessagedThread>* self, void* /*edx*/) {
    framework::CMessagedThread* const thread = framework::ObjectFromThread(self);
    S3RE_CALL(kThreadOnStartThunk, Win32_CThread_OnStart)(thread, nullptr);
    CreateMessageQueue();
    framework::CEvent* const started = thread->startedEvent;
    if (started == nullptr) {
        return;
    }
    started->Set();
}

void framework::CMessagedThread::OnStart() {
    Win32_CMessagedThread_OnStart(ThreadOverridePlace(this), nullptr);
}

// Purpose: the body of a thread with a message queue: its message loop.
std::uint32_t __fastcall Win32_CMessagedThread_Main(framework::ThreadOverrideThis<framework::CMessagedThread>* self, void* /*edx*/) {
    return framework::ObjectFromThread(self)->Run();
}

std::uint32_t framework::CMessagedThread::Main() {
    return S3RE_CALL(0x0060f470, Win32_CMessagedThread_Main)(ThreadOverridePlace(this), nullptr);
}

// Purpose: start-up of a windowed application's thread: its Windows message
// queue first, then the thread start-up.
void __fastcall Win32_CWindowedApp_OnStart(framework::ThreadOverrideThis<framework::CWindowedApp>* self, void* /*edx*/) {
    CreateMessageQueue();
    S3RE_CALL(kThreadOnStartThunk, Win32_CThread_OnStart)(
        framework::ThreadOverridePlace<framework::CApplication>(framework::ObjectFromThread(self)), nullptr);
}

void framework::CWindowedApp::OnStart() { Win32_CWindowedApp_OnStart(ThreadOverridePlace(this), nullptr); }

// Purpose: an exception that another thread caught and posted to the
// application thread is thrown again here, so it reaches the application's
// error report.
std::uint32_t __fastcall Win32_CWindowedApp_OnException(framework::CWindowedApp* /*self*/, void* /*edx*/, std::uint32_t kind,
                                                        std::uintptr_t exception) {
    GameDebugLog(texts::kWindowedAppOnException);
    switch (kind) {
        case 0:
        case 1: {
            std::uintptr_t thrown = exception;  // a Win32::CException*
            Throw(&thrown, kThrowExceptionPointer);
        }
        case kExceptionKindInt: {
            std::int32_t thrown = 0;
            Throw(&thrown, kThrowInt);
        }
        case kExceptionKindChar: {
            // (the original reuses the argument's slot: only its low byte is the char)
            std::uintptr_t thrown = (exception & ~std::uintptr_t{0xFF}) | static_cast<std::uint8_t>(kThrownChar);
            Throw(&thrown, kThrowChar);
        }
        default:
            return kind;  // (the original's EAX still holds the kind it switched on)
    }
}

std::uint32_t framework::CWindowedApp::OnException(std::uint32_t kind, std::uintptr_t exception) {
    return Win32_CWindowedApp_OnException(this, nullptr, kind, exception);
}

// Purpose: the application thread's handling of thread messages: the
// "exception in a thread" message is passed to OnException.
std::uint32_t __fastcall Win32_CWindowedApp_OnThreadMessage(framework::QueueOverrideThis<framework::CWindowedApp>* self, void* /*edx*/,
                                                            std::uint32_t message, std::uintptr_t wParam,
                                                            std::uintptr_t lParam) {
    if (message != kThreadExceptionMessage) {
        return 0;  // the original leaves the caller's EAX (ignored)
    }
    return framework::ObjectFromQueue(self)->OnException(static_cast<std::uint32_t>(wParam), lParam);  // x64-ok: a number, no address
}

std::uint32_t framework::CWindowedApp::OnThreadMessage(std::uint32_t message, std::uintptr_t wParam,
                                                       std::uintptr_t lParam) {
    return Win32_CWindowedApp_OnThreadMessage(QueueOverridePlace(this), nullptr, message, wParam, lParam);
}

// Purpose: two thread objects are the same thread (the same thread id).
std::uint32_t __fastcall Win32_CThread_Equal(framework::CThread* self, void* /*edx*/, const void* other) {
    return self->threadId == static_cast<const framework::CThread*>(other)->threadId ? 1 : 0;
}

// Purpose: the entry point of every framework thread: runs the thread's
// Execute (start-up, body, end) and returns its exit code.
std::uint32_t __stdcall Win32_CThread_ThreadProcedure(void* parameter) {
    auto* const thread = static_cast<framework::CThread*>(parameter);  // (what CThread::Start passes)
    GameDebugLog(texts::kThreadStarted);
    const std::uint32_t result = thread->Execute();
    GameDebugLog(texts::kThreadEnded);
    return result;
}

// Purpose: a checksum of the game's own code (probably a tamper check;
// CConsoleThread::OnStart keeps it).
std::uint64_t __fastcall Win32_CApplication_ChecksumCode(framework::CApplication* self, void* /*edx*/) {
    return S3RE_CALL(kChecksumModuleCode, Win32_ChecksumModuleCode)(self->instance);
}

}  // namespace s3re::game
