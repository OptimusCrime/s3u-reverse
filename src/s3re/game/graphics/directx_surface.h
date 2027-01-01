#pragma once

// What directx_surface.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);

}  // namespace s3re::game
