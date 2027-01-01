#pragma once

// What win32_cdaudio_proc.cpp offers the other files.

#include "system/handles.h"

#include <cstdint>

namespace s3re::game {

std::intptr_t Win32_CCDAudio_CallbackWindowProc(s3re::WindowHandle hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                std::intptr_t lParam);

}  // namespace s3re::game
