#pragma once

// What gfx_files.cpp offers the other files.

#include <cstdint>
#include <string>

namespace s3re::game {

bool IsPathOnRemovableDrive(const std::string& path);

}  // namespace s3re::game
