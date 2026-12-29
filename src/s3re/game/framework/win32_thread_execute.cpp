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
//
// In 64 bits exceptions work through tables the compiler makes, so there it
// is the plain C++ the original was written as: one try block with the five
// catch clauses. This file is compiled with /EHa for it (CMakeLists.txt):
// only then does the runtime hand a Windows exception to the thread's
// translator and to catch (...) here. The allocator byte is 0.

#include "common/word_size.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/exception.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"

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
struct ThreadExecuteFrame {
    framework::StdExceptionVirtuals* caughtStdException;                // [ebp-0x24] catch (exception&): the object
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
static_assert(sizeof(void*) != 4 || sizeof(ThreadExecuteFrame) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(ThreadExecuteFrame, self) == 0x24 - 0x18);
static_assert(sizeof(void*) != 4 || offsetof(ThreadExecuteFrame, allocatorByte) == 0x24 - 0x11);
static_assert(sizeof(void*) != 4 || offsetof(ThreadExecuteFrame, ehState) == 0x24 - 0x04);

namespace {

constexpr std::uintptr_t kAtExit = 0x0061e812;              // atexit (cdecl)
S3RE_CODE_CONSTANT std::uintptr_t kDestroyCaughtStatic = S3RE_CODE(0x0060e480, StaticDtor_7e8e30);  // the atexit stub: ~CStructuredException(0x7e8e30)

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

constexpr std::uint8_t kGuardConstructed = 1;

void ReportUnhandled(CThread* self, ExceptionKind kind, void* exception) {
    self->HandleUnhandledException(kind, exception);
}

}  // namespace

// --- the C++ parts ----------------------------------------------------------

// The try block: the thread's start, main loop and end (0x60e2f6..0x60e325).
std::uint32_t __cdecl ThreadExecute_Body(CThread* self) {
    self->state = kStateStarting;
    self->OnStart();
    self->state = (self->state & ~kStateNotStartedBit) | kStateRunningBit;
    const std::uint32_t result = self->Main();
    self->OnExit();
    self->state = kStateEnded;
    return result;
}

// The inlined copy into the function-local static (0x60e353..0x60e3f5): only
// the first time. (The original changes the frame's EH state to 2 while the
// message is assigned, whose unwinding destroys the static's CObject; our copy
// constructor unwinds that itself.)
void ThreadExecute_KeepStructuredCopy(ThreadExecuteFrame* frame) {
    const std::uint8_t guard = g_caughtStructuredGuard;
    if ((guard & kGuardConstructed) != 0) {
        return;
    }
    CStructuredException* const copy = g_caughtStructuredException.get().get();
    g_caughtStructuredGuard = static_cast<std::uint8_t>(guard | kGuardConstructed);
    ::new (copy) CStructuredException(*frame->caughtStructured);
    copy->message.allocator = frame->allocatorByte;
    S3RE_CALL(kAtExit, msvc6::Crt_atexit)(kDestroyCaughtStatic);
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
    const char* const what = frame->caughtStdException->what();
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

std::uint32_t __fastcall Win32_CThread_Execute(framework::CThread* self, void* edx);

using ThreadExecuteFn = decltype(&Win32_CThread_Execute);
std::uint32_t framework::CThread::Execute() { return S3RE_CALL(0x0060e2d0, Win32_CThread_Execute)(this, nullptr); }

S3RE_HOOK(0x0060e2d0, Win32_CThread_Execute, ThreadExecuteFn, Original_Win32_CThread_Execute,
          Win32_CThread_Execute);

// Purpose: Runs a framework thread: its start (OnStart), its main loop
// (Main) and its end (OnExit), and reports an exception any of them lets
// through to the thread's HandleUnhandledException. Returns the thread's
// exit code (Main's result, or -1 after an exception).
std::uint32_t __fastcall Win32_CThread_Execute(framework::CThread* self, void* /*edx*/) {
    ThreadExecuteFrame frame{};
    frame.self = self;
    try {
        return ThreadExecute_Body(self);
    } catch (framework::CException* exception) {
        frame.caughtException = exception;
        ThreadExecute_CatchException(&frame);
    } catch (CStructuredException& exception) {
        frame.caughtStructured = &exception;
        ThreadExecute_CatchStructured(&frame);
    } catch (msvc6::Exception& exception) {
        GameDebugLog(texts::kStlExceptionOccurred, exception.What());
        ReportUnhandled(self, kKindUnknown, nullptr);
    } catch (unsigned int) {
        ThreadExecute_CatchUnsignedInt(&frame);
    } catch (...) {
        ThreadExecute_CatchAll(&frame);
    }
    return ThreadExecute_AfterCatch(self);
}

}  // namespace s3re::game
