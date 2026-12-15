// The MSVC 6.0 C runtime's strftime entry point (libs-r12), cdecl.
//
//   0x0062082c strftime(buffer, max, format, tm) -> characters stored (0 if
//              they don't fit): _Strftime(buffer, max, format, tm, 0)
//              0x620847 (the locale's time names; platform code,
//              re/crt_dependencies.md, called at its address as the
//              original does). The game formats the dates of the savegame
//              and map lists with it (FillSaveGameList, FillMapList,
//              ReadSaveSlotInfo).

#include "game/call.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/host_crt_time.cpp,
// the host's _Strftime). Its struct tm is this file's CrtTm, so it is
// called with this file's function type.
struct Msvc6Tm;
std::uint32_t __cdecl HostCrt_Strftime(char* buffer, std::uint32_t size, const char* format, const Msvc6Tm* time,
                                       const void* names);

// The C runtime's struct tm (outside the anonymous namespace: other files
// declare Crt_strftime with it).
struct CrtTm {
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
static_assert(sizeof(CrtTm) == 36);

namespace {

using StrftimeLocaleFn = std::uint32_t(__cdecl*)(char* buffer, std::uint32_t max, const char* format,
                                                  const CrtTm* time, void* timeNames);
const auto CrtStrftimeWithNames = S3RE_CALL_AS(0x00620847, HostCrt_Strftime, StrftimeLocaleFn);  // _Strftime

}  // namespace

using StrftimeFn = std::uint32_t(__cdecl*)(char* buffer, std::uint32_t max, const char* format, const CrtTm* time);

std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format, const CrtTm* time);

S3RE_HOOK(0x0062082c, Crt_strftime, StrftimeFn, Original_Crt_strftime, Crt_strftime);

// Purpose: Formats a date and time as text (C runtime strftime; the dates of
// the savegame and map lists).
std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format, const CrtTm* time) {
    return CrtStrftimeWithNames(buffer, max, format, time, nullptr);  // null: the current locale's names
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random formats of all conversions (with '#') and literal text
// over random and out-of-range times, into buffers that are sometimes too
// small. Compared: the result and the buffer with guard bytes on both
// sides (and that the original writes nothing outside its room). The
// deliberately wrong version passes one byte less room.

namespace {

void CompareStrftime(test::Context& ctx, StrftimeFn ours, int cases) {
    static const char* const kParts[] = {"%a", "%A", "%b", "%B", "%c", "%d", "%H", "%I", "%j", "%m", "%M", "%p",
                                         "%S", "%U", "%w", "%W", "%x", "%X", "%y", "%Y", "%%", "%#c", "%#x",
                                         "%#d", "%#j", "-", " ", "abc", "%Z", "%#Y"};
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < cases; ++i) {
        char format[128];
        std::size_t pos = 0;
        const int parts = 1 + static_cast<int>(rng.Below(6));
        for (int k = 0; k < parts; ++k) {
            const char* part = kParts[rng.Below(30)];
            const std::size_t n = std::strlen(part);
            std::memcpy(format + pos, part, n);
            pos += n;
        }
        format[pos] = 0;
        CrtTm time;
        time.sec = rng.Range(0, 61);
        time.min = rng.Range(0, 59);
        time.hour = rng.Range(0, 23);
        time.mday = rng.Range(1, 31);
        time.mon = rng.Range(0, 11);
        time.year = rng.Range(70, 137);
        time.wday = rng.Range(0, 6);
        time.yday = rng.Range(0, 365);
        time.isdst = rng.Range(-1, 1);
        if (rng.Chance(1, 10)) {
            time.hour = rng.Range(-5, 30);  // out of range: the original's table lookups as they are
            time.yday = rng.Range(-3, 380);
        }
        const std::uint32_t max = rng.Chance(1, 4) ? rng.Below(20) : 200;
        // Guard bytes on both sides of each buffer.
        char bytesA[1056];
        char bytesB[1056];
        std::memset(bytesA, 0x5a, sizeof(bytesA));
        std::memset(bytesB, 0x5a, sizeof(bytesB));
        char* const a = bytesA + 16;
        char* const b = bytesB + 16;
        const std::uint32_t resultA = Original_Crt_strftime(a, max, format, &time);
        const std::uint32_t resultB = ours(b, max, format, &time);
        for (std::size_t k = 0; k < sizeof(bytesA); ++k) {
            if ((k < 16 || k > 16 + max) && bytesA[k] != 0x5a) {  // noqa-style: a fill byte
                ctx.Fail(__FILE__, __LINE__, "format \"%s\" max %u: the original wrote at %d", format, max,
                         static_cast<int>(k) - 16);
                return;
            }
        }
        if (!S3RE_EXPECT_EQ(resultA, resultB) || !S3RE_EXPECT_EQ(std::memcmp(bytesA, bytesB, sizeof(bytesA)), 0)) {
            ctx.Fail(__FILE__, __LINE__, "format \"%s\" max %u", format, max);
            return;
        }
    }
}

std::uint32_t __cdecl WrongCrtStrftime(char* buffer, std::uint32_t max, const char* format, const CrtTm* time) {
    return CrtStrftimeWithNames(buffer, max > 0 ? max - 1 : 0, format, time, nullptr);
}

}  // namespace

S3RE_TEST(CrtStrftime_MatchOriginal) {
    CompareStrftime(ctx, &Crt_strftime, 5000);
}

S3RE_TEST(CrtStrftime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240006, true);
    CompareStrftime(probe, &WrongCrtStrftime, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
