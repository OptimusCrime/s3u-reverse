#pragma once

// What win32_checksum.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint64_t Win32_ChecksumModuleCode(const void* module);

}  // namespace s3re::game
