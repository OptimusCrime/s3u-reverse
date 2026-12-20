#pragma once

// The MSVC 6 C runtime's struct tm (the same as today's): localtime's and
// gmtime's result (msvc6/host_crt_time.cpp) and what strftime / asctime
// format (msvc6/crt_time.cpp, msvc6/host_crt_time.cpp).

#include <cstdint>

namespace s3re::msvc6 {

struct Msvc6Tm {
    std::int32_t sec;
    std::int32_t min;
    std::int32_t hour;
    std::int32_t mday;
    std::int32_t mon;
    std::int32_t year;
    std::int32_t wday;
    std::int32_t yday;
    std::int32_t isdst;
};
static_assert(sizeof(Msvc6Tm) == 0x24);

}  // namespace s3re::msvc6
