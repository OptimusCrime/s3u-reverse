#pragma once

// What gfx_files.cpp offers the other files.

#include <cstdint>
#include <string>

namespace s3re::game {

std::uint32_t IsPathOnRemovableDrive(void* /*self*/, const std::string& path, std::uint32_t otherwise);

}  // namespace s3re::game
