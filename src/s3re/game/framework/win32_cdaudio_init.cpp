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

#include "game/framework/framework_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here.
void Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line,
                         std::uint32_t code);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

using framework::CCDAudio;

constexpr std::uint32_t kAfterSecondCatch = 0x00615716;       // the continuation (EAX after the catch)


// The catch blocks' message: s = e->Describe(), msg = text + s.
void BuildMessage(framework::CException* caught, String* described, String* message) {
    const String* s = caught->Describe(described);
    msvc6::Join(message, texts::kCDOpenError.c_str(), s);
}

// The try block of 0x615520 and its catch.
void CreateAndOpen(CCDAudio* self) {
    try {
        self->CreateCallbackWindow();
        self->Open();
    } catch (framework::CMCIException* caught) {
        String described{};
        String message{};
        BuildMessage(caught, &described, &message);
        message.Erase(0, msvc6::detail::Npos());
        message.Tidy(1);
        described.Erase(0, msvc6::detail::Npos());
        msvc6::detail::Release(described.ptr);
        delete caught;
    }
}

}  // namespace

// Purpose: opens the CD drive for the game's CD music at startup: creates
// the hidden window that receives the MCI notifications, opens the MCI
// "cdaudio" device and sets its time format to tracks; an MCI error leaves
// the CD music off (probably the normal case without a music CD).
std::uint32_t framework::CCDAudio::Init(void* instance, void* notifyWindow) {
    this->notifyWindow = notifyWindow;
    this->instance = instance;
    CreateAndOpen(this);
    if (device == 0) {
        return 0;
    }
    try {
        return SetTimeFormatTMSF();
    } catch (framework::CMCIException* caught) {
        String described{};
        String message{};
        BuildMessage(caught, &described, &message);
        msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
        message.Tidy(1);
        msvc6::detail::Erase(&described, 0, msvc6::detail::Npos());
        described.Tidy(1);
        Close();
        return kAfterSecondCatch;
    } catch (...) {
        Close();
        throw;
    }
}

S3RE_METHOD(0x00615520, framework::CCDAudio::Init);

}  // namespace s3re::game
