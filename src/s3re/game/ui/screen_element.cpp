// CScreenElement, the base class of the menu and in-game UI controls: rectangle, focus, messages, drawing; the dialogs'
// drawing resources next to it; and the members of CScreenGroup, CControl and CGroupControl that override its. Layouts
// in re/ui_classes.md.

#include "game/ui/screen_element.h"
#include "game/graphics/direct_draw.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/raw.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_message.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <array>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <vector>

namespace s3re::game {

using ui::CScreenElement;
using ui::CScreenGroup;

namespace {

// The background colour a new element fills with (CScreenElement +0x04).
constexpr std::uint32_t kDefaultBackground = 0x1111;
// A control's tooltip closes once the mouse moved this far (pixels, in x or
// y) from where it opened.
constexpr std::int32_t kTooltipCloseDistance = 50;  // compared signed, like the original
// DDPIXELFORMAT is 32 bytes (Dialog::PixelFormat copies it as dwords).
constexpr int kPixelFormatDwords = sizeof(ddraw::PixelFormat) / 4;
static_assert(kPixelFormatDwords == 8);

// The parent's CScreenElement part.
ui::CScreenElement* ParentBase(ui::CScreenGroup* parent) { return parent->Element(); }

}  // namespace

// A 20-byte input message, passed by value (game/ui/ui_message.h).
using ui::Message;

framework::CSurface* Dialog_Surface();
void* Dialog_PixelFormat(void* out);
void* Dialog_Font(std::uint32_t index);
std::uint32_t Dialog_Color(std::uint32_t index);
gfx::CGraphicsData* Dialog_GraphicsData();
void* Dialog_Pen();

// ---- Construction and destruction ----

// Constructor of a UI element with an empty rectangle.
ui::CScreenElement::CScreenElement()
    : background(kDefaultBackground),
      rect{},
      parent(nullptr),
      has_focus(0),
      mouse_inside(0),
      needs_redraw(1),
      transparent(0) {}

// Byte +0x1f is left as it was (the original doesn't set it here).
ui::CScreenElement::CScreenElement(const PixelRect& place)
    : background(kDefaultBackground), rect(place), parent(nullptr), has_focus(0), mouse_inside(0), needs_redraw(1) {}

// Destructor of a UI element: removes it from its parent.
ui::CScreenElement::~CScreenElement() noexcept(false) {
    if (parent != nullptr) {
        parent->RemoveChild(this);
    }
}

S3RE_METHOD(0x00415610, ui::CScreenElement::CScreenElement);

S3RE_METHOD(0x004156b0, ui::CScreenElement::~CScreenElement);

// ---- Rectangle ----

S3RE_METHOD(0x004156e0, ui::CScreenElement::SetRect);

// Moves and/or resizes an element and tells it (virtual "moved" and "resized" handlers, with the change).
void ui::CScreenElement::SetRect(const PixelRect& rect) {
    const PixelRect now = rect;  // a copy: `rect` may be the element's own rectangle
    PixelRect& own = this->rect;
    const PixelPoint moved{now.left - own.left, now.top - own.top};
    const PixelSize grown{(now.right - own.right) - now.left + own.left, (now.bottom - own.bottom) - now.top + own.top};
    own = now;
    if (moved.x != 0 || moved.y != 0) {
        OnMoved(now, moved);
    }
    if (grown.width != 0 || grown.height != 0) {
        OnResized(now);
    }
}

S3RE_METHOD(0x00415780, ui::CScreenElement::MoveBy);

// Moves an element by an offset.
void ui::CScreenElement::MoveBy(std::int32_t dx, std::int32_t dy) {
    const PixelRect& own = rect;
    const PixelRect moved{own.left + dx, own.top + dy, own.right + dx, own.bottom + dy};
    SetRect(moved);
}

S3RE_METHOD(0x00415800, ui::CScreenElement::ContainsPoint);

// Whether a screen point (16-bit coordinates) lies inside the element.
bool ui::CScreenElement::ContainsPoint(std::uint32_t x, std::uint32_t y) {
    const PixelPoint point{static_cast<std::int32_t>(x & 0xffff), static_cast<std::int32_t>(y & 0xffff)};
    return PointInside(rect, point);
}

// ---- Parent, focus, redraw ----

S3RE_METHOD(0x004157d0, ui::CScreenElement::SetParent);

// Puts the element into a container (or takes it out with null) and tells it.
void ui::CScreenElement::SetParent(ui::CScreenGroup* parent) {
    if (this->parent == parent) {
        return;
    }
    this->parent = parent;
    OnParentChanged(parent != nullptr);
}

S3RE_METHOD(0x00415830, ui::CScreenElement::NeedsRedraw);

// Whether the element must be drawn again.
bool ui::CScreenElement::NeedsRedraw() { return needs_redraw; }

S3RE_METHOD(0x00415840, ui::CScreenElement::IsOffScreen);

// Whether the element is not on a screen.
bool ui::CScreenElement::IsOffScreen() { return GetScreen() == nullptr; }

S3RE_METHOD(0x00415ba0, ui::CScreenElement::SetFocus);

// Gives the element the keyboard focus: tells the parent, then the element itself.
void ui::CScreenElement::SetFocus(ui::CScreenElement* /*unused*/) {
    has_focus = 1;
    if (ui::CScreenGroup* const parent = this->parent; parent != nullptr) {
        ParentBase(parent)->SetFocus(this);
    }
    OnFocusChanged(true);
}

S3RE_METHOD(0x00415bd0, ui::CScreenElement::KillFocus);

// Takes the focus away from the element (and tells it, if it had it).
void ui::CScreenElement::KillFocus() {
    if (has_focus != 0) {
        OnFocusChanged(false);
    }
    has_focus = 0;
}

S3RE_METHOD(0x00415bf0, ui::CScreenElement::Invalidate);

// Marks the element for redrawing and passes that on to its parent.
void ui::CScreenElement::Invalidate() {
    needs_redraw = 1;
    ui::CScreenGroup* const parent = this->parent;
    if (parent == nullptr) {
        return;
    }
    ParentBase(parent)->Invalidate();
}

S3RE_METHOD(0x00415ca0, ui::CScreenElement::OnParentChanged);

// Called by SetParent when the element gets or loses its parent: tells the element that it is now shown on a screen, if
// the new parent chain reaches one, or that it was removed from it.
void ui::CScreenElement::OnParentChanged(bool attached) {
    if (static_cast<std::uint8_t>(attached) == 0) {
        OnShow(false);
        return;
    }
    ui::CScreenGroup* const screen = GetScreen();
    if (screen == nullptr) {
        return;
    }
    OnShow(true);
}

S3RE_METHOD(0x004160d0, ui::CScreenElement::GetScreen);

// The screen (CScreen) the element is on: asks the parent, null without one.
ui::CScreenGroup* ui::CScreenElement::GetScreen() {
    ui::CScreenGroup* const parent = this->parent;
    if (parent == nullptr) {
        return nullptr;
    }
    return ParentBase(parent)->GetScreen();
}

S3RE_METHOD(0x00416c60, ui::CScreenElement::MakeTransparent);

// Makes the element transparent: no background is filled.
void ui::CScreenElement::MakeTransparent() { transparent = 1; }

// ---- Messages and drawing ----

S3RE_METHOD(0x00415850, ui::CScreenElement::OnMessage);

// Entry point for an input message: the element takes it if its "accepts" check agrees, then handles it.
bool ui::CScreenElement::OnMessage(Message message) {
    has_focus = 1;
    return WantsMessage(message) && RouteMessage(message);
}

S3RE_METHOD(0x00415890, ui::CScreenElement::WantsMessage);

// Whether a message concerns this element: always, or for the mouse if its position lies inside.
bool ui::CScreenElement::WantsMessage(const Message& message) {
    namespace type = ui::message_type;
    switch (message.type) {
    case type::kKeyDown:
    case type::kKeyUp:
    case type::kChar:
    case type::kTimer:
    case type::kCommand:
    case type::kMciNotify: return true;
    default: return ContainsPoint(message.x, message.y);
    }
}

S3RE_METHOD(0x004158d0, ui::CScreenElement::RouteMessage);

// Passes a message to the element's handler for its type (one virtual function per type); 0 for types it has no handler
// for.
bool ui::CScreenElement::RouteMessage(Message message) {
    namespace type = ui::message_type;
    switch (message.type) {
    case type::kKeyDown: return OnKeyDown(message);
    case type::kKeyUp: return OnKeyUp(message);
    case type::kChar: return OnChar(message);
    case type::kLButtonDown: return OnLButtonDown(message);
    case type::kLButtonUp: return OnLButtonUp(message);
    case type::kRButtonDown: return OnRButtonDown(message);
    case type::kRButtonUp: return OnRButtonUp(message);
    case type::kMouseMove: return OnMouseMove(message);
    case type::kMciNotify: return OnMciNotify(message);
    case type::kTimer: return OnTimer();
    case type::kCommand: return OnCommand(message);
    default: return false;
    }
}

S3RE_METHOD(0x00415c80, ui::CScreenElement::OnLButtonDown);  // (the other handlers too)
S3RE_METHOD(0x00415c90, ui::CScreenElement::OnFocusChanged);
S3RE_METHOD(0x00416180, ui::CScreenElement::AcceptsFocus);
S3RE_METHOD(0x00415c10, ui::CScreenElement::TrackMouse);

// Notices the mouse entering or leaving the element (from a message's position) and calls the matching handler once.
void ui::CScreenElement::TrackMouse(Message message) {
    const bool inside = ContainsPoint(message.x, message.y);
    if (inside == (mouse_inside != 0)) {
        return;
    }
    mouse_inside = inside ? 1 : 0;
    if (inside) {
        OnMouseEnter(message);
    } else {
        OnMouseLeave(message);
    }
}

S3RE_METHOD(0x00415aa0, ui::CScreenElement::DrawClipped);

// Draws the part of the element inside a clip rectangle (if any), then marks it as drawn.
void ui::CScreenElement::DrawClipped(framework::CSurface* surface, const PixelRect& clip) {
    const PixelRect visible = Overlap(clip, rect);
    if (!IsEmpty(visible)) {
        Draw(surface, visible, visible);
    }
    needs_redraw = 0;
}

S3RE_METHOD(0x00415af0, ui::CScreenElement::Draw);

// Draws the element into a rectangle unless it is empty, then marks it as drawn.
void ui::CScreenElement::Draw(framework::CSurface* surface, const PixelRect& rect, const PixelRect& /*unused*/) {
    if (!IsEmpty(rect)) {
        FillBackground(surface, rect);
    }
    needs_redraw = 0;
}

// ---- Dialog globals: the drawing resources of the menu screens, filled by Dialog::Init ----

S3RE_FUNCTION(0x00416870, Dialog_Surface);

// The DirectDraw surface the dialogs draw on with GDI (0x7a823c).
framework::CSurface* Dialog_Surface() { return g_dialogSurface; }

S3RE_FUNCTION(0x004168c0, Dialog_GraphicsData);

// The graphics data (CGraphicsData*) the dialogs take texts and GUI images from (0x7a8238).
gfx::CGraphicsData* Dialog_GraphicsData() { return g_dialogGraphicsData; }

S3RE_FUNCTION(0x00416c50, Dialog_Pen);

// The pen the dialogs draw the cursor and frames with (0x7a8240).
void* Dialog_Pen() { return g_dialogPen; }

S3RE_FUNCTION(0x00416880, Dialog_PixelFormat);

// Copies out the pixel format (DDPIXELFORMAT, 32 bytes at 0x7a8020) of the dialogs' drawing surface.
void* Dialog_PixelFormat(void* out) {
    auto* to = static_cast<std::uint32_t*>(out);
    for (int i = 0; i < kPixelFormatDwords; ++i) {
        to[i] = g_dialogPixelFormat[i];
    }
    return out;
}

S3RE_FUNCTION(0x004168a0, Dialog_Font);

// A dialog font by index (font table 0x7a809c).
void* Dialog_Font(std::uint32_t index) { return g_dialogFonts[index]; }

S3RE_FUNCTION(0x004168b0, Dialog_Color);

// A dialog colour by index (colour table 0x7a8064, 14 entries).
std::uint32_t Dialog_Color(std::uint32_t index) { return g_dialogColors[index]; }

// ---- CScreenGroup: the container of child elements ----

S3RE_METHOD(0x00417100, ui::CScreenGroup::WantsMessage);

// Whether a message concerns a group: if it concerns its element part, or unless its byte -0x78 (probably "only
// inside") is set.
bool ui::CScreenGroup::WantsMessage(const Message& message) {
    if (Element()->CScreenElement::WantsMessage(message)) {
        return true;
    }
    return only_inside == 0;
}

S3RE_METHOD(0x00417650, ui::CScreenGroup::SetFocus);

// Gives a group the focus and records which child has it, telling the previous child (virtual 0x10).
void ui::CScreenGroup::SetFocus(ui::CScreenElement* child) {
    Element()->CScreenElement::SetFocus(child);
    auto* const old = focus;
    if (old == child) {
        return;
    }
    focus = child;
    if (old == nullptr) {
        return;
    }
    old->KillFocus();
}

S3RE_METHOD(0x00417680, ui::CScreenGroup::KillFocus);

// Takes the focus from a group and from its focused child.
void ui::CScreenGroup::KillFocus() {
    auto* const old = focus;
    focus = nullptr;
    if (old != nullptr) {
        old->KillFocus();
    }
    Element()->CScreenElement::KillFocus();
}

S3RE_METHOD(0x00429d70, ui::CGroupControl::SetFocus);

// A derived class's copy of the group's SetFocus (same object pointer).
void ui::CGroupControl::SetFocus(ui::CScreenElement* child) { CScreenGroup::SetFocus(child); }

S3RE_METHOD(0x00429df0, ui::CGroupControl::WantsMessage);

// A derived class's copy of the group's WantsMessage.
bool ui::CGroupControl::WantsMessage(const Message& message) { return CScreenGroup::WantsMessage(message); }

S3RE_METHOD(0x00429fd0, ui::CGroupControl::OnParentChanged);

// A derived class's parent-changed handler: the element's.
void ui::CGroupControl::OnParentChanged(bool attached) { Element()->CScreenElement::OnParentChanged(attached); }

// Constructor of a static control (probably a text or picture element of a menu) at a screen rectangle.
ui::CStaticControl::CStaticControl(const PixelRect& place) : CScreenElement(place) {}

S3RE_METHOD(0x0041c3c0, ui::CStaticControl::CStaticControl);

namespace {

CScreenElement* Child(CScreenGroup* group, std::uint32_t index) {
    return group->children.At(static_cast<std::int32_t>(index));
}

}  // namespace

S3RE_METHOD(0x00417be0, ui::CScreenGroup::MakeTransparent);

// Makes a group and every child transparent.
void ui::CScreenGroup::MakeTransparent() {
    Element()->CScreenElement::MakeTransparent();
    for (std::uint32_t i = 0; i < children.size(); ++i) {
        Child(this, i)->MakeTransparent();
    }
}

S3RE_METHOD(0x00417ab0, ui::CScreenGroup::OnMoved);

// The "moved" handler of a group: moves every child by the same offset. The base's handler (0x45c380) is empty.
void ui::CScreenGroup::OnMoved(const PixelRect& /*rect*/, PixelPoint delta) {
    for (std::uint32_t i = 0; i < children.size(); ++i) {
        Child(this, i)->MoveBy(delta.x, delta.y);
    }
}

S3RE_METHOD(0x00417480, ui::CScreenGroup::Draw);

// Draws a group: its own background, then every child clipped to the area being drawn (the first or second rectangle,
// by byte -0x78), then clears the group's "needs redraw" byte.
void ui::CScreenGroup::Draw(framework::CSurface* surface, const PixelRect& rectA, const PixelRect& rectB) {
    Element()->CScreenElement::Draw(surface, rectA, rectB);
    for (std::uint32_t i = 0; i < children.size(); ++i) {
        const PixelRect visible = Overlap(only_inside != 0 ? rectA : rectB, Child(this, i)->rect);
        Child(this, i)->Draw(surface, visible, rectB);
    }
    Element()->needs_redraw = 0;
    children.size();
}

S3RE_METHOD(0x00417130, ui::CScreenGroup::RouteMessage);

// Message handling of a group: a child that captured the input gets the message first; otherwise the group's own
// handlers, then the focused child (keys), all children (the timer, mouse movement) or the first child that accepts it (other types).
bool ui::CScreenGroup::RouteMessage(Message message) {
    if (ui::CScreenElement* const captured = this->captured; captured != nullptr) {
        if (!captured->WantsMessage(message)) {
            return false;
        }
        // (re-read after the call, as in the original)
        return this->captured->RouteMessage(message);
    }
    bool handled = Element()->CScreenElement::RouteMessage(message);
    if (handled) {
        return true;
    }
    namespace type = ui::message_type;
    switch (message.type) {
    case type::kKeyDown:
    case type::kKeyUp:
    case type::kChar:  // keyboard: to the focus child
        if (auto* const focus = this->focus; focus != nullptr) {
            handled = focus->RouteMessage(message);
        }
        return handled;
    case type::kTimer:
    case type::kMouseMove:  // to every child
        for (std::uint32_t i = 0; i < children.size(); ++i) {
            Child(this, i)->RouteMessage(message);
        }
        return handled;
    default:
        for (std::uint32_t i = 0; i < children.size() && !handled; ++i) {
            if (Child(this, i)->WantsMessage(message)) {
                handled = Child(this, i)->RouteMessage(message);
            }
        }
        return handled;
    }
}

S3RE_METHOD(0x004176b0, ui::CScreenGroup::OnMouseMove);

// Mouse movement over a group: tracks entering/leaving for the group and each child.
bool ui::CScreenGroup::OnMouseMove(Message message) {
    Element()->TrackMouse(message);
    for (std::uint32_t i = 0; i < children.size(); ++i) {
        Child(this, i)->TrackMouse(message);
    }
    return false;
}

S3RE_METHOD(0x00429dd0, ui::CGroupControl::MakeTransparent);

// A derived class's copy of the group's MakeTransparent.
void ui::CGroupControl::MakeTransparent() { CScreenGroup::MakeTransparent(); }

S3RE_METHOD(0x0042a030, ui::CGroupControl::OnMoved);

// A derived class's copy of the group's "moved" handler.
void ui::CGroupControl::OnMoved(const PixelRect& rect, PixelPoint delta) { CScreenGroup::OnMoved(rect, delta); }

S3RE_METHOD(0x0042a180, ui::CGroupControl::Draw);

// A derived class's copy of the group's Draw.
void ui::CGroupControl::Draw(framework::CSurface* surface, const PixelRect& rectA, const PixelRect& rectB) {
    CScreenGroup::Draw(surface, rectA, rectB);
}

S3RE_METHOD(0x00429e10, ui::CGroupControl::RouteMessage);

// A derived class's copy of the group's message handling.
bool ui::CGroupControl::RouteMessage(Message message) { return CScreenGroup::RouteMessage(message); }

S3RE_METHOD(0x00417f60, ui::CScreen::RouteMessage);

// CScreen's message handling: the group's.
bool ui::CScreen::RouteMessage(Message message) { return CScreenGroup::RouteMessage(message); }

// ---- CControl: a UI element with a tooltip ----

namespace {

std::int32_t AbsoluteDifference(std::uint32_t a, std::uint32_t b) {
    const std::uint32_t d = a - b;
    const std::uint32_t sign = static_cast<std::uint32_t>(static_cast<std::int32_t>(d) >> 31);
    return static_cast<std::int32_t>((d ^ sign) - sign);  // cdq; xor; sub (so -2^31 stays negative)
}

}  // namespace

S3RE_METHOD(0x004187b0, ui::CControl::DeleteTooltip);

// Closes a control's tooltip, if one is open.
void ui::CControl::DeleteTooltip() { tooltip.reset(); }

S3RE_METHOD(0x00418380, ui::CControl::OnLButtonDown);

// A control's handler for the left mouse button going down: gives it the focus.
bool ui::CControl::OnLButtonDown(Message /*message*/) {
    Element()->SetFocus(nullptr);
    return false;
}

S3RE_METHOD(0x00418430, ui::CControl::OnMouseMove);

// A control's mouse-movement handler (message type 0x16): notes the time and position (for the tooltip delay) and
// closes the tooltip once the mouse has moved more than 50 pixels from where it opened.
bool ui::CControl::OnMouseMove(Message message) {
    last_move_time = Milliseconds();
    const std::uint32_t x = message.x;
    const std::uint32_t y = message.y;
    mouse_x = x;
    mouse_y = y;
    if (tooltip != nullptr) {
        if (AbsoluteDifference(mouse_x, tooltip_x) > kTooltipCloseDistance ||
            AbsoluteDifference(y, tooltip_y) > kTooltipCloseDistance) {
            DeleteTooltip();
        }
    }
    return false;
}

S3RE_METHOD(0x004184b0, ui::CControl::OnMouseEnter);

// A control's "mouse entered" handler: nothing beyond the base's (empty) one.
void ui::CControl::OnMouseEnter(Message /*message*/) {}

S3RE_METHOD(0x004184e0, ui::CControl::OnMouseLeave);

// A control's "mouse left" handler: closes its tooltip.
void ui::CControl::OnMouseLeave(Message /*message*/) { DeleteTooltip(); }

// ---- CGroupControl: a control that is also a group ----

S3RE_METHOD(0x00429e80, ui::CGroupControl::OnLButtonDown);

// CGroupControl's left-button-down handler (message type 0x10): the control's.
bool ui::CGroupControl::OnLButtonDown(Message message) { return CControl::OnLButtonDown(message); }

S3RE_METHOD(0x00429ec0, ui::CGroupControl::OnMouseMove);

// CGroupControl's mouse-movement handler: the control's (tooltip), then the group's (children).
bool ui::CGroupControl::OnMouseMove(Message message) {
    CControl::OnMouseMove(message);
    return CScreenGroup::OnMouseMove(message);
}

S3RE_METHOD(0x00429f50, ui::CGroupControl::OnMouseEnter);

// CGroupControl's "mouse entered" handler: the control's.
void ui::CGroupControl::OnMouseEnter(Message message) { CControl::OnMouseEnter(message); }

S3RE_METHOD(0x00429f90, ui::CGroupControl::OnMouseLeave);

// CGroupControl's "mouse left" handler: the control's (closes the tooltip).
void ui::CGroupControl::OnMouseLeave(Message message) { CControl::OnMouseLeave(message); }

// ---- Shown on a screen, and the background fill ----

S3RE_METHOD(0x004177f0, ui::CScreenGroup::OnShow);

// Tells every child of a group that the group is now shown on a screen or removed from it.
void ui::CScreenGroup::OnShow(bool shown) {
    for (std::uint32_t i = 0; i < children.size(); ++i) {
        Child(this, i)->OnShow(shown);
    }
}

S3RE_METHOD(0x00418520, ui::CControl::OnShow);

// A control removed from its screen closes its tooltip (only the low byte of the argument counts).
void ui::CControl::OnShow(bool shown) {
    if (static_cast<std::uint8_t>(shown) == 0) {
        DeleteTooltip();
    }
}

S3RE_METHOD(0x0042a000, ui::CGroupControl::OnShow);

// CGroupControl's "shown on a screen" handler: the control's (tooltip), then the group's (children).
void ui::CGroupControl::OnShow(bool shown) {
    CControl::OnShow(shown);
    CScreenGroup::OnShow(shown);
}

S3RE_METHOD(0x00415b60, ui::CScreenElement::FillBackground);

// Fills an element's area on a surface with its background colour (+0x04, 0x1111 after construction), unless it
// is transparent.
void ui::CScreenElement::FillBackground(framework::CSurface* surface, const PixelRect& rect) {
    if (transparent != 0) {
        return;
    }
    // as the original builds it
    ddraw::BltFx fx = {};
    fx.size = sizeof(fx);
    fx.fill_colour = background;
    surface->DDBlt(&rect, nullptr, nullptr, ddraw::kBltColorFill, &fx);
}

S3RE_METHOD(0x00417460, ui::CScreenGroup::FillBackground);

// A group's background fill: its CScreenElement part's.
void ui::CScreenGroup::FillBackground(framework::CSurface* surface, const PixelRect& rect) {
    Element()->CScreenElement::FillBackground(surface, rect);
}

S3RE_METHOD(0x00429e50, ui::CGroupControl::FillBackground);

// A derived class's copy of the group's background fill.
void ui::CGroupControl::FillBackground(framework::CSurface* surface, const PixelRect& rect) {
    CScreenGroup::FillBackground(surface, rect);
}

}  // namespace s3re::game
