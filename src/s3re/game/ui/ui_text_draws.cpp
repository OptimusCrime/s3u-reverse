// The drawing of the controls' texts. The error checks and the device context's helpers: ui_dialog_gdi.h.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "system/drawing.h"
#include "system/fonts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/ui_dialog_gdi.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::gdi;

// Source lines (dialog.cpp) of GetClippedDC's checks.
constexpr std::uint32_t kLineClipRegion = 0x194;
constexpr std::uint32_t kLineSelectClip = 0x197;
constexpr std::uint32_t kLineDeleteRegion = 0x19a;

// CStaticText::Draw's checks.
constexpr std::uint32_t kLineStaticBkMode = 0x772;
constexpr std::uint32_t kLineHighlightFont = 0x778;
constexpr std::uint32_t kLineHighlightColour = 0x779;
constexpr std::uint32_t kLinePlainFont = 0x77d;
constexpr std::uint32_t kLinePlainColour = 0x77e;
constexpr std::uint32_t kLineTypeFont = 0x783;
constexpr std::uint32_t kLineHeaderShadow = 0x78e;
constexpr std::uint32_t kLineTooltipShadow = 0x79c;
constexpr std::uint32_t kLineTypeColour = 0x7a2;
constexpr std::uint32_t kLineOwnColour = 0x7a6;

// Dialog font/colour indices (the font types of the VERIFY texts).
constexpr std::uint32_t kFontStaticText = 5;
constexpr std::uint32_t kFontStaticTextSelected = 6;
constexpr std::uint32_t kFontHeader = 7;
constexpr std::uint32_t kFontHeaderShadow = 11;
constexpr std::uint32_t kFontTooltip = 12;
constexpr std::uint32_t kFontTooltipShadow = 13;

constexpr std::int32_t kTextInset = 2;

// CTextView::Draw's checks.
constexpr std::uint32_t kLineViewRegion = 0xaf7;
constexpr std::uint32_t kLineViewSelectClip = 0xafa;
constexpr std::uint32_t kLineViewDeleteRegion = 0xafd;
constexpr std::uint32_t kLineViewBkMode = 0xb00;
constexpr std::uint32_t kLineViewFont = 0xb03;
constexpr std::uint32_t kLineViewColour = 0xb04;

constexpr std::int32_t kWholeText = -1;  // DrawTextA's length: up to the zero

// A clip region of `box` selected into the DC (GetClippedDC's code, with
// the callers' own lines).
void SelectClipBox(DeviceContext dc, const PixelRect& box, std::uint32_t lineRegion, std::uint32_t lineSelect,
                   std::uint32_t lineDelete) {
    void* region = NewDrawingArea(box.left, box.top, box.right, box.bottom);
    if (region == nullptr) {
        ThrowVerify(texts::kRegionNotNull, lineRegion);
    }
    if (DrawOnlyInside(dc, region) == kRegionError) {
        ThrowVerify(texts::kRetvalNotError, lineSelect);
    }
    if (DropDrawingObject(region) == 0) {
        ThrowVerify(texts::kVerifyRetval, lineDelete);
    }
}  // the text box is this much narrower on each side

void SelectFontChecked(DeviceContext dc, void* font, const char* expression, std::uint32_t line) {
    if (UseForDrawing(dc, font) == nullptr) {
        ThrowVerify(expression, line);
    }
}

void TextColourChecked(DeviceContext dc, std::uint32_t colour, const char* expression, std::uint32_t line) {
    if (SetTextColour(dc, colour) == kClrInvalid) {
        ThrowVerify(expression, line);
    }
}

void DrawLabelText(DeviceContext dc, const ui::CStaticText* label, PixelRect* box) {
    if (!label->text.empty()) {
        DrawTextInside(dc, Chars(label->text), static_cast<std::int32_t>(label->text.size()), box, label->format);
    }
}

}  // namespace

// Gets the dialog surface's device context, clipped to the area being redrawn, for drawing a control's text with GDI.
DeviceContext ui::CScreenElement::GetClippedDC(framework::CSurface* surface, std::int32_t left, std::int32_t top,
                                               std::int32_t right, std::int32_t bottom) {
    DeviceContext dc = nullptr;
    SurfaceGetDC(surface, &dc);
    void* region = NewDrawingArea(left, top, right, bottom);
    if (region == nullptr) {
        ThrowVerify(texts::kRegionNotNull, kLineClipRegion);
    }
    if (DrawOnlyInside(dc, region) == kRegionError) {
        ThrowVerify(texts::kRetvalNotError, kLineSelectClip);
    }
    if (DropDrawingObject(region) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineDeleteRegion);
    }
    return dc;
}

// Draws a text label: its text in the font and colour of its type (headers and tooltips with a shadow), or in its own
// colour.
std::uint32_t ui::CStaticText::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect*) {
    const PixelRect& rect = this->rect;
    PixelRect box{rect.left + kTextInset, rect.top, rect.right - kTextInset, rect.bottom};
    Intersect(&box, box, *clip);
    const DeviceContext dc = ui::gdi::GetClippedDC(this, surface, *clip);
    if (SetPaperMode(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineStaticBkMode);
    }

    if (font_type == kFontStaticText) {
        if (unk38 != 0) {
            SelectFontChecked(dc, Font(kFontStaticTextSelected), texts::kSelectStaticTextSelectedFont,
                              kLineHighlightFont);
            TextColourChecked(dc, Color(kFontStaticTextSelected), texts::kStaticTextSelectedColor,
                              kLineHighlightColour);
        } else {
            SelectFontChecked(dc, Font(kFontStaticText), texts::kSelectStaticTextFont, kLinePlainFont);
            TextColourChecked(dc, Color(kFontStaticText), texts::kStaticTextColor, kLinePlainColour);
        }
    } else {
        SelectFontChecked(dc, Font(font_type), texts::kSelectFontType, kLineTypeFont);
        if (font_type == kFontHeader || font_type == kFontTooltip) {
            const bool header = font_type == kFontHeader;
            const std::int32_t down = header ? 2 : 1;
            PixelRect shadow{box.left + 1, box.top + down, box.right + 1, box.bottom + down};
            Intersect(&shadow, shadow, *clip);
            if (header) {
                TextColourChecked(dc, Color(kFontHeaderShadow), texts::kHeaderShadowTextColor, kLineHeaderShadow);
            } else {
                TextColourChecked(dc, Color(kFontTooltipShadow), texts::kTooltipShadowTextColor, kLineTooltipShadow);
            }
            DrawLabelText(dc, this, &shadow);
        }
        TextColourChecked(dc, Color(font_type), texts::kFontTextColor, kLineTypeColour);
    }

    if (unk20 != 0) {
        TextColourChecked(dc, text_colour, texts::kOwnTextColor, kLineOwnColour);
    }
    DrawLabelText(dc, this, &box);
    return static_cast<std::uint32_t>(ReleaseDC(surface, dc));
}

// Draws a text view (a scrolling text): its rows group, then the text from the first visible line on, clipped to its
// client area.
std::uint32_t ui::CTextView::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    ui::CScreenElement* const element = Element();
    PixelRect clipped;
    const PixelRect box = *this->Element()->IntersectRects(&clipped, &this->client, clip);
    CScreenGroup::Draw(surface, clip, b);
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, *clip);
    if (!IsEmpty(box)) {
        SelectClipBox(dc, box, kLineViewRegion, kLineViewSelectClip, kLineViewDeleteRegion);
        if (SetPaperMode(dc, kTransparent) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineViewBkMode);
        }
        SelectFontChecked(dc, Font(kFontStaticText), texts::kSelectStaticTextFont, kLineViewFont);
        TextColourChecked(dc, Color(kFontStaticText), texts::kStaticTextColor, kLineViewColour);
        const PixelRect& client = this->client;
        const std::uint32_t scrolled = static_cast<std::uint32_t>(first_line) * static_cast<std::uint32_t>(line_height);
        PixelRect area{client.left, static_cast<std::int32_t>(static_cast<std::uint32_t>(client.top) - scrolled),
                       client.right, client.bottom};
        const auto& text = this->text;
        DrawTextInside(dc, Chars(text), kWholeText, &area, format);
    }
    return static_cast<std::uint32_t>(element->ReleaseDC(surface, dc));
}

namespace {

constexpr std::uint32_t kLineListRegion = 0x9ee;
constexpr std::uint32_t kLineListSelectClip = 0x9f1;
constexpr std::uint32_t kLineListDeleteRegion = 0x9f4;
constexpr std::uint32_t kLineListBkMode = 0x9f7;
constexpr std::uint32_t kLineSelectedFont = 0x9fe;
constexpr std::uint32_t kLineSelectedColour = 0x9ff;
constexpr std::uint32_t kLineItemFont = 0xa03;
constexpr std::uint32_t kLineItemColour = 0xa04;
constexpr std::uint32_t kLineItemText = 0xa08;

constexpr std::uint32_t kFontListBox = 2;
constexpr std::uint32_t kFontListBoxSelected = 3;

}  // namespace

// Draws a list box: its children (the scroll bar), then the visible items, the selected one in its own font and colour.
std::uint32_t ui::CListBox::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    // (a list with a fixed range is drawn from its first item)
    const std::uint32_t first = fixed_range != 0 ? 0 : static_cast<std::uint32_t>(first_visible);
    ui::CScreenElement* const element = Element();
    PixelRect clipped;
    const PixelRect box = *this->Element()->IntersectRects(&clipped, &text_rect, clip);
    CScreenGroup::Draw(surface, clip, b);
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, *clip);
    if (!IsEmpty(box)) {
        SelectClipBox(dc, box, kLineListRegion, kLineListSelectClip, kLineListDeleteRegion);
        if (SetPaperMode(dc, kTransparent) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineListBkMode);
        }
        for (std::uint32_t row = 0;; ++row) {
            const std::uint32_t count = this->items.size();
            const std::uint32_t rows = static_cast<std::uint32_t>(visible) + 1;
            const std::uint32_t shown = rows < count - first ? rows : count - first;
            if (row >= shown) {
                break;
            }
            if (row == static_cast<std::uint32_t>(selection) - first) {
                SelectFontChecked(dc, Font(kFontListBoxSelected), texts::kSelectListBoxSelectedFont, kLineSelectedFont);
                TextColourChecked(dc, Color(kFontListBoxSelected), texts::kListBoxSelectedTextColor,
                                  kLineSelectedColour);
            } else {
                SelectFontChecked(dc, Font(kFontListBox), texts::kSelectListBoxFontNoScope, kLineItemFont);
                TextColourChecked(dc, Color(kFontListBox), texts::kListBoxTextColor, kLineItemColour);
            }
            const std::uint32_t length = items.At(static_cast<std::int32_t>(first + row)).size();
            const char* text = Chars(items.At(static_cast<std::int32_t>(first + row)));
            const PixelRect& itemRect = text_rect;
            const std::uint32_t y = line_height * row + static_cast<std::uint32_t>(itemRect.top);
            if (DrawTextAt(dc, itemRect.left, static_cast<std::int32_t>(y), text, static_cast<std::int32_t>(length)) ==
                0) {
                ThrowVerify(texts::kVerifyRetval, kLineItemText);
            }
        }
    }
    return static_cast<std::uint32_t>(element->ReleaseDC(surface, dc));
}

namespace {

constexpr std::uint32_t kLineButtonBkMode = 0x6fa;
constexpr std::uint32_t kLineButtonFont = 0x6fc;
constexpr std::uint32_t kLineButtonExtent = 0x6ff;
constexpr std::uint32_t kLineButtonMetrics = 0x700;
constexpr std::uint32_t kLineButtonShadowColour = 0x70c;
constexpr std::uint32_t kLineButtonShadowText = 0x70f;
constexpr std::uint32_t kLineButtonColour = 0x712;
constexpr std::uint32_t kLineButtonText = 0x715;

constexpr std::uint32_t kFontButtonShadow = 8;
constexpr std::uint32_t kFontWithoutShadow = 10;  // a text button font drawn without a shadow
constexpr std::int32_t kPressedShift = 2;         // the text moves this far while pressed or checked

void TextOutChecked(DeviceContext dc, std::int32_t x, std::int32_t y, const std::string& text, std::uint32_t line) {
    if (DrawTextAt(dc, x, y, Chars(text), static_cast<std::int32_t>(text.size())) == 0) {
        ThrowVerify(texts::kVerifyRetval, line);
    }
}

// (a - b) / 2 rounded toward zero, as cdq; sub eax, edx; sar eax, 1.
std::int32_t HalfDifference(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)) / 2;
}

}  // namespace

// Draws a text button: its image, then its caption centred on it (with a shadow for most fonts), moved while the button
// is held down.
std::uint32_t ui::CTextButton::Draw(framework::CSurface* surface, const PixelRect* area, const PixelRect* b) {
    CImageButton::Draw(surface, area, b);
    ui::CScreenElement* const element = Element();
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, *area);
    if (SetPaperMode(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineButtonBkMode);
    }
    SelectFontChecked(dc, Font(style), texts::kSelectFontId, kLineButtonFont);
    const auto& text = this->text;
    PixelSize extent;
    if (MeasureText(dc, Chars(text), static_cast<std::int32_t>(text.size()), &extent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineButtonExtent);
    }
    FontMetrics metrics;
    if (MeasureFont(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineButtonMetrics);
    }
    std::int32_t x =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(HalfDifference(area->right - area->left, extent.width)) +
                                  static_cast<std::uint32_t>(area->left));
    std::int32_t y =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(HalfDifference(area->bottom - area->top, metrics.height)) +
                                  static_cast<std::uint32_t>(area->top));
    if (static_cast<std::uint8_t>(IsPressed()) != 0 || IsChecked()) {
        x += kPressedShift;
        y += kPressedShift;
    }
    if (style != kFontWithoutShadow) {
        TextColourChecked(dc, Color(kFontButtonShadow), texts::kButtonShadowTextColor, kLineButtonShadowColour);
        TextOutChecked(dc, x + 1, y + 1, text, kLineButtonShadowText);
    }
    TextColourChecked(dc, Color(style), texts::kFontIdTextColor, kLineButtonColour);
    TextOutChecked(dc, x, y, text, kLineButtonText);
    return static_cast<std::uint32_t>(element->ReleaseDC(surface, dc));
}

S3RE_METHOD(0x00415cd0, ui::CScreenElement::GetClippedDC);
S3RE_METHOD(0x004212b0, ui::CTextView::Draw);
S3RE_METHOD(0x0041f700, ui::CListBox::Draw);
S3RE_METHOD(0x0041b980, ui::CTextButton::Draw);
S3RE_METHOD(0x0041ca70, ui::CStaticText::Draw);

}  // namespace s3re::game
