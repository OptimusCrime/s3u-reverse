#pragma once

// Between the C++ library's times and those of system/clock.h (clock.cpp).

#include "system/clock.h"

#include <cstdint>

namespace s3re::portable {

FileTime FileTimeOf(std::int64_t secondsSince1970);
// The date and time here, now.
CalendarTime LocalNow();

}  // namespace s3re::portable
