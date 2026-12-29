// Win32::CCDAudio::Init (0x00615520, Win32\cdaudio.cpp; r18-part7):
// (HINSTANCE instance, HWND notifyWindow) ret 8, on the global CCDAudio
// 0x7a7a00 (called by CConsoleThread::OnStart). Layout as in
// win32_cdaudio.cpp (+4 instance, +8 device, +0xc callback window, +0x10
// notify window).
//
// +0x10 = notifyWindow, +4 = instance, then (FuncInfo 0x68f7a8):
//   try { CreateCallbackWindow 0x6157c0; Open 0x615740; }
//   catch (Win32::CMCIException* e) {
//       string s = e->Describe() (slot 1); string msg = "CD: Error during
//       open: " + s (0x408e50); both destroyed unused (the log call is
//       compiled out): msg with the out-of-line erase 0x407b10 and _Tidy
//       0x402170, s with 0x407b10 and the inlined free; delete e (slot 0
//       with 1, if not null).
//   }
// The code at 0x615601 (re/false_starts.tsv) is the rest of Init:
//   if (+8 != 0) {
//     try { SetTimeFormatTMSF 0x615e60; }     // EAX reaches the caller
//     catch (Win32::CMCIException* e) {
//         the same two strings (the same text), destroyed with the inlined
//         erase and _Tidy; Close 0x615e20; Init returns. e is not deleted.
//     }
//     catch (...) { Close; throw; }
//   }
// EAX: 0 when no device is open (+8), otherwise SetTimeFormatTMSF's; after
// the second catch the continuation address 0x615716 the CRT leaves in EAX
// when it jumps there.
//
// Ours: SEH filters take the clauses (msvc6/catch_match.h) and the catch
// blocks run in the __except blocks, after the unwinding, as in the
// original. catch (...) + rethrow: the filter saves the exception
// (msvc6::SaveForRethrow), the __except block closes after the inner frames
// unwound and raises it again (msvc6::Rethrow; b2-part4, Close ran in the
// filter before). Like the original's MSVC 6 catch (...), it also takes
// non-C++ (SEH) exceptions.

#include "game/framework/framework_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line,
                                    std::uint32_t code);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

using framework::CCDAudio;

constexpr std::uintptr_t kCreateCallbackWindow = 0x006157c0;  // CCDAudio::CreateCallbackWindow (ours)
constexpr std::uintptr_t kOpen = 0x00615740;                  // CCDAudio::Open (ours)
constexpr std::uintptr_t kSetTimeFormatTMSF = 0x00615e60;     // CCDAudio::SetTimeFormatTMSF (ours)
constexpr std::uintptr_t kClose = 0x00615e20;                 // CCDAudio::Close (ours)
constexpr std::uint32_t kAfterSecondCatch = 0x00615716;       // the continuation (EAX after the catch)

constexpr char kMCIExceptionName[] = ".PAVCMCIException@Win32@@";

using DescribeFn = String*(__fastcall*)(void* self, void* edx, String* out);
using ConcatTextLeftFn = String*(__fastcall*)(String* self, const char* left, const String* right);

// The catch blocks' message: s = e->Describe(), msg = text + s.
void BuildMessage(framework::CException* caught, String* described, String* message) {
    const String* s = caught->Describe(described);
    msvc6::Join(message, texts::kCDOpenError.c_str(), s);
}

// The first try's clause: CMCIException* only.
int OpenFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCMCIExceptionPointer, kMCIExceptionName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// The try block of 0x615520 and its catch.
void CreateAndOpen(CCDAudio* self) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        self->CreateCallbackWindow();
        self->Open();
    } S3RE_CATCH(OpenFilter(S3RE_THROWN, &caught)) {
        String described{};
        String message{};
        BuildMessage(caught, &described, &message);
        msvc6::String_Erase(&message, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&message, nullptr, 1);
        msvc6::String_Erase(&described, nullptr, 0, msvc6::detail::Npos());
        msvc6::detail::Release(described.ptr);
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

// The clauses of the second try: CMCIException* (handled after the
// unwinding), then catch (...): saved, closed and rethrown after the
// unwinding (`*caught` stays null). An exception that can't be saved (none
// of the game's) is closed in the search phase and passed on.
int SetTimeFormatFilter(msvc6::Thrown info, CCDAudio* self, framework::CException** caught,
                        msvc6::SavedException* saved) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(info, type_descriptor::kCMCIExceptionPointer, kMCIExceptionName);
    if (match.matched) {
        *caught = match.object;
        return msvc6::kCaught;
    }
    if (msvc6::SaveForRethrow(info, saved)) {
        return msvc6::kCaught;
    }
    self->Close();
    return msvc6::kNotCaught;
}

}  // namespace

// Purpose: opens the CD drive for the game's CD music at startup: creates
// the hidden window that receives the MCI notifications, opens the MCI
// "cdaudio" device and sets its time format to tracks; an MCI error leaves
// the CD music off (probably the normal case without a music CD).
std::uint32_t __fastcall Win32_CCDAudio_Init(CCDAudio* self, void*, void* instance, void* notifyWindow) {
    self->notifyWindow = notifyWindow;
    self->instance = instance;
    CreateAndOpen(self);
    if (self->device == 0) {
        return 0;
    }
    framework::CException* caught = nullptr;
    msvc6::SavedException saved;
    saved.saved = false;
    std::uint32_t eax = 0;
    S3RE_TRY_CATCH {
        eax = self->SetTimeFormatTMSF();
    } S3RE_CATCH(SetTimeFormatFilter(S3RE_THROWN, self, &caught, &saved)) {
        if (saved.saved) {  // catch (...)
            self->Close();
            msvc6::Rethrow(&saved);
        }
        String described{};
        String message{};
        BuildMessage(caught, &described, &message);
        msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&message, nullptr, 1);
        msvc6::detail::Erase(&described, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&described, nullptr, 1);
        self->Close();
        return kAfterSecondCatch;
    } S3RE_CATCH_END
    return eax;
}

using CDInitFn = decltype(&Win32_CCDAudio_Init);
S3RE_HOOK(0x00615520, Win32_CCDAudio_Init, CDInitFn, Original_Win32_CCDAudio_Init, Win32_CCDAudio_Init);

}  // namespace s3re::game
