// The credits' text: how it is cut into tokens, laid out and scrolled (ui/credits_layout.cpp).

#include "game/ui/credits_text.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>

namespace {

using namespace s3re::game::credits;

constexpr int kScreenWidth = 800;

// A font whose letters are all half as wide as high.
void MeasureEvenly(TextPiece& piece) {
    piece.width = static_cast<int>(piece.text.size()) * piece.style.height / 2;
    piece.height = piece.style.height;
    piece.ascent = piece.style.height * 3 / 4;
}

std::unique_ptr<TextLayout> LaidOut(const std::string& text) {
    auto layout = std::make_unique<TextLayout>();
    Scanner scanner(text);
    while (scanner.Next()) {
        for (const std::string_view token : {scanner.Blank(), scanner.Token()}) {
            if (!token.empty()) {
                layout->AddToken(token, kScreenWidth, MeasureEvenly);
            }
        }
    }
    return layout;
}

}  // namespace

TEST(Credits, ScannerCutsBlanksAndTokens) {
    Scanner scanner("  Hello&uuml;<B>\nx y");
    EXPECT_TRUE(scanner.Next());
    EXPECT_EQ("  ", scanner.Blank());
    EXPECT_EQ("Hello", scanner.Token());
    EXPECT_TRUE(scanner.Next());
    EXPECT_EQ("&uuml;", scanner.Token());
    EXPECT_TRUE(scanner.Next());
    EXPECT_EQ("<B>", scanner.Token());
    EXPECT_TRUE(scanner.Next());
    EXPECT_EQ("\n", scanner.Token());
    EXPECT_TRUE(scanner.Next());
    EXPECT_EQ("x", scanner.Token());
    EXPECT_FALSE(scanner.Next());  // (the last word counts as the end, as in the original)
    EXPECT_EQ("y", scanner.Token());
}

TEST(Credits, Entities) {
    EXPECT_EQ('\xfc', DecodeEntity("&uuml;"));
    EXPECT_EQ('<', DecodeEntity("&lt;"));
    EXPECT_EQ(' ', DecodeEntity("&nbsp;"));
}

TEST(Credits, NothingBeforeTheBody) {
    const auto layout = LaidOut("before<BODY>after</BODY>behind ");
    EXPECT_EQ(1u, layout->Pieces().size());
    EXPECT_EQ("after", layout->Pieces()[0].text);
}

TEST(Credits, WordsOfOneStyleAreJoined) {
    const auto layout = LaidOut("<BODY>one two<B>three</B> ");
    EXPECT_EQ(2u, layout->Pieces().size());
    EXPECT_EQ("one two", layout->Pieces()[0].text);
    EXPECT_EQ(7 * 12, layout->Pieces()[0].width);
    EXPECT_EQ(3 * 24, layout->Pieces()[0].height);  // (the heights are added, as in the original)
    EXPECT_EQ("three", layout->Pieces()[1].text);
    EXPECT_EQ(7 * 12, layout->Pieces()[1].x);
    EXPECT_EQ(kBold, layout->Pieces()[1].style.flags);
}

TEST(Credits, LinesShareABaseline) {
    const auto layout = LaidOut("<BODY>big<SUB>small</SUB><BR>next<BR> ");
    EXPECT_EQ(3u, layout->Pieces().size());
    EXPECT_EQ(480, layout->Pieces()[0].y);
    EXPECT_EQ(480 + 18 - 9, layout->Pieces()[1].y);
    EXPECT_EQ(480 + 24, layout->Pieces()[2].y);
    EXPECT_EQ(0, layout->Pieces()[2].x);
}

TEST(Credits, CenteredAndIndented) {
    const auto layout = LaidOut("<BODY><CENTER>four</CENTER><LEFT=30>x<BR>y<BR> ");
    EXPECT_EQ((kScreenWidth - 4 * 12) / 2, layout->Pieces()[0].x);
    EXPECT_EQ(30, layout->Pieces()[1].x);
    EXPECT_EQ(30, layout->Pieces()[2].x);
}

TEST(Credits, FrameTime) {
    EXPECT_EQ(25, LaidOut("<BODY> ")->FrameTime());
    EXPECT_EQ(50, LaidOut("<BODY><MAX-20-FRAMES> ")->FrameTime());
}

TEST(Credits, ScrollsAPixelPerTickAndStartsAgain) {
    Scroller scroller(LaidOut("<BODY>x<BR> "), 1000);  // (its last line ends at 480 + 24)
    scroller.Update(1024);
    EXPECT_EQ(0.0, scroller.Offset());
    scroller.Update(1025);
    EXPECT_EQ(-1.0, scroller.Offset());
    scroller.Update(9000);  // (one tick, however late)
    EXPECT_EQ(-2.0, scroller.Offset());
    for (int tick = 1; tick <= 503; ++tick) {
        scroller.Update(9000 + 25 * tick);
    }
    EXPECT_EQ(-505.0, scroller.Offset());
    scroller.Update(9000 + 25 * 504);
    EXPECT_EQ(0.0, scroller.Offset());
}
