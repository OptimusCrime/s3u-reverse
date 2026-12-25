// Drawing texts (GDI) into our bitmaps (docs/portable_plan.md, step 3): device contexts,
// fonts, DrawTextA with its line breaks. The shapes of the letters come from the platform
// (platform/platform.h); everything else is done here, as Windows does it:
// platform/drawing_check.cpp compares the two.

#include "objects.h"

#include "platform/platform.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace s3re::portable {
namespace {

constexpr UINT kObjectPen = 1;  // GetCurrentObject's OBJ_PEN
constexpr UINT kObjectFont = 6;
constexpr UINT kObjectBitmap = 7;
constexpr int kTransparent = 1;
constexpr int kOpaque = 2;
constexpr int kNullBrush = 5;  // GetStockObject
constexpr int kDefaultGuiFont = 17;
constexpr DWORD kNonAntialiased = 3;  // LOGFONT::lfQuality
constexpr COLORREF kWhite = 0xffffff;  // raw-ok: a colour
constexpr LONG kFarAway = 0x3fffffff;  // raw-ok: a coordinate no bitmap has

struct Drawable {
    virtual ~Drawable() = default;
    bool stock = false;
};
struct Bitmap : Drawable {
    int width = 0;
    int height = 0;
    int bits = 0;  // 1 or 16
    std::size_t pitch = 0;
    std::vector<std::uint8_t> bytes;
};
struct Font : Drawable {
    std::unique_ptr<platform::Font> shapes;
    bool smooth = true;
    bool underline = false;
};
struct Pen : Drawable {
    COLORREF colour = 0;
};
struct Region : Drawable {
    RECT rect{};
};
struct Brush : Drawable {};

struct Context {
    Bitmap* bitmap = nullptr;
    Font* font = nullptr;
    Pen* pen = nullptr;
    COLORREF text = 0;
    COLORREF back = kWhite;
    int backMode = kOpaque;
    RECT clip{-kFarAway, -kFarAway, kFarAway, kFarAway};
    POINT position{};
};

Font* DefaultFont() {
    static Font* const font = [] {
        auto* const made = new Font;
        made->stock = true;
        platform::FontWish wish;
        wish.systemDefault = true;
        made->shapes.reset(platform::OpenFont(wish));
        return made;
    }();
    return font;
}

Context* ContextOf(HDC dc) { return reinterpret_cast<Context*>(dc); }

RECT Bounds(const Context& context) {
    if (context.bitmap == nullptr) {
        return {0, 0, 0, 0};
    }
    return {(std::max)(context.clip.left, LONG{0}), (std::max)(context.clip.top, LONG{0}),
            (std::min)(context.clip.right, LONG{context.bitmap->width}),
            (std::min)(context.clip.bottom, LONG{context.bitmap->height})};
}

struct Channels {
    int red;
    int green;
    int blue;
};
Channels ChannelsOf(COLORREF colour) {
    return {static_cast<int>(colour & 0xff), static_cast<int>(colour >> 8 & 0xff), static_cast<int>(colour >> 16 & 0xff)};
}

// Puts `coverage` of 255 parts of a colour on a pixel inside the bounds.
void Put(Bitmap* bitmap, LONG x, LONG y, COLORREF colour, int coverage) {
    std::uint8_t* const row = bitmap->bytes.data() + static_cast<std::size_t>(y) * bitmap->pitch;
    const Channels wanted = ChannelsOf(colour);
    if (bitmap->bits == 1) {
        const auto bit = static_cast<std::uint8_t>(0x80 >> (x & 7));
        if (coverage >= 128) {
            const bool light = wanted.red * 3 + wanted.green * 6 + wanted.blue > 1275;
            row[x >> 3] = static_cast<std::uint8_t>(light ? row[x >> 3] | bit : row[x >> 3] & ~bit);
        }
        return;
    }
    std::uint16_t pixel;
    std::memcpy(&pixel, row + x * 2, sizeof(pixel));
    Channels now{wanted.red >> 3, wanted.green >> 2, wanted.blue >> 3};
    if (coverage < 255) {
        const auto mix = [&](int from, int to) { return from + ((to - from) * coverage + (to >= from ? 127 : -127)) / 255; };
        now = {mix(pixel >> 11, now.red), mix(pixel >> 5 & 0x3f, now.green), mix(pixel & 0x1f, now.blue)};
    }
    pixel = static_cast<std::uint16_t>(now.red << 11 | now.green << 5 | now.blue);
    std::memcpy(row + x * 2, &pixel, sizeof(pixel));
}

void FillArea(Context* context, RECT area, COLORREF colour) {
    const RECT bounds = Bounds(*context);
    area = {(std::max)(area.left, bounds.left), (std::max)(area.top, bounds.top), (std::min)(area.right, bounds.right),
            (std::min)(area.bottom, bounds.bottom)};
    for (LONG y = area.top; y < area.bottom; ++y) {
        for (LONG x = area.left; x < area.right; ++x) {
            Put(context->bitmap, x, y, colour, 255);
        }
    }
}

// `pairs`: with the font's spacing of letter pairs, which DrawTextA uses and the other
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

// The same as DrawTextA counts it.
int DrawnWidth(const Font& font, std::string_view text) {
    return WidthOf(font, text, true) + font.shapes->Metrics().overhang;
}

// One line at its top left corner; `limit`: nothing outside of it (DrawTextA).
void DrawLine(Context* context, LONG x, LONG y, std::string_view text, const RECT* limit, int underlined = -1,
              bool pairs = false) {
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
    const RECT bounds = Bounds(limited);
    const LONG width = WidthOf(font, text, pairs);
    if (context->backMode == kOpaque && !text.empty()) {
        FillArea(&limited, {x, y, x + width + metrics.overhang, y + metrics.height}, context->back);
    }
    const bool smooth = font.smooth && context->bitmap->bits != 1;
    const auto line = [&](LONG from, LONG to) {
        FillArea(&limited, {from, y + metrics.underlineTop, to, y + metrics.underlineTop + metrics.underlineHeight}, context->text);
    };
    if (font.underline) {
        line(x, x + width);
    }
    for (std::size_t k = 0; k < text.size(); ++k) {
        const platform::Glyph& glyph = font.shapes->Shape(static_cast<unsigned char>(text[k]), smooth);
        const std::uint8_t* coverage = glyph.coverage.data();
        for (int row = 0; row < glyph.height; ++row) {
            for (int column = 0; column < glyph.width; ++column, ++coverage) {
                const LONG px = x + glyph.left + column;
                const LONG py = y + glyph.top + row;
                if (*coverage != 0 && px >= bounds.left && px < bounds.right && py >= bounds.top && py < bounds.bottom) {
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
    int underlined = -1;       // the letter after a '&'
    bool broken = false;       // a line break ended it (not the width, not the end)
};

bool IsBreak(char c) { return c == '\r' || c == '\n'; }

enum class Across { kLeft, kCentre, kRight };

// DrawTextA's lines: at line breaks, and with `width` >= 0 between words. Spaces stay with
// the line as far as they fit; the first that doesn't is dropped and ends the line (not
// with lines to the right); one more is dropped there when they aren't to the left. A word
// wider than a line stays whole; `widens` (measuring): the next lines are as wide as it. A line break at the end starts no line here.
std::vector<Line> LinesOf(const Font& font, std::string_view text, int width, bool single, bool prefixes, Across across,
                          bool widens) {
    std::vector<Line> lines;
    const int overhang = font.shapes->Metrics().overhang;
    for (std::size_t at = 0; at < text.size();) {
        Line& line = lines.emplace_back();
        while (at < text.size()) {
            if (!single && IsBreak(text[at])) {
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
            if (widens && width >= 0) {
                width = (std::max)(width, WidthOf(font, line.text, true) + overhang);
            }
        }
    }
    return lines;
}

HFONT MakeFont(const LOGFONTA& wanted) {
    platform::FontWish wish;
    wish.face = Utf8Of(wanted.lfFaceName);
    wish.height = wanted.lfHeight;
    wish.bold = wanted.lfWeight > 550;
    wish.italic = wanted.lfItalic != 0;
    auto* const font = new Font;
    font->shapes.reset(platform::OpenFont(wish));
    font->smooth = wanted.lfQuality != kNonAntialiased;
    font->underline = wanted.lfUnderline != 0;
    return reinterpret_cast<HFONT>(static_cast<Drawable*>(font));
}

}  // namespace
}  // namespace s3re::portable

using namespace s3re::portable;

// ---------------------------------------------------------------------------
// Device contexts and what is selected into them
// ---------------------------------------------------------------------------

HDC CreateCompatibleDC(HDC) {
    auto* const context = new Context;
    context->font = DefaultFont();
    return reinterpret_cast<HDC>(context);
}
BOOL DeleteDC(HDC dc) {
    delete ContextOf(dc);
    return TRUE;
}
// (The window's and the screen's: only to ask or to make bitmaps with.)
HDC GetDC(HWND) { return CreateCompatibleDC(nullptr); }
int ReleaseDC(HWND, HDC dc) { return DeleteDC(dc); }
BOOL GdiFlush() { return TRUE; }

int GetDeviceCaps(HDC, int index) {
    constexpr int kPixelsAnInch = 90;  // LOGPIXELSY; 88 is LOGPIXELSX
    return index == kPixelsAnInch || index == 88 ? 96 : 0;
}

HBITMAP CreateDIBSection(HDC, const void* info, UINT, void** bits, HANDLE, DWORD) {
    std::int32_t header[4];  // the size, width, height, then planes and bits a pixel
    std::memcpy(header, info, sizeof(header));
    auto* const bitmap = new Bitmap;
    bitmap->width = header[1];
    bitmap->height = header[2] < 0 ? -header[2] : header[2];  // (the game's are all from the top down)
    bitmap->bits = header[3] >> 16;
    bitmap->pitch = static_cast<std::size_t>((bitmap->width * bitmap->bits + 31) / 32 * 4);
    bitmap->bytes.resize(bitmap->pitch * static_cast<std::size_t>(bitmap->height));
    *bits = bitmap->bytes.data();
    return reinterpret_cast<HBITMAP>(static_cast<Drawable*>(bitmap));
}

HFONT CreateFontIndirectA(const LOGFONTA* font) { return MakeFont(*font); }

HFONT CreateFontA(int height, int width, int, int, int weight, DWORD italic, DWORD underline, DWORD strikeOut,
                  DWORD charSet, DWORD, DWORD, DWORD quality, DWORD pitchAndFamily, LPCSTR face) {
    LOGFONTA font{};
    font.lfHeight = height;
    font.lfWidth = width;
    font.lfWeight = weight;
    font.lfItalic = italic != 0 ? 1 : 0;
    font.lfUnderline = underline != 0 ? 1 : 0;
    font.lfStrikeOut = strikeOut != 0 ? 1 : 0;
    font.lfCharSet = static_cast<BYTE>(charSet);
    font.lfQuality = static_cast<BYTE>(quality);
    font.lfPitchAndFamily = static_cast<BYTE>(pitchAndFamily);
    std::strncpy(font.lfFaceName, face, sizeof(font.lfFaceName) - 1);
    return MakeFont(font);
}

HGDIOBJ CreatePen(int, int, COLORREF colour) {
    auto* const pen = new Pen;
    pen->colour = colour;
    return static_cast<Drawable*>(pen);
}

HRGN CreateRectRgn(int left, int top, int right, int bottom) {
    auto* const region = new Region;
    region->rect = {(std::min)(left, right), (std::min)(top, bottom), (std::max)(left, right), (std::max)(top, bottom)};
    return reinterpret_cast<HRGN>(static_cast<Drawable*>(region));
}

HGDIOBJ GetStockObject(int object) {
    if (object == kDefaultGuiFont) {
        return static_cast<Drawable*>(DefaultFont());
    }
    static Brush* const brush = [] {
        auto* const made = new Brush;
        made->stock = true;
        return made;
    }();
    return static_cast<Drawable*>(brush);
}

BOOL DeleteObject(HGDIOBJ object) {
    auto* const drawable = static_cast<Drawable*>(object);
    if (drawable == nullptr) {
        return FALSE;
    }
    if (!drawable->stock) {
        delete drawable;
    }
    return TRUE;
}

HGDIOBJ SelectObject(HDC dc, HGDIOBJ object) {
    Context* const context = ContextOf(dc);
    auto* const drawable = static_cast<Drawable*>(object);
    // (Nothing selected yet: any object that isn't null, which would be an error.)
    const auto exchange = [](auto*& slot, auto* chosen) -> HGDIOBJ {
        Drawable* const before = slot != nullptr ? static_cast<Drawable*>(slot)
                                                 : static_cast<Drawable*>(GetStockObject(kNullBrush));
        slot = chosen;
        return before;
    };
    if (auto* const bitmap = dynamic_cast<Bitmap*>(drawable)) {
        return exchange(context->bitmap, bitmap);
    }
    if (auto* const font = dynamic_cast<Font*>(drawable)) {
        return exchange(context->font, font);
    }
    if (auto* const pen = dynamic_cast<Pen*>(drawable)) {
        return exchange(context->pen, pen);
    }
    if (dynamic_cast<Brush*>(drawable) != nullptr) {
        context->bitmap = nullptr;  // (what SelectObject gave for "no bitmap" goes back)
        return object;
    }
    return nullptr;
}

HGDIOBJ GetCurrentObject(HDC dc, UINT type) {
    const Context* const context = ContextOf(dc);
    switch (type) {
        case kObjectPen: return static_cast<Drawable*>(context->pen);
        case kObjectFont: return static_cast<Drawable*>(context->font);
        case kObjectBitmap: return static_cast<Drawable*>(context->bitmap);
        default: return nullptr;
    }
}

int SelectClipRgn(HDC dc, HRGN region) {
    constexpr int kNoArea = 1, kOneRectangle = 2;
    Context* const context = ContextOf(dc);
    if (region == nullptr) {
        context->clip = Context{}.clip;
        return kOneRectangle;
    }
    context->clip = static_cast<Region*>(reinterpret_cast<Drawable*>(region))->rect;
    return IsRectEmpty(&context->clip) != FALSE ? kNoArea : kOneRectangle;
}

COLORREF SetTextColor(HDC dc, COLORREF colour) { return std::exchange(ContextOf(dc)->text, colour); }
COLORREF SetBkColor(HDC dc, COLORREF colour) { return std::exchange(ContextOf(dc)->back, colour); }
int SetBkMode(HDC dc, int mode) { return std::exchange(ContextOf(dc)->backMode, mode); }

// ---------------------------------------------------------------------------
// Lines and texts
// ---------------------------------------------------------------------------

BOOL MoveToEx(HDC dc, int x, int y, POINT* previous) {
    Context* const context = ContextOf(dc);
    if (previous != nullptr) {
        *previous = context->position;
    }
    context->position = {x, y};
    return TRUE;
}

// The end point stays out, as in Windows.
BOOL LineTo(HDC dc, int x, int y) {
    Context* const context = ContextOf(dc);
    const POINT from = context->position;
    context->position = {x, y};
    if (context->bitmap == nullptr) {
        return TRUE;
    }
    const RECT bounds = Bounds(*context);
    const LONG dx = x - from.x;
    const LONG dy = y - from.y;
    const LONG steps = (std::max)(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy);
    for (LONG k = 0; k < steps; ++k) {
        const LONG px = from.x + dx * k / steps;
        const LONG py = from.y + dy * k / steps;
        if (px >= bounds.left && px < bounds.right && py >= bounds.top && py < bounds.bottom) {
            Put(context->bitmap, px, py, context->pen != nullptr ? context->pen->colour : 0, 255);
        }
    }
    return TRUE;
}

BOOL TextOutA(HDC dc, int x, int y, LPCSTR text, int length) {
    DrawLine(ContextOf(dc), x, y, {text, static_cast<std::size_t>(length)}, nullptr);
    return TRUE;
}

int DrawTextA(HDC dc, LPCSTR text, int length, RECT* rect, UINT format) {
    constexpr UINT kCenter = 1, kRight = 2, kVCenter = 4, kBottom = 8, kWordBreak = 0x10, kSingleLine = 0x20,
                   kNoClip = 0x100, kExternalLeading = 0x200, kCalcRect = 0x400, kNoPrefix = 0x800;
    Context* const context = ContextOf(dc);
    const std::string_view whole(text, length < 0 ? std::strlen(text) : static_cast<std::size_t>(length));
    if (whole.empty()) {
        return 0;
    }
    const bool single = (format & kSingleLine) != 0;
    const bool calculates = (format & kCalcRect) != 0;
    const std::vector<Line> lines =
        LinesOf(*context->font, whole, (format & kWordBreak) != 0 && !single ? rect->right - rect->left : -1, single,
                (format & kNoPrefix) == 0, (format & kCenter) != 0  ? Across::kCentre
                                              : (format & kRight) != 0 ? Across::kRight
                                                                       : Across::kLeft,
                calculates);
    const s3re::platform::FontMetrics& metrics = context->font->shapes->Metrics();
    const LONG lineHeight = metrics.height + ((format & kExternalLeading) != 0 ? metrics.externalLeading : 0);
    LONG y = rect->top;
    if (single && (format & kBottom) != 0) {
        y = rect->bottom - lineHeight;
    } else if (single && (format & kVCenter) != 0) {
        y = rect->top + (rect->bottom - rect->top - lineHeight) / 2;
    }
    LONG widest = 0;
    std::size_t done = 0;
    while (done < lines.size()) {
        const Line& line = lines[done];
        const LONG width = DrawnWidth(*context->font, line.text);
        widest = (std::max)(widest, width);
        if (!calculates) {
            LONG x = rect->left;
            if ((format & kCenter) != 0) {
                x = rect->left + ((rect->right - rect->left - width) >> 1);
            } else if ((format & kRight) != 0) {
                x = rect->right - width;
            }
            DrawLine(context, x, y, line.text, (format & kNoClip) != 0 ? nullptr : rect, line.underlined, true);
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

BOOL GetTextExtentPoint32A(HDC dc, LPCSTR text, int length, SIZE* size) {
    const Font& font = *ContextOf(dc)->font;
    *size = {WidthOf(font, {text, static_cast<std::size_t>(length)}), font.shapes->Metrics().height};
    return TRUE;
}

BOOL GetTextExtentExPointA(HDC dc, LPCSTR text, int length, int width, int* fits, int* widths, SIZE* size) {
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
    *size = {so, font.shapes->Metrics().height};
    return TRUE;
}

BOOL GetTextMetricsA(HDC dc, TEXTMETRICA* metrics) {
    const s3re::platform::FontMetrics& font = ContextOf(dc)->font->shapes->Metrics();
    *metrics = {};
    metrics->tmHeight = font.height;
    metrics->tmAscent = font.ascent;
    metrics->tmDescent = font.descent;
    metrics->tmExternalLeading = font.externalLeading;
    metrics->tmAveCharWidth = font.averageWidth;
    metrics->tmMaxCharWidth = font.widestWidth;
    metrics->tmOverhang = font.overhang;
    return TRUE;
}
