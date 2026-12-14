// The GDI text drawing of the dialog controls (Dirk\dialog.cpp, wip/dialog-r10).
// The VERIFY checks and the DC helpers are described in ui_dialog_gdi.h.
//
// CScreenElement::GetClippedDC (0x00415cd0): thiscall (`this` unused;
//   surface, RECT clip by value) ret 14h: the surface's DC (GetDC retry
//   loop, "CSurface::DDGetDC"), a clip region of `clip` (CreateRectRgn,
//   VERIFY "hRGN != NULL" line 0x194), selected into the DC (SelectClipRgn,
//   "retval != ERROR" line 0x197) and deleted again (DeleteObject, "retval"
//   line 0x19a). The messages' allocator byte is the low byte of `surface`.
//   EAX = the DC.
// CStaticText::Draw (0x0041ca70; vtable slot 10, this = the element): (surface,
//   const RECT* clip, b) ret 0Ch: the text box = the element rect inset by
//   2 on the left and right, clipped (IntersectRect); GetClippedDC(surface,
//   *clip); SetBkMode TRANSPARENT (VERIFY "retval", 0x772). Font type
//   (+0x40) 5 (static text): Dialog font and colour 6 when highlighted
//   (+0x38), otherwise 5 (lines 0x778/0x779, 0x77d/0x77e). Any other font
//   type t: font t (0x783); t = 7 (a header) first draws the text as a
//   shadow at (+1, +2) in colour 11 (0x78e), t = 12 (a tooltip) at (+1, +1)
//   in colour 13 (0x79c), each shadow box clipped and drawn only for a
//   non-empty text; then colour t (0x7a2). Then the own text colour (+0x24)
//   when +0x20 is set (0x7a6; this message's allocator byte is the low byte
//   of `clip`, the others' that of `surface`), DrawTextA of a non-empty
//   text (its buffer or the shared empty one) in the box with the format
//   +0x3c, and CScreenElement::ReleaseDC(surface, dc). EAX = ReleaseDC's.
// CTextView::Draw (0x004212b0; slot 10 through a thunk; this = the text view
//   + 0x434, its fields before it): (surface, const RECT* clip, b) ret 0Ch:
//   the text box = CScreenElement::IntersectRects 0x415b20(client rect
//   (this - 0x44), clip) of the element (vbptr this - 0x430); CScreenGroup::
//   Draw 0x417480 of the rows group (this - 0x37c) with (surface, clip, b);
//   GetClippedDC(surface, *clip); unless the box is empty (IsRectEmpty): a
//   clip region of the box (CreateRectRgn 0xaf7, SelectClipRgn 0xafa,
//   DeleteObject 0xafd), SetBkMode TRANSPARENT (0xb00), Dialog font 5
//   (0xb03) and colour 5 (0xb04; that message's allocator byte is the low
//   byte of `clip`, the others' that of `surface`), DrawTextA of the whole
//   text (this - 0x24, length -1) in the client rect moved up by first line
//   (this - 0x34) * line height (this - 0x28) with the format (this - 0xc).
//   Then CScreenElement::ReleaseDC(surface, dc). EAX = ReleaseDC's.
// CListBox::Draw (0x0041f700; slot 10; this = the list box's element part,
//   its fields before it): (surface, const RECT* clip, b) ret 0Ch: the first
//   item drawn = 0 when the byte this - 0x54 is set, otherwise the first
//   visible (this - 0x34); the box = IntersectRects(item rect (this - 0x48),
//   clip) of the element (vbptr this - 0x440); CScreenGroup::Draw of the
//   group (this - 0x38c) with (surface, clip, b); GetClippedDC; unless the
//   box is empty: a clip region of it (lines 0x9ee, 0x9f1, 0x9f4),
//   TRANSPARENT (0x9f7), then for i = 0 while i < min(visible rows (this -
//   0x30) + 1, items (this - 0x10) - first) (unsigned, re-read every row):
//   Dialog font and colour 3 for the selected item (this - 0x2c), otherwise
//   2 (0x9fe/0x9ff, 0xa03/0xa04); TextOutA at (item rect left, item rect
//   top + line height (this - 0x50) * i) of item first + i (the string
//   vector at this - 0x24, its index through IndexCheck 0x428c80 twice:
//   length, then text) (0xa08). All messages' allocator bytes are
//   uninitialized. Then CScreenElement::ReleaseDC. EAX = ReleaseDC's.
// CTextButton::Draw (0x0041b980; slot 10; this = the element part, its
//   fields before it): (surface, const RECT* area, b) ret 0Ch: CImageButton::
//   Draw 0x41ad70 (this - 0x14) with the same arguments; GetClippedDC(surface,
//   *area) of the element (vbptr this - 0x70); TRANSPARENT (0x6fa); the
//   button's Dialog font (id this - 8; 0x6fc); the text's (this - 0x18)
//   extent (GetTextExtentPoint32A, 0x6ff) and the font's metrics
//   (GetTextMetricsA, 0x700); the text centred in `area` (x = left + (width
//   - cx) / 2, y = top + (height - tmHeight) / 2, signed halving), 2 pixels
//   right and down while pressed or checked (CButton::IsPressed 0x41a990 /
//   IsChecked 0x41a9a0 on this - 0x74). Unless the font id is 10: a shadow
//   at (+1, +1) in Dialog colour 8 (0x70c, TextOutA 0x70f). Then colour =
//   the font id (0x712) and TextOutA (0x715). All messages' allocator bytes
//   are uninitialized. EAX = CScreenElement::ReleaseDC's.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/ui_dialog_gdi.h"
#include "hooks.h"

#include <windows.h>

#include <cstdint>

#include "msvc6/string.h"

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
RECT* __fastcall CScreenElement_IntersectRects(void*, void*, RECT* out, const RECT* a, const RECT* b);
std::uint32_t __fastcall CScreenGroup_Draw(void* self, void*, std::uint32_t surface, const RECT* rectA,
                                           const RECT* rectB);
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(std::uintptr_t self, void*);
// ui/ui_image_draws.cpp
std::uint32_t __fastcall CImageButton_Draw(std::uintptr_t self, void*, std::uintptr_t surface, const RECT* clip,
                                           std::uint32_t b);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);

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

constexpr std::uintptr_t kIntersectRects = 0x00415b20;  // CScreenElement::IntersectRects (ours)
constexpr std::uintptr_t kGroupDraw = 0x00417480;       // CScreenGroup::Draw (ours)
constexpr std::int32_t kWholeText = -1;                 // DrawTextA's length: up to the zero


// The virtual base: `this` + delta + vbtable[1], the vbptr at `this` + delta.
std::uintptr_t VirtualBase(std::uintptr_t self, std::int32_t delta) {
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(self + delta);
    return self + delta + vbtable[1];
}

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: fields before a virtual base, see the header
    return *reinterpret_cast<T*>(self + offset);
}

// CTextView::Draw's `this` relative fields.
namespace tvd {
constexpr std::int32_t kVbPtr = -0x430;
constexpr std::int32_t kRowsGroup = -0x37c;
constexpr std::int32_t kClientRect = -0x44;
constexpr std::int32_t kFirstLine = -0x34;
constexpr std::int32_t kLineHeight = -0x28;
constexpr std::int32_t kText = -0x24;
constexpr std::int32_t kFormat = -0xc;
}  // namespace tvd

// A clip region of `box` selected into the DC (GetClippedDC's code, with
// the callers' own lines).
void SelectClipBox(HDC dc, const RECT& box, std::uint32_t lineRegion, std::uint32_t lineSelect,
                   std::uint32_t lineDelete, std::uint32_t allocator) {
    void* region = g_importCreateRectRgn.get()(box.left, box.top, box.right, box.bottom);
    if (region == nullptr) {
        ThrowVerify(texts::kRegionNotNull, lineRegion, allocator);
    }
    if (g_importSelectClipRgn.get()(dc, region) == kRegionError) {
        ThrowVerify(texts::kRetvalNotError, lineSelect, allocator);
    }
    if (g_importDeleteObject.get()(region) == 0) {
        ThrowVerify(texts::kVerifyRetval, lineDelete, allocator);
    }
}  // the text box is this much narrower on each side

void SelectFontChecked(HDC dc, std::uint32_t font, const char* expression, std::uint32_t line,
                       std::uint32_t allocator) {
    if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(font)) == nullptr) {
        ThrowVerify(expression, line, allocator);
    }
}

void TextColourChecked(HDC dc, std::uint32_t colour, const char* expression, std::uint32_t line,
                       std::uint32_t allocator) {
    if (g_importSetTextColor.get()(dc, colour) == kClrInvalid) {
        ThrowVerify(expression, line, allocator);
    }
}

void DrawLabelText(HDC dc, const ui::CStaticText* label, RECT* box) {
    if (label->text.len != 0) {
        g_importDrawTextA.get()(dc, Chars(label->text), static_cast<std::int32_t>(label->text.len), box, label->format);
    }
}

}  // namespace

// Purpose: Gets the dialog surface's device context, clipped to the area
// being redrawn, for drawing a control's text with GDI.
HDC __fastcall CScreenElement_GetClippedDC(std::uintptr_t, void*, std::uint32_t surface, std::int32_t left,
                                           std::int32_t top, std::int32_t right, std::int32_t bottom) {
    HDC dc = nullptr;
    SurfaceGetDC(reinterpret_cast<Surface*>(surface), &dc);
    void* region = g_importCreateRectRgn.get()(left, top, right, bottom);
    if (region == nullptr) {
        ThrowVerify(texts::kRegionNotNull, kLineClipRegion, surface);
    }
    if (g_importSelectClipRgn.get()(dc, region) == kRegionError) {
        ThrowVerify(texts::kRetvalNotError, kLineSelectClip, surface);
    }
    if (g_importDeleteObject.get()(region) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineDeleteRegion, surface);
    }
    return dc;
}

// Purpose: Draws a text label: its text in the font and colour of its type
// (headers and tooltips with a shadow), or in its own colour.
std::int32_t __fastcall CStaticText_Draw(ui::CStaticText* self, void*, std::uint32_t surface, const RECT* clip,
                                         std::uint32_t) {
    const auto element = reinterpret_cast<std::uintptr_t>(self);
    const std::uint32_t allocator = surface;
    const RECT& rect = self->element.rect;
    RECT box{rect.left + kTextInset, rect.top, rect.right - kTextInset, rect.bottom};
    IntersectRect(&box, &box, clip);
    const HDC dc = GetClippedDC(element, surface, *clip);
    if (g_importSetBkMode.get()(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineStaticBkMode, allocator);
    }

    if (self->font_type == kFontStaticText) {
        if (self->unk38 != 0) {
            SelectFontChecked(dc, Font(kFontStaticTextSelected), texts::kSelectStaticTextSelectedFont,
                              kLineHighlightFont, allocator);
            TextColourChecked(dc, Color(kFontStaticTextSelected), texts::kStaticTextSelectedColor,
                              kLineHighlightColour, allocator);
        } else {
            SelectFontChecked(dc, Font(kFontStaticText), texts::kSelectStaticTextFont, kLinePlainFont, allocator);
            TextColourChecked(dc, Color(kFontStaticText), texts::kStaticTextColor, kLinePlainColour, allocator);
        }
    } else {
        SelectFontChecked(dc, Font(self->font_type), texts::kSelectFontType, kLineTypeFont, allocator);
        if (self->font_type == kFontHeader || self->font_type == kFontTooltip) {
            const bool header = self->font_type == kFontHeader;
            const std::int32_t down = header ? 2 : 1;
            RECT shadow{box.left + 1, box.top + down, box.right + 1, box.bottom + down};
            IntersectRect(&shadow, &shadow, clip);
            if (header) {
                TextColourChecked(dc, Color(kFontHeaderShadow), texts::kHeaderShadowTextColor, kLineHeaderShadow,
                                  allocator);
            } else {
                TextColourChecked(dc, Color(kFontTooltipShadow), texts::kTooltipShadowTextColor, kLineTooltipShadow,
                                  allocator);
            }
            DrawLabelText(dc, self, &shadow);
        }
        TextColourChecked(dc, Color(self->font_type), texts::kFontTextColor, kLineTypeColour, allocator);
    }

    if (self->unk20 != 0) {
        TextColourChecked(dc, self->text_colour, texts::kOwnTextColor, kLineOwnColour,
                          static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(clip)));
    }
    DrawLabelText(dc, self, &box);
    return ElementReleaseDC(element, surface, dc);
}

// Purpose: Draws a text view (a scrolling text): its rows group, then the
// text from the first visible line on, clipped to its client area.
std::int32_t __fastcall CTextView_Draw(std::uintptr_t self, void*, std::uint32_t surface, const RECT* clip,
                                       std::uint32_t b) {
    const std::uintptr_t element = VirtualBase(self, tvd::kVbPtr);
    RECT clipped;
    const RECT box = *S3RE_CALL(kIntersectRects, CScreenElement_IntersectRects)(
        reinterpret_cast<void*>(element), nullptr, &clipped, &Field<RECT>(self, tvd::kClientRect), clip);
    S3RE_CALL(kGroupDraw, CScreenGroup_Draw)(reinterpret_cast<void*>(self + tvd::kRowsGroup), nullptr, surface, clip,
                                             reinterpret_cast<const RECT*>(b));
    const HDC dc = GetClippedDC(element, surface, *clip);
    if (IsRectEmpty(&box) == 0) {
        SelectClipBox(dc, box, kLineViewRegion, kLineViewSelectClip, kLineViewDeleteRegion, surface);
        if (g_importSetBkMode.get()(dc, kTransparent) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineViewBkMode, surface);
        }
        SelectFontChecked(dc, Font(kFontStaticText), texts::kSelectStaticTextFont, kLineViewFont, surface);
        TextColourChecked(dc, Color(kFontStaticText), texts::kStaticTextColor, kLineViewColour,
                          static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(clip)));
        const RECT& client = Field<RECT>(self, tvd::kClientRect);
        const std::uint32_t scrolled = static_cast<std::uint32_t>(Field<std::int32_t>(self, tvd::kFirstLine)) *
                                       static_cast<std::uint32_t>(Field<std::int32_t>(self, tvd::kLineHeight));
        RECT area{client.left, static_cast<LONG>(static_cast<std::uint32_t>(client.top) - scrolled), client.right,
                  client.bottom};
        const auto& text = Field<msvc6::String>(self, tvd::kText);
        g_importDrawTextA.get()(dc, Chars(text), kWholeText, &area, Field<std::uint32_t>(self, tvd::kFormat));
    }
    return ElementReleaseDC(element, surface, dc);
}

namespace {

// CListBox::Draw's `this` relative fields.
namespace lbd {
constexpr std::int32_t kVbPtr = -0x440;
constexpr std::int32_t kGroup = -0x38c;
constexpr std::int32_t kAlwaysFromTop = -0x54;  // byte: draw from the first item (probably a dropdown's list)
constexpr std::int32_t kLineHeight = -0x50;
constexpr std::int32_t kItemRect = -0x48;
constexpr std::int32_t kFirstVisible = -0x34;
constexpr std::int32_t kVisibleRows = -0x30;
constexpr std::int32_t kSelection = -0x2c;
constexpr std::int32_t kItems = -0x24;          // WCValOrderedVector<std::string>
constexpr std::int32_t kItemCount = -0x10;
}  // namespace lbd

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

constexpr std::uintptr_t kStringVectorIndexCheck = 0x00428c80;  // WCValOrderedVector<string>::IndexCheck (ours)

// The Watcom vector of the items: its element array at +8.
#pragma pack(push, 1)
struct StringVector {
    std::uint32_t vtable;
    std::uint32_t unk04;
    msvc6::String* items;  // 0x08
};
#pragma pack(pop)


const msvc6::String& Item(StringVector* items, std::uint32_t index) {
    return items->items[S3RE_CALL(kStringVectorIndexCheck, WCValOrderedVector_String_IndexCheck)(
        reinterpret_cast<watcom::VectorBase*>(items), nullptr, index)];
}

}  // namespace

// Purpose: Draws a list box: its children (the scroll bar), then the
// visible items, the selected one in its own font and colour.
std::int32_t __fastcall CListBox_Draw(std::uintptr_t self, void*, std::uint32_t surface, const RECT* clip,
                                      std::uint32_t b) {
    const std::uint32_t first = Field<std::uint8_t>(self, lbd::kAlwaysFromTop) != 0
                                    ? 0
                                    : Field<std::uint32_t>(self, lbd::kFirstVisible);
    const std::uintptr_t element = VirtualBase(self, lbd::kVbPtr);
    RECT clipped;
    const RECT box = *S3RE_CALL(kIntersectRects, CScreenElement_IntersectRects)(
        reinterpret_cast<void*>(element), nullptr, &clipped, &Field<RECT>(self, lbd::kItemRect), clip);
    S3RE_CALL(kGroupDraw, CScreenGroup_Draw)(reinterpret_cast<void*>(self + lbd::kGroup), nullptr, surface, clip,
                                             reinterpret_cast<const RECT*>(b));
    const HDC dc = GetClippedDC(element, surface, *clip);
    if (IsRectEmpty(&box) == 0) {
        SelectClipBox(dc, box, kLineListRegion, kLineListSelectClip, kLineListDeleteRegion, 0);
        if (g_importSetBkMode.get()(dc, kTransparent) == 0) {
            ThrowVerify(texts::kVerifyRetval, kLineListBkMode, 0);
        }
        auto* items = &Field<StringVector>(self, lbd::kItems);
        for (std::uint32_t row = 0;; ++row) {
            const std::uint32_t count = Field<std::uint32_t>(self, lbd::kItemCount);
            const std::uint32_t rows = Field<std::uint32_t>(self, lbd::kVisibleRows) + 1;
            const std::uint32_t shown = rows < count - first ? rows : count - first;
            if (row >= shown) {
                break;
            }
            if (row == Field<std::uint32_t>(self, lbd::kSelection) - first) {
                SelectFontChecked(dc, Font(kFontListBoxSelected), texts::kSelectListBoxSelectedFont,
                                  kLineSelectedFont, 0);
                TextColourChecked(dc, Color(kFontListBoxSelected), texts::kListBoxSelectedTextColor,
                                  kLineSelectedColour, 0);
            } else {
                SelectFontChecked(dc, Font(kFontListBox), texts::kSelectListBoxFontNoScope, kLineItemFont, 0);
                TextColourChecked(dc, Color(kFontListBox), texts::kListBoxTextColor, kLineItemColour, 0);
            }
            const std::uint32_t length = Item(items, first + row).len;
            const char* text = Chars(Item(items, first + row));
            const RECT& itemRect = Field<RECT>(self, lbd::kItemRect);
            const std::uint32_t y = static_cast<std::uint32_t>(Field<std::int32_t>(self, lbd::kLineHeight)) * row +
                                    static_cast<std::uint32_t>(itemRect.top);
            if (g_importTextOutA.get()(dc, itemRect.left, static_cast<std::int32_t>(y), text,
                                       static_cast<std::int32_t>(length)) == 0) {
                ThrowVerify(texts::kVerifyRetval, kLineItemText, 0);
            }
        }
    }
    return ElementReleaseDC(element, surface, dc);
}

namespace {

// CTextButton::Draw's `this` relative fields.
namespace tbd {
constexpr std::int32_t kButton = -0x74;       // the CButton part (IsPressed / IsChecked)
constexpr std::int32_t kVbPtr = -0x70;
constexpr std::int32_t kImageButton = -0x14;  // the CImageButton part (its Draw)
constexpr std::int32_t kText = -0x18;
constexpr std::int32_t kFont = -0x8;          // the Dialog font and colour id
}  // namespace tbd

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
constexpr std::int32_t kPressedShift = 2;          // the text moves this far while pressed or checked

constexpr std::uintptr_t kImageButtonDraw = 0x0041ad70;  // CImageButton::Draw (ours)
constexpr std::uintptr_t kButtonIsPressed = 0x0041a990;  // CButton::IsPressed (ours)
constexpr std::uintptr_t kButtonIsChecked = 0x0041a9a0;  // CButton::IsChecked (ours)

using ButtonFlagFn = bool(__fastcall*)(std::uintptr_t self, void* edx);

void TextOutChecked(HDC dc, std::int32_t x, std::int32_t y, const msvc6::String& text, std::uint32_t line) {
    if (g_importTextOutA.get()(dc, x, y, Chars(text), static_cast<std::int32_t>(text.len)) == 0) {
        ThrowVerify(texts::kVerifyRetval, line, 0);
    }
}

// (a - b) / 2 rounded toward zero, as cdq; sub eax, edx; sar eax, 1.
std::int32_t HalfDifference(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)) / 2;
}

}  // namespace

// Purpose: Draws a text button: its image, then its caption centred on it
// (with a shadow for most fonts), moved while the button is held down.
std::int32_t __fastcall CTextButton_Draw(std::uintptr_t self, void*, std::uint32_t surface, const RECT* area,
                                         std::uint32_t b) {
    S3RE_CALL(kImageButtonDraw, CImageButton_Draw)(self + tbd::kImageButton, nullptr, surface, area, b);
    const std::uintptr_t element = VirtualBase(self, tbd::kVbPtr);
    const HDC dc = GetClippedDC(element, surface, *area);
    if (g_importSetBkMode.get()(dc, kTransparent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineButtonBkMode, 0);
    }
    SelectFontChecked(dc, Font(Field<std::uint32_t>(self, tbd::kFont)), texts::kSelectFontId, kLineButtonFont, 0);
    const auto& text = Field<msvc6::String>(self, tbd::kText);
    SIZE extent;
    if (g_importGetTextExtentPoint32A.get()(dc, Chars(text), static_cast<std::int32_t>(text.len), &extent) == 0) {
        ThrowVerify(texts::kVerifyRetval, kLineButtonExtent, 0);
    }
    TEXTMETRICA metrics;
    if (g_importGetTextMetricsA.get()(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineButtonMetrics, 0);
    }
    std::int32_t x = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(HalfDifference(area->right - area->left, extent.cx)) +
        static_cast<std::uint32_t>(area->left));
    std::int32_t y = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(HalfDifference(area->bottom - area->top, metrics.tmHeight)) +
        static_cast<std::uint32_t>(area->top));
    if (static_cast<std::uint8_t>(S3RE_CALL(kButtonIsPressed, CButton_IsPressed)(
            reinterpret_cast<const ButtonFields*>(self + tbd::kButton), nullptr)) != 0 ||
        S3RE_CALL_AS(kButtonIsChecked, CButton_IsChecked, ButtonFlagFn)(self + tbd::kButton, nullptr)) {
        x += kPressedShift;
        y += kPressedShift;
    }
    if (Field<std::uint32_t>(self, tbd::kFont) != kFontWithoutShadow) {
        TextColourChecked(dc, Color(kFontButtonShadow), texts::kButtonShadowTextColor, kLineButtonShadowColour, 0);
        TextOutChecked(dc, x + 1, y + 1, text, kLineButtonShadowText);
    }
    TextColourChecked(dc, Color(Field<std::uint32_t>(self, tbd::kFont)), texts::kFontIdTextColor, kLineButtonColour,
                      0);
    TextOutChecked(dc, x, y, text, kLineButtonText);
    return ElementReleaseDC(element, surface, dc);
}

using GetClippedDCHookFn = HDC(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface, std::int32_t left,
                                            std::int32_t top, std::int32_t right, std::int32_t bottom);
using StaticTextDrawFn = std::int32_t(__fastcall*)(ui::CStaticText* self, void* edx, std::uint32_t surface,
                                                   const RECT* clip, std::uint32_t b);

S3RE_HOOK(0x00415cd0, CScreenElement_GetClippedDC, GetClippedDCHookFn, Original_CScreenElement_GetClippedDC,
          CScreenElement_GetClippedDC);
using TextViewDrawFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface,
                                                 const RECT* clip, std::uint32_t b);
S3RE_HOOK(0x004212b0, CTextView_Draw, TextViewDrawFn, Original_CTextView_Draw, CTextView_Draw);
using ListBoxDrawFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface,
                                                const RECT* clip, std::uint32_t b);
S3RE_HOOK(0x0041f700, CListBox_Draw, ListBoxDrawFn, Original_CListBox_Draw, CListBox_Draw);
S3RE_HOOK(0x0041b980, CTextButton_Draw, ListBoxDrawFn, Original_CTextButton_Draw, CTextButton_Draw);
S3RE_HOOK(0x0041ca70, CStaticText_Draw, StaticTextDrawFn, Original_CStaticText_Draw, CStaticText_Draw);

}  // namespace s3re::game
