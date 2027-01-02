// The drawer's panel texts: each is rendered into the 1-bit text surface (text_surface.cpp) and copied onto the screen
// as rows of glyphs. Positions are in cells of g_uiCellSize pixels from the drawing origin; the panel is 40 cells wide.
// A game text is used as the format of its value.

#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/direct_draw.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/text_surface.h"
#include "game/sound/sound_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr int kHeaderIconSet = 0x40009;    // raw-ok: animation ids (group 4)
constexpr int kHeaderIconUnset = 0x4000a;  // raw-ok
constexpr int kLineColourIcons = 0x40000;  // raw-ok
constexpr int kIconPalettes = 0x10000;     // raw-ok: palette id 0x10000 + kind
constexpr int kIconSpriteFd = 0x10088;     // raw-ok: animation ids (group 1)
constexpr int kIconSpriteFe = 0x10089;     // raw-ok
constexpr int kIconSpriteFc = 0x1008b;     // raw-ok
constexpr int kColourIconKinds = 20;
constexpr int kKindFd = 0xfd;
constexpr int kKindFe = 0xfe;
constexpr int kKindFc = 0xfc;
constexpr int kFullBrightness = 0xff;
constexpr int kAnyPalette = 0xff;
constexpr int kWholeSprite = 0x10000;  // 16.16 fraction: all of it
constexpr int kOneLine = 0x40;         // DrawText flags: single line
constexpr int kMessageLineCells = 6;   // a message line is 6 cells high

constexpr int kSoundSetSansSerif = 4;  // the sound set that gets MS Sans Serif (probably Asian)
constexpr int kSmallFont = 99;         // the font id of "Small Fonts"
constexpr int kSmallFontHeight = 8;    // pixels

constexpr int kPanelCells = 40;  // panel width in cells
constexpr int kHalfPanelCells = 20;
constexpr int kLineCells = 5;  // one text line
constexpr int kFont0 = 0;
constexpr int kFont1 = 1;
constexpr int kCentered = 9;                   // DrawText flags: centred both ways
constexpr int kLeftVCentered = 8;              // vertically centred, left aligned
constexpr int kPlain = 0;                      // left, top, word break
constexpr std::uint32_t kCaptionFlags = 0x4a;  // single line, vertically centred (and bit 1, unused)
constexpr std::size_t kHundredthsBuffer = 12;
constexpr float kHundredth = 0.01f;  // 0x658ad8

// The surface's pitch and locked bits.
struct LockedSurface {
    int pitch;
    std::uint8_t* bits;
};

LockedSurface LockTextSurface(CDrawer* drawer) {
    LockedSurface locked;
    locked.pitch = drawer->text_surface->GetPitch();
    locked.bits = drawer->text_surface->Lock();
    return locked;
}

void GlyphRow(CDrawer* drawer, int column, int row, std::uint32_t bits) { drawer->DrawGlyphRow(column, row, bits); }

// The panel rect at +0x5f684.
TextRect& PanelRect(CDrawer* drawer) { return drawer->panel_text; }

void SetPanelRect(CDrawer* drawer, int left, int top, int right, int bottom) {
    drawer->panel_text.top = static_cast<int>(top);
    drawer->panel_text.bottom = static_cast<int>(bottom);
    drawer->panel_text.left = static_cast<int>(left);
    drawer->panel_text.right = static_cast<int>(right);
}

void ClearPanelRect(CDrawer* drawer) {
    const auto left = static_cast<int>(drawer->panel_text.left);
    const auto top = static_cast<int>(drawer->panel_text.top);
    drawer->ClearTextRect(left, top, drawer->panel_text.right - left, drawer->panel_text.bottom - top);
}

void BlitPanelRect(CDrawer* drawer) {
    const auto top = static_cast<int>(drawer->panel_text.top);
    const auto left = static_cast<int>(drawer->panel_text.left);
    drawer->BlitTextRect(left, top, drawer->panel_text.right - left, drawer->panel_text.bottom - top);
}

int CellSize() { return g_uiCellSize; }

int Cells(int n) { return n * CellSize(); }

int OriginX() { return g_drawOriginX.get(); }

int OriginY() { return g_drawOriginY.get(); }

// The rect of a text of `lines` lines at `row`, from cell `fromCell` to
// cell `toCell` of the panel.
void SetLinesRect(CDrawer* drawer, int row, int lines, int fromCell, int toCell) {
    const int top = OriginY() + Cells(row - 3);
    SetPanelRect(drawer, OriginX() + Cells(fromCell), top, OriginX() + Cells(toCell), top + kLineCells * Cells(lines));
}

// Draws a game text used as the format, optionally with one value.
void DrawGameText(CDrawer* drawer, int id, int font, std::uint32_t flags) {
    ClearPanelRect(drawer);
    const char* const format = drawer->graphics->TextAddress(id);
    drawer->text_surface->DrawTextF(font, PanelRect(drawer), flags, format);
    BlitPanelRect(drawer);
}

void DrawGameTextWith(CDrawer* drawer, int id, int argument, int font, std::uint32_t flags) {
    ClearPanelRect(drawer);
    const char* const format = drawer->graphics->TextAddress(id);
    drawer->text_surface->DrawTextF(font, PanelRect(drawer), flags, format, argument);
    BlitPanelRect(drawer);
}

// The small number boxes of PanelNumber / PanelPercent (8 cells wide).
void SetNumberRect(CDrawer* drawer, int column, int row, int rightAdjust) {
    const int top = OriginY() + Cells(row - 2);
    SetPanelRect(drawer, Cells(column - 4) + OriginX(), top, Cells(column + 4) + OriginX() + rightAdjust,
                 top + 4 * CellSize());
}

void DrawFormatted(CDrawer* drawer, const char* format, int value) {
    ClearPanelRect(drawer);
    drawer->text_surface->DrawTextF(kFont1, PanelRect(drawer), kCentered, format, value);
    BlitPanelRect(drawer);
}

void AddPanelFont(CDrawer* drawer, int font, const char* text, int height) {
    std::string face = text;
    drawer->text_surface->AddFont(font, &face, height, 0, 0);
}

}  // namespace

// ---- The panel fonts ----

S3RE_METHOD(0x004c6f60, CDrawer::InitPanelFonts);

// Creates the fonts of the panel texts for the current cell size (so they scale with the display mode) and sets the
// panel area.
void CDrawer::InitPanelFonts() {
    const int soundSet = sound->GetSetNumber();
    if (soundSet != kSoundSetSansSerif) {
        AddPanelFont(this, static_cast<int>(kFont0), texts::kTimesNewRoman, static_cast<int>(5 * CellSize()));
        AddPanelFont(this, static_cast<int>(kFont1), texts::kArial, static_cast<int>(4 * CellSize()));
        AddPanelFont(this, kSmallFont, texts::kSmallFonts, kSmallFontHeight);
    } else {
        AddPanelFont(this, static_cast<int>(kFont0), texts::kMsSansSerif, static_cast<int>(5 * CellSize()));
        AddPanelFont(this, static_cast<int>(kFont1), texts::kMsSansSerif, static_cast<int>(4 * CellSize()));
        std::string face(texts::kSmallFonts);
        text_surface->AddFont(kSmallFont, &face, kSmallFontHeight, 0, 0);
    }
    panel.top = static_cast<int>(OriginY() + 24 * CellSize());
    panel.bottom = static_cast<int>(OriginY() + 90 * CellSize());
    panel.left = static_cast<int>(OriginX());
    panel.right = static_cast<int>(OriginX() + Cells(kPanelCells));
    map_area = {static_cast<int>(g_sidebarWidth), 0, static_cast<int>(g_displayWidth),
                static_cast<int>(g_displayHeight)};
    for (std::int32_t& value : minimap_view_rects) {
        value = 0;
    }
}

// ---- The message texts ----

S3RE_METHOD(0x004d82b0, CDrawer::RenderMessageTexts);

// Renders the message texts at the bottom of the screen (probably the chat and game messages) into the text surface.
void CDrawer::RenderMessageTexts(const DrawDataView* data) {
    const auto bottomEdge = static_cast<int>(g_displayHeight.get());
    int cell = CellSize();
    const auto header = [](std::size_t i) { return g_messageHeaderCells[i]; };
    const auto line = [](std::size_t i) { return g_messageLineCells[i]; };
    const TextRect headerRect{static_cast<int>(header(0) * cell), static_cast<int>(header(1) * cell + bottomEdge),
                              static_cast<int>(header(2) * cell), static_cast<int>(header(3) * cell + bottomEdge)};
    if (data->message_header.shown != 0) {
        ClearTextRect(static_cast<std::uint32_t>(headerRect.left), static_cast<std::uint32_t>(headerRect.top),
                      static_cast<std::uint32_t>(headerRect.right - headerRect.left),
                      static_cast<std::uint32_t>(headerRect.bottom - headerRect.top));
        text_surface->DrawWideText(0, headerRect, kOneLine, data->message_header.text);
        cell = CellSize();
    }
    for (std::size_t k = 0; k < kDrawMessageLines; ++k) {
        const MessageLine& message = data->messages[k];
        if (message.dirty == 0) {
            continue;
        }
        const auto up = static_cast<int>(kMessageLineCells * static_cast<int>(k));
        const TextRect rect{
            static_cast<int>(line(0) * cell),
            static_cast<int>(static_cast<std::uint32_t>(g_displayHeight.get()) + (line(1) - up) * cell),
            static_cast<int>(line(2) * cell),
            static_cast<int>((line(3) - up) * cell + static_cast<std::uint32_t>(g_displayHeight.get()))};
        ClearTextRect(static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                      (line(2) - line(0)) * cell, kMessageLineCells * cell);
        if (message.lifetime != 0) {
            text_surface->DrawWideText(0, rect, kOneLine, message.text);
        }
        cell = CellSize();
    }
}

// ---- The message texts onto the screen ----

namespace {

// A sprite icon: image 0 of the animation by DrawSprite.
void DrawIconSprite(CDrawer* drawer, int animation, int x, int y, const TextRect* clip) {
    gfx::GfxDword image = gfx::FrameOf(drawer->graphics->AnimationPointer(animation), 0);
    const gfx::Point16 position = gfx::MakePoint(x, y);
    image.DrawSprite(&drawer->surface_descriptor, &position, clip, kFullBrightness, kWholeSprite);
}

}  // namespace

S3RE_METHOD(0x004d8400, CDrawer::BlitMessageTexts);

// Copies the rendered message texts onto the screen, each with its icon.
void CDrawer::BlitMessageTexts(const DrawDataView* data) {
    const auto width = static_cast<int>(g_displayWidth.get());
    const int cell = CellSize();
    const auto header = [](std::size_t i) { return g_messageHeaderCells[i]; };
    const auto line = [](std::size_t i) { return g_messageLineCells[i]; };
    const auto bottomEdge = [] { return g_displayHeight.get(); };
    const int headerLeft = header(0) * cell;
    const int headerTop = header(1) * cell + bottomEdge();
    const int headerBottom = header(3) * cell + bottomEdge();
    const int headerRight = header(2) * cell;
    const TextRect clip{0, 0, static_cast<int>(width), static_cast<int>(bottomEdge())};
    gfx::GfxDword colourList{};
    gfx::GfxDword colourImage{};

    const DrawMessageHeader& head = data->message_header;
    if (head.shown != 0 || head.text != g_setupWideText.get()) {
        BlitTextRect(headerLeft, headerTop, headerRight - headerLeft, headerBottom - headerTop);
        DrawIconSprite(this, head.to_enemies != 0 ? kHeaderIconSet : kHeaderIconUnset, (header(0) - 2) * CellSize(),
                       (header(1) + 3) * CellSize() + bottomEdge(), &clip);
    }
    for (std::size_t k = 0; k < kDrawMessageLines; ++k) {
        const MessageLine& message = data->messages[k];
        if (message.dirty == 0 && message.lifetime == 0) {
            continue;
        }
        const auto up = static_cast<int>(kMessageLineCells * static_cast<int>(k));
        if (message.lifetime != 0) {
            const int kind = message.kind;
            const auto kindBits = static_cast<std::uint32_t>(kind);
            const auto iconX = [&] { return (line(0) - 2) * CellSize(); };
            const auto iconY = [&] { return (line(1) - up + 3) * CellSize() + bottomEdge(); };
            if (kind < kColourIconKinds) {
                colourList = graphics->ColorIndexedAnimationPointer(kLineColourIcons);
                colourImage = colourList.ListImage(0);
                const std::uint16_t* const palette = graphics->PalettePointer(kindBits + kIconPalettes, kAnyPalette);
                const int y = iconY();
                const int x = iconX();
                const gfx::Point16 position = gfx::MakePoint(x, y);
                colourImage.DrawColorIndexed(&surface_descriptor, &position, &clip, palette);
            } else if (kindBits == kKindFd || kindBits == kKindFe || kindBits == kKindFc) {
                const int animation = kindBits == kKindFd   ? kIconSpriteFd
                                      : kindBits == kKindFe ? kIconSpriteFe
                                                            : kIconSpriteFc;
                gfx::GfxDword image = gfx::FrameOf(graphics->AnimationPointer(animation), 0);
                const int y = iconY();
                const int x = iconX() + (kindBits == kKindFc ? 8u : 0u);
                const gfx::Point16 position = gfx::MakePoint(x, y);
                image.DrawSprite(&surface_descriptor, &position, &clip, kFullBrightness, kWholeSprite);
            }
        }
        const int c = CellSize();
        BlitTextRect(line(0) * c, (line(1) - up) * c + bottomEdge(), (line(2) - line(0)) * c, kMessageLineCells * c);
    }
}

// ---- The text surface rect helpers ----

S3RE_METHOD(0x004d65e0, CDrawer::ClearTextRect);

// Blanks a rectangle of the text surface before a panel text is drawn into it.
void CDrawer::ClearTextRect(std::uint32_t x, int y, int width, int height) {
    const LockedSurface surface = LockTextSurface(this);
    std::uint8_t* rowStart = surface.bits + surface.pitch * y;
    const int first = x >> 3;
    const int last = (x + width - 1) >> 3;
    // Masks of the pixels to keep: those left of x, those right of the end.
    const std::uint8_t keepLeft = static_cast<std::uint8_t>(0xffu << (8 - (x & 7)));
    const std::uint8_t keepRight = static_cast<std::uint8_t>(0xffu >> (((x + width - 1) & 7) + 1));
    const int end = y + height;
    if (y < end) {
        for (int rows = end - y; rows != 0; --rows, rowStart += surface.pitch) {
            if (first == last) {
                rowStart[first] &= keepLeft & keepRight;
            } else if (first + 1 == last) {
                rowStart[first] &= keepLeft;
                rowStart[last] &= keepRight;
            } else {
                rowStart[first] &= keepLeft;
                if (first + 1 < last) {
                    std::memset(rowStart + first + 1, 0, last - (first + 1));
                }
                rowStart[last] &= keepRight;
            }
        }
    }
    text_surface->Unlock();
}

S3RE_METHOD(0x004d6740, CDrawer::BlitTextRect);

// Copies the set pixels of a text surface rectangle onto the screen (as 8-pixel glyph rows), after a panel text was
// drawn into it.
void CDrawer::BlitTextRect(std::uint32_t x, int y, int width, int height) {
    const LockedSurface surface = LockTextSurface(this);
    std::uint8_t* rowStart = surface.bits + surface.pitch * y;
    const int first = x >> 3;
    const int last = (x + width - 1) >> 3;
    // Masks of the pixels inside the span.
    const std::uint32_t inLeft = 0xffu >> (x & 7);
    const std::uint32_t inRight = 0xffu << (7 - ((x + width - 1) & 7));
    const int end = y + height;
    for (int row = y; row < end; ++row, rowStart += surface.pitch) {
        if (first == last) {
            const std::uint32_t bits = rowStart[first] & inLeft & inRight;
            if (bits != 0) {
                GlyphRow(this, first, row, bits);
            }
            continue;
        }
        const std::uint32_t leftBits = rowStart[first] & inLeft;
        if (leftBits != 0) {
            GlyphRow(this, first, row, leftBits);
        }
        if (first + 1 != last) {
            for (int column = first + 1; column < last; ++column) {
                const std::uint32_t bits = rowStart[column];
                if (bits != 0) {
                    GlyphRow(this, column, row, bits);
                }
            }
        }
        const std::uint32_t rightBits = rowStart[last] & inRight;
        if (rightBits != 0) {
            GlyphRow(this, last, row, rightBits);
        }
    }
    text_surface->Unlock();
}

// ---- The panel text helpers ----

S3RE_METHOD(0x004d6a30, CDrawer::PanelText);
S3RE_METHOD(0x004d6b10, CDrawer::PanelTextFont1);
S3RE_METHOD(0x004d6f90, CDrawer::PanelTextLeftHalf);
S3RE_METHOD(0x004d7070, CDrawer::PanelTextRightHalf);
S3RE_METHOD(0x004d6dd0, CDrawer::PanelTextArg);
S3RE_METHOD(0x004d6eb0, CDrawer::PanelTextIndentedArg);
S3RE_METHOD(0x004d7470, CDrawer::PanelTextAt);
S3RE_METHOD(0x004d7550, CDrawer::PanelTextAtFont1);
S3RE_METHOD(0x004d78d0, CDrawer::PanelTextAtArg);
S3RE_METHOD(0x004d7150, CDrawer::PanelNumber);
S3RE_METHOD(0x004d7390, CDrawer::PanelPercent);
S3RE_METHOD(0x004d7230, CDrawer::PanelHundredths);
S3RE_METHOD(0x004d6bf0, CDrawer::PanelString);
S3RE_METHOD(0x004d7630, CDrawer::PanelCaption);

// Draws a (multi-line) game text across the whole panel, centred.
void CDrawer::PanelText(int row, int lines, int id) {
    SetLinesRect(this, row, lines, 0, kPanelCells);
    DrawGameText(this, id, kFont0, kCentered);
}

// The same in the other font.
void CDrawer::PanelTextFont1(int row, int lines, int id) {
    SetLinesRect(this, row, lines, 0, kPanelCells);
    DrawGameText(this, id, kFont1, kCentered);
}

// A centred game text in the left half of the panel.
void CDrawer::PanelTextLeftHalf(int row, int lines, int id) {
    SetLinesRect(this, row, lines, 0, kHalfPanelCells);
    DrawGameText(this, id, kFont0, kCentered);
}

// A centred game text in the right half of the panel.
void CDrawer::PanelTextRightHalf(int row, int lines, int id) {
    SetLinesRect(this, row, lines, kHalfPanelCells, kPanelCells);
    DrawGameText(this, id, kFont0, kCentered);
}

// A centred game text with one value filled in (the text is the printf format).
void CDrawer::PanelTextArg(int row, int lines, int id, int argument) {
    SetLinesRect(this, row, lines, 0, kPanelCells);
    DrawGameTextWith(this, id, argument, kFont0, kCentered);
}

// A left-aligned game text with one value filled in, indented by two cells.
void CDrawer::PanelTextIndentedArg(int row, int lines, int id, int argument) {
    SetLinesRect(this, row, lines, 2, kPanelCells);
    DrawGameTextWith(this, id, argument, kFont1, kLeftVCentered);
}

// A left-aligned game text starting at a given cell column.
void CDrawer::PanelTextAt(int row, int column, int lines, int id) {
    SetLinesRect(this, row, lines, column, kPanelCells);
    DrawGameText(this, id, kFont0, kLeftVCentered);
}

// The same in the other font.
void CDrawer::PanelTextAtFont1(int row, int column, int lines, int id) {
    SetLinesRect(this, row, lines, column, kPanelCells);
    DrawGameText(this, id, kFont1, kLeftVCentered);
}

// A left-aligned game text from a cell column, with one value filled in.
void CDrawer::PanelTextAtArg(int row, int column, int lines, int id, int argument) {
    SetLinesRect(this, row, lines, column, kPanelCells);
    DrawGameTextWith(this, id, argument, kFont0, kLeftVCentered);
}

// A number centred in a small box around a cell column (probably the amounts in the panels).
void CDrawer::PanelNumber(int column, int row, int value) {
    SetNumberRect(this, column, row, -1);  // right minus 1
    DrawFormatted(this, texts::kFormatUnsigned, value);
}

// A percentage centred in a small box around a cell column.
void CDrawer::PanelPercent(int column, int row, int value) {
    SetNumberRect(this, column, row, 0);
    DrawFormatted(this, texts::kFormatPercent, value);
}

// A value given in hundredths (e.g. 250 -> "2.5"), centred around a pixel position.
int CDrawer::PanelHundredths(int font, int x, int y, int value) {
    char buffer[kHundredthsBuffer];
    int count;
    if (value % 100 == 0) {
        count = msvc6::Sprintf(buffer, texts::kFormatUnsigned, value / 100);
    } else {
        // Rounded to double once: both factors are exact.
        const double hundredths = static_cast<double>(value) * static_cast<double>(kHundredth);
        count =
            msvc6::Sprintf(buffer, value % 10 != 0 ? texts::kFormatTwoDecimals : texts::kFormatOneDecimal, hundredths);
    }
    const int top = OriginY() + y - 2;
    const auto across = static_cast<int>(x);
    SetPanelRect(this, OriginX() + across - 20, top, OriginX() + across + 19, top + 4 * CellSize());
    ClearPanelRect(this);
    text_surface->DrawTextF(font, PanelRect(this), kCentered, buffer);
    BlitPanelRect(this);
    return count;
}

// Draws a std::string (passed by value) at the right of the panel, left aligned, word-wrapped over `lines` lines.
void CDrawer::PanelString(int row, int lines, const std::string& text) {
    const int top = OriginY() + Cells(row - 2);
    SetPanelRect(this, OriginX() + Cells(3) + Cells(12), top, OriginX() + Cells(kPanelCells), top + 4 * Cells(lines));
    ClearPanelRect(this);
    text_surface->DrawText(kFont1, PanelRect(this), kPlain, text);
    BlitPanelRect(this);
}

// Draws a one-line C text (a caption, probably) across the panel.
void CDrawer::PanelCaption(int row, const char* text) {
    const int top = OriginY() + Cells(row - 2);
    SetPanelRect(this, OriginX() + Cells(2), top, OriginX() + Cells(38), top + 4 * CellSize());
    ClearPanelRect(this);
    std::string caption;
    if (text != nullptr) {
        caption = text;
    }
    text_surface->DrawText(kFont1, PanelRect(this), kCaptionFlags, caption);
    BlitPanelRect(this);
}

}  // namespace s3re::game
