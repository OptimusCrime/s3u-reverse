// The helpers for texts: missing ones, conversions, trimming.

#include "game/strings.h"

#include <gtest/gtest.h>

#include <cstring>

namespace s3re {
namespace {

using msvc6::String;
using msvc6::WString;

String Trimmed(const char* text) {
    String trimmed = text;
    game::TrimSpaces(trimmed);
    return trimmed;
}

TEST(Text, MissingIsEmpty) {
    const char* const text = "abc";
    EXPECT_EQ(text, game::OrEmpty(text));
    EXPECT_EQ(0u, std::strlen(game::OrEmpty<char>(nullptr)));
    EXPECT_EQ(0, +game::OrEmpty<char16_t>(nullptr)[0]);
}

TEST(Text, WideAndNarrow) {
    EXPECT_EQ(u"Siedler 3", game::NarrowToWideString("Siedler 3"));
    EXPECT_TRUE(game::NarrowToWideString("").empty());
    EXPECT_EQ("Siedler 3", game::WideToNarrowString(u"Siedler 3"));
    EXPECT_TRUE(game::WideToNarrowString(u"").empty());
}

TEST(Text, TrimSpaces) {
    EXPECT_EQ("two words", Trimmed("  two words "));
    EXPECT_TRUE(Trimmed("   ").empty());
    EXPECT_TRUE(Trimmed("").empty());
    EXPECT_EQ("\tx", Trimmed("\tx"));  // only spaces
}

TEST(Text, ShortenSpaceRuns) {
    String line = "a      b  c     ";
    game::ShortenSpaceRuns(line);
    EXPECT_EQ("a    b  c    ", line);
    line = "a    b";
    game::ShortenSpaceRuns(line);
    EXPECT_EQ("a    b", line);
}

}  // namespace
}  // namespace s3re
