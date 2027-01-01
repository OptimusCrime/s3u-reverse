// The start of the game's threads and of the application's thread, and whether the application is active (the
// original's DirectX\Gamebase.cpp and DirectX\Dxbase.cpp).

#include "game/framework/directx_com_start.h"
#include "game/framework/win32_throwers.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLineGamebase = 369;  // DirectX\Gamebase.cpp
constexpr std::uint32_t kLineDxbase = 75;     // DirectX\Dxbase.cpp

using CoInitializeExFn = std::int32_t (*)(void* reserved, std::uint32_t flags);

// Starts COM for this thread, with the newer function where ole32 has it.
std::uint32_t InitializeCom(const char* file, std::uint32_t line) {
    void* const ole32 = LoadedLibrary(texts::kOle32.c_str());
    if (ole32 == nullptr) {
        std::string location = texts::kEmpty.c_str();
        const std::uint32_t error = LastSystemError();
        Win32_ThrowWin32Error(texts::kVerifyKernelNotNull.c_str(), file, line, error, &location);
    }
    const auto coInitializeEx =
        framework::ProcedureAs<CoInitializeExFn>(FunctionInLibrary(ole32, texts::kCoInitializeEx.c_str()));
    if (coInitializeEx != nullptr) {
        return static_cast<std::uint32_t>(coInitializeEx(nullptr, 0));
    }
    return static_cast<std::uint32_t>(StartComponents(nullptr));
}

}  // namespace

std::uint32_t DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self);

S3RE_METHOD(0x005b6160, framework::CGameThread::OnStart);

// Start of every game thread (logic, draw, network): the base thread's start, then COM for this thread (counted, so
// that the destructor can check it was undone).
void framework::CGameThread::OnStart() {
    framework::CThread::OnStart();
    InitializeCom(texts::kGamebaseFile.c_str(), kLineGamebase);
    ++com_count;
}

S3RE_METHOD(0x005b8d40, framework::CDirectXApplication::OnStart);

// Start of the application's (main) thread: the windowed application's (message queue), then COM for this thread.
void framework::CDirectXApplication::OnStart() {
    framework::CWindowedApp::OnStart();
    InitializeCom(texts::kDxbaseFile.c_str(), kLineDxbase);
}

S3RE_METHOD(0x005b8c30, framework::CDirectXApplication::SetActive);

// Remembers whether the application window is active (the DirectX wrappers stop drawing and playing sound while it
// isn't).
std::uint32_t framework::CDirectXApplication::SetActive(std::uint32_t active) {
    const auto flag = static_cast<std::uint8_t>(active);
    this->active = flag;
    return flag;
}

S3RE_FUNCTION(0x005b8c40, DirectX_CApplication_IsActive);

// Whether the application window is active (see SetActive).
std::uint32_t DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self) {
    return self->active;
}

}  // namespace s3re::game
