#pragma once

// What win32_detach_module.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t Win32_DetachModule(void* module, std::uint32_t flags);

}  // namespace s3re::game
