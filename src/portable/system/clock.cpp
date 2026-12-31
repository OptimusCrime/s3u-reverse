// Dates, times and timers (system/clock.h) with the C++ library.

#include "system/clock.h"

#include "platform/platform.h"
#include "system/c_library.h"
#include "system/objects.h"
#include "system/times.h"

#include <atomic>
#include <chrono>
#include <ctime>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

namespace s3re {
namespace portable {
namespace {

constexpr std::int64_t kUnitsPerSecond = 10'000'000;     // a FileTime counts 100 ns
constexpr std::int64_t kSecondsTo1970 = 11'644'473'600;  // from 1601

std::int64_t UnitsOf(const FileTime& time) {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(time.high) << 32 | time.low);
}

FileTime TimeOfUnits(std::int64_t units) {
    return {static_cast<std::uint32_t>(units), static_cast<std::uint32_t>(units >> 32)};
}

// Days since 1970 of a date (the proleptic Gregorian calendar).
std::int64_t DaysOf(int year, unsigned month, unsigned day) {
    return std::chrono::sys_days(std::chrono::year(year) / std::chrono::month(month) / std::chrono::day(day))
        .time_since_epoch()
        .count();
}

CalendarTime CalendarOf(const FileTime& of) {
    const std::int64_t milliseconds = UnitsOf(of) / (kUnitsPerSecond / 1000) - kSecondsTo1970 * 1000;
    const auto time = std::chrono::sys_time<std::chrono::milliseconds>(std::chrono::milliseconds(milliseconds));
    const auto day = std::chrono::floor<std::chrono::days>(time);
    const std::chrono::year_month_day date(day);
    const std::chrono::hh_mm_ss clock(time - day);
    CalendarTime out;
    out.year = static_cast<std::uint16_t>(static_cast<int>(date.year()));
    out.month = static_cast<std::uint16_t>(static_cast<unsigned>(date.month()));
    out.weekday = static_cast<std::uint16_t>(std::chrono::weekday(day).c_encoding());
    out.day = static_cast<std::uint16_t>(static_cast<unsigned>(date.day()));
    out.hour = static_cast<std::uint16_t>(clock.hours().count());
    out.minute = static_cast<std::uint16_t>(clock.minutes().count());
    out.second = static_cast<std::uint16_t>(clock.seconds().count());
    out.milliseconds = static_cast<std::uint16_t>(clock.subseconds().count());
    return out;
}

FileTime Now() {
    using namespace std::chrono;
    const auto now = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
    return TimeOfUnits(now / 100 + kSecondsTo1970 * kUnitsPerSecond);
}

// (Windows uses today's daylight saving time for every date.)
FileTime LocalOf(const FileTime& time) {
    const std::time_t now = std::time(nullptr);
    std::tm fields{};
    platform::LocalTime(now, &fields);
    const std::int64_t asUtc =
        DaysOf(fields.tm_year + 1900, static_cast<unsigned>(fields.tm_mon + 1), static_cast<unsigned>(fields.tm_mday)) *
            86400 +
        fields.tm_hour * 3600 + fields.tm_min * 60 + fields.tm_sec;
    return TimeOfUnits(UnitsOf(time) + (asUtc - static_cast<std::int64_t>(now)) * kUnitsPerSecond);
}

// The calls of a timer, until it is stopped.
struct Timer {
    std::atomic<bool> stopped{false};
};
std::map<std::uint32_t, std::shared_ptr<Timer>> g_timers;  // (under Lock)
std::uint32_t g_nextTimer = 1;

}  // namespace

FileTime FileTimeOf(std::int64_t secondsSince1970) {
    return TimeOfUnits((secondsSince1970 + kSecondsTo1970) * kUnitsPerSecond);
}

CalendarTime LocalNow() { return CalendarOf(LocalOf(Now())); }

}  // namespace portable

using namespace portable;

std::uint32_t MillisecondsSinceStart() {
    using namespace std::chrono;
    return static_cast<std::uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

std::uint32_t Milliseconds() { return MillisecondsSinceStart(); }

void UniversalTime(void* systemTime) { *static_cast<CalendarTime*>(systemTime) = CalendarOf(Now()); }

bool WallClockTime(const FileTime& time, CalendarTime* calendar) {
    const FileTime local = LocalOf(time);
    if (UnitsOf(local) < 0) {
        SetLastSystemError(kErrorInvalidParameter);
        return false;
    }
    *calendar = CalendarOf(local);
    return true;
}

int FineCounter(std::int64_t* value) {
    using namespace std::chrono;
    *value = duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
    return 1;
}

int FineCounterRate(std::int64_t* value) {
    *value = 1'000'000'000;
    return 1;
}

std::uint32_t AskForFineTimers(std::uint32_t) { return 0; }
std::uint32_t EndFineTimers(std::uint32_t) { return 0; }

std::uint32_t StartTimer(std::uint32_t delay, std::uint32_t, TimerProcedure proc, std::uintptr_t user,
                         std::uint32_t flags) {
    constexpr std::uint32_t kPeriodic = 1;
    constexpr std::uint32_t kSignalInstead = 0x30;  // the "procedure" is a signal to raise or pulse
    if (delay == 0 || (flags & kSignalInstead) != 0) {
        return 0;
    }
    auto timer = std::make_shared<Timer>();
    std::uint32_t id;
    {
        std::lock_guard lock(Lock());
        id = g_nextTimer++;
        g_timers[id] = timer;
    }
    std::thread([=] {
        auto next = std::chrono::steady_clock::now();
        do {
            next += std::chrono::milliseconds(delay);
            std::this_thread::sleep_until(next);
            if (timer->stopped) {
                return;
            }
            proc(id, 0, user, 0, 0);
        } while ((flags & kPeriodic) != 0);
    }).detach();
    return id;
}

std::uint32_t StopTimer(std::uint32_t id) {
    constexpr std::uint32_t kNoSuchTimer = 97;
    std::lock_guard lock(Lock());
    const auto it = g_timers.find(id);
    if (it == g_timers.end()) {
        return kNoSuchTimer;
    }
    it->second->stopped = true;
    g_timers.erase(it);
    return 0;
}

}  // namespace s3re
