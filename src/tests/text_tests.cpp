// The helpers for texts: missing ones, conversions, trimming.

#include "game/strings.h"
#include "tests/unit_test.h"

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

TEST(Text_MissingIsEmpty) {
    const char* const text = "abc";
    CHECK(game::OrEmpty(text) == text);
    CHECK_EQUAL(0u, std::strlen(game::OrEmpty<char>(nullptr)));
    CHECK_EQUAL(0, +game::OrEmpty<char16_t>(nullptr)[0]);
}

TEST(Text_WideAndNarrow) {
    CHECK(game::NarrowToWideString("Siedler 3") == u"Siedler 3");
    CHECK(game::NarrowToWideString("").empty());
    CHECK(game::WideToNarrowString(u"Siedler 3") == "Siedler 3");
    CHECK(game::WideToNarrowString(u"").empty());
}

TEST(Text_TrimSpaces) {
    CHECK(Trimmed("  two words ") == "two words");
    CHECK(Trimmed("   ").empty());
    CHECK(Trimmed("").empty());
    CHECK(Trimmed("\tx") == "\tx");  // only spaces
}

TEST(Text_ShortenSpaceRuns) {
    String line = "a      b  c     ";
    game::ShortenSpaceRuns(line);
    CHECK(line == "a    b  c    ");
    line = "a    b";
    game::ShortenSpaceRuns(line);
    CHECK(line == "a    b");
}

}  // namespace
}  // namespace s3re
