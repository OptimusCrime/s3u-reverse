// Win32::CCDAudio::CreateCallbackWindow (Win32\cdaudio.cpp; console-r10):
// the hidden window that receives the CD player's messages (Play / Stop post
// 0x600 / 0x601 to it, MCI posts MM_MCINOTIFY there; its window procedure is
// 0x615bd0, still original).
//
// CreateCallbackWindow (0x006157c0): thiscall () (EAX not used):
//   RegisterClassExA({cbSize 0x30, style 0, WndProc 0x615bd0, no extra
//   bytes, hInstance = +4, no icon / cursor / brush / menu, class name
//   "CDAUDIO CALLBACKWINDOW"}) (VERIFY "RegisterClassEx (&wc)", line 104);
//   +0xc = CreateWindowExA(0, the class, "CDAUDIO", style 0,
//   CW_USEDEFAULT x 4, no parent, no menu, +4, lpParam = this) (VERIFY
//   "hWnd != NULL", line 107). Both VERIFYs throw ThrowWin32Error with
//   GetLastError() and an empty location: the first builds it through two
//   _Tidy + assign temporaries, the second through _Tidy + assign(text, n)
//   and the copy constructor string(that, 0, -1, al) (0x4078a0).
//
// The location's allocator byte is an uninitialized stack byte in the
// original, 0 in ours (never read). The code after the throws, which
// destroys the location, is not reached.

#include "game/framework/exception_strings.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
std::intptr_t __stdcall Win32_CCDAudio_CallbackWindowProc(WindowHandle hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                    std::intptr_t lParam);  // framework/win32_cdaudio_proc.cpp

namespace {

using msvc6::String;

using framework::CCDAudio;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uint32_t kLineRegisterClass = 104;  // Win32\cdaudio.cpp
constexpr std::uint32_t kLineCreateWindow = 107;

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);

void Throw(const GameText& expression, std::uint32_t line, const String* location) {
    const std::uint32_t error = LastSystemError();
    // The location is destroyed while the exception unwinds (its EH state in
    // the original, b2-part4).
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            expression.c_str(), texts::kCDAudioFile.c_str(), line, error, location);
    });
}

// The second VERIFY's location: string(text) through _Tidy + assign(text,
// n) and the copy constructor.
void AssignThroughAssignAndCopy(String* target, const char* text, const std::uint8_t* allocator) {
    String fromText;
    framework::MakeEmpty(&fromText, *allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

}  // namespace

void __fastcall Win32_CCDAudio_CreateCallbackWindow(CCDAudio* self, void* edx);

using CreateCallbackWindowFn = decltype(&Win32_CCDAudio_CreateCallbackWindow);
S3RE_HOOK(0x006157c0, Win32_CCDAudio_CreateCallbackWindow, CreateCallbackWindowFn,
          Original_Win32_CCDAudio_CreateCallbackWindow, Win32_CCDAudio_CreateCallbackWindow);

// Purpose: creates the hidden window the CD music player's commands and
// notifications go through.
void __fastcall Win32_CCDAudio_CreateCallbackWindow(CCDAudio* self, void*) {
    SizedWindowClass windowClass;
    windowClass.bytes = sizeof(SizedWindowClass);
    windowClass.style = 0;
    windowClass.procedure = S3RE_CALL(0x00615bd0, Win32_CCDAudio_CallbackWindowProc);
    windowClass.class_extra_bytes = 0;
    windowClass.window_extra_bytes = 0;
    windowClass.program = self->instance;
    windowClass.icon = nullptr;
    windowClass.cursor = nullptr;
    windowClass.background = nullptr;
    windowClass.menu_name = nullptr;
    windowClass.name = texts::kCDAudioWindowClass.c_str();
    windowClass.small_icon = nullptr;
    const std::uint8_t allocator = 0;
    if (AddSizedWindowClass(&windowClass) == 0) {
        String location;
        framework::MakeEmpty(&location, allocator);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), allocator);
        Throw(texts::kVerifyRegisterClassEx, kLineRegisterClass, &location);
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    self->window = NewWindow(0, texts::kCDAudioWindowClass.c_str(), texts::kCDAudioTitle.c_str(),
                                                 0, kAnyPlace, kAnyPlace, kAnyPlace, kAnyPlace,
                                                 nullptr, nullptr, self->instance, self);
    if (self->window == nullptr) {
        String location;
        framework::MakeEmpty(&location, allocator);
        AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str(), &allocator);
        Throw(texts::kVerifyCDWindow, kLineCreateWindow, &location);
        framework::EraseAndFree(&location);  // not reached
    }
}

}  // namespace s3re::game
