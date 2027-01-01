#pragma once

// What protect_cd.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::int32_t ProtectCD_RunEmbeddedCheck(const char* marker, std::uint32_t key);

}  // namespace s3re::game
