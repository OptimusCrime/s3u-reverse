// Drawing and measuring texts (system/drawing.h) into our pictures. The shapes of the
// letters come from the platform (platform/platform.h); lines, spaces and formats are
// done here, as Windows does them: platform/drawing_check.cpp compares the two.

#include "system/drawing.h"

#include "drawing_parts.h"
#include "system/fonts.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace s3re::portable::drawing {
namespace {

// `pairs`: with the font's spacing of letter pairs, which DrawTextInside uses and the other
// functions don't.
int WidthOf(const Font& font, std::string_view text, bool pairs = false) {
    int width = 0;
    for (std::size_t k = 0; k < text.size(); ++k) {
        const auto letter = static_cast<unsigned char>(text[k]);
        width += font.shapes->Shape(letter, false).advance;
        if (pairs && k + 1 < text.size()) {
            width += font.shapes->PairSpace(letter, static_cast<unsigned char>(text[k + 1]));
        }
    }
    return width;
}

// The same as DrawTextInside counts it.
int DrawnWidth(const Font& font, std::string_view text) {
    return WidthOf(font, text, true) + font.shapes->Metrics().overhang;
}

// One line at its top left corner; `limit`: nothing outside of it (DrawTextInside).
// `coversLetters`: the background also reaches under letters that stick out at an end (not
// where DrawTextInside looks for '&').
void DrawLine(Context* context, std::int32_t x, std::int32_t y, std::string_view text, const PixelRect* limit,
              int underlined = -1, bool pairs = false, bool coversLetters = true) {
    if (context->bitmap == nullptr) {
        return;
    }
    Font& font = *context->font;
    const platform::FontMetrics& metrics = font.shapes->Metrics();
    Context limited = *context;
    if (limit != nullptr) {
        limited.clip = {(std::max)(limited.clip.left, limit->left), (std::max)(limited.clip.top, limit->top),
                        (std::min)(limited.clip.right, limit->right), (std::min)(limited.clip.bottom, limit->bottom)};
    }
    const PixelRect bounds = Bounds(limited);
    const std::int32_t width = WidthOf(font, text, pairs);
    const bool smooth = font.smooth && context->bitmap->bits != 1;
    if (context->backMode == kPaperDrawn && !text.empty()) {
        std::int32_t left = x;
        std::int32_t right = x + width + metrics.overhang;
        std::int32_t pen = x;
        for (std::size_t k = 0; k < text.size(); ++k) {
            const auto letter = static_cast<unsigned char>(text[k]);
            const platform::Glyph& glyph = font.shapes->Shape(letter, smooth);
            if (coversLetters && glyph.width > 0) {
                left = (std::min)(left, pen + glyph.left);
                right = (std::max)(right, pen + glyph.left + glyph.width);
            }
            pen += glyph.advance;
            if (pairs && k + 1 < text.size()) {
                pen += font.shapes->PairSpace(letter, static_cast<unsigned char>(text[k + 1]));
            }
        }
        FillArea(&limited, {left, y, right, y + metrics.height}, context->back);
    }
    const auto line = [&](std::int32_t from, std::int32_t to) {
        FillArea(&limited, {from, y + metrics.underlineTop, to, y + metrics.underlineTop + metrics.underlineHeight},
                 context->text);
    };
    if (font.underline) {
        line(x, x + width);
    }
    for (std::size_t k = 0; k < text.size(); ++k) {
        const platform::Glyph& glyph = font.shapes->Shape(static_cast<unsigned char>(text[k]), smooth);
        const std::uint8_t* coverage = glyph.coverage.data();
        for (int row = 0; row < glyph.height; ++row) {
            for (int column = 0; column < glyph.width; ++column, ++coverage) {
                const std::int32_t px = x + glyph.left + column;
                const std::int32_t py = y + glyph.top + row;
                if (*coverage != 0 && px >= bounds.left && px < bounds.right && py >= bounds.top &&
                    py < bounds.bottom) {
                    Put(context->bitmap, px, py, context->text, *coverage);
                }
            }
        }
        if (static_cast<int>(k) == underlined) {
            FillArea(&limited, {x, y + metrics.ascent + 1, x + glyph.advance, y + metrics.ascent + 2}, context->text);
        }
        x += glyph.advance;
        if (pairs && k + 1 < text.size()) {
            x += font.shapes->PairSpace(static_cast<unsigned char>(text[k]), static_cast<unsigned char>(text[k + 1]));
        }
    }
}

struct Line {
    std::string text;
    int underlined = -1;  // the letter after a '&'
    bool broken = false;  // a line break ended it (not the width, not the end)
};

bool IsBreak(char c) { return c == '\r' || c == '\n'; }

enum class Across { kLeft, kCentre, kRight };

// DrawTextInside's lines: at line breaks, and with `width` >= 0 between words. Spaces stay with
// the line as far as they fit; the first that doesn't is dropped and ends the line (not
// with lines to the right); one more is dropped there when they aren't to the left. A word
// wider than a line stays whole. A line break at the end starts no line here.
std::vector<Line> LinesOf(const Font& font, std::string_view text, int width, bool single, bool prefixes,
                          Across across) {
    std::vector<Line> lines;
    const int overhang = font.shapes->Metrics().overhang;
    for (std::size_t at = 0; at < text.size();) {
        Line& line = lines.emplace_back();
        while (at < text.size()) {
            if (!single && IsBreak(text[at])) {
                // (After a word wider than the line the line break is a line of its own.)
                if (width >= 0 && !line.text.empty() && WidthOf(font, line.text, true) + overhang > width) {
                    break;
                }
                const bool pair = at + 1 < text.size() && IsBreak(text[at + 1]) && text[at + 1] != text[at];
                at += pair ? 2 : 1;
                line.broken = true;
                break;
            }
            // The next piece: one space, or a word.
            std::string piece;
            int underlined = -1;
            std::size_t end = at;
            while (end < text.size() && (single || !IsBreak(text[end]))) {
                if (text[end] == ' ' && end > at) {
                    break;
                }
                if (prefixes && text[end] == '&') {
                    if (++end >= text.size()) {
                        break;
                    }
                    if (text[end] != '&') {
                        underlined = static_cast<int>(piece.size());
                        continue;
                    }
                }
                piece += text[end++];
                if (piece == " ") {
                    break;
                }
            }
            if (width >= 0 && !line.text.empty() && WidthOf(font, line.text + piece, true) + overhang > width) {
                if (piece == " " && across != Across::kRight) {
                    at = end;
                }
                if (across != Across::kLeft && line.text.back() == ' ') {
                    line.text.pop_back();
                }
                break;
            }
            if (underlined >= 0) {
                line.underlined = static_cast<int>(line.text.size()) + underlined;
            }
            line.text += piece;
            at = end;
        }
    }
    return lines;
}

}  // namespace
}  // namespace s3re::portable::drawing

namespace s3re {

using namespace portable::drawing;

int DrawTextAt(void* dc, std::int32_t x, std::int32_t y, const char* text, std::int32_t length) {
    DrawLine(ContextOf(dc), x, y, {text, static_cast<std::size_t>(length)}, nullptr);
    return 1;
}

std::int32_t DrawTextInside(void* dc, const char* text, std::int32_t length, void* area, std::uint32_t format) {
    constexpr std::uint32_t kCenter = 1, kRight = 2, kVCenter = 4, kBottom = 8, kWordBreak = 0x10, kSingleLine = 0x20,
                            kNoClip = 0x100, kExternalLeading = 0x200, kCalcRect = 0x400, kNoPrefix = 0x800;
    auto* const rect = static_cast<PixelRect*>(area);
    Context* const context = ContextOf(dc);
    const std::string_view whole(text, length < 0 ? std::strlen(text) : static_cast<std::size_t>(length));
    if (whole.empty()) {
        return 0;
    }
    const bool single = (format & kSingleLine) != 0;
    const bool calculates = (format & kCalcRect) != 0;
    const Across across = (format & kCenter) != 0  ? Across::kCentre
                          : (format & kRight) != 0 ? Across::kRight
                                                   : Across::kLeft;
    const auto linesWithin = [&](std::int32_t width) {
        return LinesOf(*context->font, whole, width, single, (format & kNoPrefix) == 0, across);
    };
    const std::int32_t room = rect->right - rect->left;
    const bool breaksWords = (format & kWordBreak) != 0 && !single;
    std::vector<Line> lines = linesWithin(breaksWords ? room : -1);
    if (calculates && breaksWords) {
        // A word wider than the rectangle widens it for all lines, also those before it.
        std::int32_t needed = room;
        for (const Line& line : lines) {
            needed = (std::max)(needed, DrawnWidth(*context->font, line.text));
        }
        if (needed > room) {
            lines = linesWithin(needed);
        }
    }
    const platform::FontMetrics& metrics = context->font->shapes->Metrics();
    const std::int32_t lineHeight = metrics.height + ((format & kExternalLeading) != 0 ? metrics.externalLeading : 0);
    std::int32_t y = rect->top;
    if (single && (format & kBottom) != 0) {
        y = rect->bottom - lineHeight;
    } else if (single && (format & kVCenter) != 0) {
        y = rect->top + (rect->bottom - rect->top - lineHeight) / 2;
    }
    std::int32_t widest = 0;
    std::size_t done = 0;
    while (done < lines.size()) {
        const Line& line = lines[done];
        const std::int32_t width = DrawnWidth(*context->font, line.text);
        widest = (std::max)(widest, width);
        if (!calculates) {
            std::int32_t x = rect->left;
            if ((format & kCenter) != 0) {
                x = rect->left + ((rect->right - rect->left - width) >> 1);
            } else if ((format & kRight) != 0) {
                x = rect->right - width;
            }
            DrawLine(context, x, y, line.text, (format & kNoClip) != 0 ? nullptr : rect, line.underlined, true,
                     (format & kNoPrefix) != 0);
        }
        y += lineHeight;
        ++done;
        if (!calculates && (format & kNoClip) == 0 && y > rect->bottom) {
            break;
        }
    }
    // A line break at the end of the text counts as one more line, even when the rectangle
    // ended the drawing long before it.
    if (!single && IsBreak(whole.back())) {
        y += lineHeight;
    }
    if (calculates) {
        rect->right = rect->left + widest;
        rect->bottom = y;
    }
    return (std::max)(static_cast<int>(y - rect->top), 1);
}

int MeasureText(void* dc, const char* text, std::int32_t length, void* size) {
    const Font& font = *ContextOf(dc)->font;
    *static_cast<PixelSize*>(size) = {WidthOf(font, {text, static_cast<std::size_t>(length)}),
                                      font.shapes->Metrics().height};
    return 1;
}

int MeasureTextThatFits(void* dc, const char* text, std::int32_t length, std::int32_t width, std::int32_t* fits,
                        std::int32_t* widths, void* size) {
    const Font& font = *ContextOf(dc)->font;
    int so = 0;
    int fitting = 0;
    for (int k = 0; k < length; ++k) {
        so += font.shapes->Shape(static_cast<unsigned char>(text[k]), false).advance;
        if (so <= width && fitting == k) {
            ++fitting;
        }
        if (widths != nullptr) {
            widths[k] = so;
        }
    }
    if (fits != nullptr) {
        *fits = fitting;
    }
    *static_cast<PixelSize*>(size) = {so, font.shapes->Metrics().height};
    return 1;
}

int MeasureFont(void* dc, void* metrics) {
    const platform::FontMetrics& font = ContextOf(dc)->font->shapes->Metrics();
    FontMetrics measured{};
    measured.height = font.height;
    measured.ascent = font.ascent;
    measured.descent = font.descent;
    measured.external_leading = font.externalLeading;
    measured.average_width = font.averageWidth;
    measured.maximum_width = font.widestWidth;
    measured.overhang = font.overhang;
    *static_cast<FontMetrics*>(metrics) = measured;
    return 1;
}

}  // namespace s3re
