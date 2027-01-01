#pragma once

#include <cstdint>

namespace s3re::game::framework {

// A number nobody else has (16 bytes): a network session's, the game's own among programs, a DirectX class's.
struct Guid {
    std::uint32_t words[4];

    bool operator==(const Guid&) const = default;
};
static_assert(sizeof(Guid) == 16);

}  // namespace s3re::game::framework
