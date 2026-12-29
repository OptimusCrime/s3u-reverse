// CScreenElement, the base class of the menu and in-game UI controls
// (Dirk\dialog.cpp; RTTI name), its message plumbing, the dialog globals
// next to it, and the first members of a derived group class that reach it
// through a virtual base.
//
// CScreenElement layout (vtable 0x655a68; all thiscall):
//   +0x00 vtable
//   +0x04 dword, 0x1111 after construction: the background fill colour
//         (vf11, FillBackground)
//   +0x08 RECT: left, top, right, bottom (screen coordinates)
//   +0x18 parent: a container object; its own vbtable at +4 leads to its
//         CScreenElement-like virtual base, whose vtable is used
//   +0x1c byte: has the focus (set by vf03 SetFocus, cleared by vf04)
//   +0x1d byte: the mouse is inside (TrackMouse)
//   +0x1e byte: needs redrawing (set by construction and vf07, cleared after
//         drawing)
//   +0x1f byte: set by vf06; when set, vf11 does not fill the background
//         (probably "transparent")
// Virtual slots used here (byte offsets): 0x04 parent: remove child, 0x0c
// parent: child got the focus, 0x1c parent: invalidate, 0x20 accepts message
// (pointer to it), 0x24 handle message, 0x28 / 0x2c draw, 0x30..0x58
// per-message-type handlers (5-dword message by value; 0x54 without it),
// 0x5c / 0x60 mouse entered / left, 0x64 focus changed (bool), 0x68 parent
// changed (bool: attached), 0x6c shown on / removed from a screen (bool),
// 0x70 moved (rect, delta), 0x74 resized (rect, size delta), 0x78 GetScreen
// (the CScreen the element is on: the base asks its parent, CScreen 0x417f90
// returns itself). Message type 0x10 (slot 0x30) is the left button going
// down (re/ui_classes.md).
//
// Messages are 20-byte records passed by value: byte +0 type (1, 2, 3, 0x20,
// 0x30, 0x40: mouse messages, see WantsMessage), words +8 / +0xa x / y.
//
// The group class (our name; constructed by 0x416c70 and others) has a
// vbtable at this-0x7c (from the subobject these methods get) leading to its
// CScreenElement virtual base, a focus child at this-0x58 and a byte at
// this-0x78. The 0x429xxx functions are this-adjusting entry points of
// derived classes that forward to them.

#include "game/graphics/direct_draw.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/raw.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_message.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/leftover_register.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <array>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <vector>

namespace s3re::game {

using ui::CControl;
using ui::CScreenElement;
using ui::CGroupControl;
using ui::CScreen;
using ui::CScreenGroup;
using ui::ElementPlace;
using ui::ObjectFromElement;

namespace {

namespace slot = ui::element_slot;
namespace group_slot = ui::group_slot;

// The background colour a new element fills with (CScreenElement +0x04).
constexpr std::uint32_t kDefaultBackground = 0x1111;
// A control's tooltip closes once the mouse moved this far (pixels, in x or
// y) from where it opened.
constexpr std::int32_t kTooltipCloseDistance = 50;  // compared signed, like the original
// DDPIXELFORMAT is 32 bytes (Dialog::PixelFormat copies it as dwords).
constexpr int kPixelFormatDwords = sizeof(ddraw::PixelFormat) / 4;
static_assert(kPixelFormatDwords == 8);

// The parent's CScreenElement part.
ui::CScreenElement* ParentBase(ui::CScreenGroup* parent) {
    return parent->Element();
}

}  // namespace

// A 20-byte input message, passed by value (game/ui/ui_message.h).
using ui::Message;

using DtorFn = std::uint32_t(__fastcall*)(s3re::game::ui::CScreenElement* self, void* edx);
using RectFn = PixelRect*(__fastcall*)(ui::CScreenElement* self, void* edx);
using SetRectFn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, const PixelRect* rect);
using MoveByFn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, std::int32_t dx, std::int32_t dy);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using NoArgFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using ContainsPointFn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, std::uint32_t x, std::uint32_t y);
using MessageFn = std::uint32_t(__fastcall*)(void* self, void* edx, Message message);
using MessagePtrFn = std::uint32_t(__fastcall*)(void* self, void* edx, const Message* message);
using Draw2Fn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, framework::CSurface* surface, const PixelRect* clip);
using Draw3Fn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, framework::CSurface* surface, const PixelRect* rect, const PixelRect* c);
using VoidArg1Fn = void(__fastcall*)(ui::CScreenElement* self, void* edx, std::uint32_t a);
using TableFn = std::uint32_t(__stdcall*)(std::uint32_t index);
using MovedFn = std::uint32_t(__fastcall*)(ui::CScreenGroup* self, void* edx, const PixelRect* rect, const std::int32_t* delta);
using Draw3PtrFn = std::uint32_t(__fastcall*)(ui::CScreenGroup* self, void* edx, framework::CSurface* surface, const PixelRect* a,
                                              const PixelRect* b);

void* __fastcall CScreenElement_Construct(s3re::game::ui::CScreenElement* self, void* edx);
ui::CScreenElement* __fastcall CScreenElement_ConstructRect(s3re::game::ui::CScreenElement* self, void* edx, const PixelRect* rect);
void __fastcall CScreenElement_Destroy(s3re::game::ui::CScreenElement* self, void* edx);
ui::CScreenElement* __fastcall CScreenElement_DeletingDestroy(s3re::game::ui::CScreenElement* self, void* edx, std::uint32_t flags);
PixelRect* __fastcall CScreenElement_Rect(ui::CScreenElement* self, void* edx);
std::uint32_t __fastcall CScreenElement_SetRect(ui::CScreenElement* self, void* edx, const PixelRect* rect);
std::uint32_t __fastcall CScreenElement_MoveBy(ui::CScreenElement* self, void* edx, std::int32_t dx, std::int32_t dy);
std::uint32_t __fastcall CScreenElement_SetParent(ui::CScreenElement* self, void* edx, ui::CScreenGroup* parent);
std::uint32_t __fastcall CScreenElement_ContainsPoint(ui::CScreenElement* self, void* edx, std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall CScreenElement_NeedsRedraw(ui::CScreenElement* self, void* edx);
std::uint32_t __fastcall CScreenElement_IsOffScreen(ui::CScreenElement* self, void* edx);
std::uintptr_t __fastcall CScreenElement_OnMessage(ui::CScreenElement* self, void* edx, Message message);
std::uint32_t __fastcall CScreenElement_WantsMessage(ui::CScreenElement* self, void* edx, const Message* message);
std::uint32_t __fastcall CScreenElement_RouteMessage(ui::CScreenElement* self, void* edx, Message message);
void __fastcall CScreenElement_DrawClipped(ui::CScreenElement* self, void* edx, framework::CSurface* surface, const PixelRect* clip);
std::uint32_t __fastcall CScreenElement_DrawRect(ui::CScreenElement* self, void* edx, framework::CSurface* surface, const PixelRect* rect,
                                                 const PixelRect* unused);
PixelRect* __fastcall CScreenElement_IntersectRects(void* self, void* edx, PixelRect* out, const PixelRect* a, const PixelRect* b);
std::uint32_t __fastcall CScreenElement_SetFocus(ui::CScreenElement* self, void* edx, ui::CScreenElement* unused);
std::uint32_t __fastcall CScreenElement_KillFocus(ui::CScreenElement* self, void* edx);
std::uint32_t __fastcall CScreenElement_Invalidate(ui::CScreenElement* self, void* edx);
std::uint32_t __fastcall CScreenElement_TrackMouse(ui::CScreenElement* self, void* edx, Message message);
std::uint32_t __fastcall CScreenElement_OnParentChanged(ui::CScreenElement* self, void* edx, std::uint32_t attached);
ui::CScreenGroup* __fastcall CScreenElement_GetScreen(ui::CScreenElement* self, void* edx);
void __fastcall CScreenElement_SetFlag1F(ui::CScreenElement* self, void* edx, std::uint32_t unused);
framework::CSurface* __cdecl Dialog_Surface();
void* __stdcall Dialog_PixelFormat(void* out);
void* __stdcall Dialog_Font(std::uint32_t index);
std::uint32_t __stdcall Dialog_Color(std::uint32_t index);
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();
void* __cdecl Dialog_Pen();
std::uint32_t __fastcall CScreenGroup_WantsMessage(ui::ElementThis<ui::CScreenGroup>* self, void* edx, const Message* message);
std::uint32_t __fastcall CScreenGroup_SetFocus(ui::ElementThis<ui::CScreenGroup>* self, void* edx, ui::CScreenElement* child);
std::uint32_t __fastcall CScreenGroup_KillFocus(ui::ElementThis<ui::CScreenGroup>* self, void* edx);
std::uint32_t __fastcall CGroupControl_SetFocus(ui::ElementThis<ui::CGroupControl>* self, void* edx, ui::CScreenElement* child);
std::uint32_t __fastcall CGroupControl_WantsMessage(ui::ElementThis<ui::CGroupControl>* self, void* edx, const Message* message);
std::uint32_t __fastcall CGroupControl_OnParentChanged(ui::ElementThis<ui::CGroupControl>* self, void* edx, std::uint32_t attached);
std::uint32_t __fastcall CScreenGroup_SetFlag1F(ui::ElementThis<ui::CScreenGroup>* self, void* edx, std::uint32_t argument);
std::uint32_t __fastcall CScreenGroup_OnMoved(ui::ElementThis<ui::CScreenGroup>* self, void* edx, const PixelRect* rect, const std::int32_t* delta);
std::uint32_t __fastcall CScreenGroup_Draw(ui::ElementThis<ui::CScreenGroup>* self, void* edx, framework::CSurface* surface, const PixelRect* rectA,
                                           const PixelRect* rectB);
std::uint32_t __fastcall CScreenGroup_RouteMessage(ui::ElementThis<ui::CScreenGroup>* self, void* edx, Message message);
std::uint32_t __fastcall CScreenGroup_OnMouseMove(ui::ElementThis<ui::CScreenGroup>* self, void* edx, Message message);
std::uint32_t __fastcall CGroupControl_SetFlag1F(ui::ElementThis<ui::CGroupControl>* self, void* edx, std::uint32_t argument);
std::uint32_t __fastcall CGroupControl_OnMoved(ui::ElementThis<ui::CGroupControl>* self, void* edx, const PixelRect* rect,
                                                     const std::int32_t* delta);
std::uint32_t __fastcall CGroupControl_Draw(ui::ElementThis<ui::CGroupControl>* self, void* edx, framework::CSurface* surface, const PixelRect* rectA,
                                                  const PixelRect* rectB);
std::uint32_t __fastcall CGroupControl_RouteMessage(ui::ElementThis<ui::CGroupControl>* self, void* edx, Message message);
std::uint32_t __fastcall CScreen_RouteMessage(ui::ElementThis<ui::CScreen>* self, void* edx, Message message);
void __fastcall CControl_DeleteTooltip(s3re::game::ui::CControl* control, void* edx);
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void* edx, Message message);
std::uint32_t __fastcall CControl_OnMouseMove(ui::ElementThis<ui::CControl>* self, void* edx, Message message);
std::uint32_t __fastcall CControl_OnMouseEnter(ui::ElementThis<ui::CControl>* self, void* edx, Message message);
std::uint32_t __fastcall CControl_OnMouseLeave(ui::ElementThis<ui::CControl>* self, void* edx, Message message);
std::uint32_t __fastcall CGroupControl_OnLButtonDown(ui::ElementThis<ui::CGroupControl>* self, void* edx, Message message);
std::uint32_t __fastcall CGroupControl_OnMouseMove(ui::ElementThis<ui::CGroupControl>* self, void* edx, Message message);
std::uint32_t __fastcall CGroupControl_OnMouseEnter(ui::ElementThis<ui::CGroupControl>* self, void* edx, Message message);
std::uint32_t __fastcall CGroupControl_OnMouseLeave(ui::ElementThis<ui::CGroupControl>* self, void* edx, Message message);
std::uint32_t __fastcall CScreenGroup_OnShow(ui::ElementThis<ui::CScreenGroup>* self, void* edx, std::uint32_t shown);
std::uint32_t __fastcall CControl_OnShow(ui::ElementThis<ui::CControl>* self, void* edx, std::uint32_t shown);
std::uint32_t __fastcall CGroupControl_OnShow(ui::ElementThis<ui::CGroupControl>* self, void* edx, std::uint32_t shown);
std::uint32_t __fastcall CScreenElement_FillBackground(ui::CScreenElement* self, void* edx, framework::CSurface* surface, const PixelRect* rect);
std::uint32_t __fastcall CScreenGroup_FillBackground(ui::ElementThis<ui::CScreenGroup>* self, void* edx, framework::CSurface* surface, const PixelRect* rect);
std::uint32_t __fastcall CGroupControl_FillBackground(ui::ElementThis<ui::CGroupControl>* self, void* edx, framework::CSurface* surface, const PixelRect* rect);
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBlt(framework::CSimpleSurface* self, void* edx, const PixelRect* dst, s3re::game::framework::CSimpleSurface* src,
                                                const PixelRect* srcRect, std::uint32_t flags, void* fx);

// ---------------------------------------------------------------------------
// Construction and destruction
// ---------------------------------------------------------------------------

ui::CScreenElement::CScreenElement(msvc6::FromMostDerived)
    : background(kDefaultBackground), rect{}, parent(nullptr), has_focus(0), mouse_inside(0), needs_redraw(1), flag1f(0) {
    S3RE_ORIGINAL_VTABLE(this, kCScreenElement);
}

// Byte +0x1f is left as it was (the original doesn't set it here).
ui::CScreenElement::CScreenElement(msvc6::FromMostDerived, const PixelRect* place)
    : background(kDefaultBackground), rect(*place), parent(nullptr), has_focus(0), mouse_inside(0), needs_redraw(1) {
    S3RE_ORIGINAL_VTABLE(this, kCScreenElement);
}

ui::CScreenElement::~CScreenElement() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCScreenElement);
    if (parent != nullptr) {
        parent->RemoveChild(this);
    }
}

using CtorFn = decltype(&CScreenElement_Construct);
S3RE_HOOK(0x00415610, CScreenElement_Construct, CtorFn, Original_CScreenElement_Construct, CScreenElement_Construct);

// Purpose: Constructor of a UI element with an empty rectangle.
void* __fastcall CScreenElement_Construct(s3re::game::ui::CScreenElement* self, void* /*edx*/) {
    return ::new (self) CScreenElement();
}

S3RE_HOOK(0x00415660, CScreenElement_ConstructRect, decltype(&CScreenElement_ConstructRect), Original_CScreenElement_ConstructRect,
          CScreenElement_ConstructRect);

// Purpose: Constructor of a UI element at a given screen rectangle.
ui::CScreenElement* __fastcall CScreenElement_ConstructRect(s3re::game::ui::CScreenElement* self, void* /*edx*/, const PixelRect* rect) {
    return ::new (self) CScreenElement({}, rect);
}

S3RE_HOOK(0x004156b0, CScreenElement_Destroy, decltype(&CScreenElement_Destroy), Original_CScreenElement_Destroy, CScreenElement_Destroy);

// Purpose: Destructor of a UI element: removes it from its parent.
void __fastcall CScreenElement_Destroy(ui::CScreenElement* self, void* /*edx*/) {
    self->CScreenElement::~CScreenElement();
}

using DeletingDtorFn = decltype(&CScreenElement_DeletingDestroy);
S3RE_HOOK(0x00415640, CScreenElement_DeletingDestroy, DeletingDtorFn, Original_CScreenElement_DeletingDestroy,
          CScreenElement_DeletingDestroy);

// Purpose: The "delete this element" entry of the vtable: destroys it and
// frees it if asked to.
ui::CScreenElement* __fastcall CScreenElement_DeletingDestroy(s3re::game::ui::CScreenElement* self, void* /*edx*/, std::uint32_t flags) {
    CScreenElement_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// ---------------------------------------------------------------------------
// Rectangle
// ---------------------------------------------------------------------------

S3RE_HOOK(0x004156d0, CScreenElement_Rect, decltype(&CScreenElement_Rect), Original_CScreenElement_Rect, CScreenElement_Rect);

// Purpose: The element's screen rectangle.
PixelRect* __fastcall CScreenElement_Rect(ui::CScreenElement* self, void* /*edx*/) {
    return &self->rect;
}

S3RE_HOOK(0x004156e0, CScreenElement_SetRect, decltype(&CScreenElement_SetRect), Original_CScreenElement_SetRect, CScreenElement_SetRect);

// Purpose: Moves and/or resizes an element and tells it (virtual "moved"
// and "resized" handlers, with the change). EAX: the "resized" handler's
// result, or 0.
std::uint32_t __fastcall CScreenElement_SetRect(ui::CScreenElement* self, void* /*edx*/, const PixelRect* rect) {
    PixelRect& own = self->rect;
    // Everything is read before the copy, as in the original (rect may
    // point at the element's own rectangle).
    const std::int32_t newLeft = rect->left;
    const std::int32_t newTop = rect->top;
    std::int32_t move[2] = {newLeft - own.left, newTop - own.top};
    std::int32_t size[2] = {(rect->right - own.right) - newLeft + own.left,
                            (rect->bottom - own.bottom) - rect->top + own.top};
    own = *rect;
    if (move[0] != 0 || move[1] != 0) {
        self->OnMoved(rect, move);
    }
    if (size[0] != 0 || size[1] != 0) {
        return self->OnResized(rect, size);
    }
    return 0;
}

S3RE_HOOK(0x00415780, CScreenElement_MoveBy, decltype(&CScreenElement_MoveBy), Original_CScreenElement_MoveBy, CScreenElement_MoveBy);

// Purpose: Moves an element by an offset.
std::uint32_t __fastcall CScreenElement_MoveBy(ui::CScreenElement* self, void* /*edx*/, std::int32_t dx, std::int32_t dy) {
    const PixelRect& own = self->rect;
    const PixelRect moved{own.left + dx, own.top + dy, own.right + dx, own.bottom + dy};
    return CScreenElement_SetRect(self, nullptr, &moved);
}

S3RE_HOOK(0x00415800, CScreenElement_ContainsPoint, decltype(&CScreenElement_ContainsPoint), Original_CScreenElement_ContainsPoint,
          CScreenElement_ContainsPoint);

// Purpose: Whether a screen point (16-bit coordinates) lies inside the
// element.
std::uint32_t __fastcall CScreenElement_ContainsPoint(ui::CScreenElement* self, void* /*edx*/, std::uint32_t x, std::uint32_t y) {
    const PixelPoint point{static_cast<std::int32_t>(x & 0xffff), static_cast<std::int32_t>(y & 0xffff)};
    return PointInside(self->rect, point) ? 1 : 0;
}

using IntersectFn = decltype(&CScreenElement_IntersectRects);
S3RE_HOOK(0x00415b20, CScreenElement_IntersectRects, IntersectFn, Original_CScreenElement_IntersectRects,
          CScreenElement_IntersectRects);

// Purpose: The overlap of two rectangles (a helper that ignores the
// element it is called on).
PixelRect* __fastcall CScreenElement_IntersectRects(void* /*self*/, void* /*edx*/, PixelRect* out, const PixelRect* a,
                                                    const PixelRect* b) {
    PixelRect overlap;
    Intersect(&overlap, *a, *b);
    *out = overlap;
    return out;
}

// ---------------------------------------------------------------------------
// Parent, focus, redraw
// ---------------------------------------------------------------------------

S3RE_HOOK(0x004157d0, CScreenElement_SetParent, decltype(&CScreenElement_SetParent), Original_CScreenElement_SetParent,
          CScreenElement_SetParent);

// Purpose: Puts the element into a container (or takes it out with null)
// and tells it.
std::uint32_t __fastcall CScreenElement_SetParent(ui::CScreenElement* self, void* /*edx*/, ui::CScreenGroup* parent) {
    if (self->parent == parent) {
        return msvc6::PointerLeftover(parent);  // (what EAX held)
    }
    self->parent = parent;
    return self->OnParentChanged(static_cast<std::uint32_t>(parent != 0 ? 1 : 0));
}

S3RE_HOOK(0x00415830, CScreenElement_NeedsRedraw, decltype(&CScreenElement_NeedsRedraw), Original_CScreenElement_NeedsRedraw,
          CScreenElement_NeedsRedraw);

// Purpose: Whether the element must be drawn again. Only AL is the result.
std::uint32_t __fastcall CScreenElement_NeedsRedraw(ui::CScreenElement* self, void* /*edx*/) {
    return self->needs_redraw;
}

S3RE_HOOK(0x00415840, CScreenElement_IsOffScreen, decltype(&CScreenElement_IsOffScreen), Original_CScreenElement_IsOffScreen,
          CScreenElement_IsOffScreen);

// Purpose: Whether the element is not on a screen (GetScreen, slot 0x78,
// returns 0). Was IsQuery78Zero.
std::uint32_t __fastcall CScreenElement_IsOffScreen(ui::CScreenElement* self, void* /*edx*/) {
    return self->GetScreen() == 0 ? 1 : 0;
}

S3RE_HOOK(0x00415ba0, CScreenElement_SetFocus, decltype(&CScreenElement_SetFocus), Original_CScreenElement_SetFocus, CScreenElement_SetFocus);

// Purpose: Gives the element the keyboard focus: tells the parent, then the
// element itself.
std::uint32_t __fastcall CScreenElement_SetFocus(ui::CScreenElement* self, void* /*edx*/, ui::CScreenElement* /*unused*/) {
    self->has_focus = 1;
    if (ui::CScreenGroup* const parent = self->parent; parent != nullptr) {
        ParentBase(parent)->SetFocus(self);
    }
    return self->OnFocusChanged(1u);
}

S3RE_HOOK(0x00415bd0, CScreenElement_KillFocus, decltype(&CScreenElement_KillFocus), Original_CScreenElement_KillFocus,
          CScreenElement_KillFocus);

// Purpose: Takes the focus away from the element (and tells it, if it had
// it). EAX is not used by callers.
std::uint32_t __fastcall CScreenElement_KillFocus(ui::CScreenElement* self, void* /*edx*/) {
    std::uint32_t result = 0;
    if (self->has_focus != 0) {
        result = self->OnFocusChanged(0u);
    }
    self->has_focus = 0;
    return result;
}

S3RE_HOOK(0x00415bf0, CScreenElement_Invalidate, decltype(&CScreenElement_Invalidate), Original_CScreenElement_Invalidate,
          CScreenElement_Invalidate);

// Purpose: Marks the element for redrawing and passes that on to its
// parent.
std::uint32_t __fastcall CScreenElement_Invalidate(ui::CScreenElement* self, void* /*edx*/) {
    self->needs_redraw = 1;
    ui::CScreenGroup* const parent = self->parent;
    if (parent == nullptr) {
        return 0;
    }
    return ParentBase(parent)->Invalidate();
}

S3RE_HOOK(0x00415ca0, CScreenElement_OnParentChanged, decltype(&CScreenElement_OnParentChanged), Original_CScreenElement_OnParentChanged, CScreenElement_OnParentChanged);

// Purpose: Called by SetParent when the element gets or loses its parent
// (vtable slot 26, 0x68): tells the element it is now shown on a screen
// (slot 27, 0x6c, with 1) if the new parent chain reaches a screen, or that
// it was removed from it (0 when detached). Was CScreenElement::Enable.
std::uint32_t __fastcall CScreenElement_OnParentChanged(ui::CScreenElement* self, void* /*edx*/, std::uint32_t attached) {
    if (static_cast<std::uint8_t>(attached) == 0) {
        return self->OnShow(0u);
    }
    ui::CScreenGroup* const screen = self->GetScreen();
    if (screen == nullptr) {
        return 0;
    }
    return self->OnShow(1u);
}

S3RE_HOOK(0x004160d0, CScreenElement_GetScreen, decltype(&CScreenElement_GetScreen), Original_CScreenElement_GetScreen,
          CScreenElement_GetScreen);

// Purpose: The screen (CScreen) the element is on: asks the parent (slot
// 0x78), 0 without a parent. Was ParentQuery78.
ui::CScreenGroup* __fastcall CScreenElement_GetScreen(ui::CScreenElement* self, void* /*edx*/) {
    ui::CScreenGroup* const parent = self->parent;
    if (parent == nullptr) {
        return 0;
    }
    return ParentBase(parent)->GetScreen();
}

S3RE_HOOK(0x00416c60, CScreenElement_SetFlag1F, decltype(&CScreenElement_SetFlag1F), Original_CScreenElement_SetFlag1F,
          CScreenElement_SetFlag1F);

// Purpose: Sets byte +0x1f of the element (meaning unknown; the argument is
// ignored).
void __fastcall CScreenElement_SetFlag1F(ui::CScreenElement* self, void* /*edx*/, std::uint32_t /*unused*/) {
    self->flag1f = 1;
}

// ---------------------------------------------------------------------------
// Messages and drawing
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00415850, CScreenElement_OnMessage, decltype(&CScreenElement_OnMessage), Original_CScreenElement_OnMessage,
          CScreenElement_OnMessage);

// Purpose: Entry point for an input message: the element takes it if its
// "accepts" check agrees, then handles it.
std::uintptr_t __fastcall CScreenElement_OnMessage(ui::CScreenElement* self, void* /*edx*/, Message message) {
    self->has_focus = 1;
    const std::uint32_t accepted = self->WantsMessage(&message);
    if (static_cast<std::uint8_t>(accepted) == 0) {
        return accepted;
    }
    return self->RouteMessage(message);
}

S3RE_HOOK(0x00415890, CScreenElement_WantsMessage, decltype(&CScreenElement_WantsMessage), Original_CScreenElement_WantsMessage,
          CScreenElement_WantsMessage);

// Purpose: Whether a message concerns this element: always for the types
// 1, 2, 3, 0x20, 0x30 and 0x40, otherwise if its position lies inside.
// Only AL is the result.
std::uint32_t __fastcall CScreenElement_WantsMessage(ui::CScreenElement* self, void* /*edx*/, const Message* message) {
    namespace type = ui::message_type;
    switch (message->type) {
        case type::kKeyDown: case type::kKeyUp: case type::kChar: case type::kTimer: case type::kCommand:
        case type::kType20:
            return 1;
        default:
            return CScreenElement_ContainsPoint(self, nullptr, message->x, message->y);
    }
}

S3RE_HOOK(0x004158d0, CScreenElement_RouteMessage, decltype(&CScreenElement_RouteMessage), Original_CScreenElement_RouteMessage,
          CScreenElement_RouteMessage);

// Purpose: Passes a message to the element's handler for its type (one
// virtual function per type); 0 for types it has no handler for.
std::uint32_t __fastcall CScreenElement_RouteMessage(ui::CScreenElement* self, void* /*edx*/, Message message) {
    namespace type = ui::message_type;
    switch (message.type) {
        case type::kKeyDown: return self->OnKeyDown(message);
        case type::kKeyUp: return self->OnKeyUp(message);
        case type::kChar: return self->OnChar(message);
        case type::kLButtonDown: return self->OnLButtonDown(message);
        case type::kLButtonUp: return self->OnLButtonUp(message);
        case type::kType13: return self->OnMessage13(message);
        case type::kType15: return self->OnMessage15(message);
        case type::kMouseMove: return self->OnMouseMove(message);
        case type::kType20: return self->OnMessage20(message);
        case type::kTimer: return self->OnTimer();
        case type::kCommand: return self->OnCommand(message);
        default:
            // xor al, al on EAX = this.
            return msvc6::ByteOverLeftover(self, 0);
    }
}

S3RE_HOOK(0x00415c10, CScreenElement_TrackMouse, decltype(&CScreenElement_TrackMouse), Original_CScreenElement_TrackMouse,
          CScreenElement_TrackMouse);

// Purpose: Notices the mouse entering or leaving the element (from a
// message's position) and calls the matching handler once.
std::uint32_t __fastcall CScreenElement_TrackMouse(ui::CScreenElement* self, void* /*edx*/, Message message) {
    const std::uint32_t x = message.x;
    const std::uint32_t y = message.y;
    const bool inside = static_cast<std::uint8_t>(CScreenElement_ContainsPoint(self, nullptr, x, y)) != 0;
    std::uint8_t& mouseInside = self->mouse_inside;
    if (inside) {
        if (mouseInside != 0) {
            return mouseInside;
        }
        mouseInside = 1;
        return self->OnMouseEnter(message);
    }
    if (mouseInside != 1) {
        return mouseInside;
    }
    mouseInside = 0;
    return self->OnMouseLeave(message);
}

S3RE_HOOK(0x00415aa0, CScreenElement_DrawClipped,decltype(&CScreenElement_DrawClipped), Original_CScreenElement_DrawClipped,
          CScreenElement_DrawClipped);

// Purpose: Draws the part of the element inside a clip rectangle (if any),
// then marks it as drawn.
void __fastcall CScreenElement_DrawClipped(ui::CScreenElement* self, void* /*edx*/, framework::CSurface* surface,
                                                    const PixelRect* clip) {
    PixelRect visible;
    Intersect(&visible, *clip, *CScreenElement_Rect(self, nullptr));
    std::uint32_t result = static_cast<std::uint32_t>(IsEmpty(visible));
    if (result == 0) {
        result = self->Draw(surface, &visible, &visible);
    }
    self->needs_redraw = 0;
}

S3RE_HOOK(0x00415af0, CScreenElement_DrawRect, decltype(&CScreenElement_DrawRect), Original_CScreenElement_DrawRect, CScreenElement_DrawRect);

// Purpose: Draws the element into a rectangle unless it is empty, then
// marks it as drawn.
std::uint32_t __fastcall CScreenElement_DrawRect(ui::CScreenElement* self, void* /*edx*/, framework::CSurface* surface,
                                                 const PixelRect* rect, const PixelRect* /*unused*/) {
    std::uint32_t result = static_cast<std::uint32_t>(IsEmpty(*rect));
    if (result == 0) {
        result = self->FillBackground(surface, rect);
    }
    self->needs_redraw = 0;
    return result;
}

// ---------------------------------------------------------------------------
// Dialog globals (0x7a8020..0x7a8240): the drawing resources of the menu
// screens, filled by Dialog::Init (0x416190) and freed by Dialog::Shutdown
// (0x416760)
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00416870, Dialog_Surface, decltype(&Dialog_Surface), Original_Dialog_Surface, Dialog_Surface);

// Purpose: The DirectDraw surface the dialogs draw on with GDI (0x7a823c).
framework::CSurface* __cdecl Dialog_Surface() {
    return g_dialogSurface;
}

S3RE_HOOK(0x004168c0, Dialog_GraphicsData, decltype(&Dialog_GraphicsData), Original_Dialog_GraphicsData, Dialog_GraphicsData);

// Purpose: The graphics data (CGraphicsData*) the dialogs take texts and GUI
// images from (0x7a8238).
gfx::CGraphicsData* __cdecl Dialog_GraphicsData() {
    return g_dialogGraphicsData;
}

using GlobalFn = std::uint32_t(__cdecl*)();  // (the tests' type for the three getters)
S3RE_HOOK(0x00416c50, Dialog_Pen, decltype(&Dialog_Pen), Original_Dialog_Pen, Dialog_Pen);

// Purpose: The pen the dialogs draw the cursor and frames with (0x7a8240).
void* __cdecl Dialog_Pen() {
    return g_dialogPen;
}

using PixelFormatFn = decltype(&Dialog_PixelFormat);
S3RE_HOOK(0x00416880, Dialog_PixelFormat, PixelFormatFn, Original_Dialog_PixelFormat,
          Dialog_PixelFormat);

// Purpose: Copies out the pixel format (DDPIXELFORMAT, 32 bytes at
// 0x7a8020) of the dialogs' drawing surface.
void* __stdcall Dialog_PixelFormat(void* out) {
    auto* to = static_cast<std::uint32_t*>(out);
    for (int i = 0; i < kPixelFormatDwords; ++i) {
        to[i] = g_dialogPixelFormat[i];
    }
    return out;
}

S3RE_HOOK(0x004168a0, Dialog_Font, decltype(&Dialog_Font), Original_Dialog_Font, Dialog_Font);

// Purpose: A dialog font by index (font table 0x7a809c).
void* __stdcall Dialog_Font(std::uint32_t index) {
    return g_dialogFonts[index];
}

S3RE_HOOK(0x004168b0, Dialog_Color, decltype(&Dialog_Color), Original_Dialog_Color, Dialog_Color);

// Purpose: A dialog colour by index (colour table 0x7a8064, 14 entries).
std::uint32_t __stdcall Dialog_Color(std::uint32_t index) {
    return g_dialogColors[index];
}

// ---------------------------------------------------------------------------
// Group class (virtual base CScreenElement through the vbtable at this-0x7c)
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00417100, CScreenGroup_WantsMessage, decltype(&CScreenGroup_WantsMessage), Original_CScreenGroup_WantsMessage, CScreenGroup_WantsMessage);

// Purpose: Whether a message concerns a group: if it concerns its element
// part, or unless its byte -0x78 (probably "only inside") is set. AL only.
std::uint32_t __fastcall CScreenGroup_WantsMessage(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, const Message* message) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
        if (static_cast<std::uint8_t>(group->Element()->CScreenElement::WantsMessage(message)) != 0) {
        return 1;
    }
    return group->only_inside != 0 ? 0 : 1;
}

S3RE_HOOK(0x00417650, CScreenGroup_SetFocus, decltype(&CScreenGroup_SetFocus), Original_CScreenGroup_SetFocus, CScreenGroup_SetFocus);

// Purpose: Gives a group the focus and records which child has it,
// telling the previous child (virtual 0x10).
std::uint32_t __fastcall CScreenGroup_SetFocus(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, ui::CScreenElement* child) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    const std::uint32_t result = group->Element()->CScreenElement::SetFocus(child);
    auto* const old = group->focus;
    if (old == child) {
        return result;
    }
    group->focus = child;
    if (old == nullptr) {
        return result;
    }
    return old->KillFocus();
}

S3RE_HOOK(0x00417680, CScreenGroup_KillFocus, decltype(&CScreenGroup_KillFocus), Original_CScreenGroup_KillFocus, CScreenGroup_KillFocus);

// Purpose: Takes the focus from a group and from its focused child. Only AL
// of EAX is defined.
std::uint32_t __fastcall CScreenGroup_KillFocus(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    auto* const old = group->focus;
    group->focus = 0;
    if (old != nullptr) {
        old->KillFocus();
    }
    return group->Element()->CScreenElement::KillFocus();
}

S3RE_HOOK(0x00429d70, CGroupControl_SetFocus, decltype(&CGroupControl_SetFocus), Original_CGroupControl_SetFocus, CGroupControl_SetFocus);

// Purpose: A derived class's copy of the group's SetFocus (same object
// pointer).
std::uint32_t __fastcall CGroupControl_SetFocus(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, ui::CScreenElement* child) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::SetFocus(child);
}

S3RE_HOOK(0x00429df0, CGroupControl_WantsMessage, decltype(&CGroupControl_WantsMessage), Original_CGroupControl_WantsMessage,
          CGroupControl_WantsMessage);

// Purpose: A derived class's copy of the group's WantsMessage.
std::uint32_t __fastcall CGroupControl_WantsMessage(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, const Message* message) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::WantsMessage(message);
}

S3RE_HOOK(0x00429fd0, CGroupControl_OnParentChanged, decltype(&CGroupControl_OnParentChanged), Original_CGroupControl_OnParentChanged, CGroupControl_OnParentChanged);

// Purpose: A derived class's parent-changed handler (slot 26), forwarded to
// its CScreenElement part (vbtable at this-0xb4: the vbptr of the control
// part whose "this" is this-0x7c, as in CGroupControl).
std::uint32_t __fastcall CGroupControl_OnParentChanged(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, std::uint32_t attached) {
    CGroupControl* const control = ObjectFromElement<CGroupControl>(self);
    return control->Element()->CScreenElement::OnParentChanged(attached);
}

// CStaticControl (RTTI name; vtable 0x6560d8): a CScreenElement with its
// own vtable (probably static text or pictures in the menus).

ui::CStaticControl* __fastcall CStaticControl_Construct(ui::CStaticControl* self, void* edx, const PixelRect* rect);

ui::CStaticControl::CStaticControl(const PixelRect* place) : CScreenElement({}, place) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticControl);
}

using CtorRectFn = decltype(&CStaticControl_Construct);
S3RE_HOOK(0x0041c3c0, CStaticControl_Construct, CtorRectFn, Original_CStaticControl_Construct,
          CStaticControl_Construct);

// Purpose: Constructor of a static control (probably a text or picture
// element of a menu) at a screen rectangle.
ui::CStaticControl* __fastcall CStaticControl_Construct(ui::CStaticControl* self, void* /*edx*/, const PixelRect* rect) {
    return ::new (self) ui::CStaticControl(rect);
}

// ---------------------------------------------------------------------------
// CScreenGroup: the container of child elements (the "group class" above;
// RTTI name CScreenGroup). Its children are a Watcom pointer vector at
// this-0x74 (watcom/ptr_vector.h; length at this-0x60), its CScreenElement
// base is reached through the vbtable at this-0x7c, a child that has
// captured the input is at this-0x50 (our reading of 0x417130) and the
// focused child at this-0x58. Every access to a child goes through the
// vector's operator[] bounds check, inlined by the compiler; ours use
// PtrVector_Index, which behaves the same (an index can only be out of range
// when a child's virtual call changed the vector).
// ---------------------------------------------------------------------------

namespace {

CScreenElement* Child(CScreenGroup* group, std::uint32_t index) {
    const std::uint32_t at = group->children->Plain()->OwnIndex(static_cast<std::int32_t>(index));
    return (*group->children)[at];
}

}  // namespace

S3RE_HOOK(0x00417be0, CScreenGroup_SetFlag1F, decltype(&CScreenGroup_SetFlag1F), Original_CScreenGroup_SetFlag1F, CScreenGroup_SetFlag1F);

// Purpose: Sets the group's flag +0x1f (vf06, meaning unknown) and passes
// the call on to every child. EAX: the last child's result, or 0.
std::uint32_t __fastcall CScreenGroup_SetFlag1F(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, std::uint32_t argument) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    group->Element()->CScreenElement::SetFlag1F(argument);
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i < group->children->length; ++i) {
        result = Child(group, i)->SetFlag1F(argument);
    }
    return result;
}

S3RE_HOOK(0x00417ab0, CScreenGroup_OnMoved, decltype(&CScreenGroup_OnMoved), Original_CScreenGroup_OnMoved, CScreenGroup_OnMoved);

// Purpose: The "moved" handler of a group: moves every child by the same
// offset. The base's handler (0x45c380) is empty. EAX: the last child's
// MoveBy result, or 0.
std::uint32_t __fastcall CScreenGroup_OnMoved(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, const PixelRect* /*rect*/,
                                              const std::int32_t* delta) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i < group->children->length; ++i) {
        result = Child(group, i)->MoveBy(delta[0], delta[1]);
    }
    return result;
}

S3RE_HOOK(0x00417480, CScreenGroup_Draw, decltype(&CScreenGroup_Draw), Original_CScreenGroup_Draw, CScreenGroup_Draw);

// Purpose: Draws a group: its own background, then every child clipped to
// the area being drawn (the first or second rectangle, by byte -0x78), then
// clears the group's "needs redraw" byte. EAX: the child count.
std::uint32_t __fastcall CScreenGroup_Draw(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, framework::CSurface* surface, const PixelRect* rectA,
                                           const PixelRect* rectB) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    group->Element()->CScreenElement::Draw(surface, rectA, rectB);
    for (std::uint32_t i = 0; i < group->children->length; ++i) {
        PixelRect visible;
        const PixelRect* area = group->only_inside != 0 ? rectA : rectB;
        Intersect(&visible, *area, *Child(group, i)->Rect());
        Child(group, i)->Draw(surface, &visible, rectB);
    }
    group->Element()->needs_redraw = 0;
    return group->children->length;
}

S3RE_HOOK(0x00417130, CScreenGroup_RouteMessage, decltype(&CScreenGroup_RouteMessage), Original_CScreenGroup_RouteMessage,
          CScreenGroup_RouteMessage);

// Purpose: Message handling of a group: a child that captured the input
// gets the message first; otherwise the group's own handlers, then the
// focused child (types 1..3, probably keys), all children (0x30, 0x16) or
// the first child that accepts it (other types). AL: handled.
//
// Known difference: when the capturing child declines the message, the
// original returns an uninitialized stack byte in AL; ours returns 0 (not
// handled).
std::uint32_t __fastcall CScreenGroup_RouteMessage(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, Message message) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    if (ui::CScreenElement* const captured = group->captured; captured != nullptr) {
        const std::uint32_t accepted =
            captured->WantsMessage(&message);
        if (static_cast<std::uint8_t>(accepted) == 0) {
            return 0;
        }
        // (re-read after the call, as in the original)
        return group->captured
            ->RouteMessage(message);
    }
    std::uint8_t handled =
        static_cast<std::uint8_t>(group->Element()->CScreenElement::RouteMessage(message));
    if (handled != 0) {
        return handled;
    }
    namespace type = ui::message_type;
    switch (message.type) {
        case type::kKeyDown: case type::kKeyUp: case type::kChar:  // keyboard: to the focus child
            if (auto* const focus = group->focus; focus != nullptr) {
                handled = static_cast<std::uint8_t>(
                    focus->RouteMessage(message));
            }
            return handled;
        case type::kTimer:
        case type::kMouseMove:  // to every child
            for (std::uint32_t i = 0; i < group->children->length; ++i) {
                Child(group, i)->RouteMessage(message);
            }
            return handled;
        default:
            for (std::uint32_t i = 0; i < group->children->length && handled == 0; ++i) {
                const std::uint32_t accepts =
                    Child(group, i)->WantsMessage(&message);
                if (static_cast<std::uint8_t>(accepts) != 0) {
                    handled = static_cast<std::uint8_t>(
                        Child(group, i)->RouteMessage(message));
                }
            }
            return handled;
    }
}

S3RE_HOOK(0x004176b0, CScreenGroup_OnMouseMove, decltype(&CScreenGroup_OnMouseMove), Original_CScreenGroup_OnMouseMove,
          CScreenGroup_OnMouseMove);

// Purpose: Mouse movement over a group: tracks entering/leaving for the
// group and each child. AL is 0 (not handled); the rest of EAX is the last
// TrackMouse result, or 0.
std::uint32_t __fastcall CScreenGroup_OnMouseMove(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, Message message) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    group->Element()->TrackMouse(message);
    std::uint32_t result = 0;
    for (std::uint32_t i = 0; i < group->children->length; ++i) {
        result = Child(group, i)->TrackMouse(message);
    }
    return result & ~0xffu;
}

// The same members in the vtables of derived classes (CGroupControl,
// CDialog, the menu dialogs; CScreen for 0x417f60).

S3RE_HOOK(0x00429dd0, CGroupControl_SetFlag1F, decltype(&CGroupControl_SetFlag1F), Original_CGroupControl_SetFlag1F,
          CGroupControl_SetFlag1F);

// Purpose: A derived class's copy of the group's SetFlag1F.
std::uint32_t __fastcall CGroupControl_SetFlag1F(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, std::uint32_t argument) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::SetFlag1F(argument);
}

S3RE_HOOK(0x0042a030, CGroupControl_OnMoved, decltype(&CGroupControl_OnMoved), Original_CGroupControl_OnMoved,
          CGroupControl_OnMoved);

// Purpose: A derived class's copy of the group's "moved" handler.
std::uint32_t __fastcall CGroupControl_OnMoved(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, const PixelRect* rect,
                                                     const std::int32_t* delta) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::OnMoved(rect, delta);
}

S3RE_HOOK(0x0042a180, CGroupControl_Draw, decltype(&CGroupControl_Draw), Original_CGroupControl_Draw,
          CGroupControl_Draw);

// Purpose: A derived class's copy of the group's Draw.
std::uint32_t __fastcall CGroupControl_Draw(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, framework::CSurface* surface, const PixelRect* rectA,
                                                  const PixelRect* rectB) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::Draw(surface, rectA, rectB);
}

S3RE_HOOK(0x00429e10, CGroupControl_RouteMessage, decltype(&CGroupControl_RouteMessage), Original_CGroupControl_RouteMessage,
          CGroupControl_RouteMessage);

// Purpose: A derived class's copy of the group's message handling.
std::uint32_t __fastcall CGroupControl_RouteMessage(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, Message message) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::RouteMessage(message);
}

S3RE_HOOK(0x00417f60, CScreen_RouteMessage, decltype(&CScreen_RouteMessage), Original_CScreen_RouteMessage, CScreen_RouteMessage);

// Purpose: CScreen's message handling: the group's, on its group part at
// this-0x18.
std::uint32_t __fastcall CScreen_RouteMessage(ui::ElementThis<ui::CScreen>* self, void* /*edx*/, Message message) {
    CScreen* const screen = ObjectFromElement<CScreen>(self);
    return CScreenGroup_RouteMessage(ElementPlace<CScreenGroup>(screen), nullptr, message);
}

// ---------------------------------------------------------------------------
// CControl: a UI element with a tooltip (RTTI name; buttons, edit fields and
// the dialogs derive from it). These members get the address of its
// CScreenElement part ("this" below = control + 0x3c); the base is found
// through the vbtable at this-0x38. Fields (offsets from the control):
//   +0x08 a functor called on every timer tick (CControl::OnTimer
//         0x4183c0, not done)
//   +0x0c disabled (= !enabled, CControl::SetEnabled 0x418810)
//   +0x10 std::string: the tooltip text
//   +0x20 the tooltip object (deleted through its vtable slot 0)
//   +0x24 timeGetTime() of the last mouse movement
//   +0x28, +0x2c the mouse position then (16-bit message coordinates)
//   +0x30, +0x34 where the mouse was when the tooltip was opened
// The base's handler they end with (0x415c80, CScreenElement::vf12) is `xor
// al,al; ret 14h`: it does nothing and returns AL = 0, so these return
// whatever EAX held with AL cleared (callers only use AL).
// ---------------------------------------------------------------------------

namespace {

std::uint32_t BaseHandlerResult(const void* eax) {
    return msvc6::ByteOverLeftover(eax, 0);
}

// EAX left over in the control's handlers: its vbtable pointer.
std::uint32_t ControlVbptr(const CControl* control) {
    return msvc6::PointerLeftover(ui::Vbtable(control));
}

std::int32_t AbsoluteDifference(std::uint32_t a, std::uint32_t b) {
    const std::uint32_t d = a - b;
    const std::uint32_t sign = static_cast<std::uint32_t>(static_cast<std::int32_t>(d) >> 31);
    return static_cast<std::int32_t>((d ^ sign) - sign);  // cdq; xor; sub (so -2^31 stays negative)
}

}  // namespace

using VoidNoArgFn = decltype(&CControl_DeleteTooltip);
S3RE_HOOK(0x004187b0, CControl_DeleteTooltip, VoidNoArgFn, Original_CControl_DeleteTooltip, CControl_DeleteTooltip);

// Purpose: Closes a control's tooltip, if one is open. ECX is the control
// itself here.
void __fastcall CControl_DeleteTooltip(CControl* part, void* /*edx*/) {
    ui::CScreenElement* tooltip = part->tooltip;
    if (tooltip == nullptr) {
        return;
    }
    delete tooltip;  // scalar deleting destructor
    part->tooltip = 0;
}

S3RE_HOOK(0x00418380, CControl_OnLButtonDown, decltype(&CControl_OnLButtonDown), Original_CControl_OnLButtonDown, CControl_OnLButtonDown);

// Purpose: A control's handler for message type 0x10, the left mouse button
// going down: gives it the focus (vf03 with 0). Was OnMessage10.
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void* /*edx*/, Message /*message*/) {
    CControl* const control = ObjectFromElement<CControl>(self);
    control->Element()->SetFocus(nullptr);
    return BaseHandlerResult(ui::Vbtable(control));
}

S3RE_HOOK(0x00418430, CControl_OnMouseMove, decltype(&CControl_OnMouseMove), Original_CControl_OnMouseMove, CControl_OnMouseMove);

// Purpose: A control's mouse-movement handler (message type 0x16): notes the
// time and position (for the tooltip delay) and closes the tooltip once the
// mouse has moved more than 50 pixels from where it opened. Only AL (0) is
// defined in EAX.
std::uint32_t __fastcall CControl_OnMouseMove(ui::ElementThis<ui::CControl>* self, void* /*edx*/, Message message) {
    CControl* const control = ObjectFromElement<CControl>(self);
        control->last_move_time = Milliseconds();
    const std::uint32_t x = message.x;
    const std::uint32_t y = message.y;
    control->mouse_x = x;
    control->mouse_y = y;
    if (control->tooltip != nullptr) {
        if (AbsoluteDifference(control->mouse_x, control->tooltip_x) > kTooltipCloseDistance ||
            AbsoluteDifference(y, control->tooltip_y) > kTooltipCloseDistance) {
            CControl_DeleteTooltip(control, nullptr);
        }
    }
    return 0;
}

S3RE_HOOK(0x004184b0, CControl_OnMouseEnter, decltype(&CControl_OnMouseEnter), Original_CControl_OnMouseEnter, CControl_OnMouseEnter);

// Purpose: A control's "mouse entered" handler: nothing beyond the base's
// (empty) one.
std::uint32_t __fastcall CControl_OnMouseEnter(ui::ElementThis<ui::CControl>* self, void* /*edx*/, Message /*message*/) {
    return BaseHandlerResult(self);  // EAX still holds ECX
}

S3RE_HOOK(0x004184e0, CControl_OnMouseLeave, decltype(&CControl_OnMouseLeave), Original_CControl_OnMouseLeave, CControl_OnMouseLeave);

// Purpose: A control's "mouse left" handler: closes its tooltip.
std::uint32_t __fastcall CControl_OnMouseLeave(ui::ElementThis<ui::CControl>* self, void* /*edx*/, Message /*message*/) {
    CControl* const control = ObjectFromElement<CControl>(self);
    CControl_DeleteTooltip(control, nullptr);
    return BaseHandlerResult(ui::Vbtable(control));
}

// CGroupControl (a control that is also a group; its group part is "this"
// here, its control part's CScreenElement address this-0x7c).

S3RE_HOOK(0x00429e80, CGroupControl_OnLButtonDown, decltype(&CGroupControl_OnLButtonDown), Original_CGroupControl_OnLButtonDown,
          CGroupControl_OnLButtonDown);

// Purpose: CGroupControl's left-button-down handler (message type 0x10):
// the control's.
std::uint32_t __fastcall CGroupControl_OnLButtonDown(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, Message message) {
    CGroupControl* const control = ObjectFromElement<CGroupControl>(self);
    return CControl_OnLButtonDown(ElementPlace<CControl>(control), nullptr, message);
}

S3RE_HOOK(0x00429ec0, CGroupControl_OnMouseMove, decltype(&CGroupControl_OnMouseMove), Original_CGroupControl_OnMouseMove,
          CGroupControl_OnMouseMove);

// Purpose: CGroupControl's mouse-movement handler: the control's (tooltip),
// then the group's (children).
std::uint32_t __fastcall CGroupControl_OnMouseMove(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, Message message) {
    CGroupControl* const control = ObjectFromElement<CGroupControl>(self);
    CControl_OnMouseMove(ElementPlace<CControl>(control), nullptr, message);
    return CScreenGroup_OnMouseMove(ElementPlace<CScreenGroup>(control), nullptr, message);
}

S3RE_HOOK(0x00429f50, CGroupControl_OnMouseEnter, decltype(&CGroupControl_OnMouseEnter), Original_CGroupControl_OnMouseEnter,
          CGroupControl_OnMouseEnter);

// Purpose: CGroupControl's "mouse entered" handler: the control's.
std::uint32_t __fastcall CGroupControl_OnMouseEnter(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, Message message) {
    CGroupControl* const control = ObjectFromElement<CGroupControl>(self);
    return CControl_OnMouseEnter(ElementPlace<CControl>(control), nullptr, message);
}

S3RE_HOOK(0x00429f90, CGroupControl_OnMouseLeave, decltype(&CGroupControl_OnMouseLeave), Original_CGroupControl_OnMouseLeave,
          CGroupControl_OnMouseLeave);

// Purpose: CGroupControl's "mouse left" handler: the control's (closes the
// tooltip).
std::uint32_t __fastcall CGroupControl_OnMouseLeave(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, Message message) {
    CGroupControl* const control = ObjectFromElement<CGroupControl>(self);
    return CControl_OnMouseLeave(ElementPlace<CControl>(control), nullptr, message);
}

// ---------------------------------------------------------------------------
// Batch 25: the "shown on a screen" notification (vtable slot 0x6c, vf27) of
// groups and controls, and the background fill (slot 0x2c, vf11)
// ---------------------------------------------------------------------------

S3RE_HOOK(0x004177f0, CScreenGroup_OnShow, decltype(&CScreenGroup_OnShow), Original_CScreenGroup_OnShow, CScreenGroup_OnShow);

// Purpose: Tells every child of a group that the group is now shown on a
// screen or removed from it (vf27 of each child). The base's handler
// (0x582530) is empty. Was OnEnable.
// EAX: the vbtable pointer at this-0x7c (left over from that base call).
std::uint32_t __fastcall CScreenGroup_OnShow(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, std::uint32_t shown) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    for (std::uint32_t i = 0; i < group->children->length; ++i) {
        Child(group, i)->OnShow(shown);
    }
    return msvc6::PointerLeftover(ui::Vbtable(group));
}

S3RE_HOOK(0x00418520, CControl_OnShow, decltype(&CControl_OnShow), Original_CControl_OnShow, CControl_OnShow);

// Purpose: A control removed from its screen closes its tooltip (only the
// low byte of the argument counts). EAX: the vbtable pointer at this-0x38.
std::uint32_t __fastcall CControl_OnShow(ui::ElementThis<ui::CControl>* self, void* /*edx*/, std::uint32_t shown) {
    CControl* const control = ObjectFromElement<CControl>(self);
    if (static_cast<std::uint8_t>(shown) == 0) {
        CControl_DeleteTooltip(control, nullptr);
    }
    return ControlVbptr(control);
}

S3RE_HOOK(0x0042a000, CGroupControl_OnShow, decltype(&CGroupControl_OnShow), Original_CGroupControl_OnShow, CGroupControl_OnShow);

// Purpose: CGroupControl's "shown on a screen" handler: the control's
// (tooltip), then the group's (children).
std::uint32_t __fastcall CGroupControl_OnShow(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, std::uint32_t shown) {
    CGroupControl* const control = ObjectFromElement<CGroupControl>(self);
    CControl_OnShow(ElementPlace<CControl>(control), nullptr, shown);
    return CScreenGroup_OnShow(ElementPlace<CScreenGroup>(control), nullptr, shown);
}

using FillFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* surface, const PixelRect* rect);

S3RE_HOOK(0x00415b60, CScreenElement_FillBackground, decltype(&CScreenElement_FillBackground), Original_CScreenElement_FillBackground,
          CScreenElement_FillBackground);

// Purpose: Fills an element's area on a surface with its background colour
// (+0x04, 0x1111 after construction), unless its byte +0x1f is set
// (probably "transparent"). EAX: DDBlt's 0, else the byte in AL (the rest
// of EAX is the caller's; callers only pass it on).
std::uint32_t __fastcall CScreenElement_FillBackground(ui::CScreenElement* self, void* /*edx*/, framework::CSurface* surface, const PixelRect* rect) {
    const std::uint8_t transparent = self->flag1f;
    if (transparent != 0) {
        return transparent;
    }
    static_assert(sizeof(void*) != 4 || (sizeof(ddraw::BltFx) == 0x64 && offsetof(ddraw::BltFx, fill_colour) == 0x50));  // as the original builds it
    ddraw::BltFx fx = {};  // the original leaves all but these two fields uninitialized
    fx.size = sizeof(fx);
    fx.fill_colour = self->background;
    return DirectX_CSimpleSurface_DDBlt(surface, nullptr, rect, nullptr, nullptr, ddraw::kBltColorFill, &fx);
}

S3RE_HOOK(0x00417460, CScreenGroup_FillBackground, decltype(&CScreenGroup_FillBackground), Original_CScreenGroup_FillBackground,
          CScreenGroup_FillBackground);

// Purpose: A group's background fill: its CScreenElement part's.
std::uint32_t __fastcall CScreenGroup_FillBackground(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/, framework::CSurface* surface, const PixelRect* rect) {
    CScreenGroup* const group = ObjectFromElement<CScreenGroup>(self);
    return group->Element()->CScreenElement::FillBackground(surface, rect);
}

S3RE_HOOK(0x00429e50, CGroupControl_FillBackground, decltype(&CGroupControl_FillBackground), Original_CGroupControl_FillBackground,
          CGroupControl_FillBackground);

// Purpose: A derived class's copy of the group's background fill.
std::uint32_t __fastcall CGroupControl_FillBackground(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/, framework::CSurface* surface,
                                                            const PixelRect* rect) {
    return ObjectFromElement<CGroupControl>(self)->CScreenGroup::FillBackground(surface, rect);
}

}  // namespace s3re::game
