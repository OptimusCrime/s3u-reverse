// platform.h's formats of dates and numbers and the time zone with the C++ library alone,
// for every system: read off from how it writes known dates.

#include "platform/platform.h"

#include <array>
#include <ctime>
#include <iterator>
#include <locale>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>

namespace s3re::platform {

namespace {

// The user's settings; the C language's when the system has none it knows.
const std::locale& UserLocale() {
    static const std::locale user = [] {
        try {
            return std::locale("");
        } catch (const std::exception&) {
            return std::locale::classic();
        }
    }();
    return user;
}

std::string Written(const std::tm& time, char kind) {
    std::ostringstream out;
    out.imbue(UserLocale());
    std::use_facet<std::time_put<char>>(UserLocale()).put(std::ostreambuf_iterator<char>(out), out, ' ', &time, kind);
    return out.str();
}

struct Part {
    std::string_view written;
    std::string_view pattern;
};

// `text` with each part's first appearance replaced by its pattern.
template <std::size_t N>
std::string PatternOf(const std::string& text, const std::array<Part, N>& parts) {
    std::string pattern;
    for (std::size_t at = 0; at < text.size();) {
        const Part* found = nullptr;
        for (const Part& part : parts) {
            if (std::string_view(text).substr(at).starts_with(part.written)) {
                found = &part;
                break;
            }
        }
        if (found != nullptr) {
            pattern += found->pattern;
            at += found->written.size();
        } else {
            pattern += text[at++];
        }
    }
    return pattern;
}

// How far the local time is ahead of UTC then.
long SecondsAhead(std::time_t when, const std::tm& local) {
    const std::tm utc = *std::gmtime(&when);
    const int days = local.tm_year != utc.tm_year ? (local.tm_year > utc.tm_year ? 1 : -1) : local.tm_yday - utc.tm_yday;
    return ((days * 24L + local.tm_hour - utc.tm_hour) * 60 + local.tm_min - utc.tm_min) * 60 + local.tm_sec - utc.tm_sec;
}

std::mutex g_timeLock;  // (std::localtime has one result for all threads)

}  // namespace

std::string DatePattern() {
    // Saturday, 3 February 2001: every number a different one.
    std::tm date{};
    date.tm_year = 101;
    date.tm_mon = 1;
    date.tm_mday = 3;
    date.tm_wday = 6;
    date.tm_yday = 33;
    return PatternOf(Written(date, 'x'), std::array<Part, 6>{{{"2001", "yyyy"},
                                                             {"01", "yy"},
                                                             {"02", "MM"},
                                                             {"03", "dd"},
                                                             {"2", "M"},
                                                             {"3", "d"}}});
}

std::string TimePattern() {
    // 13:04:05 tells 24 hours from 12, 01:04:05 the zero before the hour.
    std::tm time{};
    time.tm_year = 101;
    time.tm_mday = 1;
    time.tm_min = 4;
    time.tm_sec = 5;
    time.tm_hour = 1;
    const bool zero = Written(time, 'X').find("01") != std::string::npos;
    time.tm_hour = 13;
    const std::string afternoon = Written(time, 'X');
    const std::string sign = Written(time, 'p');
    return PatternOf(afternoon, std::array<Part, 8>{{{"13", zero ? "HH" : "H"},
                                                    {"01", "hh"},
                                                    {"04", "mm"},
                                                    {"05", "ss"},
                                                    {sign.empty() ? std::string_view("PM") : std::string_view(sign), "tt"},
                                                    {"1", "h"},
                                                    {"4", "m"},
                                                    {"5", "s"}}});
}

std::string DecimalSign() { return {std::use_facet<std::numpunct<char>>(UserLocale()).decimal_point()}; }

bool LocalTime(std::int64_t seconds, std::tm* fields) {
    const auto when = static_cast<std::time_t>(seconds);
    const std::lock_guard guard(g_timeLock);
    const std::tm* const local = std::localtime(&when);
    if (local == nullptr) {
        return false;
    }
    *fields = *local;
    return true;
}

Zone LocalZone() {
    Zone zone{};
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    LocalTime(now, &local);
    const std::lock_guard guard(g_timeLock);
    long summer = 0;
    constexpr std::time_t kMonth = 30 * 24 * 60 * 60;
    for (int k = 0; k < 12; ++k) {  // (the year's months: winter's and summer's time)
        const std::time_t when = now - (local.tm_mon - k) * kMonth;
        const std::tm then = *std::localtime(&when);
        const bool isSummer = then.tm_isdst > 0;
        char name[64] = {};
        std::strftime(name, sizeof(name), "%Z", &then);
        zone.names[isSummer ? 1 : 0] = name;
        (isSummer ? summer : zone.secondsWest) = -SecondsAhead(when, then);
        zone.hasDaylight = zone.hasDaylight || isSummer;
    }
    zone.daylightBias = zone.hasDaylight ? summer - zone.secondsWest : 0;
    return zone;
}

}  // namespace s3re::platform
