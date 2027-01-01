#pragma once

// The CScreenElement family of UI classes, named after their RTTI classes: CScreenGroup and CControl derive virtually
// from CScreenElement. Only the fields our code uses are named; unkXX = unknown. More in re/ui_classes.md.

#include "containers/vector.h"
#include "game/class_types.h"
#include "game/ui/functors.h"
#include "game/ui/ui_message.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <memory>
#include <vector>

namespace s3re::game::ui {
struct CStaticText;
}

namespace s3re::game::ui {

// The base of all controls and screens.
struct CScreenElement {
    CScreenElement();                        // 0x415610: an empty rectangle
    CScreenElement(const PixelRect* place);  // 0x415660: leaves flag1f as it was
    CScreenElement(const CScreenElement&) = delete;
    CScreenElement& operator=(const CScreenElement&) = delete;
    virtual ~CScreenElement() noexcept(false);                 // 0x4156b0
    virtual std::uint32_t SetParent(CScreenGroup* container);  // 0x4157d0
    virtual std::uint32_t OnMessage(Message message);          // 0x415850
    // 0x415ba0 a group remembers the child
    virtual std::uint32_t SetFocus(CScreenElement* child);
    virtual std::uint32_t KillFocus();                  // 0x415bd0
    virtual std::uint32_t AcceptsFocus() { return 0; }  // 0x416180
    // 0x416c60 probably "transparent"
    virtual std::uint32_t SetFlag1F(std::uint32_t flag);
    virtual std::uint32_t Invalidate();                          // 0x415bf0
    virtual std::uint32_t WantsMessage(const Message* message);  // 0x415890
    virtual std::uint32_t RouteMessage(Message message);         // 0x4158d0
    // 0x415af0
    virtual std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b);
    virtual std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect);  // 0x415b60
    // The handlers per message type (DispatchMessage); not handled here.
    virtual std::uint32_t OnLButtonDown(Message) { return 0; }                     // 0x415c80
    virtual std::uint32_t OnLButtonUp(Message) { return 0; }                       // 0x415c80
    virtual std::uint32_t OnMessage13(Message) { return 0; }                       // 0x415c80
    virtual std::uint32_t OnMessage15(Message) { return 0; }                       // 0x415c80
    virtual std::uint32_t OnMouseMove(Message) { return 0; }                       // 0x415c80
    virtual std::uint32_t OnKeyDown(Message) { return 0; }                         // 0x415c80
    virtual std::uint32_t OnKeyUp(Message) { return 0; }                           // 0x415c80
    virtual std::uint32_t OnChar(Message) { return 0; }                            // 0x415c80
    virtual std::uint32_t OnMessage20(Message) { return 0; }                       // 0x415c80
    virtual std::uint32_t OnTimer() { return 0; }                                  // 0x416180
    virtual std::uint32_t OnCommand(Message) { return 0; }                         // 0x415c80
    virtual std::uint32_t OnMouseEnter(Message) { return 0; }                      // 0x415c80
    virtual std::uint32_t OnMouseLeave(Message) { return 0; }                      // 0x415c80
    virtual std::uint32_t OnFocusChanged(std::uint32_t /*focused*/) { return 0; }  // 0x415c90
    virtual std::uint32_t OnParentChanged(std::uint32_t attached);                 // 0x415ca0
    // The original's three are empty (shared functions); no caller uses a result.
    virtual std::uint32_t OnShow(std::uint32_t /*shown*/) { return 0; }                                      // 0x582530
    virtual std::uint32_t OnMoved(const PixelRect* /*rect*/, const std::int32_t* /*delta*/) { return 0; }    // 0x45c380
    virtual std::uint32_t OnResized(const PixelRect* /*rect*/, const std::int32_t* /*delta*/) { return 0; }  // 0x45c380
    virtual CScreenGroup* GetScreen();                                                                       // 0x4160d0
    virtual std::uint32_t QueueMessage(Message message);                                                     // 0x4160f0

    std::uint32_t background;   // 0x04 fill colour (0x1111 after construction)
    PixelRect rect;             // 0x08 screen coordinates
    CScreenGroup* parent;       // 0x18 the container: a CScreenGroup (sub)object
    std::uint8_t has_focus;     // 0x1c
    std::uint8_t mouse_inside;  // 0x1d
    std::uint8_t needs_redraw;  // 0x1e
    std::uint8_t flag1f;        // 0x1f set by vf06; probably "transparent" (no background fill)

    std::uint32_t ContainsPoint(std::uint32_t x, std::uint32_t y);
    void DrawClipped(framework::CSurface* surface, const PixelRect* clip);
    ddraw::DeviceContext GetClippedDC(framework::CSurface* surface, std::int32_t left, std::int32_t top,
                                      std::int32_t right, std::int32_t bottom);
    std::int32_t GetLineHeight(std::uint32_t arg1);
    std::uint32_t IsOffScreen();
    std::uint32_t MoveBy(std::int32_t dx, std::int32_t dy);
    std::uint32_t NeedsRedraw();
    std::uint32_t PostCommand(std::uint32_t a, std::uint32_t b);
    PixelRect* Rect();
    std::int32_t ReleaseDC(framework::CSurface* surface, ddraw::DeviceContext dc);
    std::uint32_t SetRect(const PixelRect* rect);
    std::uint32_t TrackMouse(Message message);

    PixelRect* IntersectRects(PixelRect* out, const PixelRect* a, const PixelRect* b);
};

// The base of the labels and pictures.
struct CStaticControl : CScreenElement {
    explicit CStaticControl(const PixelRect* place);  // 0x41c3c0
};

// A static control with a text.
struct CStaticText : CStaticControl {
    CStaticText(const PixelRect* place, const std::string* label, std::uint32_t font);  // 0x41c3e0
    CStaticText(const PixelRect* place, std::uint32_t textId, std::uint32_t font);      // 0x41c680
    ~CStaticText() noexcept(false) override;                                            // 0x41c580
    // 0x41ca70
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;

    std::uint8_t unk20;  // 0x20 set to 0; Draw: "has its own text colour" (+0x24)
    std::uint8_t unk21[3];
    std::uint32_t text_colour;  // 0x24 Draw's colour when unk20 is set (CStaticText::SetTextColor 0x41ca30)
    std::string text;           // 0x28
    std::uint8_t unk38;         // 0x38 set to 0; highlighted (CStaticText::SetHighlight 0x41ca20)
    std::uint8_t unk39[3];
    // 0x3c the DrawTextA format of Draw (0x24 = DT_VCENTER | DT_SINGLELINE when 0 is passed).
    std::uint32_t format;
    // 0x40 the Dialog font and colour index of Draw (the iFontType of the
    // original's VERIFY texts; 5 = static text, 6 its highlighted form, 7 a
    // header with a shadow, 0xc a tooltip with a shadow). Was `style`.
    std::uint32_t font_type;

    void SetColor(std::uint32_t colour);
    void SetFontType(std::uint32_t fontType);
    void SetFormat(std::uint32_t format);
    void SetHighlight(std::uint32_t highlight);
    void SetTextId(std::uint32_t textId);
};

using ChildVector = containers::Vector<CScreenElement*>;
// The mode some of the UI's searches for a child pass (an ordered vector
// ignores it and finds the first equal one from the index on).

// The container of child elements.
struct CScreenGroup : virtual CScreenElement {
    explicit CScreenGroup(const PixelRect* place);                // 0x416c70
    ~CScreenGroup() noexcept(false) override;                     // 0x416da0
    virtual std::uint32_t AddChild(CScreenElement* child);        // 0x416f10
    virtual std::uint32_t RemoveChild(CScreenElement* child);     // 0x416fe0
    std::uint32_t SetFocus(CScreenElement* child) override;       // 0x417650
    std::uint32_t KillFocus() override;                           // 0x417680
    std::uint32_t SetFlag1F(std::uint32_t flag) override;         // 0x417be0
    std::uint32_t WantsMessage(const Message* message) override;  // 0x417100
    std::uint32_t RouteMessage(Message message) override;         // 0x417130
    // 0x417480
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) override;
    // 0x417460
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;
    std::uint32_t OnMouseMove(Message message) override;                               // 0x4176b0
    std::uint32_t OnShow(std::uint32_t shown) override;                                // 0x4177f0
    std::uint32_t OnMoved(const PixelRect* rect, const std::int32_t* delta) override;  // 0x417ab0

    std::uint8_t only_inside;  // 0x08 1 after construction; probably "only messages
                               //      inside"; also picks Draw's clip
    std::uint8_t unk09[3];
    ChildVector children;      // 0x0c
    CScreenElement* focus;     // 0x28 focused child
    std::uint32_t unk2c;       // 0x2c
    CScreenElement* captured;  // 0x30 child that captured the input
    // What PushModal saved for PopModal (the last pushed is taken first; PopModal without a PushModal finds none).
    std::vector<CScreenElement*> saved_captured;  // 0x34
    std::vector<CScreenElement*> saved_focus;     // 0x4c
    std::vector<bool> saved_added;                // 0x64 PushModal added the child

    // The CScreenElement virtual base.
    CScreenElement* Element() const { return const_cast<CScreenElement*>(&static_cast<const CScreenElement&>(*this)); }

    void PopModal(CScreenElement* child);
    void PushModal(CScreenElement* element);
    std::uint32_t ShowChild(std::uint32_t show, CScreenElement* child);
};

// A whole screen or menu page.
struct CScreen : CScreenGroup {
    CScreen();                                             // 0x417d10: 800 x 600
    ~CScreen() noexcept(false) override;                   // 0x42a750
    std::uint32_t OnMessage(Message message) override;     // 0x417e70
    std::uint32_t RouteMessage(Message message) override;  // 0x417f60
    CScreen* GetScreen() override { return this; }         // 0x417f90
    std::uint32_t QueueMessage(Message message) override;  // 0x417fa0

    std::deque<Message> messages;  // 0x7c queued console messages

    std::uint32_t HasQueuedMessages() const;
    void* InitDialogs(framework::CSurface* surface, gfx::CGraphicsData* graphicsData);
    void ProcessQueuedMessage();
};

// A UI element with a tooltip.
struct CControl : virtual CScreenElement {
    explicit CControl(PixelRect place);                       // 0x417fe0
    ~CControl() noexcept(false) override;                     // 0x4180a0
    virtual std::uint32_t SetEnabled(std::uint32_t enabled);  // 0x418810
    std::uint32_t AcceptsFocus() override { return 1; }       // 0x418800
    // 0x4187d0
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) override;
    std::uint32_t OnLButtonDown(Message message) override;  // 0x418380
    std::uint32_t OnMouseMove(Message message) override;    // 0x418430
    std::uint32_t OnTimer() override;                       // 0x4183c0
    std::uint32_t OnMouseEnter(Message message) override;   // 0x4184b0
    std::uint32_t OnMouseLeave(Message message) override;   // 0x4184e0
    std::uint32_t OnShow(std::uint32_t shown) override;     // 0x418520

    // 0x08 a functor called on every timer tick (CControl::OnTimer 0x4183c0), 0 = none
    SenderCallback* timer_functor;
    std::uint8_t disabled;  // 0x0c = !enabled (CControl::SetEnabled 0x418810)
    std::uint8_t pad0d[3];
    std::string tooltip_text;              // 0x10
    std::unique_ptr<CStaticText> tooltip;  // 0x20 the tooltip object
    std::uint32_t last_move_time;          // 0x24 timeGetTime() of the last mouse movement
    std::uint32_t mouse_x;                 // 0x28
    std::uint32_t mouse_y;                 // 0x2c
    std::uint32_t tooltip_x;               // 0x30 where the mouse was when the tooltip opened
    std::uint32_t tooltip_y;               // 0x34

    // The CScreenElement virtual base.
    CScreenElement* Element() const { return const_cast<CScreenElement*>(&static_cast<const CScreenElement&>(*this)); }

    void DeleteTooltip();
    void SetTooltipTextId(std::uint32_t textId);
    void ShowTooltip();
};

// A control with children. Both bases override some of the element's functions, so it overrides them all, by the one
// named or by both.
struct CGroupControl : CControl, CScreenGroup {
    explicit CGroupControl(PixelRect place);                                    // 0x41a5a0
    ~CGroupControl() noexcept(false) override;                                  // 0x41e210
    std::uint32_t SetFocus(CScreenElement* child) override;                     // 0x429d70 the group's
    std::uint32_t KillFocus() override { return CScreenGroup::KillFocus(); }    // 0x429d90
    std::uint32_t AcceptsFocus() override { return CControl::AcceptsFocus(); }  // 0x429db0
    std::uint32_t SetFlag1F(std::uint32_t flag) override;                       // 0x429dd0 the group's
    std::uint32_t WantsMessage(const Message* message) override;                // 0x429df0 the group's
    std::uint32_t RouteMessage(Message message) override;                       // 0x429e10 the group's
    // 0x42a180 the group's
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) override;
    // 0x429e50 the group's
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;
    std::uint32_t OnLButtonDown(Message message) override;           // 0x429e80 the control's
    std::uint32_t OnMouseMove(Message message) override;             // 0x429ec0 both
    std::uint32_t OnTimer() override;                                // 0x429f10 the control's
    std::uint32_t OnMouseEnter(Message message) override;            // 0x429f50 the control's
    std::uint32_t OnMouseLeave(Message message) override;            // 0x429f90 the control's
    std::uint32_t OnParentChanged(std::uint32_t attached) override;  // 0x429fd0 the element's
    std::uint32_t OnShow(std::uint32_t shown) override;              // 0x42a000 both
    // 0x42a030 the group's
    std::uint32_t OnMoved(const PixelRect* rect, const std::int32_t* delta) override;
    std::uint32_t SetEnabled(std::uint32_t enabled) override;  // 0x41a680

    using CControl::Element;  // both parts lead to the same element
};

// A control as a member of another object: a complete object, its
// CScreenElement at the end. (The dialog layouts say WithElement<X>; X alone
// means the same since these are C++ classes with a virtual base.)
template <typename Control>
using WithElement = Control;

// The element of a dialog or control that may be null.
template <typename Control>
CScreenElement* ElementOrNull(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

// CScreenElement's virtual functions, as byte offsets into its vtable (slot
// number * 4; re/ui_classes.md "Virtual slots").
namespace element_slot {
inline constexpr std::uint32_t kDeletingDestructor = 0x00;
inline constexpr std::uint32_t kSetParent = 0x04;
inline constexpr std::uint32_t kOnMessage = 0x08;
inline constexpr std::uint32_t kSetFocus = 0x0c;  // (child): a group remembers it as its focus child
inline constexpr std::uint32_t kKillFocus = 0x10;
inline constexpr std::uint32_t kSetFlag1F = 0x18;
inline constexpr std::uint32_t kInvalidate = 0x1c;
inline constexpr std::uint32_t kWantsMessage = 0x20;     // (const Message*)
inline constexpr std::uint32_t kDispatchMessage = 0x24;  // (Message by value)
inline constexpr std::uint32_t kDraw = 0x28;             // (surface, rect A, rect B)
inline constexpr std::uint32_t kFillBackground = 0x2c;   // (surface, rect)
// The per-message-type handlers (Message by value; the timer without it).
inline constexpr std::uint32_t kOnLButtonDown = 0x30;  // type 0x10
inline constexpr std::uint32_t kOnLButtonUp = 0x34;    // type 0x12
inline constexpr std::uint32_t kOnMessage13 = 0x38;    // type 0x13 (probably double click or right button)
inline constexpr std::uint32_t kOnMessage15 = 0x3c;    // type 0x15
inline constexpr std::uint32_t kOnMouseMove = 0x40;    // type 0x16
inline constexpr std::uint32_t kOnKeyDown = 0x44;      // type 1
inline constexpr std::uint32_t kOnKeyUp = 0x48;        // type 2 (probably)
inline constexpr std::uint32_t kOnChar = 0x4c;         // type 3
inline constexpr std::uint32_t kOnMessage20 = 0x50;    // type 0x20
inline constexpr std::uint32_t kOnTimer = 0x54;        // type 0x30, no argument
inline constexpr std::uint32_t kOnCommand = 0x58;      // type 0x40
inline constexpr std::uint32_t kOnMouseEnter = 0x5c;
inline constexpr std::uint32_t kOnMouseLeave = 0x60;
inline constexpr std::uint32_t kOnFocusChanged = 0x64;   // (bool)
inline constexpr std::uint32_t kOnParentChanged = 0x68;  // (bool attached)
inline constexpr std::uint32_t kOnShow = 0x6c;           // (bool shown on a screen)
inline constexpr std::uint32_t kOnMoved = 0x70;          // (rect, delta)
inline constexpr std::uint32_t kOnResized = 0x74;        // (rect, size delta)
inline constexpr std::uint32_t kGetScreen = 0x78;
inline constexpr std::uint32_t kPostMessage = 0x7c;
}  // namespace element_slot

// CScreenGroup's own vtable (0x655b70), also as byte offsets.
namespace group_slot {
inline constexpr std::uint32_t kAddChild = 0x00;
inline constexpr std::uint32_t kRemoveChild = 0x04;
}  // namespace group_slot

// Message types (byte +0 of a Message; re/ui_classes.md).
namespace message_type {
inline constexpr std::uint8_t kKeyDown = 0x01;
inline constexpr std::uint8_t kKeyUp = 0x02;  // probably
inline constexpr std::uint8_t kChar = 0x03;
inline constexpr std::uint8_t kLButtonDown = 0x10;
inline constexpr std::uint8_t kLButtonUp = 0x12;
inline constexpr std::uint8_t kType13 = 0x13;
inline constexpr std::uint8_t kType15 = 0x15;
inline constexpr std::uint8_t kMouseMove = 0x16;
inline constexpr std::uint8_t kType20 = 0x20;
inline constexpr std::uint8_t kTimer = 0x30;
inline constexpr std::uint8_t kCommand = 0x40;
}  // namespace message_type

// Byte distance from the start of these parts to the pointer the methods
// get ("this", the CScreenElement part).
constexpr std::ptrdiff_t kGroupThis = 0x80;  // the part and its vtordisp
constexpr std::ptrdiff_t kControlThis = 0x3c;

// The element of a complete object.
template <typename Object>
CScreenElement& CompleteElement(Object& object) {
    return object;
}

}  // namespace s3re::game::ui
