#pragma once

// Which system the program runs on.

#include <cstdint>

namespace s3re {

struct SystemVersion {
    std::uint32_t bytes;  // of this struct: filled in by the caller
    std::uint32_t major;
    std::uint32_t minor;
    std::uint32_t build;
    std::uint32_t platform;  // 1 = Windows 9x, 2 = Windows NT
    char service_pack[128];
};
static_assert(sizeof(SystemVersion) == 148);

}  // namespace s3re
