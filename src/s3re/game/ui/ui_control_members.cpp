// Small members of the UI controls (Dirk\dialog.cpp; layouts in
// re/ui_classes.md). All thiscall; "this" is the CScreenElement part (the
// virtual base) unless noted, so the controls' own fields sit before it.
//
// CControl::Draw (0x004187d0): (surface, rect A, rect B) ret 0xc:
//   CScreenElement::DrawRect 0x415af0 on the virtual base (this - 0x38 +
//   vbtable[1]); EAX = its.
// CControl::SetEnabled (0x00418810; CControl's own vtable slot 0, this = the
//   control): (bool) ret 4: disabled (+0xc) = !enabled. EAX: AL = the new
//   byte, the rest is the caller's (both callers overwrite EAX); ours
//   returns the byte zero-extended.
// CControl::SetTooltipTextId (0x00418330; this = the control): (text id)
//   ret 4: id 0: the tooltip text (+0x10) = "" (0x7a7868); otherwise
//   Dialog::GraphicsData 0x4168c0 on the virtual base (this + 4 +
//   vbtable[1]; it takes no arguments, the original pushes TextAddress's
//   (id, -1) before calling it), CGraphicsData::TextAddress 0x5faaa0(id, -1)
//   on its result, and that
//   text assigned (std::string assign_cstr_or_empty 0x413d70). EAX = the
//   assign's.
// CScreen::HasQueuedMessages (0x00417f50; this = the screen): EAX = (the
//   message count +0x84 != 0).
// CEditControl::OnLButtonDown (0x00419b30): (message by value, 20 bytes)
//   ret 0x14: disabled (this-0x64 != 0): the base handler on the virtual
//   base (0x415c80; `xor al, al`), else CControl's handler 0x418380 (this -
//   0x34) with the message. EAX = the handler's. (The second branch,
//   0x419b5f, is listed as a function start of its own: not a real one.)
// CVScrollBar::OnMoved (0x0041e9e0): (rect*, delta) ret 8:
//   CScreenGroup::OnMoved 0x417ab0 (this - 0x23c), then the inner rect
//   (this-0x24) = rect with top + 12 and bottom - 12 (the arrow buttons).
//   EAX = the new top.
// CDropdown::SetFlag1F (0x00422490): (flag) ret 4: CScreenGroup::SetFlag1F
//   0x417be0 (this - 0x5b4), then flag1f (+0x1f) of the edit field's
//   CScreenElement (its vbptr at this-0x668) cleared, so the field stays
//   opaque. EAX = SetFlag1F's.
// CListView::GetHeaderHeight (0x00424590; this = the list view): the header
//   height (+0x180) when headers are shown (+0x4f2), else 0.
// CListView::CColumn (0x20 bytes) and CLine (0x14 bytes): copy constructors
//   (0x004275a0, 0x004277a0) and assignments (0x00427600, 0x00427800; a
//   self-assignment does nothing) copy the fields and take the owned
//   pointer (+0x1c header text / +0x10 row group) from the source, which is
//   cleared (auto_ptr style). CLine copies its flag as a byte. EAX = this.
//   CColumn::operator== (0x00427830): AL = the indexes (+0) are equal; the
//   rest of EAX is this index's. CColumn::SetPosition (0x00427650): (x, y,
//   height) ret 0xc: x (+0x14) = x; with a header text (+0x1c):
//   CScreenElement::SetRect 0x4156e0 on it with {x, y, x + width (+8),
//   y + height}; EAX = SetRect's, or this without a header.
// CStaticImage (0x0041d7a0), CStaticFrame (0x0041d960) and
//   CStaticColorIndexedFrame (0x0041db90) constructors: (rect, a[, b[, c]])
//   ret 8 / 0xc / 0x10: CStaticControl(rect) 0x41c3c0, the class vtable
//   (0x6561e0 / 0x656264 / 0x6562e8) and the values at +0x20, +0x24,
//   +0x28. EAX = this.
// CVScrollBar::OnResized (0x0041e940), CDropdown::OnResized (0x004224c0),
//   CUpDown::OnResized (0x00422d90): (rect*, size delta) ret 8: place the
//   member controls with CScreenElement::SetRect 0x4156e0 (each one's
//   element through its vbptr, the up-down's edit field directly), the rect
//   re-read after each call. Scroll bar: up arrow {l, t, r, t + 12} (vbptr
//   this-0x238), down arrow {l, b - 12, r, b} (this-0x1b8), then the track
//   (this-0x24) = {l, t + 12, r, b - 12}; EAX = t + 12. Dropdown: the edit
//   field {l, t, r - 14, b} (this-0x5b0), the button {r - 12, t, r, b}
//   (this-0x520), the drop list {l - 4, b + 2, r - 10, b + 40} (this-0x4a0).
//   Up-down: the field {l, t, r - 12, b} (this-0x16c), up {r - 12, t, r,
//   (t + b) / 2} (this-0x124), down {r - 12, (t + b) / 2, r, b} (this-0xa4;
//   the halves rounded toward zero). EAX = the last SetRect's.
// CEditControl::~CEditControl (0x00421f50, this = the element, +0x70): the
//   text (a 16-bit string at this-0x24: buffer this-0x20, its count byte
//   just before it, the block 2 bytes before) released: count 0 or 0xff:
//   operator delete, else the count decremented; buffer/length/capacity =
//   0; then ~CControl 0x4180a0 (this - 0x34). EAX = its.
// CListView::Draw (0x004267c0, this = the list view's element part,
//   the fields relative to it): (surface, clip rect, b) ret 0xc: the base's
//   DrawRect 0x415af0(surface, clip, b) (vbptr this-0x598); with the
//   header shown (byte this-0xaa) the header's DrawClipped 0x415aa0(surface,
//   clip) (vbptr this-0xa4); with a frame (byte this-0xac) the frame's
//   (vbptr this-0x400) DrawClipped(surface, IntersectRects(its Rect, clip));
//   then the rows group (this-0x4e4) CScreenGroup::Draw 0x417480(surface,
//   IntersectRects(this-0xbc, clip), b). EAX = Draw's.
// CListView::FillBackground (0x004273f0): (surface, rect) ret 8: unless the
//   base is transparent (flag1f): the rows group's FillBackground 0x417460
//   (surface, rect), then the client area (IntersectRects(this-0xbc, rect))
//   filled with colour this-0x4d8 (CSurface::DDBlt 0x5bf0c0(area, 0, 0,
//   DDBLT_COLORFILL, fx); only fx.dwSize = 0x64 and dwFillColor are set).
//   EAX = DDBlt's, or the vbtable address (transparent).
// WCValOrderedVector<CListView::CColumn>::base_equivalent (0x00427fc0):
//   (a, b) ret 8 (ECX unused): CColumn::operator== 0x427830 (this = a, b);
//   EAX = its AL.
// WCIsvSListBase::WCListDelete (0x00428300): (link) ret 4 (ECX unused): a
//   non-null link: the empty function 0x428720 (the link's folded
//   destructor) on it, then operator delete. EAX unused.
// UI_MoveWords (0x00418cf0): fastcall (ECX = to, EDX = from, stack: count)
//   ret 4: memmove of 16-bit characters (backwards when the ranges overlap
//   with from < to). EAX = to.

#include "game/framework/surface_access.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/ui_message.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "msvc6/leftover_register.h"

#include <bit>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void* edx, ui::Message message);  // ui/screen_element.cpp
// debug_log.cpp
void __cdecl Hooked_DebugLog(const char*, ...);
// graphics/directx_surface.cpp
// graphics/graphics_helpers.cpp
// ui/control.cpp
void __fastcall CControl_Destroy(ui::ElementThis<ui::CControl>* self, void*);
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
// ui/ui_constant_slots.cpp
std::uint32_t __fastcall CScreenElement_OnLButtonDown(ui::CScreenElement* self, void* edx, ui::Message message);

using ui::ObjectFromElement;

namespace {

// The parts of the controls these members use, each anchored where the
// member's `this` points (the field offsets in the comments are from it;
// the ones other files need are in game/ui/ui_control_fields.h).

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;
using MessageHandlerFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, Message message);

constexpr std::uintptr_t kDrawRect = 0x00415af0;              // CScreenElement::DrawRect (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;          // Dialog::GraphicsData (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;           // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kAssignText = 0x00413d70;            // std::string::assign_cstr_or_empty (ours)
constexpr std::uintptr_t kElementOnLButtonDown = 0x00415c80;  // CScreenElement::vf12 (`xor al, al`)
constexpr std::uintptr_t kControlOnLButtonDown = 0x00418380;  // CControl's handler
constexpr std::uintptr_t kGroupOnMoved = 0x00417ab0;          // CScreenGroup::OnMoved (ours)
constexpr std::uintptr_t kGroupSetFlag1F = 0x00417be0;        // CScreenGroup::SetFlag1F (ours)
constexpr std::uintptr_t kSetRect = 0x004156e0;               // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;        // the game's operator delete
constexpr std::uintptr_t kDrawClipped = 0x00415aa0;           // CScreenElement::DrawClipped (ours)
constexpr std::uintptr_t kIntersectRects = 0x00415b20;        // CScreenElement::IntersectRects (ours)
constexpr std::uintptr_t kElementRect = 0x004156d0;           // CScreenElement::Rect (ours)
constexpr std::uintptr_t kGroupFillBackground = 0x00417460;   // CScreenGroup::FillBackground (ours)
constexpr std::uintptr_t kGroupDraw = 0x00417480;             // CScreenGroup::Draw (ours)
constexpr std::uintptr_t kSurfaceBlt = 0x005bf0c0;            // DirectX::CSurface::DDBlt (ours)
constexpr std::uintptr_t kColumnEqual = 0x00427830;           // CListView::CColumn::operator== (ours)
constexpr std::uintptr_t kLinkDestroy = 0x00428720;           // the links' destructor (an empty function)

constexpr std::uint32_t kScrollArrowHeight = 12;  // the scroll bar's arrow buttons
constexpr std::int32_t kDropButtonWidth = 12;     // the dropdown's and up-down's buttons
constexpr std::int32_t kDropFieldGap = 14;        // the dropdown's field ends 14 before the right edge
constexpr std::int32_t kDropListOverhang = 4;     // the drop list reaches 4 left of the field
constexpr std::int32_t kDropListRightInset = 10;
constexpr std::int32_t kDropListTop = 2;          // below the field
constexpr std::int32_t kDropListBottom = 40;

using ddraw::BltFx;
constexpr std::uint32_t kBltColourFill = 0x400;  // DDBLT_COLORFILL

// SetRect on a member control's element.
std::uint32_t PlaceMember(ui::CScreenElement* element, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    const PixelRect rect{left, top, right, bottom};
    return element->SetRect(&rect);
}

}  // namespace

// Purpose: Draws a control (its element part's DrawRect).
std::uint32_t __fastcall CControl_Draw(ui::ElementThis<ui::CControl>* self, void*, framework::CSurface* surface, const PixelRect* a,
                                       const PixelRect* b) {
    auto* const control = ObjectFromElement<ui::CControl>(self);
    return control->Element()->CScreenElement::Draw(surface, a, b);
}

// Purpose: Enables or disables a control (buttons, edit fields).
std::uint32_t __fastcall CControl_SetEnabled(ui::CControl* self, void*, std::uint32_t enabled) {
    self->disabled = static_cast<std::uint8_t>(enabled) == 0 ? 1 : 0;
    return self->disabled;  // (only AL is defined in the original; callers overwrite EAX)
}

// Purpose: Sets the text id of a control's tooltip (0: none).
void __fastcall CControl_SetTooltipTextId(ui::CControl* self, void*, std::uint32_t textId) {
    auto* tooltipText = &self->tooltip_text;
    if (textId == 0) {
        tooltipText->AssignTextOrEmpty(texts::kEmpty.c_str());
        return;
    }
    // GraphicsData takes no arguments (`mov eax, [g]; ret`); the original
    // pushes TextAddress's two arguments before calling it.
    auto* graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
    const char* const text = (graphics)->TextAddress(textId, 0xFFFFFFFFu);
    tooltipText->AssignTextOrEmpty(text);
}

// Purpose: Whether a screen has UI messages waiting.
std::uint32_t __fastcall CScreen_HasQueuedMessages(const ui::CScreen* self, void*) {
    return self->messages->last != nullptr ? 1 : 0;
}

// Purpose: Left click on an edit field: a disabled one ignores it, an
// enabled one handles it as a control (focus, tooltip).
std::uint32_t __fastcall CEditControl_OnLButtonDown(ui::ElementThis<ui::CEditControl>* self, void*, Message message) {
    auto* const edit = ObjectFromElement<ui::CEditControl>(self);
    if (edit->disabled != 0) {
        return S3RE_CALL(kElementOnLButtonDown, CScreenElement_OnLButtonDown)(edit->Element(), nullptr, message);
    }
    return edit->CControl::OnLButtonDown(message);
}

// Purpose: Moves a vertical scroll bar: its group moves, and the track
// between the arrow buttons follows.
std::uint32_t __fastcall CVScrollBar_OnMoved(ui::ElementThis<CVScrollBar>* self, void*, const PixelRect* rect, const std::int32_t* delta) {
    auto* const bar = ObjectFromElement<CVScrollBar>(self);
    bar->CScreenGroup::OnMoved(rect, delta);
    PixelRect& track = bar->track;
    const PixelRect moved = *rect;
    track.left = moved.left;
    track.top = moved.top + kScrollArrowHeight;
    track.right = moved.right;
    track.bottom = moved.bottom - kScrollArrowHeight;
    return static_cast<std::uint32_t>(track.top);
}

// Purpose: Sets a dropdown's "transparent" flag (its group), keeping its
// edit field opaque.
std::uint32_t __fastcall CDropdown_SetFlag1F(ui::ElementThis<CDropdown>* self, void*, std::uint32_t flag) {
    auto* const dropdown = ObjectFromElement<CDropdown>(self);
    const std::uint32_t result = dropdown->CScreenGroup::SetFlag1F(flag);
    dropdown->Element()->flag1f = 0;
    return result;
}

// Purpose: The height of a list view's header row (0 when hidden).
std::uint32_t __fastcall CListView_GetHeaderHeight(const ui::CListView* self, void*) {
    return self->headers_shown != 0 ? self->header_height : 0;
}

// Purpose: Copy constructors and assignments of the list view's columns and
// lines (they take over the source's header text / row group).
ListColumn* __fastcall CColumn_CopyConstruct(ListColumn* self, void*, ListColumn* other) {
    *self = *other;
    other->header = nullptr;
    return self;
}
ListColumn* __fastcall CColumn_Assign(ListColumn* self, void*, ListColumn* other) {
    if (self != other) {
        *self = *other;
        other->header = nullptr;
    }
    return self;
}
ListLine* __fastcall CLine_CopyConstruct(ListLine* self, void*, ListLine* other) {
    self->index = other->index;
    self->height = other->height;
    self->y = other->y;
    self->hidden = other->hidden;  // (the padding after it is not copied)
    self->cells = other->cells;
    other->cells = nullptr;
    return self;
}
ListLine* __fastcall CLine_Assign(ListLine* self, void*, ListLine* other) {
    if (self != other) {
        CLine_CopyConstruct(self, nullptr, other);
    }
    return self;
}

// Purpose: Whether two list view columns are the same column (by index).
std::uint32_t __fastcall CColumn_Equal(const ListColumn* self, void*, const ListColumn* other) {
    return (self->index & 0xFFFFFF00u) | (self->index == other->index ? 1u : 0u);
}

// Purpose: Places a list view column (and its header text) at x.
void __fastcall CColumn_SetPosition(ListColumn* self, void*, std::uint32_t x, std::uint32_t y,
                                             std::uint32_t height) {
    self->x = x;
    if (self->header == nullptr) {
        return;
    }
    PixelRect rect;
    rect.left = static_cast<std::int32_t>(x);
    rect.top = static_cast<std::int32_t>(y);
    rect.right = static_cast<std::int32_t>(self->width + x);
    rect.bottom = static_cast<std::int32_t>(y + height);
    self->header
        ->SetRect(&rect);
}

ui::CStaticImage::CStaticImage(const PixelRect* place, std::uint32_t picture) : CStaticControl(place), image(picture) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticImage);
}
ui::CStaticFrame::CStaticFrame(const PixelRect* place, std::uint32_t gfxFile, std::uint32_t gfxFrame)
    : CStaticControl(place), file(gfxFile), frame(gfxFrame) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticFrame);
}
ui::CStaticColorIndexedFrame::CStaticColorIndexedFrame(const PixelRect* place, std::uint32_t gfxFile, std::uint32_t gfxFrame,
                                                       std::uint32_t palette)
    : CStaticControl(place), file(gfxFile), frame(gfxFrame), colour(palette) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticColorIndexedFrame);
}

// Purpose: Constructors of the static picture controls (a GUI image, a GFX
// frame, a colour-indexed frame).
ui::CStaticImage* __fastcall CStaticImage_Construct(ui::CStaticImage* self, void*, const PixelRect* rect,
                                                   std::uint32_t image) {
    return ::new (self) ui::CStaticImage(rect, image);
}
ui::CStaticFrame* __fastcall CStaticFrame_Construct(ui::CStaticFrame* self, void*, const PixelRect* rect,
                                                   std::uint32_t file, std::uint32_t frame) {
    return ::new (self) ui::CStaticFrame(rect, file, frame);
}
ui::CStaticColorIndexedFrame* __fastcall CStaticColorIndexedFrame_Construct(ui::CStaticColorIndexedFrame* self, void*,
                                                                           const PixelRect* rect, std::uint32_t file,
                                                                           std::uint32_t frame, std::uint32_t colour) {
    return ::new (self) ui::CStaticColorIndexedFrame(rect, file, frame, colour);
}

// Purpose: A vertical scroll bar was resized: places its arrow buttons at
// the ends and the track between them.
std::uint32_t __fastcall CVScrollBar_OnResized(ui::ElementThis<CVScrollBar>* self, void*, const PixelRect* rect, const std::int32_t* /*delta*/) {
    auto* const bar = ObjectFromElement<CVScrollBar>(self);
    const std::int32_t arrow = static_cast<std::int32_t>(kScrollArrowHeight);
    PlaceMember(bar->buttons[0].button.Element(), rect->left, rect->top, rect->right, rect->top + arrow);
    PlaceMember(bar->buttons[1].button.Element(), rect->left, rect->bottom - arrow, rect->right, rect->bottom);
    PixelRect& track = bar->track;
    const PixelRect now = *rect;
    track.left = now.left;
    track.top = now.top + arrow;
    track.right = now.right;
    track.bottom = now.bottom - arrow;
    return static_cast<std::uint32_t>(track.top);
}

// Purpose: A dropdown was resized: places its edit field, its button and
// its (closed) drop list.
std::uint32_t __fastcall CDropdown_OnResized(ui::ElementThis<CDropdown>* self, void*, const PixelRect* rect, const std::int32_t* /*delta*/) {
    auto* const dropdown = ObjectFromElement<CDropdown>(self);
    PlaceMember(dropdown->edit.Element(), rect->left, rect->top, rect->right - kDropFieldGap, rect->bottom);
    PlaceMember(dropdown->arrow.Element(), rect->right - kDropButtonWidth, rect->top, rect->right, rect->bottom);
    return PlaceMember(dropdown->list.Element(), rect->left - kDropListOverhang, rect->bottom + kDropListTop,
                       rect->right - kDropListRightInset, rect->bottom + kDropListBottom);
}

// Purpose: An up-down control was resized: its number field on the left,
// the up and down buttons stacked on the right.
std::uint32_t __fastcall CUpDown_OnResized(ui::ElementThis<CUpDown>* self, void*, const PixelRect* rect, const std::int32_t* /*delta*/) {
    auto* const spinner = ObjectFromElement<CUpDown>(self);
    PlaceMember(&spinner->text, rect->left, rect->top, rect->right - kDropButtonWidth, rect->bottom);
    const std::int32_t upMiddle = (rect->top + rect->bottom) / 2;
    PlaceMember(spinner->up.Element(), rect->right - kDropButtonWidth, rect->top, rect->right, upMiddle);
    const std::int32_t downMiddle = (rect->top + rect->bottom) / 2;
    return PlaceMember(spinner->down.Element(), rect->right - kDropButtonWidth, downMiddle, rect->right, rect->bottom);
}

// Releases the text; ~CControl follows.
ui::CEditControl::~CEditControl() noexcept(false) {
    S3RE_PART_FUNCTION(CEditControl_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kCEditControl);
    S3RE_ORIGINAL_VTABLE(Element(), kCEditControl_element);
    if (text.ptr != nullptr) {
        std::uint8_t& count = text.ReferenceCount();
        if (count != 0 && count != 0xff) {
            --count;  // still shared
        } else {
            msvc6::GameOperatorDelete(text.ptr - 1);
        }
    }
    text.ptr = nullptr;
    text.len = 0;
    text.res = 0;
}

S3RE_DESTROY_PART(ui::ElementThis<ui::CEditControl>, CEditControl_DestroyPart);

// Purpose: Destroys an edit field: releases its text, then the control.
void __fastcall CEditControl_Destroy(ui::ElementThis<ui::CEditControl>* self, void*) {
    CEditControl_DestroyPart(self);
}

// Purpose: Draws a list view: its frame, header, border and the visible
// rows (clipped to the client area).
std::uint32_t __fastcall CListView_Draw(ui::ElementThis<ui::CListView>* self, void*, framework::CSurface* surface, const PixelRect* a,
                                        const PixelRect* b) {
    auto* const view = ObjectFromElement<ui::CListView>(self);
    const auto* clip = a;
    view->Element()->CScreenElement::Draw(surface, clip, b);
    if (view->headers_shown != 0) {
        view->header_group.Element()->DrawClipped(surface, clip);
    }
    if (view->scroll_bar_shown != 0) {
        const PixelRect* const frame = view->scroll_bar.Element()->Rect();
        PixelRect inside;
        const PixelRect* const part = view->Element()->IntersectRects(&inside, frame, clip);
        view->scroll_bar.Element()->DrawClipped(surface, part);
    }
    PixelRect client;
    const PixelRect rows = *view->Element()->IntersectRects(&client, &view->client, clip);
    return view->CScreenGroup::Draw(surface, &rows, b);
}

// Purpose: Fills a list view's background: the rows group's, then the
// client area in the list's colour (nothing for a transparent list).
std::uint32_t __fastcall CListView_FillBackground(ui::ElementThis<ui::CListView>* self, void*, framework::CSurface* surface, const PixelRect* rect) {
    auto* const view = ObjectFromElement<ui::CListView>(self);
    if (view->Element()->flag1f != 0) {
        return msvc6::PointerLeftover(ui::Vbtable(view));  // (EAX left over)
    }
    PixelRect client;
    const PixelRect area = *view->Element()->IntersectRects(&client, &view->client, rect);
    view->CScreenGroup::FillBackground(surface, rect);
    BltFx fx;
    fx.size = sizeof(BltFx);
    fx.fill_colour = view->background_colour;
    return surface->DDBlt(&area, nullptr, nullptr, kBltColourFill, &fx);
}

// Purpose: The Watcom column vector's element comparison (CColumn ==).
std::uint32_t __stdcall CColumnVector_BaseEquivalent(const ListColumn* a, const ListColumn* b) {
    return a->Equal(b) & 0xff;
}

// Purpose: Frees a link of a Watcom intrusive list.
void __stdcall WCIsvSListBase_ListDelete(watcom::SLink* link) {
    if (link == nullptr) {
        return;
    }
    S3RE_CALL(0x00428720, EmptyDestructor)(link, nullptr);
    msvc6::GameOperatorDelete(link);
}

// Purpose: Moves 16-bit characters inside a wide-character buffer (the edit
// field's text when inserting or deleting).
char16_t* __fastcall UI_MoveWords(char16_t* to, const char16_t* from, std::uint32_t count) {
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

using ColumnCopyFn = ListColumn*(__fastcall*)(ListColumn*, void*, ListColumn*);
using LineCopyFn = ListLine*(__fastcall*)(ListLine*, void*, ListLine*);
using SetPositionFn = std::uint32_t(__fastcall*)(ListColumn*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using StaticImageFn = decltype(&CStaticImage_Construct);
using StaticFrameFn = decltype(&CStaticFrame_Construct);
using StaticColorFrameFn = decltype(&CStaticColorIndexedFrame_Construct);
using OnResizedFn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, const PixelRect*, std::uint32_t);
using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t, void*);

S3RE_HOOK(0x004187d0, CControl_Draw, decltype(&CControl_Draw), Original_CControl_Draw, CControl_Draw);
using SetEnabledFn = decltype(&CControl_SetEnabled);
S3RE_HOOK(0x00418810, CControl_SetEnabled, SetEnabledFn, Original_CControl_SetEnabled, CControl_SetEnabled);
S3RE_HOOK(0x00418330, CControl_SetTooltipTextId, decltype(&CControl_SetTooltipTextId), Original_CControl_SetTooltipTextId,
          CControl_SetTooltipTextId);
using HasQueuedFn = decltype(&CScreen_HasQueuedMessages);
S3RE_HOOK(0x00417f50, CScreen_HasQueuedMessages, HasQueuedFn, Original_CScreen_HasQueuedMessages,
          CScreen_HasQueuedMessages);
using OnLButtonDownFn = decltype(&CEditControl_OnLButtonDown);
S3RE_HOOK(0x00419b30, CEditControl_OnLButtonDown, OnLButtonDownFn, Original_CEditControl_OnLButtonDown,
          CEditControl_OnLButtonDown);
using OnMovedFn = decltype(&CVScrollBar_OnMoved);
S3RE_HOOK(0x0041e9e0, CVScrollBar_OnMoved, OnMovedFn, Original_CVScrollBar_OnMoved, CVScrollBar_OnMoved);
using SetFlagFn = decltype(&CDropdown_SetFlag1F);
S3RE_HOOK(0x00422490, CDropdown_SetFlag1F, SetFlagFn, Original_CDropdown_SetFlag1F, CDropdown_SetFlag1F);
using HeaderHeightFn = decltype(&CListView_GetHeaderHeight);
S3RE_HOOK(0x00424590, CListView_GetHeaderHeight, HeaderHeightFn, Original_CListView_GetHeaderHeight,
          CListView_GetHeaderHeight);
S3RE_HOOK(0x004275a0, CColumn_CopyConstruct, decltype(&CColumn_CopyConstruct), Original_CColumn_CopyConstruct, CColumn_CopyConstruct);
S3RE_HOOK(0x00427600, CColumn_Assign, decltype(&CColumn_Assign), Original_CColumn_Assign, CColumn_Assign);
S3RE_HOOK(0x004277a0, CLine_CopyConstruct, decltype(&CLine_CopyConstruct), Original_CLine_CopyConstruct, CLine_CopyConstruct);
S3RE_HOOK(0x00427800, CLine_Assign, decltype(&CLine_Assign), Original_CLine_Assign, CLine_Assign);
using ColumnEqualFn = decltype(&CColumn_Equal);
S3RE_HOOK(0x00427830, CColumn_Equal, ColumnEqualFn, Original_CColumn_Equal, CColumn_Equal);
S3RE_HOOK(0x00427650, CColumn_SetPosition, decltype(&CColumn_SetPosition), Original_CColumn_SetPosition, CColumn_SetPosition);
S3RE_HOOK(0x0041d7a0, CStaticImage_Construct, StaticImageFn, Original_CStaticImage_Construct,
          CStaticImage_Construct);
S3RE_HOOK(0x0041d960, CStaticFrame_Construct, StaticFrameFn, Original_CStaticFrame_Construct,
          CStaticFrame_Construct);
S3RE_HOOK(0x0041db90, CStaticColorIndexedFrame_Construct, StaticColorFrameFn,
          Original_CStaticColorIndexedFrame_Construct, CStaticColorIndexedFrame_Construct);
using MoveWordsFn = decltype(&UI_MoveWords);
S3RE_HOOK(0x00418cf0, UI_MoveWords, MoveWordsFn, Original_UI_MoveWords, UI_MoveWords);
S3RE_HOOK(0x0041e940, CVScrollBar_OnResized, decltype(&CVScrollBar_OnResized), Original_CVScrollBar_OnResized, CVScrollBar_OnResized);
S3RE_HOOK(0x004224c0, CDropdown_OnResized, decltype(&CDropdown_OnResized), Original_CDropdown_OnResized, CDropdown_OnResized);
S3RE_HOOK(0x00422d90, CUpDown_OnResized, decltype(&CUpDown_OnResized), Original_CUpDown_OnResized, CUpDown_OnResized);
using ControlDrawFn = decltype(&CListView_Draw);
S3RE_HOOK(0x004267c0, CListView_Draw, ControlDrawFn, Original_CListView_Draw, CListView_Draw);
using ListFillFn = decltype(&CListView_FillBackground);
S3RE_HOOK(0x004273f0, CListView_FillBackground, ListFillFn, Original_CListView_FillBackground,
          CListView_FillBackground);
using BaseEquivalentFn = decltype(&CColumnVector_BaseEquivalent);
S3RE_HOOK(0x00427fc0, CColumnVector_BaseEquivalent, BaseEquivalentFn, Original_CColumnVector_BaseEquivalent,
          CColumnVector_BaseEquivalent);
using ListDeleteFn = decltype(&WCIsvSListBase_ListDelete);
S3RE_HOOK(0x00428300, WCIsvSListBase_ListDelete, ListDeleteFn, Original_WCIsvSListBase_ListDelete,
          WCIsvSListBase_ListDelete);
S3RE_HOOK(0x00421f50, CEditControl_Destroy, decltype(&CEditControl_Destroy), Original_CEditControl_Destroy, CEditControl_Destroy);

}  // namespace s3re::game
