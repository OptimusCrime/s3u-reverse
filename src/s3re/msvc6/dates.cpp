#include "msvc6/dates.h"

#include "msvc6/system_c.h"
#include "system/languages.h"

#include <cstring>

namespace s3re::msvc6 {
namespace {

constexpr int kNoon = 12;

std::string TextOf(LanguageItem first, int after = 0) {
    char text[80] = "";
    LanguageText(UserLanguage(), static_cast<LanguageItem>(static_cast<std::uint32_t>(first) + after), text,
                 sizeof(text));
    return text;
}

// (The system's week starts on Monday.)
int DayAfterMonday(const std::tm& time) { return (time.tm_wday + 6) % 7; }

std::string Digits(int number, bool two) {
    const std::string text = std::to_string(number);
    return two && text.size() < 2 ? "0" + text : text;
}

// What `count` times the letter stands for; empty: nothing, it is copied.
std::string FieldOf(char letter, std::size_t count, const std::tm& time) {
    const bool two = count == 2;
    switch (letter) {
    case 'd':
        return count <= 2   ? Digits(time.tm_mday, two)
               : count == 3 ? TextOf(LanguageItem::FirstShortDay, DayAfterMonday(time))
               : count == 4 ? TextOf(LanguageItem::FirstDay, DayAfterMonday(time))
                            : "";
    case 'M':
        return count <= 2   ? Digits(time.tm_mon + 1, two)
               : count == 3 ? TextOf(LanguageItem::FirstShortMonth, time.tm_mon)
               : count == 4 ? TextOf(LanguageItem::FirstMonth, time.tm_mon)
                            : "";
    case 'y': return two ? Digits(time.tm_year % 100, true) : count == 4 ? Digits(time.tm_year + 1900, false) : "";
    case 'H': return count <= 2 ? Digits(time.tm_hour, two) : "";
    case 'h': return count <= 2 ? Digits(time.tm_hour % kNoon == 0 ? kNoon : time.tm_hour % kNoon, two) : "";
    case 'm': return count <= 2 ? Digits(time.tm_min, two) : "";
    case 's': return count <= 2 ? Digits(time.tm_sec, two) : "";
    case 't': return TextOf(time.tm_hour < kNoon ? LanguageItem::Morning : LanguageItem::Afternoon).substr(0, count);
    default: return "";
    }
}

bool ToLocalTime(std::int32_t seconds, std::tm* time) { return seconds >= 0 && system_c::LocalTime(seconds, time); }

}  // namespace

std::int32_t SecondsNow() { return static_cast<std::int32_t>(std::time(nullptr)); }

std::string TimeByPattern(const char* pattern, const std::tm& time) {
    std::string text;
    while (*pattern != '\0') {
        const std::size_t count = std::strspn(pattern, std::string(1, *pattern).c_str());
        if (*pattern == '\'') {
            pattern += count;
            if (count % 2 != 0) {  // up to the next one: plain text
                const std::size_t length = std::strcspn(pattern, "'");
                text.append(pattern, length);
                pattern += length + (pattern[length] != '\0' ? 1 : 0);
            }
            continue;
        }
        const std::string field = FieldOf(*pattern, count, time);
        if (field.empty()) {
            text += *pattern++;
            continue;
        }
        text += field;
        pattern += count;
    }
    return text;
}

std::string DateAndTime(std::int32_t seconds) {
    std::tm time{};
    if (!ToLocalTime(seconds, &time)) {
        return "";
    }
    return TimeByPattern(TextOf(LanguageItem::ShortDate).c_str(), time) + " " +
           TimeByPattern(TextOf(LanguageItem::TimeFormat).c_str(), time);
}

std::string PlainDateAndTime(std::int32_t seconds) {
    constexpr const char* kDays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    constexpr const char* kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    std::tm time{};
    if (!ToLocalTime(seconds, &time)) {
        return "";
    }
    return std::string(kDays[time.tm_wday]) + " " + kMonths[time.tm_mon] + " " +
           TimeByPattern("dd HH:mm:ss yyyy", time);
}

}  // namespace s3re::msvc6
