#pragma once

// What ai_site_notes.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_HasSiteNoteNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance);

}  // namespace s3re::game
