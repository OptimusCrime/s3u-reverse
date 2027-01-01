// The CD music player's hidden window.

#include "game/framework/win32_cdaudio_proc.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLineRegisterClass = 104;  // Win32\cdaudio.cpp
constexpr std::uint32_t kLineCreateWindow = 107;

void Throw(const GameText& expression, std::uint32_t line, const std::string* location) {
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression.c_str(), texts::kCDAudioFile.c_str(), line, error, location);
}

}  // namespace

S3RE_METHOD(0x006157c0, framework::CCDAudio::CreateCallbackWindow);

// Creates the hidden window the CD music player's commands and notifications go through.
void framework::CCDAudio::CreateCallbackWindow() {
    SizedWindowClass windowClass;
    windowClass.bytes = sizeof(SizedWindowClass);
    windowClass.style = 0;
    windowClass.procedure = &Win32_CCDAudio_CallbackWindowProc;
    windowClass.class_extra_bytes = 0;
    windowClass.window_extra_bytes = 0;
    windowClass.program = instance;
    windowClass.icon = nullptr;
    windowClass.cursor = nullptr;
    windowClass.background = nullptr;
    windowClass.menu_name = nullptr;
    windowClass.name = texts::kCDAudioWindowClass.c_str();
    windowClass.small_icon = nullptr;
    if (AddSizedWindowClass(&windowClass) == 0) {
        std::string location = texts::kEmpty.c_str();
        Throw(texts::kVerifyRegisterClassEx, kLineRegisterClass, &location);
    }
    window = NewWindow(0, texts::kCDAudioWindowClass.c_str(), texts::kCDAudioTitle.c_str(), 0, kAnyPlace, kAnyPlace,
                       kAnyPlace, kAnyPlace, nullptr, nullptr, instance, this);
    if (window == nullptr) {
        const std::string location;
        Throw(texts::kVerifyCDWindow, kLineCreateWindow, &location);
    }
}

}  // namespace s3re::game
