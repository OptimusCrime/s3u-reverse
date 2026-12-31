// What is left of the original's C runtime: expected values are what the functions of 2000 gave.

#include "msvc6/characters.h"
#include "msvc6/dates.h"
#include "msvc6/format.h"
#include "msvc6/game_heap.h"
#include "msvc6/random.h"
#include "msvc6/range_errors.h"
#include "msvc6/truncate.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <ctime>
#include <limits>
#include <stdexcept>
#include <string>

namespace s3re::msvc6 {
namespace {

template <typename... Args>
std::string Formatted(const char* format, Args... args) {
    char text[200];
    const int length = Sprintf(text, format, args...);
    EXPECT_EQ(std::strlen(text), static_cast<std::size_t>(length)) << format;
    return text;
}

TEST(Rand, IsTheOriginalsSequence) {
    SeedRand(1);
    for (const std::uint32_t expected : {41u, 18467u, 6334u, 26500u, 19169u, 15724u, 11478u, 29358u}) {
        EXPECT_EQ(expected, Rand());
    }
    SeedRand(0);
    EXPECT_EQ(38u, Rand());
}

TEST(Format, Numbers) {
    EXPECT_EQ("-5 4294967291 fffffffb FB", Formatted("%d %u %x %X", -5, -5, -5, 0xfb));
    EXPECT_EQ("07| 7|    7|007|7   |", Formatted("%02d|%2i|%5u|%.3d|%-4d|", 7, 7, 7, 7, 7));
    EXPECT_EQ("0a 001f 0000beef", Formatted("%02x %04x %08x", 10, 31, 0xbeef));
    EXPECT_EQ("+3 | 3|0x1f|0", Formatted("%+d |% d|%#x|%#x", 3, 3, 31, 0));
    EXPECT_EQ("-1 65535 18446744073709551615", Formatted("%hd %hu %I64u", 65535, 65535, ~std::uint64_t{0}));
    EXPECT_EQ("   42|42   |", Formatted("%*d|%*d|", 5, 42, -5, 42));
}

TEST(Format, Texts) {
    EXPECT_EQ("Map: Delta!", Formatted("Map: %s%c", "Delta", '!'));
    EXPECT_EQ("(null)|ab|   ab|ab   |",
              Formatted("%s|%.2s|%5.2s|%-5s|", static_cast<const char*>(nullptr), "abc", "abc", "ab"));
}

TEST(Format, PercentSignsOfNamesAndTexts) {
    EXPECT_EQ("100%", Formatted("100%%"));
    EXPECT_EQ("100", Formatted("100%"));
    EXPECT_EQ("90Kraft", Formatted("90% Kraft"));  // as the original
    EXPECT_EQ("a", Formatted("%na"));              // the original wrote to memory
}

// The panels show hundredths as value * 0.01f; the sign is the user's.
TEST(Format, Hundredths) {
    const auto shown = [](std::uint32_t value, const char* format) {
        std::string text = Formatted(format, static_cast<double>(value) * static_cast<double>(0.01f));
        text[text.size() - (format[3] == '1' ? 2 : 3)] = '.';
        return text;
    };
    EXPECT_EQ("2.5", shown(250, "%2.1f"));
    EXPECT_EQ("0.01", shown(1, "%2.2f"));
    EXPECT_EQ("12.34", shown(1234, "%2.2f"));
    EXPECT_EQ("99999.99", shown(9999999, "%2.2f"));
}

TEST(Numbers, ReadFromTexts) {
    EXPECT_EQ(42, NumberOf(" \t42 maps"));
    EXPECT_EQ(-7, NumberOf("-7"));
    EXPECT_EQ(8, NumberOf("+8"));
    EXPECT_EQ(0, NumberOf("x1"));
    EXPECT_EQ(0, NumberOf("- 1"));
    EXPECT_EQ(1, NumberOf("4294967297"));  // wraps
    std::int32_t number = 5;
    EXPECT_FALSE(ReadNumber("=3", &number));
    EXPECT_EQ(5, number);
    EXPECT_TRUE(ReadNumber("30>", &number));
    EXPECT_EQ(30, number);
    EXPECT_EQ("7c00", HexText(0x7c00));
    EXPECT_EQ("0", HexText(0));
}

TEST(Truncated, TowardsZeroThrough64Bits) {
    EXPECT_EQ(2, Truncated(2.999999));
    EXPECT_EQ(-2, Truncated(-2.999999));
    EXPECT_EQ(0, Truncated(-0.5));
    EXPECT_EQ(5, Truncated(4294967301.7));  // 2^32 + 5: the low 32 bits
    EXPECT_EQ(std::numeric_limits<std::int32_t>::min(), Truncated(2147483648.0));
    EXPECT_EQ(0, Truncated(1e30));
    EXPECT_EQ(0, Truncated(-1e30));
    EXPECT_EQ(0, Truncated(std::numeric_limits<double>::quiet_NaN()));
}

TEST(Dates, ByPattern) {
    std::tm time{};
    time.tm_year = 126;
    time.tm_mon = 2;
    time.tm_mday = 4;
    time.tm_wday = 3;
    time.tm_hour = 15;
    time.tm_min = 5;
    time.tm_sec = 9;
    EXPECT_EQ("04.03.2026", TimeByPattern("dd.MM.yyyy", time));
    EXPECT_EQ("4/3/26", TimeByPattern("d/M/yy", time));
    EXPECT_EQ("15:05:09", TimeByPattern("HH:mm:ss", time));
    EXPECT_EQ("3:5:9 PM", TimeByPattern("h:m:s tt", time));
    EXPECT_EQ("Wed Mar", TimeByPattern("ddd MMM", time));
    EXPECT_EQ("Wednesday, March", TimeByPattern("dddd, MMMM", time));
    EXPECT_EQ("4 de March", TimeByPattern("d' de 'MMMM", time));
    time.tm_hour = 0;
    EXPECT_EQ("12 AM", TimeByPattern("h tt", time));
}

TEST(Dates, NothingBefore1970) {
    EXPECT_EQ("", DateAndTime(-1));
    EXPECT_EQ("", PlainDateAndTime(-1));
    EXPECT_EQ(24u, PlainDateAndTime(1000000000).size());
}

TEST(Characters, CodePage1252) {
    EXPECT_EQ(u'\u00e4', WideCharacter('\xe4'));
    EXPECT_EQ(u'\u20ac', WideCharacter('\x80'));
    EXPECT_EQ(u"S\u00f6ldner", WideText("S\xf6ldner"));
    EXPECT_EQ("S\xf6ldner?", NarrowText(u"S\u00f6ldner\u4e2d"));
    EXPECT_EQ("", NarrowText(u""));
    EXPECT_EQ('\xc4', UpperCaseOf('\xe4'));
    EXPECT_EQ('Z', UpperCaseOf('z'));
    EXPECT_EQ('\xdf', UpperCaseOf('\xdf'));
    EXPECT_EQ('1', UpperCaseOf('1'));
}

TEST(Characters, WhatAKeyTypes) {
    for (const char16_t c : {u'a', u' ', u'!', u'9', u'\u00fc'}) {
        EXPECT_TRUE(IsPrintable(c)) << static_cast<int>(c);
    }
    for (const char16_t c : {u'\b', u'\r', u'\x1b', u'\x7f', u'\0'}) {
        EXPECT_FALSE(IsPrintable(c)) << static_cast<int>(c);
    }
}

TEST(GameHeap, BlocksAreZeroed) {
    for (int round = 0; round < 3; ++round) {
        auto* const block = static_cast<unsigned char*>(GameOperatorNew(100));
        ASSERT_NE(nullptr, block);
        for (int i = 0; i < 100; ++i) {
            EXPECT_EQ(0, block[i]);
            block[i] = 0xff;
        }
        EXPECT_EQ(0u, GameOperatorDelete(block));
    }
    EXPECT_EQ(nullptr, GameOperatorNew(0xffffffff));
}

TEST(RangeErrors, AreTheStandardLibrarys) {
    EXPECT_THROW(Std_Xlen(), std::length_error);
    EXPECT_THROW(Std_Xran(), std::out_of_range);
    EXPECT_THROW(ThrowBitsetPosition(), std::out_of_range);
}

}  // namespace
}  // namespace s3re::msvc6
