// The credits text's fonts and drawing (Blue Byte's Credits\cpp_exo_text__diverses.h); classes in ui/credits_text.h.

#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "registration.h"
#include "system/drawing.h"

#include <cstdint>

namespace s3re::game::credits {

namespace {

// The source lines of the original's reports.
constexpr std::uint32_t kLineNoFont = 0x133;
constexpr std::uint32_t kLineTextExtent = 0x16f;
constexpr std::uint32_t kLineTextMetrics = 0x170;

constexpr std::int32_t kWeightNormal = 400;  // FW_NORMAL
constexpr std::int32_t kWeightBold = 700;    // FW_BOLD
constexpr std::uint32_t kNonAntialiasedQuality = 3;
constexpr std::uint32_t kVariablePitch = 2;
constexpr std::int32_t kTransparent = 1;  // SetBkMode
constexpr std::int32_t kObjFont = 6;      // GetCurrentObject

struct Size {
    std::int32_t cx, cy;
};
struct TextMetrics {  // TEXTMETRICA (only the start is read)
    std::int32_t height;
    std::int32_t ascent;  // +0x04
    std::uint8_t rest[0x38 - 8];
};
static_assert(sizeof(TextMetrics) == 0x38);

FontCache g_fonts;

[[noreturn]] void Throw(const GameText& message, std::uint32_t line) {
    ThrowCreditsError(message.c_str(), texts::kCreditsTextSource.c_str(), line);
}

std::int32_t Length(const std::string& text) { return static_cast<std::int32_t>(text.size()); }

}  // namespace

S3RE_METHOD(0x005a1a60, FontCache::~FontCache);
S3RE_METHOD(0x005a1df0, FontCache::FontOf);
S3RE_METHOD(0x005a1cc0, TextPiece::Measure);
S3RE_METHOD(0x005a1930, TextPiece::Draw);
S3RE_METHOD(0x005a1bf0, Scroller::Draw);

FontCache::~FontCache() {
    for (const Entry& entry : entries_) {
        DropDrawingObject(entry.font);
    }
}

// Purpose: The font of a credits text style (bold, italic, underline from its flags).
void* FontCache::FontOf(const TextStyle& style) {
    for (const Entry& entry : entries_) {
        if (entry.style.SameFont(style)) {
            return entry.font;
        }
    }
    void* const font =
        NewFont(style.height, 0, 0, 0, (style.flags & kBold) != 0 ? kWeightBold : kWeightNormal, style.flags & kItalic,
                style.flags & kUnderline, 0, 0, 0, 0, kNonAntialiasedQuality, kVariablePitch, style.face);
    if (font == nullptr) {
        Throw(texts::kNoFont, kLineNoFont);
    }
    entries_.push_back({style, font});
    return font;
}

// Purpose: Measures a piece of the credits text in its font (width, height, ascent).
void TextPiece::Measure(void* dc) {
    font = g_fonts.FontOf(style);
    UseForDrawing(dc, font);
    Size size;
    if (MeasureText(dc, text.c_str(), Length(text), &size) == 0) {
        Throw(texts::kWindowsRefuses, kLineTextExtent);
    }
    TextMetrics metrics;
    if (MeasureFont(dc, &metrics) == 0) {
        Throw(texts::kWindowsRefuses, kLineTextMetrics);
    }
    width = size.cx;
    height = size.cy;
    ascent = metrics.ascent;
}

// Purpose: Draws a piece of the credits text (font, colour, transparent).
void TextPiece::Draw(void* dc, std::int32_t scrolled, void** current) const {
    if (font != *current) {
        UseForDrawing(dc, font);
        *current = font;
    }
    SetPaperMode(dc, kTransparent);
    SetTextColour(dc, style.color);
    DrawTextAt(dc, x, y + scrolled, text.c_str(), Length(text));
}

// Purpose: Draws the credits text at its scroll position (only the pieces that can be seen).
void Scroller::Draw(void* dc, std::int32_t width, std::int32_t height) const {
    void* const previous = UsedForDrawing(dc, kObjFont);
    void* current = previous;
    const auto scrolled = static_cast<std::int32_t>(offset_);
    for (const TextPiece& piece : layout_->Pieces()) {
        const std::int32_t top = piece.y + scrolled;
        if (piece.x < width - 1 && 0 < piece.width + piece.x - 1 && top < height - 1 && 0 < piece.height + top - 1) {
            piece.Draw(dc, scrolled, &current);
        }
    }
    if (previous != nullptr) {
        UseForDrawing(dc, previous);
    }
}

}  // namespace s3re::game::credits
