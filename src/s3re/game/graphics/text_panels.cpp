// The drawer's panel texts: each is rendered into the 1-bit text surface (text_surface.cpp) and copied onto the screen
// as rows of glyphs. Positions are in cells of g_uiCellSize pixels from the drawing origin; the panel is 40 cells wide.
// A game text is used as the format of its value.

#include "game/graphics/text_panels.h"
#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/direct_draw.h"
#include "game/call.h"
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

constexpr std::uint32_t kHeaderIconSet = 0x40009;    // raw-ok: animation ids (group 4)
constexpr std::uint32_t kHeaderIconUnset = 0x4000a;  // raw-ok
constexpr std::uint32_t kLineColourIcons = 0x40000;  // raw-ok
constexpr std::uint32_t kIconPalettes = 0x10000;     // raw-ok: palette id 0x10000 + kind
constexpr std::uint32_t kIconSpriteFd = 0x10088;     // raw-ok: animation ids (group 1)
constexpr std::uint32_t kIconSpriteFe = 0x10089;     // raw-ok
constexpr std::uint32_t kIconSpriteFc = 0x1008b;     // raw-ok
constexpr std::int32_t kColourIconKinds = 20;
constexpr std::uint32_t kKindFd = 0xfd;
constexpr std::uint32_t kKindFe = 0xfe;
constexpr std::uint32_t kKindFc = 0xfc;
constexpr std::uint32_t kFullBrightness = 0xff;
constexpr std::uint32_t kAnyPalette = 0xff;
constexpr std::uint32_t kWholeSprite = 0x10000;  // 16.16 fraction: all of it
constexpr std::uint32_t kOneLine = 0x40;         // DrawText flags: single line
constexpr std::int32_t kMessageLineCells = 6;    // a message line is 6 cells high

constexpr std::uint32_t kSoundSetSansSerif = 4;  // the sound set that gets MS Sans Serif (probably Asian)
constexpr std::int32_t kSmallFont = 99;          // the font id of "Small Fonts"
constexpr std::int32_t kSmallFontHeight = 8;     // pixels

constexpr std::uint32_t kAnyLanguage = 0xffffffff;  // TextAddress's second argument
constexpr std::int32_t kPanelCells = 40;            // panel width in cells
constexpr std::int32_t kHalfPanelCells = 20;
constexpr std::int32_t kLineCells = 5;  // one text line
constexpr std::uint32_t kFont0 = 0;
constexpr std::uint32_t kFont1 = 1;
constexpr std::uint32_t kCentered = 9;         // DrawText flags: centred both ways
constexpr std::uint32_t kLeftVCentered = 8;    // vertically centred, left aligned
constexpr std::uint32_t kPlain = 0;            // left, top, word break
constexpr std::uint32_t kCaptionFlags = 0x4a;  // single line, vertically centred (and bit 1, unused)
constexpr std::size_t kHundredthsBuffer = 12;
constexpr float kHundredth = 0.01f;  // 0x658ad8

// The surface's pitch and locked bits (the surface pointer is read for
// each call, as the original does).
struct LockedSurface {
    std::uint32_t pitch;
    std::uint8_t* bits;
};

LockedSurface LockTextSurface(CDrawer* drawer) {
    LockedSurface locked;
    locked.pitch = drawer->text_surface->GetPitch();
    locked.bits = (drawer->text_surface)->Lock();
    return locked;
}

void UnlockTextSurface(CDrawer* drawer) { (drawer->text_surface)->Unlock(); }

void GlyphRow(CDrawer* drawer, std::uint32_t column, std::uint32_t row, std::uint32_t bits) {
    drawer->DrawGlyphRow(column, row, bits);
}

// The panel rect at +0x5f684.
TextRect* PanelRect(CDrawer* drawer) { return &drawer->panel_text; }

// Wraps around on overflow, as the original.
void SetPanelRect(CDrawer* drawer, std::uint32_t left, std::uint32_t top, std::uint32_t right, std::uint32_t bottom) {
    drawer->panel_text.top = static_cast<std::int32_t>(top);
    drawer->panel_text.bottom = static_cast<std::int32_t>(bottom);
    drawer->panel_text.left = static_cast<std::int32_t>(left);
    drawer->panel_text.right = static_cast<std::int32_t>(right);
}

void ClearPanelRect(CDrawer* drawer) {
    const auto left = static_cast<std::uint32_t>(drawer->panel_text.left);
    const auto top = static_cast<std::uint32_t>(drawer->panel_text.top);
    drawer->ClearTextRect(left, top, static_cast<std::uint32_t>(drawer->panel_text.right) - left,
                          static_cast<std::uint32_t>(drawer->panel_text.bottom) - top);
}

void BlitPanelRect(CDrawer* drawer) {
    const auto top = static_cast<std::uint32_t>(drawer->panel_text.top);
    const auto left = static_cast<std::uint32_t>(drawer->panel_text.left);
    drawer->BlitTextRect(left, top, static_cast<std::uint32_t>(drawer->panel_text.right) - left,
                         static_cast<std::uint32_t>(drawer->panel_text.bottom) - top);
}

const char* GameText(CDrawer* drawer, std::uint32_t id) { return drawer->graphics->TextAddress(id, kAnyLanguage); }

std::uint32_t CellSize() { return static_cast<std::uint32_t>(g_uiCellSize.get()); }

std::uint32_t Cells(std::int32_t n) { return static_cast<std::uint32_t>(n) * CellSize(); }

std::uint32_t OriginX() { return g_drawOriginX.get(); }

std::uint32_t OriginY() { return g_drawOriginY.get(); }

// The rect of a text of `lines` lines at `row`, from cell `fromCell` to
// cell `toCell` of the panel.
void SetLinesRect(CDrawer* drawer, std::int32_t row, std::int32_t lines, std::int32_t fromCell, std::int32_t toCell) {
    const std::uint32_t top = OriginY() + Cells(row - 3);
    SetPanelRect(drawer, OriginX() + Cells(fromCell), top, OriginX() + Cells(toCell), top + kLineCells * Cells(lines));
}

// Draws a game text used as the format, optionally with one value.
void DrawGameText(CDrawer* drawer, std::uint32_t id, std::uint32_t font, std::uint32_t flags) {
    ClearPanelRect(drawer);
    const char* const format = GameText(drawer, id);
    TextRect drawn;
    CTextSurface_DrawTextF(drawer->text_surface.get(), &drawn, font, PanelRect(drawer), flags, format);
    BlitPanelRect(drawer);
}

void DrawGameTextWith(CDrawer* drawer, std::uint32_t id, std::uint32_t argument, std::uint32_t font,
                      std::uint32_t flags) {
    ClearPanelRect(drawer);
    const char* const format = GameText(drawer, id);
    TextRect drawn;
    CTextSurface_DrawTextF(drawer->text_surface.get(), &drawn, font, PanelRect(drawer), flags, format, argument);
    BlitPanelRect(drawer);
}

// The small number boxes of PanelNumber / PanelPercent (8 cells wide).
void SetNumberRect(CDrawer* drawer, std::int32_t column, std::int32_t row, std::uint32_t rightAdjust) {
    const std::uint32_t top = OriginY() + Cells(row - 2);
    SetPanelRect(drawer, Cells(column - 4) + OriginX(), top, Cells(column + 4) + OriginX() + rightAdjust,
                 top + 4 * CellSize());
}

void DrawFormatted(CDrawer* drawer, const char* format, std::uint32_t value) {
    ClearPanelRect(drawer);
    TextRect drawn;
    CTextSurface_DrawTextF(drawer->text_surface.get(), &drawn, kFont1, PanelRect(drawer), kCentered, format, value);
    BlitPanelRect(drawer);
}

void AddPanelFont(CDrawer* drawer, std::int32_t font, const char* text, std::int32_t height) {
    std::string face = text;
    drawer->text_surface->AddFont(font, &face, height, 0, 0);
}

}  // namespace

// ---- The panel fonts ----

S3RE_METHOD(0x004c6f60, CDrawer::InitPanelFonts);

// Creates the fonts of the panel texts for the current cell size (so they scale with the display mode) and sets the
// panel area.
void CDrawer::InitPanelFonts() {
    const std::uint32_t soundSet = (sound)->GetSetNumber();
    if (soundSet != kSoundSetSansSerif) {
        AddPanelFont(this, static_cast<std::int32_t>(kFont0), texts::kTimesNewRoman,
                     static_cast<std::int32_t>(5 * CellSize()));
        AddPanelFont(this, static_cast<std::int32_t>(kFont1), texts::kArial, static_cast<std::int32_t>(4 * CellSize()));
        AddPanelFont(this, kSmallFont, texts::kSmallFonts, kSmallFontHeight);
    } else {
        AddPanelFont(this, static_cast<std::int32_t>(kFont0), texts::kMsSansSerif,
                     static_cast<std::int32_t>(5 * CellSize()));
        AddPanelFont(this, static_cast<std::int32_t>(kFont1), texts::kMsSansSerif,
                     static_cast<std::int32_t>(4 * CellSize()));
        std::string face(texts::kSmallFonts);
        (text_surface)->AddFont(kSmallFont, &face, kSmallFontHeight, 0, 0);
    }
    panel.top = static_cast<std::int32_t>(OriginY() + 24 * CellSize());
    panel.bottom = static_cast<std::int32_t>(OriginY() + 90 * CellSize());
    panel.left = static_cast<std::int32_t>(OriginX());
    unk05f668 = 0;
    panel.right = static_cast<std::int32_t>(OriginX() + Cells(kPanelCells));
    unk05f670 = g_displayHeight;
    unk05f664 = g_sidebarWidth;
    unk05f66c = g_displayWidth;
    for (std::int32_t& value : unk05f694) {
        value = 0;
    }
}

// ---- The message texts ----

S3RE_METHOD(0x004d82b0, CDrawer::RenderMessageTexts);

// Renders the message texts at the bottom of the screen (probably the chat and game messages) into the text surface.
void CDrawer::RenderMessageTexts(const DrawDataView* data) {
    const auto bottomEdge = static_cast<std::uint32_t>(g_displayHeight.get());
    std::uint32_t cell = CellSize();
    const auto header = [](std::size_t i) { return static_cast<std::uint32_t>(g_messageHeaderCells[i]); };
    const auto line = [](std::size_t i) { return static_cast<std::uint32_t>(g_messageLineCells[i]); };
    const TextRect headerRect{
        static_cast<std::int32_t>(header(0) * cell), static_cast<std::int32_t>(header(1) * cell + bottomEdge),
        static_cast<std::int32_t>(header(2) * cell), static_cast<std::int32_t>(header(3) * cell + bottomEdge)};
    if (data->message_header.shown != 0) {
        ClearTextRect(static_cast<std::uint32_t>(headerRect.left), static_cast<std::uint32_t>(headerRect.top),
                      static_cast<std::uint32_t>(headerRect.right - headerRect.left),
                      static_cast<std::uint32_t>(headerRect.bottom - headerRect.top));
        TextRect drawn;
        CTextSurface_DrawWideText(text_surface.get(), &drawn, 0, &headerRect, kOneLine, &data->message_header.text);
        cell = CellSize();
    }
    for (std::size_t k = 0; k < kDrawMessageLines; ++k) {
        const MessageLine& message = data->messages[k];
        if (message.dirty == 0) {
            continue;
        }
        const auto up = static_cast<std::uint32_t>(kMessageLineCells * static_cast<std::int32_t>(k));
        const TextRect rect{
            static_cast<std::int32_t>(line(0) * cell),
            static_cast<std::int32_t>(static_cast<std::uint32_t>(g_displayHeight.get()) + (line(1) - up) * cell),
            static_cast<std::int32_t>(line(2) * cell),
            static_cast<std::int32_t>((line(3) - up) * cell + static_cast<std::uint32_t>(g_displayHeight.get()))};
        ClearTextRect(static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                      (line(2) - line(0)) * cell, kMessageLineCells * cell);
        if (message.lifetime != 0) {
            TextRect drawn;
            CTextSurface_DrawWideText(text_surface.get(), &drawn, 0, &rect, kOneLine, &message.text);
        }
        cell = CellSize();
    }
}

// ---- The message texts onto the screen ----

namespace {

// Image 0 of a list (the count is not checked).
gfx::GfxDword FirstImage(gfx::GfxDword list) { return {list.image + gfx::RecordOf<gfx::ImageList>(list)->offsets[0]}; }

// A sprite icon: image 0 of the animation by DrawSprite.
void DrawIconSprite(CDrawer* drawer, std::uint32_t animation, std::uint32_t x, std::uint32_t y, const TextRect* clip) {
    gfx::GfxDword image = FirstImage(gfx::Animation(drawer->graphics.get(), animation));
    const gfx::Point16 position = gfx::MakePoint(x, y);
    image.DrawSprite(&drawer->surface_descriptor, &position, clip, kFullBrightness, kWholeSprite);
}

}  // namespace

S3RE_METHOD(0x004d8400, CDrawer::BlitMessageTexts);

// Copies the rendered message texts onto the screen, each with its icon.
void CDrawer::BlitMessageTexts(const DrawDataView* data) {
    const auto width = static_cast<std::uint32_t>(g_displayWidth.get());
    const std::uint32_t cell = CellSize();
    const auto header = [](std::size_t i) { return static_cast<std::uint32_t>(g_messageHeaderCells[i]); };
    const auto line = [](std::size_t i) { return static_cast<std::uint32_t>(g_messageLineCells[i]); };
    const auto bottomEdge = [] { return static_cast<std::uint32_t>(g_displayHeight.get()); };
    const std::uint32_t headerLeft = header(0) * cell;
    const std::uint32_t headerTop = header(1) * cell + bottomEdge();
    const std::uint32_t headerBottom = header(3) * cell + bottomEdge();
    const std::uint32_t headerRight = header(2) * cell;
    const TextRect clip{0, 0, static_cast<std::int32_t>(width), static_cast<std::int32_t>(bottomEdge())};
    gfx::GfxDword colourList{};
    gfx::GfxDword colourImage{};
    colourList.Construct(nullptr);
    colourImage.Construct(nullptr);

    const DrawMessageHeader& head = data->message_header;
    if (head.shown != 0 || head.text != g_setupWideText.get()) {
        BlitTextRect(headerLeft, headerTop, headerRight - headerLeft, headerBottom - headerTop);
        DrawIconSprite(this, head.unk10 != 0 ? kHeaderIconSet : kHeaderIconUnset, (header(0) - 2) * CellSize(),
                       (header(1) + 3) * CellSize() + bottomEdge(), &clip);
    }
    for (std::size_t k = 0; k < kDrawMessageLines; ++k) {
        const MessageLine& message = data->messages[k];
        if (message.dirty == 0 && message.lifetime == 0) {
            continue;
        }
        const auto up = static_cast<std::uint32_t>(kMessageLineCells * static_cast<std::int32_t>(k));
        if (message.lifetime != 0) {
            const std::int32_t kind = message.kind;
            const auto kindBits = static_cast<std::uint32_t>(kind);
            const auto iconX = [&] { return (line(0) - 2) * CellSize(); };
            const auto iconY = [&] { return (line(1) - up + 3) * CellSize() + bottomEdge(); };
            if (kind < kColourIconKinds) {
                colourList = gfx::ColourAnimation(graphics.get(), kLineColourIcons);
                colourImage = gfx::ListImage(colourList, 0);
                const std::uint16_t* const palette = graphics->PalettePointer(kindBits + kIconPalettes, kAnyPalette);
                const std::uint32_t y = iconY();
                const std::uint32_t x = iconX();
                const gfx::Point16 position = gfx::MakePoint(x, y);
                colourImage.DrawColorIndexed(&surface_descriptor, &position, &clip, palette);
            } else if (kindBits == kKindFd || kindBits == kKindFe || kindBits == kKindFc) {
                const std::uint32_t animation = kindBits == kKindFd   ? kIconSpriteFd
                                                : kindBits == kKindFe ? kIconSpriteFe
                                                                      : kIconSpriteFc;
                gfx::GfxDword image = FirstImage(gfx::Animation(graphics.get(), animation));
                const std::uint32_t y = iconY();
                const std::uint32_t x = iconX() + (kindBits == kKindFc ? 8u : 0u);
                const gfx::Point16 position = gfx::MakePoint(x, y);
                image.DrawSprite(&surface_descriptor, &position, &clip, kFullBrightness, kWholeSprite);
            }
        }
        const std::uint32_t c = CellSize();
        BlitTextRect(line(0) * c, (line(1) - up) * c + bottomEdge(), (line(2) - line(0)) * c, kMessageLineCells * c);
    }
}

// ---- The text surface rect helpers ----

S3RE_METHOD(0x004d65e0, CDrawer::ClearTextRect);

// Blanks a rectangle of the text surface before a panel text is drawn into it.
void CDrawer::ClearTextRect(std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height) {
    const LockedSurface surface = LockTextSurface(this);
    std::uint8_t* rowStart = surface.bits + surface.pitch * y;
    const std::uint32_t first = x >> 3;
    const std::uint32_t last = (x + width - 1) >> 3;
    // Masks of the pixels to keep: those left of x, those right of the end.
    const std::uint8_t keepLeft = static_cast<std::uint8_t>(0xffu << (8 - (x & 7)));
    const std::uint8_t keepRight = static_cast<std::uint8_t>(0xffu >> (((x + width - 1) & 7) + 1));
    const std::uint32_t end = y + height;
    if (y < end) {
        for (std::uint32_t rows = end - y; rows != 0; --rows, rowStart += surface.pitch) {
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
    UnlockTextSurface(this);
}

S3RE_METHOD(0x004d6740, CDrawer::BlitTextRect);

// Copies the set pixels of a text surface rectangle onto the screen (as 8-pixel glyph rows), after a panel text was
// drawn into it.
void CDrawer::BlitTextRect(std::uint32_t x, std::uint32_t y, std::uint32_t width, std::uint32_t height) {
    const LockedSurface surface = LockTextSurface(this);
    std::uint8_t* rowStart = surface.bits + surface.pitch * y;
    const std::uint32_t first = x >> 3;
    const std::uint32_t last = (x + width - 1) >> 3;
    // Masks of the pixels inside the span.
    const std::uint32_t inLeft = 0xffu >> (x & 7);
    const std::uint32_t inRight = 0xffu << (7 - ((x + width - 1) & 7));
    const std::uint32_t end = y + height;
    for (std::uint32_t row = y; row < end; ++row, rowStart += surface.pitch) {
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
            for (std::uint32_t column = first + 1; column < last; ++column) {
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
    UnlockTextSurface(this);
}

// ---- The panel text helpers ----

void CDrawer_PanelString(CDrawer* self, std::int32_t row, std::int32_t lines, std::string text);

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
S3RE_FUNCTION(0x004d6bf0, CDrawer_PanelString);
S3RE_METHOD(0x004d7630, CDrawer::PanelCaption);

// Draws a (multi-line) game text across the whole panel, centred.
void CDrawer::PanelText(std::int32_t row, std::int32_t lines, std::uint32_t id) {
    SetLinesRect(this, row, lines, 0, kPanelCells);
    DrawGameText(this, id, kFont0, kCentered);
}

// The same in the other font.
void CDrawer::PanelTextFont1(std::int32_t row, std::int32_t lines, std::uint32_t id) {
    SetLinesRect(this, row, lines, 0, kPanelCells);
    DrawGameText(this, id, kFont1, kCentered);
}

// A centred game text in the left half of the panel.
void CDrawer::PanelTextLeftHalf(std::int32_t row, std::int32_t lines, std::uint32_t id) {
    SetLinesRect(this, row, lines, 0, kHalfPanelCells);
    DrawGameText(this, id, kFont0, kCentered);
}

// A centred game text in the right half of the panel.
void CDrawer::PanelTextRightHalf(std::int32_t row, std::int32_t lines, std::uint32_t id) {
    SetLinesRect(this, row, lines, kHalfPanelCells, kPanelCells);
    DrawGameText(this, id, kFont0, kCentered);
}

// A centred game text with one value filled in (the text is the printf format).
void CDrawer::PanelTextArg(std::int32_t row, std::int32_t lines, std::uint32_t id, std::uint32_t argument) {
    SetLinesRect(this, row, lines, 0, kPanelCells);
    DrawGameTextWith(this, id, argument, kFont0, kCentered);
}

// A left-aligned game text with one value filled in, indented by two cells.
void CDrawer::PanelTextIndentedArg(std::int32_t row, std::int32_t lines, std::uint32_t id, std::uint32_t argument) {
    SetLinesRect(this, row, lines, 2, kPanelCells);
    DrawGameTextWith(this, id, argument, kFont1, kLeftVCentered);
}

// A left-aligned game text starting at a given cell column.
void CDrawer::PanelTextAt(std::int32_t row, std::int32_t column, std::int32_t lines, std::uint32_t id) {
    SetLinesRect(this, row, lines, column, kPanelCells);
    DrawGameText(this, id, kFont0, kLeftVCentered);
}

// The same in the other font.
void CDrawer::PanelTextAtFont1(std::int32_t row, std::int32_t column, std::int32_t lines, std::uint32_t id) {
    SetLinesRect(this, row, lines, column, kPanelCells);
    DrawGameText(this, id, kFont1, kLeftVCentered);
}

// A left-aligned game text from a cell column, with one value filled in.
void CDrawer::PanelTextAtArg(std::int32_t row, std::int32_t column, std::int32_t lines, std::uint32_t id,
                             std::uint32_t argument) {
    SetLinesRect(this, row, lines, column, kPanelCells);
    DrawGameTextWith(this, id, argument, kFont0, kLeftVCentered);
}

// A number centred in a small box around a cell column (probably the amounts in the panels).
void CDrawer::PanelNumber(std::int32_t column, std::int32_t row, std::uint32_t value) {
    SetNumberRect(this, column, row, 0xffffffffu);  // right minus 1
    DrawFormatted(this, texts::kFormatUnsigned, value);
}

// A percentage centred in a small box around a cell column.
void CDrawer::PanelPercent(std::int32_t column, std::int32_t row, std::uint32_t value) {
    SetNumberRect(this, column, row, 0);
    DrawFormatted(this, texts::kFormatPercent, value);
}

// A value given in hundredths (e.g. 250 -> "2.5"), centred around a pixel position.
std::uint32_t CDrawer::PanelHundredths(std::uint32_t font, std::int32_t x, std::int32_t y, std::uint32_t value) {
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
    const std::uint32_t top = OriginY() + static_cast<std::uint32_t>(y) - 2;
    const auto across = static_cast<std::uint32_t>(x);
    SetPanelRect(this, OriginX() + across - 20, top, OriginX() + across + 19, top + 4 * CellSize());
    ClearPanelRect(this);
    TextRect drawn;
    CTextSurface_DrawTextF(text_surface.get(), &drawn, font, PanelRect(this), kCentered, buffer);
    BlitPanelRect(this);
    return static_cast<std::uint32_t>(count);
}

// Draws a std::string (passed by value) at the right of the panel, left aligned, word-wrapped over `lines` lines.
void CDrawer_PanelString(CDrawer* self, std::int32_t row, std::int32_t lines, std::string text) {
    const std::uint32_t top = OriginY() + Cells(row - 2);
    SetPanelRect(self, OriginX() + Cells(3) + Cells(12), top, OriginX() + Cells(kPanelCells), top + 4 * Cells(lines));
    ClearPanelRect(self);
    TextRect drawn;
    CTextSurface_DrawText(self->text_surface.get(), &drawn, kFont1, PanelRect(self), kPlain, &text);
    BlitPanelRect(self);
}

// Draws a one-line C text (a caption, probably) across the panel.
void CDrawer::PanelCaption(std::int32_t row, const char* text) {
    const std::uint32_t top = OriginY() + Cells(row - 2);
    SetPanelRect(this, OriginX() + Cells(2), top, OriginX() + Cells(38), top + 4 * CellSize());
    ClearPanelRect(this);
    std::string caption;
    if (text != nullptr) {
        caption = text;
    }
    TextRect drawn;
    CTextSurface_DrawText(text_surface.get(), &drawn, kFont1, PanelRect(this), kCaptionFlags, &caption);
    BlitPanelRect(this);
}

}  // namespace s3re::game
