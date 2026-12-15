// The framework's handlers of an exception that nobody caught in a thread
// (Win32\Classes.cpp, framework-r12): CThread::Execute 0x60e2d0 catches
// everything its OnStart / Main / OnExit throw and passes it to the
// thread's virtual slot 8, HandleUnhandledException(kind, exception).
//
// The kinds (Execute's catch blocks):
//   0  a Win32::CException* (heap object; its owner deletes it)
//   1  a Win32::CStructuredException (a static copy at 0x7e8e30)
//   2  a thrown unsigned int (null; reported as out of memory)
//   3  anything else (an STL exception, after DebugLog of its what(), or
//      "..."; null)
//
// Win32::CThread::HandleUnhandledException (0x0060e5e0): (kind, exception)
//   ret 8. A message string (allocator byte: the low byte of `kind`). Kinds
//   0 and 1: "CThread::HandleUnhandledException: " + Describe() (0x408e50)
//   is built and thrown away (the leftover of a removed log call); other
//   kinds: DebugLog("...: Unknown exception"). Then the thread to tell: the
//   parent (+0x24) if it is a messaged thread (slot 3, then
//   __RTDynamicCast to CMessagedThread), else the application g_app's
//   CMessagedThread part (+0xc) if the application's thread part says it
//   is one (slot 3; g_app is read without a null check first). With such a
//   thread: kinds other than 1 are posted to it as message 0x600 (wParam
//   kind, lParam exception; CMessagedThread::PostThreadMessage 0x60f480);
//   a structured exception shows its description in a message box
//   ("Error!", MB_ICONHAND | MB_SYSTEMMODAL) and ends the process (exit(-1)).
//   Without one: the message gets the exception's description (kind 0:
//   then the exception is deleted, slot 0 with flags 1), "Not enough memory
//   for exception handling" (2) or "Got an unknown exception. This
//   shouldn't happen!" (3), and goes to cerr (MSVCIRT's stream 0x7e92d0:
//   operator<<(const char*), put('\n'), the flush manipulator through
//   ostream_ApplyManipulator 0x4063f0). The message is erased and freed.
//   EAX: not used by Execute.
// Win32::CApplication::HandleUnhandledException (0x0060f010; ECX = the
//   application's CThread part, reached through the thunk 0x610180):
//   (kind, exception) ret 8: DebugLog("CApplication::HandleUnhandled
//   Exception: Terminating the process. No destructors called"), the
//   message as above (its allocator byte, and that of the texts of kinds 2
//   and 3: the low byte of `exception`), a message box with it and
//   exit(-1). Never returns.

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "msvc6/host_crt_iostream.h"

#include <windows.h>

#include <cstdint>
#include <type_traits>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c);   // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const rtti::TypeDescriptor* srcType,
                               const rtti::TypeDescriptor* targetType,
                               std::int32_t isReference);  // ../msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/host_mode.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(
    void* self, void* /*edx*/, std::uint32_t message, std::uint32_t wParam,
    std::uint32_t lParam);  // framework/win32_synchronize.cpp
void* __fastcall ostream_ApplyManipulator(
    void* self, void*, void(__cdecl* manipulator)(void* stream));  // framework/console_thread_small.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kConcatTextLeft = 0x00408e50;     // String = text + String (fastcall)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;        // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;  // Win32::CMessagedThread::PostThreadMessage
constexpr std::uintptr_t kExit = 0x0061f097;               // exit (CRT, cdecl)
constexpr std::uintptr_t kStreamPutText = 0x0061c6b2;      // ostream::operator<<(const char*) (MSVCIRT)
constexpr std::uintptr_t kStreamPut = 0x0061c4f0;          // ostream::put(char) (MSVCIRT)
constexpr std::uintptr_t kApplyManipulator = 0x004063f0;   // ostream_ApplyManipulator
S3RE_CODE_CONSTANT std::uintptr_t kFlushManipulator = S3RE_CODE(0x00406410, ostream_Flush);   // flush(ostream&) (jumps to MSVCIRT's)

enum ExceptionKind : std::uint32_t {
    kKindException = 0,   // Win32::CException*
    kKindStructured = 1,  // Win32::CStructuredException
    kKindOutOfMemory = 2,  // a thrown unsigned int (Execute's catch (unsigned int))
    kKindUnknown = 3,
};

constexpr std::uint32_t kMessageUnhandledException = 0x600;  // posted to the parent thread
constexpr std::uint32_t kSlotDeletingDestructor = 0;         // the exceptions' vtable slots
constexpr std::uint32_t kSlotDescribe = 1;
constexpr std::uint32_t kSlotIsMessagedThread = 3;           // CThread's
constexpr std::uint32_t kDeleteFlags = 1;
constexpr std::uint32_t kAppMessagedThread = 0x0c;           // the application's CMessagedThread part
constexpr std::uint32_t kErrorBoxStyle = MB_ICONHAND | MB_SYSTEMMODAL;  // 0x1010
constexpr int kExitCode = -1;
constexpr char kNewline = '\n';

template <typename T>
std::uint32_t ArgWord(T value) {
    if constexpr (std::is_pointer_v<T>) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value));
    } else {
        return static_cast<std::uint32_t>(value);
    }
}

template <typename T>
using WordOf = std::uint32_t;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(self, nullptr, ArgWord(args)...);
}

template <typename... Args>
std::uint32_t CallVirtual(const void* object, std::uint32_t slot, Args... args) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(object);
    return CallThis(vtable[slot], object, args...);
}

// exception->Describe(&result) (slot 1); returns the string it filled.
const String* Describe(void* exception, String* result) {
    return reinterpret_cast<const String*>(
        static_cast<std::uintptr_t>(CallVirtual(exception, kSlotDescribe, result)));
}

// A string's text, the static empty string for none.
const char* TextOf(const String* s) {
    return s->ptr != nullptr ? s->ptr : g_stringNullBuffer.get();
}

[[noreturn]] void ExitProcessNow() {
    using ExitFn = void(__cdecl*)(int code);
    S3RE_CALL_AS(kExit, host::HostExit, ExitFn)(kExitCode);
    // (exit never returns; tests replace it by a stub that raises)
    __assume(0);
}

void ShowErrorBox(const char* text) {
    g_importMessageBoxA.get()(nullptr, text, texts::kErrorTitle.c_str(), kErrorBoxStyle);
}

// 0x60e636: "CThread::HandleUnhandledException: " + the description, built
// and freed without being used (its log call was compiled out).
void BuildUnusedLogLine(void* exception) {
    String described;
    const String* const description = Describe(exception, &described);
    String line;
    using ConcatFn = String*(__fastcall*)(String* self, const char* left, const String* right);
    S3RE_CALL_AS(kConcatTextLeft, msvc6::String_ConcatCharsLeft, ConcatFn)(&line, texts::kThreadUnhandledPrefix.c_str(),
                                                                           description);
    framework::CallEraseAndFree(&line);
    framework::CallEraseAndFree(&described);
}

// The thread to tell about the exception (0x60e6a1): the parent if it is a
// messaged thread, else the application's messaged-thread part, else none.
void* FindMessagedThread(const framework::CThread* thread) {
    void* const parent = reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread->unk24));
    if (parent != nullptr && CallVirtual(parent, kSlotIsMessagedThread) != 0) {
        using DynamicCastFn = void*(__cdecl*)(void* object, std::int32_t vfDelta, std::uintptr_t source,
                                              std::uintptr_t target, std::int32_t isReference);
        void* const messaged = S3RE_CALL_AS(kDynamicCast, msvc6::Rtti_DynamicCast, DynamicCastFn)(
            parent, 0, type_descriptor::kCThread, type_descriptor::kCMessagedThread, 0);
        if (messaged != nullptr) {
            return messaged;
        }
    }
    // The application's CThread part: its virtual base (vbtable at +4).
    std::uint8_t* const app = g_app;
    const auto* const vbtable = *reinterpret_cast<const std::int32_t* const*>(app + 4);
    const void* const appThread = app + 4 + vbtable[1];
    if (CallVirtual(appThread, kSlotIsMessagedThread) == 0) {
        return nullptr;
    }
    const auto appAgain = reinterpret_cast<std::uintptr_t>(g_app.get());
    if (appAgain == 0 || appAgain + kAppMessagedThread == 0) {  // (the original tests both)
        return nullptr;
    }
    return reinterpret_cast<void*>(appAgain + kAppMessagedThread);
}

// The message for an exception nobody is told about (0x60e765 / 0x60f055):
// the description, or the text of kinds 2 and 3 (their temporary's
// allocator byte `allocator`); kind 0's exception is deleted.
void DescribeForReport(String* message, std::uint32_t kind, void* exception, std::uint8_t allocator) {
    switch (kind) {
    case kKindException:
    case kKindStructured: {
        String described;
        const String* const description = Describe(exception, &described);
        msvc6::String_AssignSubstr(message, nullptr, description, 0, msvc6::detail::Npos());
        framework::CallEraseAndFree(&described);
        if (kind == kKindException && exception != nullptr) {
            CallVirtual(exception, kSlotDeletingDestructor, kDeleteFlags);
        }
        break;
    }
    case kKindOutOfMemory:
    case kKindUnknown: {
        const char* const text = kind == kKindOutOfMemory ? texts::kNoMemoryForExceptionHandling.c_str()
                                                          : texts::kUnknownExceptionShouldnt.c_str();
        String temporary;
        framework::MakeEmpty(&temporary, allocator);
        msvc6::String_AssignChars(&temporary, nullptr, text, msvc6::detail::Length(text));
        msvc6::String_AssignSubstr(message, nullptr, &temporary, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&temporary, nullptr, 1);
        break;
    }
    default:
        break;
    }
}

}  // namespace

void __fastcall Win32_CThread_HandleUnhandledException(framework::CThread* self, void* edx, std::uint32_t kind, void* exception);
void __fastcall Win32_CApplication_HandleUnhandledException(framework::CThread* self, void* edx, std::uint32_t kind,
                                                            void* exception);
using HandleUnhandledFn = decltype(&Win32_CThread_HandleUnhandledException);

S3RE_HOOK(0x0060e5e0, Win32_CThread_HandleUnhandledException, HandleUnhandledFn,
          Original_Win32_CThread_HandleUnhandledException, Win32_CThread_HandleUnhandledException);
S3RE_HOOK(0x0060f010, Win32_CApplication_HandleUnhandledException, HandleUnhandledFn,
          Original_Win32_CApplication_HandleUnhandledException, Win32_CApplication_HandleUnhandledException);

// Purpose: reports an exception that ended a framework thread: tells the
// parent (or the application) thread by a message so that it can react;
// without one, writes the description to the error stream. A structured
// exception (a crash) with someone to tell shows an error box and ends the
// game.
void __fastcall Win32_CThread_HandleUnhandledException(framework::CThread* self, void* /*edx*/, std::uint32_t kind,
                                                       void* exception) {
    const auto* const thread = reinterpret_cast<const framework::CThread*>(self);
    String message;
    framework::MakeEmpty(&message, static_cast<std::uint8_t>(kind));
    if (kind == kKindException || kind == kKindStructured) {
        BuildUnusedLogLine(exception);
    } else {
        GameDebugLog(texts::kThreadUnknownException);
    }

    if (void* const target = FindMessagedThread(thread); target != nullptr) {
        if (kind != kKindStructured) {
            CallThis(S3RE_CALL(kPostThreadMessage, Win32_CMessagedThread_PostThreadMessage), target,
                     kMessageUnhandledException, kind, exception);
            framework::EraseAndFree(&message);
            return;
        }
        String described;
        ShowErrorBox(TextOf(Describe(exception, &described)));
        framework::CallEraseAndFree(&described);
        ExitProcessNow();
    }

    DescribeForReport(&message, kind, exception, static_cast<std::uint8_t>(kind));
    const void* const stream = &g_cerr.get();
    CallThis(S3RE_CALL(kStreamPutText, msvc6::old_ios::Host_Ostream_PutText), stream, TextOf(&message));
    const auto* const afterNewline = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kStreamPut, msvc6::old_ios::Host_Ostream_PutChar), stream, kNewline)));
    CallThis(S3RE_CALL(kApplyManipulator, ostream_ApplyManipulator), afterNewline, kFlushManipulator);
    framework::EraseAndFree(&message);
}

// Purpose: the application's last resort for an exception nobody caught:
// shows its description in an error box and ends the process.
void __fastcall Win32_CApplication_HandleUnhandledException(framework::CThread* /*self*/, void* /*edx*/, std::uint32_t kind,
                                                            void* exception) {
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(exception));
    String message;
    framework::MakeEmpty(&message, allocator);
    GameDebugLog(texts::kApplicationTerminating);
    DescribeForReport(&message, kind, exception, allocator);
    ShowErrorBox(TextOf(&message));
    ExitProcessNow();
}

}  // namespace s3re::game
