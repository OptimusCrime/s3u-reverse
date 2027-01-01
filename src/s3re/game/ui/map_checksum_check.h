#pragma once

// What map_checksum_check.cpp offers the other files.

#include <cstdint>
#include <string>

namespace s3re::game::ui {

bool CheckMapChecksum(const std::string& mapName, std::uint32_t checksum, std::uint32_t kind);

}  // namespace s3re::game::ui
