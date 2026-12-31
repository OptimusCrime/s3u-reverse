// The credits' text: how it is cut into tokens, laid out and scrolled (ui/credits_layout.cpp).

#include "game/ui/credits_text.h"
#include "unit_test.h"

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

TEST(Credits_ScannerCutsBlanksAndTokens) {
    Scanner scanner("  Hello&uuml;<B>\nx y");
    CHECK(scanner.Next());
    CHECK_EQUAL("  ", scanner.Blank());
    CHECK_EQUAL("Hello", scanner.Token());
    CHECK(scanner.Next());
    CHECK_EQUAL("&uuml;", scanner.Token());
    CHECK(scanner.Next());
    CHECK_EQUAL("<B>", scanner.Token());
    CHECK(scanner.Next());
    CHECK_EQUAL("\n", scanner.Token());
    CHECK(scanner.Next());
    CHECK_EQUAL("x", scanner.Token());
    CHECK(!scanner.Next());  // (the last word counts as the end, as in the original)
    CHECK_EQUAL("y", scanner.Token());
}

TEST(Credits_Entities) {
    CHECK_EQUAL('\xfc', DecodeEntity("&uuml;"));
    CHECK_EQUAL('<', DecodeEntity("&lt;"));
    CHECK_EQUAL(' ', DecodeEntity("&nbsp;"));
}

TEST(Credits_NothingBeforeTheBody) {
    const auto layout = LaidOut("before<BODY>after</BODY>behind ");
    CHECK_EQUAL(1u, layout->Pieces().size());
    CHECK_EQUAL("after", layout->Pieces()[0].text);
}

TEST(Credits_WordsOfOneStyleAreJoined) {
    const auto layout = LaidOut("<BODY>one two<B>three</B> ");
    CHECK_EQUAL(2u, layout->Pieces().size());
    CHECK_EQUAL("one two", layout->Pieces()[0].text);
    CHECK_EQUAL(7 * 12, layout->Pieces()[0].width);
    CHECK_EQUAL(3 * 24, layout->Pieces()[0].height);  // (the heights are added, as in the original)
    CHECK_EQUAL("three", layout->Pieces()[1].text);
    CHECK_EQUAL(7 * 12, layout->Pieces()[1].x);
    CHECK_EQUAL(kBold, layout->Pieces()[1].style.flags);
}

TEST(Credits_LinesShareABaseline) {
    const auto layout = LaidOut("<BODY>big<SUB>small</SUB><BR>next<BR> ");
    CHECK_EQUAL(3u, layout->Pieces().size());
    CHECK_EQUAL(480, layout->Pieces()[0].y);
    CHECK_EQUAL(480 + 18 - 9, layout->Pieces()[1].y);
    CHECK_EQUAL(480 + 24, layout->Pieces()[2].y);
    CHECK_EQUAL(0, layout->Pieces()[2].x);
}

TEST(Credits_CenteredAndIndented) {
    const auto layout = LaidOut("<BODY><CENTER>four</CENTER><LEFT=30>x<BR>y<BR> ");
    CHECK_EQUAL((kScreenWidth - 4 * 12) / 2, layout->Pieces()[0].x);
    CHECK_EQUAL(30, layout->Pieces()[1].x);
    CHECK_EQUAL(30, layout->Pieces()[2].x);
}

TEST(Credits_FrameTime) {
    CHECK_EQUAL(25, LaidOut("<BODY> ")->FrameTime());
    CHECK_EQUAL(50, LaidOut("<BODY><MAX-20-FRAMES> ")->FrameTime());
}

TEST(Credits_ScrollsAPixelPerTickAndStartsAgain) {
    Scroller scroller(LaidOut("<BODY>x<BR> "), 1000);  // (its last line ends at 480 + 24)
    scroller.Update(1024);
    CHECK_EQUAL(0.0, scroller.Offset());
    scroller.Update(1025);
    CHECK_EQUAL(-1.0, scroller.Offset());
    scroller.Update(9000);  // (one tick, however late)
    CHECK_EQUAL(-2.0, scroller.Offset());
    for (int tick = 1; tick <= 503; ++tick) {
        scroller.Update(9000 + 25 * tick);
    }
    CHECK_EQUAL(-505.0, scroller.Offset());
    scroller.Update(9000 + 25 * 504);
    CHECK_EQUAL(0.0, scroller.Offset());
}
