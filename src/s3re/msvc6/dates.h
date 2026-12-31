#pragma once

// Dates and times as the game shows and writes them. Seconds count from 1970, UTC.

#include <cstdint>
#include <ctime>
#include <string>

namespace s3re::msvc6 {

std::int32_t SecondsNow();

// The local time as the user's system writes it, "31.12.2026 15:04:05"; empty before 1970.
std::string DateAndTime(std::int32_t seconds);
// The local time always in the same way, "Thu Dec 31 15:04:05 2026"; empty before 1970.
std::string PlainDateAndTime(std::int32_t seconds);

// A time by a Windows pattern ("dd.MM.yyyy", "h:mm:ss tt").
std::string TimeByPattern(const char* pattern, const std::tm& time);

}  // namespace s3re::msvc6
