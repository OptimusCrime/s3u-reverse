#pragma once

// What win32_synchronize.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void Win32_CMutex_Create(framework::CWin32Waitable* self, SecurityAttributes* security, std::uint32_t initialOwner,
                         const char* name);
void* Win32_CSemaphore_Create(framework::CWin32Waitable* self, SecurityAttributes* security, std::uint32_t initial,
                              std::uint32_t maximum, const char* name);
std::uint32_t Win32_CSemaphore_Release(framework::CWin32Waitable* self, std::uint32_t count);

}  // namespace s3re::game
