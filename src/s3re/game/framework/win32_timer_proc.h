#pragma once

// What win32_timer_proc.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t Win32_CTimer_TimeProc(std::uint32_t id, std::uint32_t message, std::uintptr_t user,
                                    std::uintptr_t reserved1, std::uintptr_t reserved2);

}  // namespace s3re::game
