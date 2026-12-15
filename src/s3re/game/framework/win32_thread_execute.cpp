// Win32::CThread::Execute (0x0060e2d0, Win32\Classes.cpp; u1): the body of
// every framework thread (vtable slot 7; the application's own thread
// through 0x60f000, the others from the thread start routine). thiscall, no
// arguments; EAX = the thread's exit code.
//
//   state (+0x18) = 5; OnStart (slot 4); state = (state & ~1) | 2;
//   result = Main (slot 5); OnExit (slot 6); state = 0x12; return result.
//
// All of it inside one try block (EH state 0) with five catch clauses
// (funcinfo 0x68e340, frame handler stub 0x6527aa), each reporting the
// exception through slot 8, HandleUnhandledException(kind, exception)
// (win32_unhandled.cpp), then state = 0x12 and EAX = -1 (continuation
// 0x60e459):
//   catch (Win32::CException* e)            kind 0, e (0x60e33f)
//   catch (Win32::CStructuredException& e)  kind 1, a static copy (0x60e353):
//       the first one caught is copied (inlined copy constructor) into the
//       function-local static 0x7e8e30 (guard 0x7e8e28 bit 0; atexit stub
//       0x60e480 destroys it); later ones pass that first copy again. The
//       message is assigned under EH state 2 (unwind action 0x6527a0:
//       ~CObject on the static), the rest under state 1. The message's
//       allocator byte is [ebp-0x11], a frame byte never written.
//   catch (exception& e)  (MSVC 6.0's STL base class)  DebugLog("BASE: STL
//       Exception occurred %s", e.what()) (slot 1), then kind 3, null
//       (0x60e40d)
//   catch (unsigned int)                    kind 2, null (0x60e435)
//   catch (...)                             kind 3, null (0x60e447)
// What the clauses catch is decided by the game's own C++ runtime
// (__CxxFrameHandler 0x61ec26 with this funcinfo): type matching through
// the thrown object's catchable types, a rethrow (`throw;`) replaced by the
// exception in flight, a Windows exception first given to the thread's SE
// translator (_set_se_translator, set by CThread::OnStart 0x610370: it
// throws a CStructuredException) and otherwise caught by catch (...)
// (breakpoints excepted), the inner frames unwound before the catch block,
// a thrown object destroyed after it.
//
// Ours keeps that machinery instead of imitating it: the same frame layout
// (EBP-based, the EH registration at [ebp-0x10]), its own copy of the
// funcinfo (the same clauses, type descriptors, catch-object offsets and
// unwind map, our catch blocks) and a frame handler that hands it to the
// game's __CxxFrameHandler, exactly as the compiler-generated stub 0x6527aa
// does. So every exception is caught (or not) at the same moment, in the
// same order against the inner frames' unwinding and with the same object
// lifetimes as in the original. The parts the runtime calls are naked
// (the entry, the catch blocks, which run with EBP = our frame and return
// the continuation address, and the continuation); the work is C++. The
// frame handler is registered as a safe exception handler of s3re.dll
// (win32_thread_execute_safeseh.asm): Windows only calls handlers that a
// SafeSEH image lists.
//
// The allocator byte: ours reads the same never-written frame byte as the
// original (the frame is mirrored, docs/reimplementation_notes.md "Mirrored
// frames"); its value is never used (MSVC 6.0's allocator is empty).

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/call.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl Crt_atexit(std::uintptr_t function);  // ../msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using framework::CStructuredException;
using framework::CThread;

// The frame, mirrored from the original (EBP-relative; struct base EBP -
// 0x24). The catch-object slots are written by the runtime before a catch
// block runs (the funcinfo's offsets).
#pragma pack(push, 1)
struct ThreadExecuteFrame {
    void* caughtStdException;                // [ebp-0x24] catch (exception&): the object
    CStructuredException* caughtStructured;  // [ebp-0x20] catch (CStructuredException&): the object
    void* caughtException;                   // [ebp-0x1c] catch (CException*): the pointer
    CThread* self;                           // [ebp-0x18]
    std::uint8_t unused14[3];                // [ebp-0x14]
    std::uint8_t allocatorByte;              // [ebp-0x11] never written (the static's message allocator)
    std::uint32_t savedEsp;                  // [ebp-0x10] the EH registration: ESP for the continuation
    std::uint32_t next;                      // [ebp-0x0c]   the previous fs:[0]
    std::uint32_t handler;                   // [ebp-0x08]   the frame handler
    std::int32_t ehState;                    // [ebp-0x04]   EH state
};
#pragma pack(pop)
static_assert(sizeof(ThreadExecuteFrame) == 0x24);
static_assert(offsetof(ThreadExecuteFrame, self) == 0x24 - 0x18);
static_assert(offsetof(ThreadExecuteFrame, allocatorByte) == 0x24 - 0x11);
static_assert(offsetof(ThreadExecuteFrame, ehState) == 0x24 - 0x04);

namespace {

constexpr std::uintptr_t kAtExit = 0x0061e812;              // atexit (cdecl)
S3RE_CODE_CONSTANT std::uintptr_t kDestroyCaughtStatic = S3RE_CODE(0x0060e480, StaticDtor_7e8e30);  // the atexit stub: ~CStructuredException(0x7e8e30)
constexpr std::uintptr_t kUnwindCaughtStatic = 0x006527a0;  // unwind action: ~CObject(0x7e8e30) (code; raw-ok)

// Win32::CThread's virtual slots.
constexpr std::uint32_t kSlotOnStart = 4;
constexpr std::uint32_t kSlotMain = 5;
constexpr std::uint32_t kSlotOnExit = 6;
constexpr std::uint32_t kSlotHandleUnhandledException = 8;
constexpr std::uint32_t kSlotWhat = 1;  // exception::what

// CThread::state (+0x18) values.
constexpr std::uint32_t kStateStarting = 5;
constexpr std::uint32_t kStateNotStartedBit = 1;  // set by the constructor, cleared after OnStart
constexpr std::uint32_t kStateRunningBit = 2;     // set after OnStart
constexpr std::uint32_t kStateEnded = 0x12;

constexpr std::uint32_t kExitCodeAfterException = 0xFFFFFFFFu;  // -1

// HandleUnhandledException's kinds (win32_unhandled.cpp).
enum ExceptionKind : std::uint32_t {
    kKindException = 0,   // a Win32::CException*
    kKindStructured = 1,  // a Win32::CStructuredException (the static copy)
    kKindUnsignedInt = 2,  // a thrown unsigned int (reported as "Not enough memory ...")
    kKindUnknown = 3,     // an STL exception or anything else
};

// EH states of the frame.
constexpr std::int32_t kEhStateTry = 0;
constexpr std::int32_t kEhStateInCatch = 1;     // what the runtime sets for the catch blocks
constexpr std::int32_t kEhStateCopyingMessage = 2;

constexpr std::uint8_t kGuardConstructed = 1;
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;  // the length -1 the original pushes

// MSVC 6.0's exception-handling tables (the compiler's layout; magic
// 0x19930520).
#pragma pack(push, 4)
struct UnwindMapEntry {
    std::int32_t toState;
    std::uint32_t action;  // code address, 0 = nothing to do
};
struct HandlerType {
    std::uint32_t adjectives;      // 8: the clause takes a reference
    std::uint32_t typeDescriptor;  // 0: catch (...)
    std::int32_t catchObject;      // EBP-relative slot of the caught object, 0: none
    void (*handler)();             // the catch block
};
struct TryBlockMapEntry {
    std::int32_t tryLow, tryHigh, catchHigh, catchCount;
    const HandlerType* handlers;
};
struct FuncInfo {
    std::uint32_t magic;
    std::int32_t maxState;
    const UnwindMapEntry* unwindMap;
    std::uint32_t tryBlockCount;
    const TryBlockMapEntry* tryBlockMap;
    std::uint32_t ipMapCount;  // unused on x86
    const void* ipToStateMap;
};
#pragma pack(pop)

constexpr std::uint32_t kFuncInfoMagic = 0x19930520;
constexpr std::uint32_t kByReference = 8;

using Slot0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using HandleUnhandledFn = void(__fastcall*)(void* self, void* edx, std::uint32_t kind, const void* exception);
using AtExitFn = int(__cdecl*)(std::uintptr_t function);

void* const* VtableOf(const void* object) { return *static_cast<void* const* const*>(object); }

std::uint32_t CallSlot(void* object, std::uint32_t slot) {
    return reinterpret_cast<Slot0Fn>(VtableOf(object)[slot])(object, nullptr);
}

void ReportUnhandled(CThread* self, ExceptionKind kind, const void* exception) {
    reinterpret_cast<HandleUnhandledFn>(VtableOf(self)[kSlotHandleUnhandledException])(self, nullptr, kind,
                                                                                         exception);
}

}  // namespace

// --- the C++ parts ----------------------------------------------------------

// The try block: the thread's start, main loop and end (0x60e2f6..0x60e325).
std::uint32_t __cdecl ThreadExecute_Body(CThread* self) {
    self->state = kStateStarting;
    CallSlot(self, kSlotOnStart);
    self->state = (self->state & ~kStateNotStartedBit) | kStateRunningBit;
    const std::uint32_t result = CallSlot(self, kSlotMain);
    CallSlot(self, kSlotOnExit);
    self->state = kStateEnded;
    return result;
}

// The inlined copy into the function-local static (0x60e353..0x60e3f5): only
// the first time. The EH state is 2 while the message is assigned (the
// original writes the low byte of a state the runtime set to 1).
void ThreadExecute_KeepStructuredCopy(ThreadExecuteFrame* frame) {
    const std::uint8_t guard = g_caughtStructuredGuard;
    if ((guard & kGuardConstructed) != 0) {
        return;
    }
    CStructuredException& copy = g_caughtStructuredException.get();
    const CStructuredException& source = *frame->caughtStructured;
    copy.base.vbase = vbtables::kCStructuredException;
    g_caughtStructuredGuard = static_cast<std::uint8_t>(guard | kGuardConstructed);
    copy.base.vtable = vtables::kCObject;
    msvc6::String* const message = &copy.base.message;
    message->allocator = frame->allocatorByte;
    frame->ehState = kEhStateCopyingMessage;
    msvc6::detail::Clear(message);
    msvc6::String_AssignSubstr(message, nullptr, &source.base.message, 0, kWholeString);
    copy.base.vtable = vtables::kCRunTimeError;
    copy.code = source.code;
    std::memcpy(&copy.record, &source.record, sizeof(copy.record));
    std::memcpy(&copy.context, &source.context, sizeof(copy.context));
    frame->ehState = kEhStateInCatch;
    copy.base.vtable = vtables::kCStructuredException;
    S3RE_CALL_AS(kAtExit, msvc6::Crt_atexit, AtExitFn)(kDestroyCaughtStatic);
}

// The catch blocks' work.
void __cdecl ThreadExecute_CatchException(ThreadExecuteFrame* frame) {
    ReportUnhandled(frame->self, kKindException, frame->caughtException);
}

void __cdecl ThreadExecute_CatchStructured(ThreadExecuteFrame* frame) {
    ThreadExecute_KeepStructuredCopy(frame);
    ReportUnhandled(frame->self, kKindStructured, &g_caughtStructuredException);
}

void __cdecl ThreadExecute_CatchStdException(ThreadExecuteFrame* frame) {
    const auto what = CallSlot(frame->caughtStdException, kSlotWhat);
    GameDebugLog(texts::kStlExceptionOccurred, what);
    ReportUnhandled(frame->self, kKindUnknown, nullptr);
}

void __cdecl ThreadExecute_CatchUnsignedInt(ThreadExecuteFrame* frame) {
    ReportUnhandled(frame->self, kKindUnsignedInt, nullptr);
}

void __cdecl ThreadExecute_CatchAll(ThreadExecuteFrame* frame) {
    ReportUnhandled(frame->self, kKindUnknown, nullptr);
}

// After a catch block (0x60e459): the thread has ended, exit code -1.
std::uint32_t __cdecl ThreadExecute_AfterCatch(CThread* self) {
    self->state = kStateEnded;
    return kExitCodeAfterException;
}

// --- the parts the runtime calls ----------------------------------------------

std::uint32_t __fastcall Win32_CThread_Execute(void* self, void* edx);
extern "C" void Win32_CThread_Execute_FrameHandler();
void ThreadExecute_Continuation();
void ThreadExecute_CatchExceptionBlock();
void ThreadExecute_CatchStructuredBlock();
void ThreadExecute_CatchStdExceptionBlock();
void ThreadExecute_CatchUnsignedIntBlock();
void ThreadExecute_CatchAllBlock();

namespace {

// The funcinfo (0x68e340's contents with our catch blocks).
constinit const UnwindMapEntry kUnwindMap[] = {
    {-1, 0},                    // 0: the try block
    {-1, 0},                    // 1: a catch block
    {1, kUnwindCaughtStatic},   // 2: the static's message being assigned
};
// Not constinit: the type descriptors are addresses in our data copy in the
// direct build (game/vtables.h, S3RE_DATA_CONSTANT).
const HandlerType kHandlers[] = {
    {0, type_descriptor::kCWin32ExceptionPointer, -0x1c, &ThreadExecute_CatchExceptionBlock},
    {kByReference, type_descriptor::kCStructuredException, -0x20, &ThreadExecute_CatchStructuredBlock},
    {kByReference, type_descriptor::kStdException, -0x24, &ThreadExecute_CatchStdExceptionBlock},
    {0, type_descriptor::kUnsignedInt, 0, &ThreadExecute_CatchUnsignedIntBlock},
    {0, 0, 0, &ThreadExecute_CatchAllBlock},
};
constinit const TryBlockMapEntry kTryBlocks[] = {
    {kEhStateTry, kEhStateTry, kEhStateCopyingMessage, 5, kHandlers},
};

}  // namespace

constinit const FuncInfo g_threadExecuteFuncInfo = {kFuncInfoMagic, 3, kUnwindMap, 1, kTryBlocks, 0, nullptr};

using ThreadExecuteFn = decltype(&Win32_CThread_Execute);
S3RE_HOOK(0x0060e2d0, Win32_CThread_Execute, ThreadExecuteFn, Original_Win32_CThread_Execute,
          Win32_CThread_Execute);

// Purpose: Runs a framework thread: its start (OnStart), its main loop
// (Main) and its end (OnExit), and reports an exception any of them lets
// through to the thread's HandleUnhandledException. Returns the thread's
// exit code (Main's result, or -1 after an exception).
__declspec(naked) std::uint32_t __fastcall Win32_CThread_Execute(void* /*self*/, void* /*edx*/) {
    __asm {
        push ebp
        mov ebp, esp
        push -1                                  // EH state: none yet
        push offset Win32_CThread_Execute_FrameHandler
        mov eax, dword ptr fs:[0]
        push eax
        mov dword ptr fs:[0], esp                // the EH registration at [ebp-0x10]
        sub esp, 0x18                            // the locals (ThreadExecuteFrame)
        push ebx
        push esi
        push edi
        mov [ebp-0x10], esp                      // ESP for the continuation
        mov [ebp-0x18], ecx                      // self
        mov dword ptr [ebp-4], 0                 // the try block
        push ecx
        call ThreadExecute_Body
        add esp, 4
        mov ecx, [ebp-0x0c]
        mov dword ptr fs:[0], ecx
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}

// __CxxFrameHandler (MSVC 6.0 runtime; EAX = the function's tables).
static S3RE_CODE_CONSTANT std::uintptr_t kCxxFrameHandler = S3RE_CODE(0x0061ec26, HostCxxFrameHandler);

// Purpose: The frame's exception handler: the game's C++ runtime with the
// frame's tables (the compiler's stub, as 0x6527aa).
extern "C" __declspec(naked) void Win32_CThread_Execute_FrameHandler() {
    __asm {
        mov eax, offset g_threadExecuteFuncInfo
        jmp dword ptr [kCxxFrameHandler]
    }
}

// The catch blocks: called by the runtime with EBP = the frame; they
// return the continuation's address.
#define S3RE_THREAD_EXECUTE_CATCH_BLOCK(block, work) \
    __declspec(naked) void block() {                 \
        __asm lea eax, [ebp-0x24]                    \
        __asm push eax                               \
        __asm call work                              \
        __asm add esp, 4                             \
        __asm mov eax, offset ThreadExecute_Continuation \
        __asm ret                                    \
    }

S3RE_THREAD_EXECUTE_CATCH_BLOCK(ThreadExecute_CatchExceptionBlock, ThreadExecute_CatchException)
S3RE_THREAD_EXECUTE_CATCH_BLOCK(ThreadExecute_CatchStructuredBlock, ThreadExecute_CatchStructured)
S3RE_THREAD_EXECUTE_CATCH_BLOCK(ThreadExecute_CatchStdExceptionBlock, ThreadExecute_CatchStdException)
S3RE_THREAD_EXECUTE_CATCH_BLOCK(ThreadExecute_CatchUnsignedIntBlock, ThreadExecute_CatchUnsignedInt)
S3RE_THREAD_EXECUTE_CATCH_BLOCK(ThreadExecute_CatchAllBlock, ThreadExecute_CatchAll)

#undef S3RE_THREAD_EXECUTE_CATCH_BLOCK

// The continuation after a catch block: the runtime jumps here with EBP
// and ESP of the frame (ESP = [ebp-0x10]).
__declspec(naked) void ThreadExecute_Continuation() {
    __asm {
        push dword ptr [ebp-0x18]
        call ThreadExecute_AfterCatch
        add esp, 4
        mov ecx, [ebp-0x0c]
        mov dword ptr fs:[0], ecx
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}

}  // namespace s3re::game
