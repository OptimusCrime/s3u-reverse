// What the game takes from the system, answered by ourselves (src/s3re/system, src/portable/system).
// The expected values are what Windows' functions of the same purpose answer.

#include "portable/system/installer_settings.h"
#include "system/geometry.h"
#include "system/languages.h"
#include "system/text_format.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace s3re {
namespace {

TEST(Rectangle, RightAndBottomAreOutside) {
    const PixelRect rect{10, 20, 12, 21};
    EXPECT_FALSE(IsEmpty(rect));
    EXPECT_TRUE(PointInside(rect, {10, 20}));
    EXPECT_TRUE(PointInside(rect, {11, 20}));
    EXPECT_FALSE(PointInside(rect, {12, 20}));
    EXPECT_FALSE(PointInside(rect, {10, 21}));
    EXPECT_FALSE(PointInside(rect, {9, 20}));
}

TEST(Rectangle, TurnedAroundIsEmpty) {
    EXPECT_TRUE(IsEmpty({5, 0, 5, 9}));
    EXPECT_TRUE(IsEmpty({5, 0, 4, 9}));
    EXPECT_TRUE(IsEmpty({0, 9, 5, 9}));
}

TEST(Rectangle, SharedPart) {
    PixelRect common{};
    EXPECT_TRUE(Intersect(&common, {0, 0, 10, 10}, {4, -5, 20, 6}));
    EXPECT_EQ(4, common.left);
    EXPECT_EQ(0, common.top);
    EXPECT_EQ(10, common.right);
    EXPECT_EQ(6, common.bottom);
}

TEST(Rectangle, NothingSharedGivesZeros) {
    PixelRect common{1, 2, 3, 4};
    EXPECT_FALSE(Intersect(&common, {0, 0, 10, 10}, {10, 0, 20, 10}));  // (they only touch)
    EXPECT_EQ(0, common.left);
    EXPECT_EQ(0, common.top);
    EXPECT_EQ(0, common.right);
    EXPECT_EQ(0, common.bottom);
}

TEST(Rectangle, ResultMayBeOneOfTheTwo) {
    PixelRect rect{0, 0, 10, 10};
    EXPECT_TRUE(Intersect(&rect, rect, {5, 5, 20, 20}));
    EXPECT_EQ(5, rect.left);
    EXPECT_EQ(10, rect.right);
}

TEST(ShortText, LongNumbersHave32Bits) {
    char text[64] = {};
    EXPECT_EQ(13, FormatShortText(text, "%ld %lu %08lx", -1, 7u, 0xabcu));
    EXPECT_STREQ("-1 7 00000abc", text);
}

TEST(ShortText, EndsAt1024Characters) {
    std::vector<char> text(2000, 'x');
    EXPECT_EQ(1024, FormatShortText(text.data(), "%s", std::string(1500, 'a').c_str()));
    EXPECT_EQ(std::string(1024, 'a'), text.data());
}

std::vector<portable::InstallerSetting> Settings(const std::string& script) {
    std::istringstream in(script);
    return portable::ReadInstallerSettings(in, "C:\\Games\\S3");
}

TEST(InstallerSettings, KeysNamesAndKinds) {
    const auto settings = Settings(
        "@echo off\r\n"
        "SET regpath=\"HKEY_LOCAL_MACHINE\\SOFTWARE\\Some Firm\\Game\"\r\n"
        "REG ADD %regpath% /v \"Name\" /t REG_SZ /d \"two words\" /f /reg:32\r\n"
        "REG ADD %REGPATH% /v \"Count\" /t REG_DWORD /d 17 /f /reg:32\r\n"
        "REG ADD %regpath% /v \"Raw\" /t REG_BINARY /d 0aff10 /f /reg:32\r\n");
    ASSERT_EQ(3u, settings.size());
    EXPECT_EQ("HKEY_LOCAL_MACHINE\\SOFTWARE\\Some Firm\\Game", settings[0].key);
    EXPECT_EQ("Name", settings[0].name);
    EXPECT_EQ(1u, settings[0].type);
    EXPECT_EQ("two words", std::string(settings[0].data.begin(), settings[0].data.end() - 1));
    EXPECT_EQ(0, settings[0].data.back());
    EXPECT_EQ(4u, settings[1].type);
    EXPECT_EQ((std::vector<std::uint8_t>{17, 0, 0, 0}), settings[1].data);
    EXPECT_EQ(3u, settings[2].type);
    EXPECT_EQ((std::vector<std::uint8_t>{0x0a, 0xff, 0x10}), settings[2].data);
}

TEST(InstallerSettings, OtherLinesAreLeftOut) {
    EXPECT_TRUE(Settings("rem REG ADD x /v a /t REG_SZ /d b\r\necho hello\r\n\r\n").empty());
    EXPECT_TRUE(Settings("").empty());
}

constexpr std::uint32_t kWestern = 1252;

TEST(Languages, WesternLettersToWideAndBack) {
    const char bytes[] = "S\xfc\xdf \x80";  // S, u with two dots, sharp s, a space, the euro sign
    char16_t wide[8] = {};
    ASSERT_EQ(6, BytesToWide(kWestern, false, bytes, -1, wide, 8));
    EXPECT_EQ(std::u16string(u"S\u00fc\u00df \u20ac"), wide);
}

TEST(Languages, TooSmallARoomIsAnError) {
    char16_t wide[2] = {};
    EXPECT_EQ(0, BytesToWide(kWestern, false, "abc", -1, wide, 2));
    EXPECT_TRUE(LastTextWasTooLong());
}

TEST(Languages, SizeZeroAsksForTheLength) { EXPECT_EQ(4, BytesToWide(kWestern, false, "abc", -1, nullptr, 0)); }

int Compared(const std::u16string& a, const std::u16string& b, std::uint32_t flags = 0) {
    constexpr std::uint32_t kGerman = 0x407;
    return CompareTexts(kGerman, flags, a.c_str(), -1, b.c_str(), -1);
}
constexpr int kFirst = 1;  // the answers of CompareString
constexpr int kEqual = 2;
constexpr int kLater = 3;

TEST(Languages, TextsAreSortedLettersThenAccentsThenCase) {
    EXPECT_EQ(kFirst, Compared(u"a", u"B"));  // not by their codes
    EXPECT_EQ(kFirst, Compared(u"a", u"A"));
    EXPECT_EQ(kFirst, Compared(u"Ab", u"ac"));
    EXPECT_EQ(kFirst, Compared(u"resume", u"r\u00e9sum\u00e9"));
    EXPECT_EQ(kLater, Compared(u"resumes", u"r\u00e9sum\u00e9"));  // the letters count first
    EXPECT_EQ(kEqual, Compared(u"Map 1", u"Map 1"));
    EXPECT_EQ(kFirst, Compared(u"Map 1", u"Map 10"));
    EXPECT_EQ(kFirst, Compared(u"Map 10", u"Map 2"));
}

TEST(Languages, AHyphenCountsLast) {
    EXPECT_EQ(kFirst, Compared(u"coop", u"co-op"));
    EXPECT_EQ(kFirst, Compared(u"co-op", u"cooq"));
}

TEST(Languages, CapitalsCanBeIgnored) {
    constexpr std::uint32_t kIgnoreCapitals = 1;  // NORM_IGNORECASE
    EXPECT_EQ(kEqual, Compared(u"SIEDLER", u"Siedler", kIgnoreCapitals));
    EXPECT_EQ(kFirst, Compared(u"SIEDLER", u"Siedlers", kIgnoreCapitals));
}

}  // namespace
}  // namespace s3re
