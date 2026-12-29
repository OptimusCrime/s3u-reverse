// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's time functions.
//
//   0x0061f6a7 time(timer): the current time as seconds since 1970 (UTC);
//              the original converts GetLocalTime with the time zone
//              (__loctotime_t 0x625e10, a cache at 0x7e93b0), the host
//              takes today's _time32.
//   0x0061f547 localtime(timer): null for a negative time; else the local
//              time in the thread's struct tm buffer (_tiddata +0x40, 0x24
//              bytes from the heap; a static one if that fails). The host
//              converts with today's _localtime64_s (same struct tm, same
//              Windows time zone rules).
//   0x0061f455 asctime(tm): "Www Mmm dd hh:mm:ss yyyy\n" in the thread's
//              buffer (_tiddata +0x38, 0x1a bytes): names from the tables
//              0x65dfb0 / 0x65dfc8 indexed by tm_wday / tm_mon unchecked,
//              two characters per number (tens + '0', units + '0'), the
//              year as (tm_year / 100 + 19) and (tm_year % 100).
//   0x00620847 _Strftime(buffer, size, format, tm, lc_time): strftime with
//              the locale's names (lc_time null: __lc_time_curr), ported
//              with its quirks: _store_number 0x620dc6 swaps the byte
//              before the output when nothing fits; %#x / %#c's long date
//              and the "dd" / "H" ... pictures of the Windows date formats
//              (_store_winword 0x620e0f); "tt" copies the AM/PM string by
//              count, not up to its end; a '%' at the end of the format
//              steps over the terminator (callers' formats don't end so).
//              No terminator when the text fills the buffer (result 0).
//              The no-leading-zeros flag of %#d etc. is per call here (the
//              original keeps it in 0x7eaaa8 / 0x7eaaac, set again before
//              every use).
//   __tzset 0x625744 (no inventory row; %Z / %z): once, from today's
//              _tzset into _tzname / _timezone / _daylight / _dstbias.

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "host/host_mode.h"
#include "log.h"
#include "msvc6/crt_tm.h"
#include "msvc6/host_crt.h"
#include "msvc6/system_c.h"

#include <cstdint>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>

namespace s3re::msvc6 {

namespace {

// __lc_time_data: the names and formats of a locale (0xac bytes).
struct LcTime {
    const char* dayAbbreviations[7];    // +0x00
    const char* days[7];                // +0x1c
    const char* monthAbbreviations[12]; // +0x38
    const char* months[12];             // +0x68
    const char* amPm[2];                // +0x98
    const char* shortDate;              // +0xa0
    const char* longDate;               // +0xa4
    const char* timeFormat;             // +0xa8
};
static_assert(sizeof(void*) != 4 || sizeof(LcTime) == 0xac);

constexpr std::uint16_t kLeadByte = 0x8000;
constexpr std::int32_t kNoon = 11;  // hours above: PM

bool IsLeadByte(char c) {
    return (game::g_pctype[static_cast<std::uint8_t>(c)] & kLeadByte) != 0;
}

}  // namespace

// Purpose: time: the current time in seconds since 1970 (the game's
// random seeds and timestamps).
std::int32_t __cdecl HostCrt_Time(std::int32_t* timer) {
    const std::int32_t now = static_cast<std::int32_t>(std::time(nullptr));
    if (timer != nullptr) {
        *timer = now;
    }
    return now;
}

namespace {

Msvc6Tm g_staticTm;           // the original's fallback 0x7e9510
char g_staticAsctime[0x1a];   // 0x7e9390
constexpr std::uint32_t kAsctimeSize = 0x1a;

}  // namespace

// Purpose: localtime: a time as local calendar fields.
Msvc6Tm* __cdecl HostCrt_Localtime(const std::int32_t* timer) {
    if (*timer < 0) {
        return nullptr;
    }
    ThreadData* data = host_crt::CurrentThreadData();
    auto* result = data->gmtimeBuffer;
    if (result == nullptr) {
        result = static_cast<Msvc6Tm*>(host_crt::Allocate(sizeof(Msvc6Tm)));
        data->gmtimeBuffer = result;
        if (result == nullptr) {
            result = &g_staticTm;
        }
    }
    std::tm converted{};
    if (!system_c::LocalTime(*timer, &converted)) {
        return nullptr;
    }
    // (Field by field: other systems' struct tm has more fields.)
    *result = {converted.tm_sec,  converted.tm_min,  converted.tm_hour, converted.tm_mday, converted.tm_mon,
               converted.tm_year, converted.tm_wday, converted.tm_yday, converted.tm_isdst};
    return result;
}

namespace {

// 0x61f51f: two digits (tens may be more than 9).
char* StoreTwo(char* out, std::int32_t value) {
    out[0] = static_cast<char>(value / 10 + '0');
    out[1] = static_cast<char>(value % 10 + '0');
    return out + 2;
}

}  // namespace

// Purpose: asctime: a calendar time as "Www Mmm dd hh:mm:ss yyyy\n".
char* __cdecl HostCrt_Asctime(const Msvc6Tm* time) {
    ThreadData* data = host_crt::CurrentThreadData();
    char* buffer = static_cast<char*>(data->asctimeBuffer);
    if (buffer == nullptr) {
        buffer = static_cast<char*>(host_crt::Allocate(kAsctimeSize));
        data->asctimeBuffer = buffer;
        if (buffer == nullptr) {
            buffer = g_staticAsctime;
        }
    }
    // Indexed without a range check, like the original.
    const char* day = &game::g_crtDayAbbreviations[0] + time->wday * 3;
    const char* month = &game::g_crtMonthAbbreviations[0] + time->mon * 3;
    for (int k = 0; k < 3; ++k) {
        buffer[k] = day[k];
        buffer[4 + k] = month[k];
    }
    buffer[3] = ' ';
    buffer[7] = ' ';
    char* p = StoreTwo(buffer + 8, time->mday);
    *p++ = ' ';
    p = StoreTwo(p, time->hour);
    *p++ = ':';
    p = StoreTwo(p, time->min);
    *p++ = ':';
    p = StoreTwo(p, time->sec);
    *p++ = ' ';
    p = StoreTwo(p, time->year / 100 + 19);
    p = StoreTwo(p, time->year % 100);
    p[0] = '\n';
    p[1] = '\0';
    return buffer;
}

namespace {

constexpr std::size_t kTzNameSize = 64;

// __tzset 0x625744: once.
void TzSet() {
    static std::once_flag once;
    std::call_once(once, [] {
        const system_c::Zone& zone = system_c::LocalZone();
        game::g_crtTimezone = zone.secondsWest;
        game::g_crtDaylight = zone.hasDaylight ? 1 : 0;
        game::g_crtDstBias = zone.daylightBias;
        for (int k = 0; k < 2; ++k) {
            char* target = game::g_crtTzName[k];
            const std::size_t length = zone.names[k].copy(target, kTzNameSize - 1);
            target[length] = '\0';
        }
    });
}

// The output state of one _Strftime call.
struct Output {
    char* out;
    std::uint32_t left;
    bool alternate = false;      // '#' seen (0x7eaaa8)
    bool noLeadZeros = false;    // 0x7eaaac
    const Msvc6Tm* time;
    const LcTime* names;
};

// _store_str 0x620d30.
void StoreString(Output& o, const char* text) {
    if (o.left == 0) {
        return;
    }
    while (*text != '\0') {
        *o.out++ = *text++;
        if (--o.left == 0) {
            break;
        }
    }
}

// _store_number 0x620dc6: digits without leading zeros, reversed in place.
void StoreNumber(Output& o, std::int32_t value) {
    char* start = o.out;
    char* p = start;
    while (o.left > 1) {
        *p++ = static_cast<char>(value % 10 + '0');
        value /= 10;
        --o.left;
        if (value <= 0) {
            break;
        }
    }
    o.out = p;
    char* low = start;
    char* high = p - 1;
    do {  // nothing written: swaps start[0] and start[-1], as the original
        const char swap = *low;
        *low = *high;
        *high = swap;
        ++low;
        --high;
    } while (low < high);
}

// _store_num 0x620d57.
void StoreNum(Output& o, std::int32_t value, std::uint32_t digits) {
    if (o.noLeadZeros) {
        StoreNumber(o, value);
        return;
    }
    if (digits >= o.left) {
        o.left = 0;
        return;
    }
    std::uint32_t written = 0;
    for (std::int32_t at = static_cast<std::int32_t>(digits) - 1; at >= 0; --at) {
        o.out[at] = static_cast<char>(value % 10 + '0');
        value /= 10;
        ++written;
    }
    o.out += written;
    o.left -= written;
}

void ExpandTime(Output& o, char specifier);

bool EqualsIgnoringCase(const char* a, const char* b) {
    // _stricmp 0x627ed0 (the comparisons here are with "am/pm" and "a/p").
    for (;; ++a, ++b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') {
            ca = static_cast<char>(ca - 'A' + 'a');
        }
        if (cb >= 'A' && cb <= 'Z') {
            cb = static_cast<char>(cb - 'A' + 'a');
        }
        if (ca != cb) {
            return false;
        }
        if (ca == '\0') {
            return true;
        }
    }
}

// _store_winword 0x620e0f: a Windows date or time picture ("dd.MM.yyyy",
// "HH:mm:ss", "h:mm:ss tt").
void StoreWinWord(Output& o, const char* format) {
    while (*format != '\0' && o.left != 0) {
        o.noLeadZeros = false;
        const char c = *format;
        std::uint32_t count = 1;
        while (format[count] == c) {
            ++count;
        }
        const char* next = format + count;
        char specifier = 0;
        switch (c) {
        case 'd':
            if (count == 1) {
                o.noLeadZeros = true;
            }
            specifier = count <= 2 ? 'd' : count == 3 ? 'a' : count == 4 ? 'A' : 0;
            break;
        case 'M':
            if (count == 1) {
                o.noLeadZeros = true;
            }
            specifier = count <= 2 ? 'm' : count == 3 ? 'b' : count == 4 ? 'B' : 0;
            break;
        case 'H':
            if (count == 1) {
                o.noLeadZeros = true;
            }
            specifier = count <= 2 ? 'H' : 0;
            break;
        case 'h':
            if (count == 1) {
                o.noLeadZeros = true;
            }
            specifier = count <= 2 ? 'I' : 0;
            break;
        case 'm':
            if (count == 1) {
                o.noLeadZeros = true;
            }
            specifier = count <= 2 ? 'M' : 0;
            break;
        case 's':
            if (count == 1) {
                o.noLeadZeros = true;
            }
            specifier = count <= 2 ? 'S' : 0;
            break;
        case 'y':
            specifier = count == 2 ? 'y' : count == 4 ? 'Y' : 0;
            break;
        case 'A':
        case 'a':
            if (EqualsIgnoringCase(format, game::texts::kCrtAmPm)) {
                next = format + 5;
            } else if (EqualsIgnoringCase(format, game::texts::kCrtAP)) {
                next = format + 3;
            }
            specifier = 'p';
            break;
        case 't': {
            // AM / PM by count, without looking for its end.
            const char* text = o.time->hour > kNoon ? o.names->amPm[1] : o.names->amPm[0];
            for (std::int32_t left = static_cast<std::int32_t>(count); left > 0 && o.left != 0; --left) {
                if (IsLeadByte(*text) && o.left > 1) {
                    *o.out++ = *text++;
                    --o.left;
                }
                *o.out++ = *text++;
                --o.left;
            }
            format = next;
            continue;
        }
        case '\'':
            if ((count & 1) != 0) {
                // Copy up to the closing quote, which is skipped.
                const char* p = format + count;
                while (*p != '\0' && o.left != 0) {
                    if (*p == '\'') {
                        ++p;
                        break;
                    }
                    if (IsLeadByte(*p) && o.left > 1) {
                        *o.out++ = *p++;
                        --o.left;
                    }
                    *o.out++ = *p++;
                    --o.left;
                }
                format = p;
            } else {
                format += count;
            }
            continue;
        default: break;
        }
        if (specifier == 0) {
            // Any other character: copied (two for a lead byte), one step on.
            const char* p = format;
            if (IsLeadByte(c)) {
                *o.out++ = c;
                --o.left;
                p = format + 1;
            }
            *o.out++ = *p++;
            --o.left;
            format = p;
            continue;
        }
        ExpandTime(o, specifier);
        format = next;
    }
}

// The week number of %U (first = Sunday) / %W (first = Monday).
std::int32_t WeekNumber(std::int32_t yday, std::int32_t first) {
    if (yday < first) {
        return 0;
    }
    std::int32_t week = yday / 7;
    if (yday % 7 >= first) {
        ++week;
    }
    return week;
}

// _expandtime 0x620941.
void ExpandTime(Output& o, char specifier) {
    const Msvc6Tm& t = *o.time;
    const LcTime& n = *o.names;
    switch (specifier) {
    case 'a': StoreString(o, n.dayAbbreviations[t.wday]); break;
    case 'A': StoreString(o, n.days[t.wday]); break;
    case 'b': StoreString(o, n.monthAbbreviations[t.mon]); break;
    case 'B': StoreString(o, n.months[t.mon]); break;
    case 'c':
        if (o.alternate) {
            o.alternate = false;
            StoreWinWord(o, n.longDate);
        } else {
            StoreWinWord(o, n.shortDate);
        }
        if (o.left != 0) {
            *o.out++ = ' ';
            --o.left;
            StoreWinWord(o, n.timeFormat);
        }
        break;
    case 'd':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.mday, 2);
        break;
    case 'H':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.hour, 2);
        break;
    case 'I': {
        o.noLeadZeros = o.alternate;
        std::int32_t hour = t.hour % 12;
        if (hour == 0) {
            hour = 12;
        }
        StoreNum(o, hour, 2);
        break;
    }
    case 'j':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.yday + 1, 3);
        break;
    case 'm':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.mon + 1, 2);
        break;
    case 'M':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.min, 2);
        break;
    case 'p': StoreString(o, t.hour > kNoon ? n.amPm[1] : n.amPm[0]); break;
    case 'S':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.sec, 2);
        break;
    case 'U':
        o.noLeadZeros = o.alternate;
        StoreNum(o, WeekNumber(t.yday, t.wday), 2);
        break;
    case 'w':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.wday, 1);
        break;
    case 'W':
        o.noLeadZeros = o.alternate;
        StoreNum(o, WeekNumber(t.yday, t.wday == 0 ? 6 : t.wday - 1), 2);
        break;
    case 'x':
        if (o.alternate) {
            o.alternate = false;
            StoreWinWord(o, n.longDate);
        } else {
            StoreWinWord(o, n.shortDate);
        }
        break;
    case 'X':
        o.alternate = false;
        StoreWinWord(o, n.timeFormat);
        break;
    case 'y':
        o.noLeadZeros = o.alternate;
        StoreNum(o, t.year % 100, 2);
        break;
    case 'Y':
        o.noLeadZeros = o.alternate;
        StoreNum(o, (t.year / 100 + 19) * 100 + t.year % 100, 4);
        break;
    case 'z':
    case 'Z':
        TzSet();
        StoreString(o, game::g_crtTzName[t.isdst != 0 ? 1 : 0]);
        break;
    case '%':
        *o.out++ = '%';
        --o.left;
        break;
    default: break;
    }
}

}  // namespace

// Purpose: _Strftime: formats a calendar time with the locale's names
// (strftime; the game formats dates of savegames and the clock).
std::uint32_t __cdecl HostCrt_Strftime(char* buffer, std::uint32_t size, const char* format, const Msvc6Tm* time,
                                       const void* names) {
    static std::mutex lock;  // the original's _strftime lock
    std::lock_guard<std::mutex> guard(lock);
    Output o;
    o.out = buffer;
    o.left = size;
    o.time = time;
    o.names = static_cast<const LcTime*>(names != nullptr ? names : game::g_crtLcTimeCurrent.get());
    while (o.left > 0 && *format != '\0') {
        if (*format == '%') {
            o.alternate = false;
            ++format;
            if (*format == '#') {
                o.alternate = true;
                ++format;
            }
            ExpandTime(o, *format);
            ++format;
        } else {
            if (IsLeadByte(*format) && o.left > 1) {
                *o.out++ = *format++;
                --o.left;
            }
            *o.out++ = *format++;
            --o.left;
        }
    }
    if (o.left > 0) {
        *o.out = '\0';
        return size - o.left;
    }
    return 0;
}

S3RE_HOST_CRT(0x0061f6a7, time, HostCrt_Time);
S3RE_HOST_CRT(0x0061f547, localtime, HostCrt_Localtime);
S3RE_HOST_CRT(0x0061f455, asctime, HostCrt_Asctime);
S3RE_HOST_CRT(0x00620847, _Strftime, HostCrt_Strftime);

}  // namespace s3re::msvc6
