#pragma once
// The credits screen's text (Blue Byte's Credits\cpp_exo_text*.cpp, cmy_scanning.cpp). It is an HTML-like file in
// DATA.DAT's folder ("data.dat"): tags (<BODY>, <BR>, <H1>, <RED>, <CENTER>, <LEFT=n>, ...), entities (&uuml; ...) and
// words. The scanner cuts it into blank runs and tokens, the layout turns them into text pieces ("TextStueck") with
// positions and fonts, and the scroller moves them up the screen.

#include "system/drawing.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace s3re::game::framework {
struct CSurface;
}

namespace s3re::game::credits {

// What the credits code throws (cmy::exceptions::Exception, a class without members).
struct CreditsError {};

// Tells the debugger of the error and throws it. (credits_view.cpp; 0x59e7d0)
[[noreturn]] void ThrowCreditsError(const char* message, const char* file, std::uint32_t line);

// TextStyle::flags
inline constexpr std::uint32_t kBold = 1;
inline constexpr std::uint32_t kItalic = 2;
inline constexpr std::uint32_t kUnderline = 4;

struct TextStyle {
    TextStyle();  // 0x5a0960: Times New Roman, 12 high, red

    bool SameFont(const TextStyle& other) const;  // face, flags and height

    const char* face;
    std::uint32_t flags = 0;
    std::int32_t height = 12;
    std::uint32_t color = 0xff;  // a COLORREF
};

// The fonts of the credits' styles; each is created when it is first needed.
class FontCache {
public:
    FontCache() = default;
    ~FontCache();
    FontCache(const FontCache&) = delete;
    FontCache& operator=(const FontCache&) = delete;

    void* FontOf(const TextStyle& style);

private:
    struct Entry {
        TextStyle style;
        void* font;
    };
    std::vector<Entry> entries_;
};

// One piece of text with its position, size and style ("TextStueck").
struct TextPiece {
    std::string text;
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::int32_t ascent = 0;  // of the font above the baseline
    TextStyle style;
    void* font = nullptr;

    // Finds the font and the text's size in it. (credits_fonts.cpp)
    void Measure(void* dc);
    // Draws it `scrolled` lower; `current`: the font the drawing surface has. (credits_fonts.cpp)
    void Draw(void* dc, std::int32_t scrolled, void** current) const;
};

// Lays the text out: a pen, the style of the next piece, and the pieces so far.
class TextLayout {
public:
    // Fills in a piece's width, height and ascent.
    using Measure = std::function<void(TextPiece& piece)>;

    TextLayout();

    // The next blank run or token of the file; `width`: of the screen.
    void AddToken(std::string_view token, std::int32_t width, const Measure& measure);

    const std::vector<TextPiece>& Pieces() const { return pieces_; }
    std::int32_t FrameTime() const { return frameTime_; }  // milliseconds, <MAX-n-FRAMES>

private:
    bool ApplyTag(std::string_view tag, std::int32_t width);
    void SetIndent(std::string_view number);
    void AddText(std::string text, const Measure& measure);
    void Append(TextPiece piece);
    void NewLine();
    void AlignBaseline();
    void EndCentering(std::int32_t width);

    std::vector<TextPiece> pieces_;
    std::size_t lineStart_ = 0;  // the current line's first piece
    std::int32_t x_ = 0;         // the pen
    std::int32_t y_;
    std::int32_t lineHeight_ = 0;  // the highest piece of the line
    std::int32_t lineAscent_ = 0;  // the largest ascent of the line
    TextStyle current_;            // of the next piece
    TextStyle defaults_;           // at the start
    bool inBody_ = false;
    std::int32_t frameTime_;
    std::int32_t indent_ = 0;  // <LEFT=n>: x of a new line
    bool centering_ = false;   // inside <CENTER>
    bool separate_ = false;    // the next piece isn't joined to the last one
};

// Cuts the file into blank runs and tokens (cmy_scanning.cpp).
class Scanner {
public:
    explicit Scanner(std::string_view text) : rest_(text) {}

    // The next blank run (without line breaks) and the token after it: a line break, "&...;", "<...>" or a word. False
    // when that reaches the end of the text, unless the token is a line break.
    bool Next();

    std::string_view Blank() const { return blank_; }
    std::string_view Token() const { return token_; }

private:
    std::string_view rest_;
    std::string_view blank_;
    std::string_view token_;
};

char DecodeEntity(std::string_view entity);

// Moves the text up by a pixel per tick, and starts again when all of it has passed (cpp::exo::text::_t_Scroller with
// its cmy::impuls::Timer).
class Scroller {
public:
    Scroller(std::unique_ptr<const TextLayout> layout, std::int32_t now);

    void Update(std::int32_t now);
    void Draw(void* dc, std::int32_t width, std::int32_t height) const;  // credits_fonts.cpp
    double Offset() const { return offset_; }                            // (negative: up)

private:
    void Tick();

    std::unique_ptr<const TextLayout> layout_;
    double offset_ = 0.0;
    std::int32_t next_;  // the time of the next tick
};

// The credits dialog's view: the text on the dialog's surface.
class CreditsView {
public:
    // Reads the text, lays it out and starts the scrolling. (0x5a3fc0)
    void Init(framework::CSurface* surface);
    // Scrolls by the time that has passed and draws. (0x5a4160)
    void Draw();

private:
    framework::CSurface* surface_ = nullptr;
    std::unique_ptr<Scroller> scroller_;
    std::int32_t width_ = 0;  // the surface's
    std::int32_t height_ = 0;
};

}  // namespace s3re::game::credits
