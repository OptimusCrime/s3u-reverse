// The credits screen's text layout (Blue Byte's Credits\cmy_scanning.cpp, cpp_exo_text.cpp); classes in
// ui/credits_text.h. No drawing here: sizes come from the caller (src/tests/credits_tests.cpp).

#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "registration.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>

namespace s3re::game::credits {

namespace {

constexpr std::size_t kLongestJoined = 159;  // (the original joins them in a buffer of 160 bytes)
constexpr std::size_t kLongestNumber = 77;   // <LEFT=n>
constexpr std::int32_t kStartY = 480;
constexpr std::int32_t kStartFrameTime = 25;
constexpr double kSpeed = -1.0;  // pixels per tick (up)

// The source lines of the original's reports.
constexpr std::uint32_t kLineMergeOverflow = 0x2c;
constexpr std::uint32_t kLineLeftOverflow = 0x51;

bool Is(std::string_view token, const GameText& tag) { return token == tag.c_str(); }

bool IsBlank(char c) { return static_cast<std::uint8_t>(c) <= ' ' && c != '\n'; }

std::string_view Cut(std::string_view& text, std::size_t length) {
    const std::string_view cut = text.substr(0, length);
    text.remove_prefix(cut.size());
    return cut;
}

}  // namespace

S3RE_METHOD(0x0059fe00, Scanner::Next);
S3RE_FUNCTION(0x005a0b40, DecodeEntity);
S3RE_METHOD(0x005a0960, TextStyle::TextStyle);
S3RE_METHOD(0x005a1dc0, TextStyle::SameFont);
S3RE_METHOD(0x005a1e80, TextLayout::TextLayout);
S3RE_METHOD(0x005a0990, TextLayout::Append);
S3RE_METHOD(0x005a0ce0, TextLayout::NewLine);
S3RE_METHOD(0x005a1f40, TextLayout::AlignBaseline);
S3RE_METHOD(0x005a0d20, TextLayout::AddToken);
S3RE_METHOD(0x005a1b70, Scroller::Scroller);
S3RE_METHOD(0x005a1bb0, Scroller::Tick);
S3RE_METHOD(0x0059f250, Scroller::Update);

// Purpose: Cuts the next blank run and token (word, tag, entity or line break) out of the credits text.
bool Scanner::Next() {
    std::size_t length = 0;
    while (length < rest_.size() && IsBlank(rest_[length])) {
        ++length;
    }
    blank_ = Cut(rest_, length);
    if (rest_.empty()) {
        token_ = {};
        return false;
    }
    const char first = rest_.front();
    if (first == '\n') {
        token_ = Cut(rest_, 1);
        return true;
    }
    if (first == '&' || first == '<') {
        const std::size_t last = rest_.find(first == '&' ? ';' : '>');
        token_ = Cut(rest_, last == std::string_view::npos ? last : last + 1);
    } else {
        length = 1;
        while (length < rest_.size() && static_cast<std::uint8_t>(rest_[length]) > ' ' && rest_[length] != '<' &&
               rest_[length] != '&') {
            ++length;
        }
        token_ = Cut(rest_, length);
    }
    return !rest_.empty();
}

// Purpose: The character of an HTML entity of the credits text (German umlauts, '<'; anything unknown is a space).
char DecodeEntity(std::string_view entity) {
    const std::pair<const GameText&, char> entities[] = {
        {texts::kEntityLt, '<'},           {texts::kEntityUumlSmall, '\xfc'}, {texts::kEntityAumlSmall, '\xe4'},
        {texts::kEntityOumlSmall, '\xf6'}, {texts::kEntityUuml, '\xdc'},      {texts::kEntityAuml, '\xc4'},
        {texts::kEntityOuml, '\xd6'},
    };
    for (const auto& [text, character] : entities) {
        if (Is(entity, text)) {
            return character;
        }
    }
    return ' ';  // &nbsp; and everything else
}

TextStyle::TextStyle() : face(texts::kTimesNewRoman.c_str()) {}

// Purpose: Whether two text styles need the same font.
bool TextStyle::SameFont(const TextStyle& other) const {
    return std::strcmp(face, other.face) == 0 && flags == other.flags && height == other.height;
}

// Purpose: An empty text, the pen at the bottom of a screen of 480 lines, letters 24 high.
TextLayout::TextLayout() : y_(kStartY), frameTime_(kStartFrameTime) {
    current_.height *= 2;
    defaults_ = current_;
}

// Purpose: Adds a measured piece to the text: joined to the last piece if it continues it in the same font, otherwise
// after it. (A joined piece's height is added as well, as in the original.)
void TextLayout::Append(TextPiece piece) {
    const bool separate = std::exchange(separate_, false);
    if (!separate && !pieces_.empty()) {
        TextPiece& last = pieces_.back();
        if (last.y == piece.y && last.style.SameFont(piece.style)) {
            if (last.text.size() + piece.text.size() > kLongestJoined) {
                ThrowCreditsError(texts::kFormatterOverflow.c_str(), texts::kCreditsTextSource.c_str(),
                                  kLineMergeOverflow);
            }
            last.text += piece.text;
            last.width += piece.width;
            last.height += piece.height;
            return;
        }
    }
    pieces_.push_back(std::move(piece));
}

// Purpose: Ends the current line of the credits text (unless centering): aligns it on its baseline and moves the pen to
// the next line.
void TextLayout::NewLine() {
    if (centering_) {
        return;
    }
    AlignBaseline();
    y_ += lineHeight_;
    x_ = indent_;
    lineHeight_ = 0;
    lineAscent_ = 0;
    lineStart_ = pieces_.size();
}

// Purpose: Puts the pieces of the current line on a common baseline.
void TextLayout::AlignBaseline() {
    for (std::size_t k = lineStart_; k < pieces_.size(); ++k) {
        pieces_[k].y = lineAscent_ - pieces_[k].ascent + y_;
    }
}

void TextLayout::EndCentering(std::int32_t width) {
    for (std::size_t k = lineStart_; k < pieces_.size(); ++k) {
        pieces_[k].x += (width - x_) / 2;
    }
    centering_ = false;
    NewLine();
}

// The tags that change the style or the position (0x5a0e21..0x5a17a0); false: none of them.
bool TextLayout::ApplyTag(std::string_view tag, std::int32_t width) {
    const auto is = [tag](const GameText& text) { return Is(tag, text); };
    if (is(texts::kTagBr)) {
        NewLine();
    } else if (is(texts::kTagP)) {
        NewLine();
        y_ += current_.height;
    } else if (is(texts::kTagB)) {
        current_.flags |= kBold;
    } else if (is(texts::kTagBEnd)) {
        current_.flags &= ~kBold;
    } else if (is(texts::kTagI)) {
        current_.flags |= kItalic;
    } else if (is(texts::kTagIEnd)) {
        current_.flags &= ~kItalic;
    } else if (is(texts::kTagU)) {
        current_.flags |= kUnderline;
    } else if (is(texts::kTagUEnd)) {
        current_.flags &= ~kUnderline;
    } else if (is(texts::kTagSub)) {
        current_.height = defaults_.height / 2;
    } else if (is(texts::kTagSubEnd)) {
        current_.height = defaults_.height;
    } else if (is(texts::kTagH1) || is(texts::kTagH2) || is(texts::kTagH3)) {
        NewLine();
        current_.height = is(texts::kTagH1)   ? defaults_.height * 3
                          : is(texts::kTagH2) ? defaults_.height * 2
                                              : defaults_.height * 3 / 2;
        current_.flags |= kBold;
    } else if (is(texts::kTagH1End) || is(texts::kTagH2End) || is(texts::kTagH3End)) {
        current_.height = defaults_.height;
        current_.flags = defaults_.flags;
        NewLine();
    } else if (is(texts::kTagHandwriting)) {
        current_.face = texts::kArial.c_str();
    } else if (is(texts::kTagPrint)) {
        current_.face = texts::kTimesNewRoman.c_str();
    } else if (is(texts::kTagBodyEnd)) {
        NewLine();
        inBody_ = false;
    } else if (is(texts::kTagMiddle)) {
        if (x_ < width / 2) {
            x_ = width / 2;
        }
    } else if (is(texts::kTagLeftMiddle)) {
        if (x_ < width / 4) {
            x_ = width / 4;
        }
        separate_ = true;
    } else if (is(texts::kTagCenter)) {
        NewLine();
        centering_ = true;
    } else if (is(texts::kTagCenterEnd)) {
        EndCentering(width);
    } else {
        const std::pair<const GameText&, std::uint32_t> colors[] = {
            {texts::kTagRed, 0xff},        {texts::kTagGreen, 0xff00},    {texts::kTagBlue, 0xff0000},
            {texts::kTagYellow, 0x13a6e3}, {texts::kTagOrange, 0x1b53d4}, {texts::kTagWhite, 0xffffff},
            {texts::kTagBlack, 0},
        };
        for (const auto& [text, color] : colors) {
            if (is(text)) {
                current_.color = color;
                return true;
            }
        }
        const std::pair<const GameText&, std::int32_t> frameTimes[] = {
            {texts::kTagMax10Frames, 100}, {texts::kTagMax15Frames, 66}, {texts::kTagMax20Frames, 50},
            {texts::kTagMax30Frames, 33},  {texts::kTagMax40Frames, 25}, {texts::kTagMax60Frames, 16},
            {texts::kTagMax80Frames, 12},  {texts::kTagMaxFrames, 0},
        };
        for (const auto& [text, time] : frameTimes) {
            if (is(text)) {
                frameTime_ = time;
                return true;
            }
        }
        return false;
    }
    return true;
}

// <LEFT=n> (0x5a17a6..0x5a1858), from the n on: where lines begin, and the pen at least there.
void TextLayout::SetIndent(std::string_view number) {
    if (number.size() > kLongestNumber) {
        ThrowCreditsError(texts::kStringTooLong.c_str(), texts::kCreditsDiversesSource.c_str(), kLineLeftOverflow);
    }
    std::sscanf(std::string(number).c_str(), "%d", &indent_);
    if (x_ < indent_) {
        x_ = indent_;
        separate_ = true;
    }
}

// A piece of text at the pen (0x5a1863..0x5a18e9).
void TextLayout::AddText(std::string text, const Measure& measure) {
    TextPiece piece;
    piece.text = std::move(text);
    piece.style = current_;
    piece.x = x_;
    piece.y = y_;
    measure(piece);
    x_ += piece.width;
    lineHeight_ = std::max(lineHeight_, piece.height);
    lineAscent_ = std::max(lineAscent_, piece.ascent);
    Append(std::move(piece));
}

// Purpose: Interprets one token of the credits text: a word becomes a measured piece at the pen, a tag changes the style
// or the position. Nothing before <BODY> counts.
void TextLayout::AddToken(std::string_view token, std::int32_t width, const Measure& measure) {
    const std::string_view left = texts::kTagLeft.c_str();
    if (Is(token, texts::kTagBody)) {
        inBody_ = true;
    } else if (!inBody_) {
        // (nothing)
    } else if (token.front() == '\n') {
        AddText(" ", measure);
    } else if (ApplyTag(token, width)) {
        // (done)
    } else if (token.front() == '\r') {
        // (dropped)
    } else if (token.front() == '&') {
        AddText(std::string(1, DecodeEntity(token)), measure);
    } else if (token.starts_with(left)) {
        SetIndent(token.substr(left.size()));
    } else {
        AddText(std::string(token.substr(0, token.find('\0'))), measure);
    }
}

// Purpose: The credits' scrolling, from the start of the text.
Scroller::Scroller(std::unique_ptr<const TextLayout> layout, std::int32_t now)
    : layout_(std::move(layout)), next_(now + layout_->FrameTime()) {}

// Purpose: Lets the scroller tick when its time has come: once, missed ticks are skipped.
void Scroller::Update(std::int32_t now) {
    if (next_ > now) {
        return;
    }
    Tick();
    next_ = std::max(next_ + layout_->FrameTime(), now);
}

// Purpose: One step of the credits' scrolling: up by the speed until the whole text has passed, then back to the start.
void Scroller::Tick() {
    const std::vector<TextPiece>& pieces = layout_->Pieces();
    const std::int32_t bottom = pieces.empty() ? 0 : pieces.back().height + pieces.back().y;
    if (-offset_ > static_cast<double>(bottom)) {
        offset_ = 0.0;
    } else {
        offset_ += kSpeed;
    }
}

}  // namespace s3re::game::credits
