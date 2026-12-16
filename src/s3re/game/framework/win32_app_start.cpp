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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void* __cdecl Crt_set_se_translator(void* translator);  // ../msvc6/crt_misc.cpp
void __cdecl JmpThunk_60e5d0();                         // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // ../msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CMessageQueue_Run(s3re::game::framework::CMessageQueue* self, void*);    // framework/win32_timer_queue.cpp
std::uint64_t __fastcall Win32_ChecksumModuleCode(const void* module);  // framework/win32_checksum.cpp

namespace {

constexpr std::uintptr_t kSetSeTranslator = 0x00622a47;   // the CRT's _set_se_translator
S3RE_CODE_CONSTANT std::uintptr_t kSeTranslator = S3RE_CODE(0x00610380, Win32_TranslateStructuredException);      // throws Win32::CStructuredException
constexpr std::uintptr_t kThreadOnStartThunk = 0x0060e5d0;  // jmp CThread::OnStart
constexpr std::uintptr_t kEventSet = 0x0042cf80;          // Win32::CEvent::Set
constexpr std::uintptr_t kMessageQueueRun = 0x0060d6b0;   // Win32::CMessageQueue::Run
constexpr std::uintptr_t kChecksumModuleCode = 0x0061b6e0;  // Win32::ChecksumModuleCode (ECX = HMODULE)
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

// ThrowInfo of the rethrown objects.
const std::uintptr_t kThrowExceptionPointer = throw_info::kCExceptionPointer;
const std::uintptr_t kThrowInt = throw_info::kInt;
const std::uintptr_t kThrowChar = throw_info::kChar;

constexpr std::uint32_t kMessagedThreadSubobject = 0xc;  // `this` of the thunked members, from the object
constexpr std::uint32_t kWindowedAppThreadPart = 0x10;   // CWindowedApp::OnStart's `this` minus the CThread part
constexpr std::uint32_t kWindowedAppQueuePart = 0x4c;    // OnThreadMessage's `this` minus the object
constexpr std::uint32_t kThreadExceptionMessage = 0x600;  // posted when a thread caught an exception
constexpr std::uint32_t kSlotOnException = 1;
constexpr std::uint32_t kSlotExecute = 7;  // the thread's Win32::CThread::Execute
constexpr std::uint32_t kPeekNoRemove = 0;  // PM_NOREMOVE
constexpr std::size_t kMessageBytes = 0x1c;  // MSG
constexpr std::uint32_t kExceptionKindInt = 2;
constexpr std::uint32_t kExceptionKindChar = 3;
constexpr char kThrownChar = 'a';

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }

// The object part at vbtable entry `entry` of a thunked member's `this`.
std::uint8_t* VirtualBasePart(void* self, std::uint32_t entry) {
    std::uint8_t* const object = Bytes(self) - kMessagedThreadSubobject;
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(object);
    return object + vbtable[entry];
}

std::uint32_t CreateMessageQueue() {
    std::uint8_t message[kMessageBytes];
    return static_cast<std::uint32_t>(g_importPeekMessageA.get()(message, nullptr, 0, 0, kPeekNoRemove));
}

[[noreturn]] void Throw(void* object, std::uintptr_t info) {
    using CxxThrowFn = void(__stdcall*)(void* object, const void* info);
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, CxxThrowFn)(object,
                                                                               reinterpret_cast<const void*>(info));
    __assume(0);
}

}  // namespace

using ThreadOnStartFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using OnExceptionFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t kind, std::uint32_t exception);
using ThreadMessageFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t message,
                                                   std::uint32_t wParam, std::uint32_t lParam);
using ThreadEqualFn = std::uint32_t(__fastcall*)(framework::CThread* self, void* edx, const void* other);
using ChecksumFn = std::uint64_t(__fastcall*)(void* self, void* edx);
using ThreadProcedureFn = std::uint32_t(__stdcall*)(void* thread);

std::uint32_t __fastcall Win32_CThread_OnStart(void* self, void* edx);
std::uint32_t __fastcall Win32_CMessagedThread_OnStart(void* self, void* edx);
std::uint32_t __fastcall Win32_CMessagedThread_Main(void* self, void* edx);
std::uint32_t __fastcall Win32_CWindowedApp_OnStart(void* self, void* edx);
std::uint32_t __fastcall Win32_CWindowedApp_OnException(void* self, void* edx, std::uint32_t kind,
                                                        std::uint32_t exception);
std::uint32_t __fastcall Win32_CWindowedApp_OnThreadMessage(void* self, void* edx, std::uint32_t message,
                                                            std::uint32_t wParam, std::uint32_t lParam);
std::uint32_t __fastcall Win32_CThread_Equal(framework::CThread* self, void* edx, const void* other);
std::uint64_t __fastcall Win32_CApplication_ChecksumCode(void* self, void* edx);
std::uint32_t __stdcall Win32_CThread_ThreadProcedure(void* thread);

S3RE_HOOK(0x00610370, Win32_CThread_OnStart, ThreadOnStartFn, Original_Win32_CThread_OnStart, Win32_CThread_OnStart);
S3RE_HOOK(0x0060f430, Win32_CMessagedThread_OnStart, ThreadOnStartFn, Original_Win32_CMessagedThread_OnStart,
          Win32_CMessagedThread_OnStart);
S3RE_HOOK(0x0060f470, Win32_CMessagedThread_Main, ThreadOnStartFn, Original_Win32_CMessagedThread_Main,
          Win32_CMessagedThread_Main);
S3RE_HOOK(0x0060f880, Win32_CWindowedApp_OnStart, ThreadOnStartFn, Original_Win32_CWindowedApp_OnStart,
          Win32_CWindowedApp_OnStart);
S3RE_HOOK(0x0060f8b0, Win32_CWindowedApp_OnException, OnExceptionFn, Original_Win32_CWindowedApp_OnException,
          Win32_CWindowedApp_OnException);
S3RE_HOOK(0x0060f940, Win32_CWindowedApp_OnThreadMessage, ThreadMessageFn,
          Original_Win32_CWindowedApp_OnThreadMessage, Win32_CWindowedApp_OnThreadMessage);
S3RE_HOOK(0x0060ec00, Win32_CThread_Equal, decltype(&Win32_CThread_Equal), Original_Win32_CThread_Equal, Win32_CThread_Equal);
S3RE_HOOK(0x0060eff0, Win32_CApplication_ChecksumCode, ChecksumFn, Original_Win32_CApplication_ChecksumCode,
          Win32_CApplication_ChecksumCode);
S3RE_HOOK(0x0060ec20, Win32_CThread_ThreadProcedure, ThreadProcedureFn, Original_Win32_CThread_ThreadProcedure,
          Win32_CThread_ThreadProcedure);

// Purpose: start-up of every framework thread: Windows exceptions (access
// violations...) in the thread are turned into the framework's C++
// exception, so the thread's error handling sees them.
std::uint32_t __fastcall Win32_CThread_OnStart(void* /*self*/, void* /*edx*/) {
    using SetTranslatorFn = std::uint32_t(__cdecl*)(std::uintptr_t translator);
    return S3RE_CALL_AS(kSetSeTranslator, msvc6::Crt_set_se_translator, SetTranslatorFn)(kSeTranslator);
}

// Purpose: start-up of a thread with a message queue: the thread start-up,
// then its Windows message queue is created, then whoever started the
// thread is told that it runs.
std::uint32_t __fastcall Win32_CMessagedThread_OnStart(void* self, void* /*edx*/) {
    S3RE_CALL_AS(kThreadOnStartThunk, msvc6::JmpThunk_60e5d0, ThisFn)(VirtualBasePart(self, 1), nullptr);
    const std::uint32_t peeked = CreateMessageQueue();
    void* const started = *reinterpret_cast<void**>(Bytes(self) - kMessagedThreadSubobject + 4);
    if (started == nullptr) {
        return peeked;
    }
    return reinterpret_cast<framework::CEvent*>(started)->Set();
}

// Purpose: the body of a thread with a message queue: its message loop.
std::uint32_t __fastcall Win32_CMessagedThread_Main(void* self, void* /*edx*/) {
    return S3RE_CALL_AS(kMessageQueueRun, Win32_CMessageQueue_Run, ThisFn)(VirtualBasePart(self, 2), nullptr);
}

// Purpose: start-up of a windowed application's thread: its Windows message
// queue first, then the thread start-up.
std::uint32_t __fastcall Win32_CWindowedApp_OnStart(void* self, void* /*edx*/) {
    CreateMessageQueue();
    return S3RE_CALL_AS(kThreadOnStartThunk, msvc6::JmpThunk_60e5d0, ThisFn)(Bytes(self) - kWindowedAppThreadPart,
                                                                             nullptr);
}

// Purpose: an exception that another thread caught and posted to the
// application thread is thrown again here, so it reaches the application's
// error report.
std::uint32_t __fastcall Win32_CWindowedApp_OnException(void* /*self*/, void* /*edx*/, std::uint32_t kind,
                                                        std::uint32_t exception) {
    GameDebugLog(texts::kWindowedAppOnException);
    switch (kind) {
        case 0:
        case 1: {
            std::uint32_t thrown = exception;  // a Win32::CException*
            Throw(&thrown, kThrowExceptionPointer);
        }
        case kExceptionKindInt: {
            std::int32_t thrown = 0;
            Throw(&thrown, kThrowInt);
        }
        case kExceptionKindChar: {
            // (the original reuses the argument's slot: only its low byte is the char)
            std::uint32_t thrown = (exception & 0xFFFFFF00u) | static_cast<std::uint8_t>(kThrownChar);
            Throw(&thrown, kThrowChar);
        }
        default:
            return kind;  // (the original's EAX still holds the kind it switched on)
    }
}

// Purpose: the application thread's handling of thread messages: the
// "exception in a thread" message is passed to OnException.
std::uint32_t __fastcall Win32_CWindowedApp_OnThreadMessage(void* self, void* /*edx*/, std::uint32_t message,
                                                            std::uint32_t wParam, std::uint32_t lParam) {
    if (message != kThreadExceptionMessage) {
        return 0;  // the original leaves the caller's EAX (ignored)
    }
    void* const object = Bytes(self) - kWindowedAppQueuePart;
    const auto onException =
        reinterpret_cast<Arg2Fn>((*static_cast<void* const* const*>(object))[kSlotOnException]);
    return onException(object, nullptr, wParam, lParam);
}

// Purpose: two thread objects are the same thread (same +0x14).
std::uint32_t __fastcall Win32_CThread_Equal(framework::CThread* self, void* /*edx*/, const void* other) {
    const auto mine = *reinterpret_cast<const std::uint32_t*>(Bytes(self) + 0x14);
    const auto theirs = *reinterpret_cast<const std::uint32_t*>(static_cast<const std::uint8_t*>(other) + 0x14);
    return mine == theirs ? 1 : 0;
}

// Purpose: the entry point of every framework thread: runs the thread's
// Execute (start-up, body, end) and returns its exit code.
std::uint32_t __stdcall Win32_CThread_ThreadProcedure(void* thread) {
    GameDebugLog(texts::kThreadStarted);
    const std::uint32_t result = CallAt<ThisFn>(
        reinterpret_cast<std::uintptr_t>((*static_cast<void* const* const*>(thread))[kSlotExecute]))(thread, nullptr);
    GameDebugLog(texts::kThreadEnded);
    return result;
}

// Purpose: a checksum of the game's own code (probably a tamper check;
// CConsoleThread::OnStart keeps it).
std::uint64_t __fastcall Win32_CApplication_ChecksumCode(void* self, void* /*edx*/) {
    void* const module = *reinterpret_cast<void**>(Bytes(self) + 8);
    return S3RE_CALL_AS(kChecksumModuleCode, Win32_ChecksumModuleCode, std::uint64_t(__fastcall*)(void*, void*))(
        module, nullptr);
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
    return {Original_Win32_CThread_OnStart,      Original_Win32_CMessagedThread_OnStart,
            Original_Win32_CMessagedThread_Main, Original_Win32_CWindowedApp_OnStart,
            Original_Win32_CWindowedApp_OnException, Original_Win32_CWindowedApp_OnThreadMessage,
            Original_Win32_CThread_Equal,        Original_Win32_CApplication_ChecksumCode,
            Original_Win32_CThread_ThreadProcedure};
}

Functions Ours() {
    return {&Win32_CThread_OnStart,      &Win32_CMessagedThread_OnStart, &Win32_CMessagedThread_Main,
            &Win32_CWindowedApp_OnStart, &Win32_CWindowedApp_OnException, &Win32_CWindowedApp_OnThreadMessage,
            &Win32_CThread_Equal,        &Win32_CApplication_ChecksumCode, &Win32_CThread_ThreadProcedure};
}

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
            case 0: out.eax = f.messagedOnStart(g_object + kMessagedThreadSubobject, nullptr); break;
            case 1: out.eax = f.messagedMain(g_object + kMessagedThreadSubobject, nullptr); break;
            case 2: out.eax = f.appOnStart(g_object + 0x20, nullptr); break;
            case 3: out.thrown = Guarded(f.onException, in.args[0], in.args[1], &out.eax); break;
            case 4:
                out.eax = f.onThreadMessage(g_object + 0x10 + kWindowedAppQueuePart, nullptr, in.args[0], in.args[1],
                                            in.args[2]);
                if (in.args[0] != kThreadExceptionMessage) {
                    out.eax = 0;  // the original's is the caller's (not compared)
                }
                break;
            case 5: out.eax = f.threadProcedure(g_object + 0x10); break;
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
    const std::uint32_t a = Original_Win32_CThread_OnStart(nullptr, nullptr);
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
        std::uint8_t app[16] = {};
        std::memcpy(app + 8, &module, sizeof(module));
        same &= S3RE_EXPECT_EQ(Original_Win32_CApplication_ChecksumCode(app, nullptr), ours(app, nullptr));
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

std::uint32_t __fastcall WrongMessagedOnStart(framework::CThread* self, void* edx) {
    CreateMessageQueue();  // wrong: the queue is made before the thread start-up
    CallAt<ThisFn>(kThreadOnStartThunk)(VirtualBasePart(self, 1), nullptr);
    void* const started = *reinterpret_cast<void**>(Bytes(self) - kMessagedThreadSubobject + 4);
    return started != nullptr ? CallAt<ThisFn>(kEventSet)(started, edx) : 0;
}

std::uint32_t __fastcall WrongOnException(framework::CThread* self, void* edx, std::uint32_t kind, std::uint32_t exception) {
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
