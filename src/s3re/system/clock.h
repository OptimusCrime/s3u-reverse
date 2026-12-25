#pragma once

// Dates and times as the system gives them.

#include <cstdint>

namespace s3re {

using TimerProcedure = std::uint32_t(__stdcall*)(std::uint32_t id, std::uint32_t message, std::uintptr_t user,
                                                 std::uintptr_t reserved1, std::uintptr_t reserved2);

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

// Functions (Windows' own names: system/clock.cpp).

// Milliseconds since the computer was started, in steps of about 16.
std::uint32_t MillisecondsSinceStart();
// Milliseconds since the computer was started: the game's clock.
std::uint32_t Milliseconds();
// The date and time in London's winter time, as a CalendarTime.
void UniversalTime(void* systemTime);
// The finest counter there is; 0: none.
int FineCounter(std::int64_t* value);
// How often a second it counts; 0: none.
int FineCounterRate(std::int64_t* value);
// Asks for timers that are exact to this many milliseconds; 0: granted.
std::uint32_t AskForFineTimers(std::uint32_t period);
// Takes that back.
std::uint32_t EndFineTimers(std::uint32_t period);
// Calls the procedure after `delay` milliseconds, or every so many; 0: refused.
std::uint32_t StartTimer(std::uint32_t delay, std::uint32_t resolution, TimerProcedure proc, std::uintptr_t user,
                         std::uint32_t flags);
// Ends such a timer.
std::uint32_t StopTimer(std::uint32_t id);

}  // namespace s3re
