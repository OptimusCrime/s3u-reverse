#pragma once

#include <cstdint>

namespace s3re::game::framework {

// A GUID as DirectPlay passes it (16 bytes, copied as four dwords).
struct Guid {
    std::uint32_t words[4];
};
static_assert(sizeof(Guid) == 16);

}  // namespace s3re::game::framework
