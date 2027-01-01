// Small members of the UI controls: drawing, enabling, tooltips, places after a resize, the list view's columns.
// Layouts in re/ui_classes.md.

#include "game/ui/screen_element.h"
#include "game/ui/ui_constant_slots.h"
#include "game/strings.h"
#include "game/framework/surface_access.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/ui_message.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "msvc6/address_number.h"

#include <bit>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

// The parts of the controls these members use, each anchored where the
// member's `this` points (the field offsets in the comments are from it;
// the ones other files need are in game/ui/ui_control_fields.h).

using Thiscall0 = std::uint32_t (*)(std::uintptr_t);

using Message = ui::Message;

constexpr std::uint32_t kScrollArrowHeight = 12;  // the scroll bar's arrow buttons
constexpr std::int32_t kDropButtonWidth = 12;     // the dropdown's and up-down's buttons
constexpr std::int32_t kDropFieldGap = 14;        // the dropdown's field ends 14 before the right edge
constexpr std::int32_t kDropListOverhang = 4;     // the drop list reaches 4 left of the field
constexpr std::int32_t kDropListRightInset = 10;
constexpr std::int32_t kDropListTop = 2;  // below the field
constexpr std::int32_t kDropListBottom = 40;

using ddraw::BltFx;
constexpr std::uint32_t kBltColourFill = 0x400;  // DDBLT_COLORFILL

// SetRect on a member control's element.
std::uint32_t PlaceMember(ui::CScreenElement* element, std::int32_t left, std::int32_t top, std::int32_t right,
                          std::int32_t bottom) {
    const PixelRect rect{left, top, right, bottom};
    return element->SetRect(&rect);
}

}  // namespace

// Draws a control (its element part's DrawRect).
std::uint32_t ui::CControl::Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) {
    return Element()->CScreenElement::Draw(surface, a, b);
}

// Enables or disables a control (buttons, edit fields).
std::uint32_t ui::CControl::SetEnabled(std::uint32_t enabled) {
    disabled = static_cast<std::uint8_t>(enabled) == 0 ? 1 : 0;
    return disabled;
}

// Sets the text id of a control's tooltip (0: none).
void ui::CControl::SetTooltipTextId(std::uint32_t textId) {
    if (textId == 0) {
        tooltip_text.clear();
        return;
    }
    // GraphicsData takes no arguments (`mov eax, [g]; ret`); the original
    // pushes TextAddress's two arguments before calling it.
    auto* graphics = Dialog_GraphicsData();
    const char* const text = (graphics)->TextAddress(textId, 0xFFFFFFFFu);
    tooltip_text = OrEmpty(text);
}

// Whether a screen has UI messages waiting.
std::uint32_t ui::CScreen::HasQueuedMessages() const { return messages.empty() ? 0 : 1; }

// Left click on an edit field: a disabled one ignores it, an enabled one handles it as a control (focus, tooltip).
std::uint32_t ui::CEditControl::OnLButtonDown(Message message) {
    if (disabled != 0) {
        return CScreenElement_OnLButtonDown(Element(), message);
    }
    return CControl::OnLButtonDown(message);
}

// Moves a vertical scroll bar: its group moves, and the track between the arrow buttons follows.
std::uint32_t CVScrollBar::OnMoved(const PixelRect* rect, const std::int32_t* delta) {
    CScreenGroup::OnMoved(rect, delta);
    PixelRect& track = this->track;
    const PixelRect moved = *rect;
    track.left = moved.left;
    track.top = moved.top + kScrollArrowHeight;
    track.right = moved.right;
    track.bottom = moved.bottom - kScrollArrowHeight;
    return static_cast<std::uint32_t>(track.top);
}

// Sets a dropdown's "transparent" flag (its group), keeping its edit field opaque.
std::uint32_t CDropdown::SetFlag1F(std::uint32_t flag) {
    const std::uint32_t result = CScreenGroup::SetFlag1F(flag);
    Element()->flag1f = 0;
    return result;
}

// The height of a list view's header row (0 when hidden).
std::uint32_t ui::CListView::GetHeaderHeight() const { return headers_shown != 0 ? header_height : 0; }

// Places a list view column (and its header text) at x.
void ListColumn::SetPosition(std::uint32_t x, std::uint32_t y, std::uint32_t height) {
    this->x = x;
    if (header == nullptr) {
        return;
    }
    PixelRect rect;
    rect.left = static_cast<std::int32_t>(x);
    rect.top = static_cast<std::int32_t>(y);
    rect.right = static_cast<std::int32_t>(width + x);
    rect.bottom = static_cast<std::int32_t>(y + height);
    header->SetRect(&rect);
}

// Constructors of the static picture controls (a GUI image, a GFX frame, a colour-indexed frame).
ui::CStaticImage::CStaticImage(const PixelRect* place, std::uint32_t picture) : CStaticControl(place), image(picture) {}
ui::CStaticFrame::CStaticFrame(const PixelRect* place, std::uint32_t gfxFile, std::uint32_t gfxFrame)
    : CStaticControl(place), file(gfxFile), frame(gfxFrame) {}
ui::CStaticColorIndexedFrame::CStaticColorIndexedFrame(const PixelRect* place, std::uint32_t gfxFile,
                                                       std::uint32_t gfxFrame, std::uint32_t palette)
    : CStaticControl(place), file(gfxFile), frame(gfxFrame), colour(palette) {}

// A vertical scroll bar was resized: places its arrow buttons at the ends and the track between them.
std::uint32_t CVScrollBar::OnResized(const PixelRect* rect, const std::int32_t* /*delta*/) {
    const std::int32_t arrow = static_cast<std::int32_t>(kScrollArrowHeight);
    PlaceMember(buttons[0].button.Element(), rect->left, rect->top, rect->right, rect->top + arrow);
    PlaceMember(buttons[1].button.Element(), rect->left, rect->bottom - arrow, rect->right, rect->bottom);
    PixelRect& track = this->track;
    const PixelRect now = *rect;
    track.left = now.left;
    track.top = now.top + arrow;
    track.right = now.right;
    track.bottom = now.bottom - arrow;
    return static_cast<std::uint32_t>(track.top);
}

// A dropdown was resized: places its edit field, its button and its (closed) drop list.
std::uint32_t CDropdown::OnResized(const PixelRect* rect, const std::int32_t* /*delta*/) {
    PlaceMember(edit.Element(), rect->left, rect->top, rect->right - kDropFieldGap, rect->bottom);
    PlaceMember(arrow.Element(), rect->right - kDropButtonWidth, rect->top, rect->right, rect->bottom);
    return PlaceMember(list.Element(), rect->left - kDropListOverhang, rect->bottom + kDropListTop,
                       rect->right - kDropListRightInset, rect->bottom + kDropListBottom);
}

// An up-down control was resized: its number field on the left, the up and down buttons stacked on the right.
std::uint32_t CUpDown::OnResized(const PixelRect* rect, const std::int32_t* /*delta*/) {
    PlaceMember(&text, rect->left, rect->top, rect->right - kDropButtonWidth, rect->bottom);
    const std::int32_t upMiddle = (rect->top + rect->bottom) / 2;
    PlaceMember(up.Element(), rect->right - kDropButtonWidth, rect->top, rect->right, upMiddle);
    const std::int32_t downMiddle = (rect->top + rect->bottom) / 2;
    return PlaceMember(down.Element(), rect->right - kDropButtonWidth, downMiddle, rect->right, rect->bottom);
}

// Releases the text; ~CControl follows.
// 0x421f50
ui::CEditControl::~CEditControl() noexcept(false) = default;

// Draws a list view: its frame, header, border and the visible rows (clipped to the client area).
std::uint32_t ui::CListView::Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) {
    const auto* clip = a;
    Element()->CScreenElement::Draw(surface, clip, b);
    if (headers_shown != 0) {
        header_group.Element()->DrawClipped(surface, clip);
    }
    if (scroll_bar_shown != 0) {
        const PixelRect* const frame = scroll_bar.Element()->Rect();
        PixelRect inside;
        const PixelRect* const part = Element()->IntersectRects(&inside, frame, clip);
        scroll_bar.Element()->DrawClipped(surface, part);
    }
    PixelRect client;
    const PixelRect rows = *this->Element()->IntersectRects(&client, &this->client, clip);
    return CScreenGroup::Draw(surface, &rows, b);
}

// Fills a list view's background: the rows group's, then the client area in the list's colour (nothing for a
// transparent list).
std::uint32_t ui::CListView::FillBackground(framework::CSurface* surface, const PixelRect* rect) {
    if (Element()->flag1f != 0) {
        return 0;
    }
    PixelRect client;
    const PixelRect area = *this->Element()->IntersectRects(&client, &this->client, rect);
    CScreenGroup::FillBackground(surface, rect);
    BltFx fx;
    fx.size = sizeof(BltFx);
    fx.fill_colour = background_colour;
    return surface->DDBlt(&area, nullptr, nullptr, kBltColourFill, &fx);
}

// Moves 16-bit characters inside a wide-character buffer (the edit field's text when inserting or deleting).
char16_t* UI_MoveWords(char16_t* to, const char16_t* from, std::uint32_t count) {
    if (from < to && to < from + count) {
        for (std::uint32_t i = count; i > 0; --i) {
            to[i - 1] = from[i - 1];
        }
        return to;
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        to[i] = from[i];
    }
    return to;
}

S3RE_METHOD(0x004187d0, ui::CControl::Draw);
S3RE_METHOD(0x00418810, ui::CControl::SetEnabled);
S3RE_METHOD(0x00418330, ui::CControl::SetTooltipTextId);
S3RE_METHOD(0x00417f50, ui::CScreen::HasQueuedMessages);
S3RE_METHOD(0x00419b30, ui::CEditControl::OnLButtonDown);
S3RE_METHOD(0x0041e9e0, CVScrollBar::OnMoved);
S3RE_METHOD(0x00422490, CDropdown::SetFlag1F);
S3RE_METHOD(0x00424590, ui::CListView::GetHeaderHeight);
S3RE_METHOD(0x00427650, ListColumn::SetPosition);
S3RE_METHOD(0x0041d7a0, ui::CStaticImage::CStaticImage);
S3RE_METHOD(0x0041d960, ui::CStaticFrame::CStaticFrame);
S3RE_METHOD(0x0041db90, ui::CStaticColorIndexedFrame::CStaticColorIndexedFrame);
S3RE_FUNCTION(0x00418cf0, UI_MoveWords);
S3RE_METHOD(0x0041e940, CVScrollBar::OnResized);
S3RE_METHOD(0x004224c0, CDropdown::OnResized);
S3RE_METHOD(0x00422d90, CUpDown::OnResized);
S3RE_METHOD(0x004267c0, ui::CListView::Draw);
S3RE_METHOD(0x004273f0, ui::CListView::FillBackground);

}  // namespace s3re::game
