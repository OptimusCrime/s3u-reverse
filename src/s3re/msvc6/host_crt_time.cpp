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
#include "msvc6/host_crt.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>

namespace s3re::msvc6 {

// The MSVC 6 struct tm (the same as today's). Outside the anonymous
// namespace: msvc6/crt_time.cpp calls HostCrt_Strftime (S3RE_CALL).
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
static_assert(sizeof(std::tm) == sizeof(Msvc6Tm));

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
static_assert(sizeof(LcTime) == 0xac);

constexpr std::uint16_t kLeadByte = 0x8000;
constexpr std::int32_t kNoon = 11;  // hours above: PM

bool IsLeadByte(char c) {
    return (game::g_pctype[static_cast<std::uint8_t>(c)] & kLeadByte) != 0;
}

}  // namespace

// Purpose: time: the current time in seconds since 1970 (the game's
// random seeds and timestamps).
std::int32_t __cdecl HostCrt_Time(std::int32_t* timer) {
    const std::int32_t now = static_cast<std::int32_t>(_time32(nullptr));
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
    auto* result = static_cast<Msvc6Tm*>(data->gmtimeBuffer);
    if (result == nullptr) {
        result = static_cast<Msvc6Tm*>(host_crt::Allocate(sizeof(Msvc6Tm)));
        data->gmtimeBuffer = result;
        if (result == nullptr) {
            result = &g_staticTm;
        }
    }
    const __time64_t time = *timer;
    std::tm converted{};
    if (_localtime64_s(&converted, &time) != 0) {
        return nullptr;
    }
    std::memcpy(result, &converted, sizeof(Msvc6Tm));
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
        _tzset();
        long timezone = 0;
        int daylight = 0;
        long dstBias = 0;
        _get_timezone(&timezone);
        _get_daylight(&daylight);
        _get_dstbias(&dstBias);
        game::g_crtTimezone = timezone;
        game::g_crtDaylight = daylight;
        game::g_crtDstBias = dstBias;
        for (int k = 0; k < 2; ++k) {
            char name[kTzNameSize] = {};
            std::size_t size = 0;
            char* target = game::g_crtTzName[k];
            if (_get_tzname(&size, name, sizeof(name), k) == 0) {
                std::memcpy(target, name, kTzNameSize - 1);
                target[kTzNameSize - 1] = '\0';
            } else {
                target[0] = '\0';
            }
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original time functions (injected build) against the host
// versions. time() can differ by the second ticking between the calls;
// localtime and asctime return per-thread buffers of their own C runtime,
// so their contents are compared.

namespace {

using TimeFn = std::int32_t(__cdecl*)(std::int32_t* timer);
using LocaltimeFn = Msvc6Tm*(__cdecl*)(const std::int32_t* timer);
using AsctimeFn = char*(__cdecl*)(const Msvc6Tm* time);
using StrftimeFn = std::uint32_t(__cdecl*)(char* buffer, std::uint32_t size, const char* format, const Msvc6Tm* time,
                                           const void* names);

const auto OriginalTime = reinterpret_cast<TimeFn>(0x0061f6a7);
const auto OriginalLocaltime = reinterpret_cast<LocaltimeFn>(0x0061f547);
const auto OriginalAsctime = reinterpret_cast<AsctimeFn>(0x0061f455);
const auto OriginalStrftime = reinterpret_cast<StrftimeFn>(0x00620847);

void CompareClock(test::Context& ctx, TimeFn host) {
    for (int i = 0; i < 20; ++i) {
        std::int32_t storedA = 0, storedB = 0;
        const std::int32_t a = OriginalTime(&storedA);
        const std::int32_t b = host(&storedB);
        const std::int32_t c = host(nullptr);
        if (!S3RE_EXPECT(b - a >= 0 && b - a <= 1) || !S3RE_EXPECT_EQ(storedA, a) || !S3RE_EXPECT_EQ(storedB, b) ||
            !S3RE_EXPECT(c - b >= 0 && c - b <= 1)) {
            ctx.Fail(__FILE__, __LINE__, "  time: original %d host %d", a, b);
            return;
        }
    }
}

// Times around the daylight saving changes (Sundays of March, April,
// October, November), the start of 1970, the end of the 32-bit range, and
// random ones.
std::int32_t RandomTime(test::Rng& rng) {
    switch (rng.Below(5)) {
    case 0: return rng.Range(-100, 4 * 86400);
    case 1: return 0x7fffffff - static_cast<std::int32_t>(rng.Below(4 * 86400));
    case 2: {
        SYSTEMTIME day{};
        day.wYear = static_cast<WORD>(1971 + rng.Below(67));
        static const WORD kMonths[] = {3, 4, 10, 11};
        day.wMonth = kMonths[rng.Below(4)];
        day.wDay = static_cast<WORD>(1 + rng.Below(28));
        FILETIME file;
        SystemTimeToFileTime(&day, &file);
        const std::int64_t ticks = (static_cast<std::int64_t>(file.dwHighDateTime) << 32) | file.dwLowDateTime;
        const std::int64_t seconds = ticks / 10000000 - 11644473600LL;
        return static_cast<std::int32_t>(seconds + rng.Range(-2 * 3600, 6 * 3600));
    }
    default: return static_cast<std::int32_t>(rng.Next32() & 0x7fffffff);
    }
}

void CompareLocaltime(test::Context& ctx, LocaltimeFn host) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 4000; ++i) {
        const std::int32_t t = RandomTime(rng);
        const Msvc6Tm* a = OriginalLocaltime(&t);
        Msvc6Tm copyA{};
        if (a != nullptr) {
            copyA = *a;
        }
        const Msvc6Tm* b = host(&t);
        if (!S3RE_EXPECT_EQ(a == nullptr, b == nullptr) ||
            (a != nullptr && !S3RE_EXPECT_MEM_EQ(&copyA, b, sizeof(Msvc6Tm)))) {
            ctx.Fail(__FILE__, __LINE__, "  localtime(%d)", t);
            return;
        }
    }
}

void CompareAsctime(test::Context& ctx, AsctimeFn host) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 4000; ++i) {
        Msvc6Tm t{};
        t.sec = rng.Range(0, 99);
        t.min = rng.Range(0, 99);
        t.hour = rng.Range(0, 99);
        t.mday = rng.Range(0, 99);
        t.mon = rng.Range(0, 11);
        t.wday = rng.Range(0, 6);
        t.year = rng.Chance(1, 4) ? rng.Range(-1900, 8099) : rng.Range(60, 140);
        if (rng.Chance(1, 10)) {
            t.sec = rng.Range(-99, 999);  // more than two digits: characters past '9'
            t.hour = rng.Range(-99, 999);
        }
        char a[kAsctimeSize];
        char b[kAsctimeSize];
        std::memcpy(a, OriginalAsctime(&t), sizeof(a));
        std::memcpy(b, host(&t), sizeof(b));
        if (!S3RE_EXPECT_MEM_EQ(a, b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  asctime: %.25s / %.25s", a, b);
            return;
        }
    }
}

std::string RandomPicture(test::Rng& rng) {
    static const char* const kParts[] = {
        "d",  "dd",  "ddd",  "dddd", "ddddd", "M",   "MM",    "MMM",    "MMMM",  "MMMMM", "y",     "yy",
        "yyy", "yyyy", "yyyyy", "h",  "hh",    "hhh", "H",     "HH",     "HHH",   "m",     "mm",    "mmm",
        "s",  "ss",  "sss",  "t",    "tt",    "ttt", "'lit'", "''",     "'''x'", "'open", "am/pm", "AM/PM",
        "a/p", "A",  "a",    "x",    ":",     " ",   "/",     ".",      ", "};
    std::string picture;
    const std::uint32_t parts = rng.Below(7);
    for (std::uint32_t k = 0; k < parts; ++k) {
        picture += kParts[rng.Below(sizeof(kParts) / sizeof(kParts[0]))];
    }
    return picture;
}

std::string RandomFormat(test::Rng& rng) {
    static const char* const kParts[] = {"%a", "%A",  "%b", "%B",  "%c", "%#c", "%d", "%#d",  "%H",  "%#H",
                                         "%I", "%j",  "%#j", "%m", "%M", "%p",  "%S", "%U",   "%#U", "%w",
                                         "%W", "%x",  "%#x", "%X", "%y", "%#y", "%Y", "%#Y",  "%%",  "%Z",
                                         "%z", "%Q",  "%#Q", "text", " ", "-",  "%#%"};
    std::string format;
    const std::uint32_t parts = rng.Below(8);
    for (std::uint32_t k = 0; k < parts; ++k) {
        format += kParts[rng.Below(sizeof(kParts) / sizeof(kParts[0]))];
    }
    return format;
}

// The original's __tzset first (through %Z), then the host's into cleared
// globals: the same names and offsets.
void CompareTimeZone(test::Context& ctx, StrftimeFn host) {
    Msvc6Tm t{};
    char text[64];
    OriginalStrftime(text, sizeof(text), "%Z", &t, nullptr);
    char saved[2][kTzNameSize];
    std::memcpy(saved[0], game::g_crtTzName[0], kTzNameSize);
    std::memcpy(saved[1], game::g_crtTzName[1], kTzNameSize);
    const std::int32_t timezone = game::g_crtTimezone;
    const std::int32_t daylight = game::g_crtDaylight;
    const std::int32_t bias = game::g_crtDstBias;
    std::memset(game::g_crtTzName[0], 0, kTzNameSize);
    std::memset(game::g_crtTzName[1], 0, kTzNameSize);
    game::g_crtTimezone = -1;
    game::g_crtDaylight = -1;
    game::g_crtDstBias = -1;
    host(text, sizeof(text), "%Z", &t, nullptr);
    if (!S3RE_EXPECT(std::strcmp(saved[0], game::g_crtTzName[0]) == 0) ||
        !S3RE_EXPECT(std::strcmp(saved[1], game::g_crtTzName[1]) == 0)) {
        ctx.Fail(__FILE__, __LINE__, "  _tzname: \"%s\" \"%s\" / \"%s\" \"%s\"", saved[0], saved[1],
                 game::g_crtTzName[0], game::g_crtTzName[1]);
    }
    S3RE_EXPECT_EQ(timezone, game::g_crtTimezone.get());
    S3RE_EXPECT_EQ(daylight, game::g_crtDaylight.get());
    S3RE_EXPECT_EQ(bias, game::g_crtDstBias.get());
    std::memcpy(game::g_crtTzName[0], saved[0], kTzNameSize);
    std::memcpy(game::g_crtTzName[1], saved[1], kTzNameSize);
    game::g_crtTimezone = timezone;
    game::g_crtDaylight = daylight;
    game::g_crtDstBias = bias;
}

void CompareStrftime(test::Context& ctx, StrftimeFn host) {
    test::Rng& rng = ctx.rng();
    LcTime pictures = *static_cast<const LcTime*>(game::g_crtLcTimeCurrent.get());
    std::string shortDate, longDate, timeFormat;
    char amPm[2][16];
    std::memcpy(amPm[0], "AM\0padding-am", 14);
    std::memcpy(amPm[1], "PM\0padding-pm", 14);
    for (int i = 0; i < 20000; ++i) {
        Msvc6Tm t{};
        t.sec = rng.Range(0, 60);
        t.min = rng.Range(0, 59);
        t.hour = rng.Range(0, 23);
        t.mday = rng.Range(1, 31);
        t.mon = rng.Range(0, 11);
        t.year = rng.Range(0, 200);
        t.wday = rng.Range(0, 6);
        t.yday = rng.Range(0, 365);
        t.isdst = rng.Range(0, 1);
        const void* names = nullptr;
        if (rng.Chance(1, 2)) {
            shortDate = RandomPicture(rng);
            longDate = RandomPicture(rng);
            timeFormat = RandomPicture(rng);
            pictures.shortDate = shortDate.c_str();
            pictures.longDate = longDate.c_str();
            pictures.timeFormat = timeFormat.c_str();
            pictures.amPm[0] = amPm[0];
            pictures.amPm[1] = amPm[1];
            names = &pictures;
        }
        const std::string format = RandomFormat(rng);
        const std::uint32_t size = rng.Chance(1, 3) ? rng.Below(12) : rng.Below(100);
        constexpr std::size_t kBefore = 8;  // _store_number may swap the byte before the output
        char a[kBefore + 160];
        char b[kBefore + 160];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(b));
        const std::uint32_t ra = OriginalStrftime(a + kBefore, size, format.c_str(), &t, names);
        const std::uint32_t rb = host(b + kBefore, size, format.c_str(), &t, names);
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  _Strftime(size %u, \"%s\") pictures \"%s\" \"%s\" \"%s\"", size,
                     format.c_str(), names ? shortDate.c_str() : "-", names ? longDate.c_str() : "-",
                     names ? timeFormat.c_str() : "-");
            return;
        }
    }
}

// Deliberately wrong versions.
char* __cdecl WrongAsctime(const Msvc6Tm* time) {
    char* text = HostCrt_Asctime(time);
    const std::int32_t year = time->year + 1900;
    StoreTwo(StoreTwo(text + 20, year / 100), year % 100);
    return text;
}

Msvc6Tm* __cdecl WrongLocaltime(const std::int32_t* timer) {
    return *timer < 86400 ? nullptr : HostCrt_Localtime(timer);
}

std::uint32_t __cdecl WrongStrftime(char* buffer, std::uint32_t size, const char* format, const Msvc6Tm* time,
                                    const void* names) {
    const std::uint32_t result = HostCrt_Strftime(buffer, size, format, time, names);
    if (result == 0 && size != 0) {
        buffer[size - 1] = '\0';  // a terminator the original does not write
    }
    return result;
}

}  // namespace

S3RE_TEST(HostCrtTime_MatchOriginal) {
    CompareClock(ctx, &HostCrt_Time);
    CompareLocaltime(ctx, &HostCrt_Localtime);
    CompareAsctime(ctx, &HostCrt_Asctime);
}

S3RE_TEST(HostCrtTime_StrftimeMatchesOriginal) {
    CompareTimeZone(ctx, &HostCrt_Strftime);
    CompareStrftime(ctx, &HostCrt_Strftime);
}

S3RE_TEST(HostCrtTime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x4C0A4001, true);
    CompareAsctime(probe, &WrongAsctime);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 0x4C0A4002, true);
    CompareLocaltime(probe2, &WrongLocaltime);
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 0x4C0A4003, true);
    CompareStrftime(probe3, &WrongStrftime);
    S3RE_EXPECT(probe3.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
