// The drawing of the controls' texts. The error checks and the device context's helpers: ui_dialog_gdi.h.

#include "game/ui/controls_layout.h"
#include "game/wrapping.h"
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
constexpr int kLineClipRegion = 0x194;
constexpr int kLineSelectClip = 0x197;
constexpr int kLineDeleteRegion = 0x19a;

// CStaticText::Draw's checks.
constexpr int kLineStaticBkMode = 0x772;
constexpr int kLineHighlightFont = 0x778;
constexpr int kLineHighlightColour = 0x779;
constexpr int kLinePlainFont = 0x77d;
constexpr int kLinePlainColour = 0x77e;
constexpr int kLineTypeFont = 0x783;
constexpr int kLineHeaderShadow = 0x78e;
constexpr int kLineTooltipShadow = 0x79c;
constexpr int kLineTypeColour = 0x7a2;
constexpr int kLineOwnColour = 0x7a6;

// Dialog font/colour indices (the font types of the VERIFY texts).
constexpr int kFontStaticText = 5;
constexpr int kFontStaticTextSelected = 6;
constexpr int kFontHeader = 7;
constexpr int kFontHeaderShadow = 11;
constexpr int kFontTooltip = 12;
constexpr int kFontTooltipShadow = 13;

constexpr int kTextInset = 2;

// CTextView::Draw's checks.
constexpr int kLineViewRegion = 0xaf7;
constexpr int kLineViewSelectClip = 0xafa;
constexpr int kLineViewDeleteRegion = 0xafd;
constexpr int kLineViewBkMode = 0xb00;
constexpr int kLineViewFont = 0xb03;
constexpr int kLineViewColour = 0xb04;

constexpr int kWholeText = -1;  // DrawTextA's length: up to the zero

// A clip region of `box` selected into the DC (GetClippedDC's code, with
// the callers' own lines).
void SelectClipBox(DeviceContext dc, const PixelRect& box, int lineRegion, int lineSelect, int lineDelete) {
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

void SelectFontChecked(DeviceContext dc, void* font, const char* expression, int line) {
    if (UseForDrawing(dc, font) == nullptr) {
        ThrowVerify(expression, line);
    }
}

void TextColourChecked(DeviceContext dc, std::uint32_t colour, const char* expression, int line) {
    if (SetTextColour(dc, colour) == kClrInvalid) {
        ThrowVerify(expression, line);
    }
}

void DrawLabelText(DeviceContext dc, const ui::CStaticText* label, PixelRect* box) {
    if (!label->text.empty()) {
        DrawTextInside(dc, label->text.c_str(), static_cast<int>(label->text.size()), box, label->format);
    }
}

}  // namespace

// Gets the dialog surface's device context, clipped to the area being redrawn, for drawing a control's text with GDI.
DeviceContext ui::CScreenElement::GetClippedDC(framework::CSurface* surface, int left, int top, int right, int bottom) {
    DeviceContext dc = nullptr;
    ddraw::GetDCChecked(surface, &dc);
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
void ui::CStaticText::Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect&) {
    const PixelRect& rect = this->rect;
    PixelRect box{rect.left + kTextInset, rect.top, rect.right - kTextInset, rect.bottom};
    Intersect(&box, box, clip);
    const DeviceContext dc = ui::gdi::GetClippedDC(this, surface, clip);
    if (SetPaperMode(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineStaticBkMode);
    }

    if (font_type == kFontStaticText) {
        if (highlighted != 0) {
            SelectFontChecked(dc, Dialog_Font(kFontStaticTextSelected), texts::kSelectStaticTextSelectedFont,
                              kLineHighlightFont);
            TextColourChecked(dc, Dialog_Color(kFontStaticTextSelected), texts::kStaticTextSelectedColor,
                              kLineHighlightColour);
        } else {
            SelectFontChecked(dc, Dialog_Font(kFontStaticText), texts::kSelectStaticTextFont, kLinePlainFont);
            TextColourChecked(dc, Dialog_Color(kFontStaticText), texts::kStaticTextColor, kLinePlainColour);
        }
    } else {
        SelectFontChecked(dc, Dialog_Font(font_type), texts::kSelectFontType, kLineTypeFont);
        if (font_type == kFontHeader || font_type == kFontTooltip) {
            const bool header = font_type == kFontHeader;
            const int down = header ? 2 : 1;
            PixelRect shadow{box.left + 1, box.top + down, box.right + 1, box.bottom + down};
            Intersect(&shadow, shadow, clip);
            if (header) {
                TextColourChecked(dc, Dialog_Color(kFontHeaderShadow), texts::kHeaderShadowTextColor,
                                  kLineHeaderShadow);
            } else {
                TextColourChecked(dc, Dialog_Color(kFontTooltipShadow), texts::kTooltipShadowTextColor,
                                  kLineTooltipShadow);
            }
            DrawLabelText(dc, this, &shadow);
        }
        TextColourChecked(dc, Dialog_Color(font_type), texts::kFontTextColor, kLineTypeColour);
    }

    if (has_text_colour != 0) {
        TextColourChecked(dc, text_colour, texts::kOwnTextColor, kLineOwnColour);
    }
    DrawLabelText(dc, this, &box);
    ReleaseDC(surface, dc);
}

// Draws a text view (a scrolling text): its rows group, then the text from the first visible line on, clipped to its
// client area.
void ui::CTextView::Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) {
    ui::CScreenElement* const element = Element();
    const PixelRect box = Overlap(client, clip);
    CScreenGroup::Draw(surface, clip, b);
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, clip);
    if (!IsEmpty(box)) {
        SelectClipBox(dc, box, kLineViewRegion, kLineViewSelectClip, kLineViewDeleteRegion);
        if (SetPaperMode(dc, kTransparent) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineViewBkMode);
        }
        SelectFontChecked(dc, Dialog_Font(kFontStaticText), texts::kSelectStaticTextFont, kLineViewFont);
        TextColourChecked(dc, Dialog_Color(kFontStaticText), texts::kStaticTextColor, kLineViewColour);
        const PixelRect& client = this->client;
        const int scrolled = first_line * line_height;
        PixelRect area{client.left, client.top - scrolled, client.right, client.bottom};
        const auto& text = this->text;
        DrawTextInside(dc, text.c_str(), kWholeText, &area, format);
    }
    element->ReleaseDC(surface, dc);
}

namespace {

constexpr int kLineListRegion = 0x9ee;
constexpr int kLineListSelectClip = 0x9f1;
constexpr int kLineListDeleteRegion = 0x9f4;
constexpr int kLineListBkMode = 0x9f7;
constexpr int kLineSelectedFont = 0x9fe;
constexpr int kLineSelectedColour = 0x9ff;
constexpr int kLineItemFont = 0xa03;
constexpr int kLineItemColour = 0xa04;
constexpr int kLineItemText = 0xa08;

constexpr int kFontListBox = 2;
constexpr int kFontListBoxSelected = 3;

}  // namespace

// Draws a list box: its children (the scroll bar), then the visible items, the selected one in its own font and colour.
void ui::CListBox::Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) {
    // (a list with a fixed range is drawn from its first item)
    const int first = fixed_range != 0 ? 0 : first_visible;
    ui::CScreenElement* const element = Element();
    const PixelRect box = Overlap(text_rect, clip);
    CScreenGroup::Draw(surface, clip, b);
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, clip);
    if (!IsEmpty(box)) {
        SelectClipBox(dc, box, kLineListRegion, kLineListSelectClip, kLineListDeleteRegion);
        if (SetPaperMode(dc, kTransparent) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineListBkMode);
        }
        for (int row = 0;; ++row) {
            const int count = this->items.size();
            const int rows = visible + 1;
            const int rest = count - first;
            // (a list scrolled past its end: the last item in every row, as in the original)
            const int shown = rest >= 0 && rest < rows ? rest : rows;
            if (row >= shown) {
                break;
            }
            if (row == selection - first) {
                SelectFontChecked(dc, Dialog_Font(kFontListBoxSelected), texts::kSelectListBoxSelectedFont,
                                  kLineSelectedFont);
                TextColourChecked(dc, Dialog_Color(kFontListBoxSelected), texts::kListBoxSelectedTextColor,
                                  kLineSelectedColour);
            } else {
                SelectFontChecked(dc, Dialog_Font(kFontListBox), texts::kSelectListBoxFontNoScope, kLineItemFont);
                TextColourChecked(dc, Dialog_Color(kFontListBox), texts::kListBoxTextColor, kLineItemColour);
            }
            const int length = items.At(first + row).size();
            const char* text = items.At(first + row).c_str();
            const PixelRect& itemRect = text_rect;
            const int y = line_height * row + itemRect.top;
            if (DrawTextAt(dc, itemRect.left, y, text, length) == 0) {
                ThrowVerify(texts::kVerifyRetval, kLineItemText);
            }
        }
    }
    element->ReleaseDC(surface, dc);
}

namespace {

constexpr int kLineButtonBkMode = 0x6fa;
constexpr int kLineButtonFont = 0x6fc;
constexpr int kLineButtonExtent = 0x6ff;
constexpr int kLineButtonMetrics = 0x700;
constexpr int kLineButtonShadowColour = 0x70c;
constexpr int kLineButtonShadowText = 0x70f;
constexpr int kLineButtonColour = 0x712;
constexpr int kLineButtonText = 0x715;

constexpr int kFontButtonShadow = 8;
constexpr int kFontWithoutShadow = 10;  // a text button font drawn without a shadow
constexpr int kPressedShift = 2;        // the text moves this far while pressed or checked

void TextOutChecked(DeviceContext dc, int x, int y, const std::string& text, int line) {
    if (DrawTextAt(dc, x, y, text.c_str(), static_cast<int>(text.size())) == 0) {
        ThrowVerify(texts::kVerifyRetval, line);
    }
}

// (a - b) / 2 rounded toward zero.
int HalfDifference(int a, int b) { return Minus(a, b) / 2; }

}  // namespace

// Draws a text button: its image, then its caption centred on it (with a shadow for most fonts), moved while the button
// is held down.
void ui::CTextButton::Draw(framework::CSurface* surface, const PixelRect& area, const PixelRect& b) {
    CImageButton::Draw(surface, area, b);
    ui::CScreenElement* const element = Element();
    const DeviceContext dc = ui::gdi::GetClippedDC(element, surface, area);
    if (SetPaperMode(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineButtonBkMode);
    }
    SelectFontChecked(dc, Dialog_Font(style), texts::kSelectFontId, kLineButtonFont);
    const auto& text = this->text;
    PixelSize extent;
    if (MeasureText(dc, text.c_str(), static_cast<int>(text.size()), &extent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineButtonExtent);
    }
    FontMetrics metrics;
    if (MeasureFont(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineButtonMetrics);
    }
    int x = HalfDifference(area.right - area.left, extent.width) + area.left;
    int y = HalfDifference(area.bottom - area.top, metrics.height) + area.top;
    if (IsPressed() || IsChecked()) {
        x += kPressedShift;
        y += kPressedShift;
    }
    if (style != kFontWithoutShadow) {
        TextColourChecked(dc, Dialog_Color(kFontButtonShadow), texts::kButtonShadowTextColor, kLineButtonShadowColour);
        TextOutChecked(dc, x + 1, y + 1, text, kLineButtonShadowText);
    }
    TextColourChecked(dc, Dialog_Color(style), texts::kFontIdTextColor, kLineButtonColour);
    TextOutChecked(dc, x, y, text, kLineButtonText);
    element->ReleaseDC(surface, dc);
}

S3RE_METHOD(0x00415cd0, ui::CScreenElement::GetClippedDC);
S3RE_METHOD(0x004212b0, ui::CTextView::Draw);
S3RE_METHOD(0x0041f700, ui::CListBox::Draw);
S3RE_METHOD(0x0041b980, ui::CTextButton::Draw);
S3RE_METHOD(0x0041ca70, ui::CStaticText::Draw);

}  // namespace s3re::game
