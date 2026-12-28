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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/framework/framework_layout.h"
#include "msvc6/crt_thread_data.h"
#include "msvc6/throw.h"
#include "system/compiler.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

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

#if S3RE_WITH_TESTS
template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}
#endif  // S3RE_WITH_TESTS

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// OnStart members: the callees are stubbed (the CThread::OnStart thunk,
// CEvent::Set, CMessageQueue::Run; ECX recorded relative to the object) and
// PeekMessageA is a fake that logs its arguments (the MSG by presence);
// CThread::OnStart itself runs against the real _set_se_translator (the
// previous translator is put back after each case). OnException is called
// under SEH: compared are that both throw, the ThrowInfo and the thrown
// dword. OnThreadMessage: the object's slot 1 is a logging fake.
// operator==: random +0x14 values. ChecksumCode: the modules S3.EXE and
// s3re.dll (a null module makes it throw), compared in EDX:EAX.

namespace {

std::vector<std::uint32_t>* g_log = nullptr;

int __stdcall FakePeekMessage(void* msg, void* window, std::uint32_t first, std::uint32_t last,
                              std::uint32_t remove) {
    g_log->insert(g_log->end(), {0xBEEF, msg != nullptr, static_cast<std::uint32_t>(
                                                            reinterpret_cast<std::uintptr_t>(window)),
                                 first, last, remove});
    return static_cast<int>(g_log->size() * 3 + 1);
}

std::uint32_t __fastcall FakeOnException(void* self, void*, std::uint32_t kind, std::uint32_t exception) {
    g_log->insert(g_log->end(), {0x1001, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)), kind,
                                 exception});
    return 0x5151;
}
std::uint32_t __fastcall FakeExecute(void* self, void*) {
    g_log->insert(g_log->end(), {0x1007, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))});
    return 0x7007;
}
void* const kFakeAppVtable[] = {nullptr, reinterpret_cast<void*>(&FakeOnException), nullptr, nullptr, nullptr,
                                nullptr, nullptr, reinterpret_cast<void*>(&FakeExecute)};

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    std::uint32_t value = 0;
};

int ThrowFilter(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->value = *reinterpret_cast<const std::uint32_t*>(record->ExceptionInformation[1]);
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

Thrown Guarded(OnExceptionFn fn, std::uint32_t kind, std::uint32_t exception, std::uint32_t* eax) {
    Thrown out;
    __try {
        *eax = fn(nullptr, nullptr, kind, exception);
    } __except (ThrowFilter(GetExceptionInformation(), &out)) {
    }
    return out;
}

struct Functions {
    ThreadOnStartFn threadOnStart, messagedOnStart, messagedMain, appOnStart;
    OnExceptionFn onException;
    ThreadMessageFn onThreadMessage;
    ThreadEqualFn equal;
    ChecksumFn checksum;
    ThreadProcedureFn threadProcedure;
};

Functions Originals() {
    return {test::AnyFunction(Original_Win32_CThread_OnStart),      test::AnyFunction(Original_Win32_CMessagedThread_OnStart),
            Original_Win32_CMessagedThread_Main, test::AnyFunction(Original_Win32_CWindowedApp_OnStart),
            Original_Win32_CWindowedApp_OnException, Original_Win32_CWindowedApp_OnThreadMessage,
            test::AnyFunction(Original_Win32_CThread_Equal),        Original_Win32_CApplication_ChecksumCode,
            Original_Win32_CThread_ThreadProcedure};
}

Functions Ours() {
    return {test::AnyFunction(&Win32_CThread_OnStart),      test::AnyFunction(&Win32_CMessagedThread_OnStart), &Win32_CMessagedThread_Main,
            test::AnyFunction(&Win32_CWindowedApp_OnStart), &Win32_CWindowedApp_OnException, &Win32_CWindowedApp_OnThreadMessage,
            test::AnyFunction(&Win32_CThread_Equal),        &Win32_CApplication_ChecksumCode, &Win32_CThread_ThreadProcedure};
}

constexpr std::uint32_t kMessagedThreadSubobject = 0xc;  // `this` of the thunked members, from the object
constexpr std::uint32_t kWindowedAppQueuePart = 0x4c;    // OnThreadMessage's `this` minus the object
constexpr std::size_t kObjectBytes = 0x80;
alignas(16) std::uint8_t g_object[kObjectBytes];
alignas(16) std::uint8_t g_other[kObjectBytes];
std::int32_t g_vbtable[3];

struct Outcome {
    std::uint32_t eax = 0;
    std::uint64_t checksum = 0;
    Thrown thrown;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::uint8_t object[kObjectBytes];
};

struct CaseInput {
    std::uint32_t op;
    std::uint8_t object[kObjectBytes];
    std::uint8_t other[kObjectBytes];
    std::int32_t vbtable[3];
    std::uint32_t args[3];
    bool hasEvent;
};

Outcome RunCase(const Functions& f, const CaseInput& in) {
    Outcome out;
    std::memcpy(g_object, in.object, kObjectBytes);
    std::memcpy(g_other, in.other, kObjectBytes);
    std::memcpy(g_vbtable, in.vbtable, sizeof(g_vbtable));
    *reinterpret_cast<std::int32_t**>(g_object) = g_vbtable;
    *reinterpret_cast<void**>(g_object + 4) = in.hasEvent ? g_other : nullptr;
    *reinterpret_cast<void* const**>(g_object + 0x10) = kFakeAppVtable;
    g_log = &out.log;
    const std::uintptr_t peekSlot = g_importPeekMessageA.address();
    const void* fakePeek = reinterpret_cast<const void*>(&FakePeekMessage);
    test::PatchBytes(peekSlot, &fakePeek, sizeof(fakePeek));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(g_object));
        stubs.Install<0, kThreadOnStartThunk>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
            return 0x6100u + self;
        });
        stubs.Install<0, kEventSet>([](CGameData*, std::uint32_t self, const std::uint32_t*) { return 0x6200u + self; });
        stubs.Install<0, kMessageQueueRun>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
            return 0x6300u + self;
        });
        switch (in.op) {
            case 0: out.eax = f.messagedOnStart(test::AnyPointer(g_object + kMessagedThreadSubobject), nullptr); break;
            case 1: out.eax = f.messagedMain(test::AnyPointer(g_object + kMessagedThreadSubobject), nullptr); break;
            case 2: out.eax = f.appOnStart(test::AnyPointer(g_object + 0x20), nullptr); break;
            case 3: out.thrown = Guarded(f.onException, in.args[0], in.args[1], &out.eax); break;
            case 4:
                out.eax = f.onThreadMessage(test::AnyPointer(g_object + 0x10 + kWindowedAppQueuePart), nullptr, in.args[0], in.args[1],
                                            in.args[2]);
                if (in.args[0] != kThreadExceptionMessage) {
                    out.eax = 0;  // the original's is the caller's (not compared)
                }
                break;
            case 5: out.eax = f.threadProcedure(reinterpret_cast<framework::CThread*>(g_object + 0x10)); break;
            default: out.eax = f.equal(test::AnyPointer(g_object), nullptr, g_other); break;
        }
        out.calls = stubs.Take();
    }
    test::UnpatchBytes(peekSlot);
    g_log = nullptr;
    std::memcpy(out.object, g_object, kObjectBytes);
    return out;
}

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    test::Rng& rng = ctx.rng();
    CaseInput in{};
    in.op = rng.Below(7);
    rng.Fill(in.object, sizeof(in.object));
    rng.Fill(in.other, sizeof(in.other));
    if (rng.Chance(1, 2)) {
        std::memcpy(in.other + 0x14, in.object + 0x14, 4);
    }
    in.vbtable[0] = 0;
    in.vbtable[1] = static_cast<std::int32_t>(rng.Below(0x40)) - 8;
    in.vbtable[2] = static_cast<std::int32_t>(rng.Below(0x40)) - 8;
    static constexpr std::uint32_t kMessages[] = {kThreadExceptionMessage, 0x5ff, 0x601, 0, 0x400};
    in.args[0] = in.op == 3 ? (rng.Chance(1, 6) ? rng.Next32() : rng.Below(5))
                            : (rng.Chance(1, 2) ? kThreadExceptionMessage : kMessages[rng.Below(5)]);
    in.args[1] = rng.Next32();
    in.args[2] = rng.Next32();
    in.hasEvent = rng.Chance(2, 3);
    const Outcome a = RunCase(Originals(), in);
    const Outcome b = RunCase(ours, in);
    bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
    same &= S3RE_EXPECT_EQ(a.thrown.threw, b.thrown.threw);
    same &= S3RE_EXPECT_EQ(a.thrown.info, b.thrown.info);
    same &= S3RE_EXPECT_EQ(a.thrown.value, b.thrown.value);
    same &= S3RE_EXPECT(a.log == b.log);
    same &= S3RE_EXPECT(a.calls == b.calls);
    same &= S3RE_EXPECT_MEM_EQ(a.object, b.object, kObjectBytes);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u, arg 0x%x", index, in.op, in.args[0]);
    }
    return same;
}

bool CompareThreadOnStart(test::Context& ctx, ThreadOnStartFn ours) {
    using SetTranslatorFn = std::uintptr_t(__cdecl*)(std::uintptr_t translator);
    const auto set = reinterpret_cast<SetTranslatorFn>(kSetSeTranslator);
    const std::uintptr_t before = set(0);
    const std::uint32_t a = (Original_Win32_CThread_OnStart(nullptr, nullptr), 0u);
    const std::uintptr_t afterOriginal = set(0);
    const std::uint32_t b = ours(nullptr, nullptr);
    const std::uintptr_t afterOurs = set(before);
    bool same = S3RE_EXPECT_EQ(a, 0u);  // set(0) cleared it before each call
    same &= S3RE_EXPECT_EQ(b, 0u);
    same &= S3RE_EXPECT_EQ(afterOriginal, kSeTranslator);
    same &= S3RE_EXPECT_EQ(afterOurs, afterOriginal);
    return same;
}

bool CompareChecksum(test::Context& ctx, ChecksumFn ours) {
    // (not null: ChecksumModuleCode throws a CHResult for a module <= 0)
    void* const modules[] = {reinterpret_cast<void*>(0x00400000), GetModuleHandleA("s3re.dll")};
    bool same = true;
    for (void* module : modules) {
        msvc6::ObjectBytes<framework::CApplication> app{};
        app->instance = module;
        same &= S3RE_EXPECT_EQ(Original_Win32_CApplication_ChecksumCode(app.get(), nullptr), ours(app.get(), nullptr));
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    if (!CompareThreadOnStart(ctx, ours.threadOnStart) || !CompareChecksum(ctx, ours.checksum)) {
        return;
    }
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

std::uint32_t __fastcall WrongMessagedOnStart(framework::ThreadOverrideThis<framework::CMessagedThread>* self, void* edx) {
    CreateMessageQueue();  // wrong: the queue is made before the thread start-up
    framework::CMessagedThread* const thread = framework::ObjectFromThread(self);
    CallAt<ThisFn>(kThreadOnStartThunk)(static_cast<framework::CThread*>(thread), nullptr);
    void* const started = thread->startedEvent;
    return started != nullptr ? CallAt<ThisFn>(kEventSet)(started, edx) : 0;
}

std::uint32_t __fastcall WrongOnException(framework::CWindowedApp* self, void* edx, std::uint32_t kind, std::uintptr_t exception) {
    return Win32_CWindowedApp_OnException(self, edx, kind == 3 ? 2 : kind, exception);  // wrong: char as int
}

}  // namespace

S3RE_TEST(Win32AppStart_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(Win32AppStart_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.messagedOnStart = test::AnyFunction(&WrongMessagedOnStart);
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.onException = test::AnyFunction(&WrongOnException);
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
