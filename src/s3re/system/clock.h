#pragma once

// Dates and times as the system gives them.

#include <cstdint>

namespace s3re {

// A date and time of day in fields.
struct CalendarTime {
    std::uint16_t year;
    std::uint16_t month;  // 1..12
    std::uint16_t weekday;  // 0 = Sunday
    std::uint16_t day;
    std::uint16_t hour;
    std::uint16_t minute;
    std::uint16_t second;
    std::uint16_t milliseconds;
};
static_assert(sizeof(CalendarTime) == 16);

// A file's time: 100 ns steps since 1601, in two halves.
struct FileTime {
    std::uint32_t low;
    std::uint32_t high;
};
static_assert(sizeof(FileTime) == 8);

}  // namespace s3re
