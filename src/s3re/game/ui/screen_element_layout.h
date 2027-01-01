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
    CScreenElement(const PixelRect& place);  // 0x415660: leaves transparent as it was
    CScreenElement(const CScreenElement&) = delete;
    CScreenElement& operator=(const CScreenElement&) = delete;
    virtual ~CScreenElement() noexcept(false);        // 0x4156b0
    virtual void SetParent(CScreenGroup* container);  // 0x4157d0
    virtual bool OnMessage(Message message);          // 0x415850
    // 0x415ba0 a group remembers the child
    virtual void SetFocus(CScreenElement* child);
    virtual void KillFocus();                      // 0x415bd0
    virtual bool AcceptsFocus() { return false; }  // 0x416180
    // 0x416c60
    virtual void MakeTransparent();
    virtual void Invalidate();                          // 0x415bf0
    virtual bool WantsMessage(const Message& message);  // 0x415890
    virtual bool RouteMessage(Message message);         // 0x4158d0
    // 0x415af0
    virtual void Draw(framework::CSurface* surface, const PixelRect& a, const PixelRect& b);
    virtual void FillBackground(framework::CSurface* surface, const PixelRect& rect);  // 0x415b60
    // The handlers per message type (DispatchMessage); not handled here.
    virtual bool OnLButtonDown(Message) { return false; }                     // 0x415c80
    virtual bool OnLButtonUp(Message) { return false; }                       // 0x415c80
    virtual bool OnRButtonDown(Message) { return false; }                     // 0x415c80
    virtual bool OnRButtonUp(Message) { return false; }                       // 0x415c80
    virtual bool OnMouseMove(Message) { return false; }                       // 0x415c80
    virtual bool OnKeyDown(Message) { return false; }                         // 0x415c80
    virtual bool OnKeyUp(Message) { return false; }                           // 0x415c80
    virtual bool OnChar(Message) { return false; }                            // 0x415c80
    virtual bool OnMciNotify(Message) { return false; }                       // 0x415c80
    virtual bool OnTimer() { return false; }                                  // 0x416180
    virtual bool OnCommand(Message) { return false; }                         // 0x415c80
    virtual void OnMouseEnter(Message) {}                                     // 0x415c80
    virtual void OnMouseLeave(Message) {}                                     // 0x415c80
    virtual void OnFocusChanged(bool /*focused*/) {}                          // 0x415c90
    virtual void OnParentChanged(bool attached);                              // 0x415ca0
    virtual void OnShow(bool /*shown*/) {}                                    // 0x582530
    virtual void OnMoved(const PixelRect& /*rect*/, PixelPoint /*delta*/) {}  // 0x45c380
    virtual void OnResized(const PixelRect& /*rect*/) {}                      // 0x45c380
    virtual CScreenGroup* GetScreen();                                        // 0x4160d0
    virtual void QueueMessage(Message message);                               // 0x4160f0

    std::uint32_t background;   // 0x04 fill colour (0x1111 after construction)
    PixelRect rect;             // 0x08 screen coordinates
    CScreenGroup* parent;       // 0x18 the container: a CScreenGroup (sub)object
    std::uint8_t has_focus;     // 0x1c
    std::uint8_t mouse_inside;  // 0x1d
    std::uint8_t needs_redraw;  // 0x1e
    std::uint8_t transparent;   // 0x1f no background fill

    bool ContainsPoint(std::uint32_t x, std::uint32_t y);
    void DrawClipped(framework::CSurface* surface, const PixelRect& clip);
    ddraw::DeviceContext GetClippedDC(framework::CSurface* surface, std::int32_t left, std::int32_t top,
                                      std::int32_t right, std::int32_t bottom);
    std::int32_t GetLineHeight(std::uint32_t arg1);
    bool IsOffScreen();
    void MoveBy(std::int32_t dx, std::int32_t dy);
    bool NeedsRedraw();
    void PostCommand(std::uint32_t a, std::uint32_t b);
    std::int32_t ReleaseDC(framework::CSurface* surface, ddraw::DeviceContext dc);
    void SetRect(const PixelRect& rect);
    void TrackMouse(Message message);
};

// The base of the labels and pictures.
struct CStaticControl : CScreenElement {
    explicit CStaticControl(const PixelRect& place);  // 0x41c3c0
};

// A static control with a text.
struct CStaticText : CStaticControl {
    CStaticText(const PixelRect& place, const std::string& label, std::uint32_t font);  // 0x41c3e0
    CStaticText(const PixelRect& place, std::uint32_t textId, std::uint32_t font);      // 0x41c680
    ~CStaticText() noexcept(false) override;                                            // 0x41c580
    // 0x41ca70
    void Draw(framework::CSurface* surface, const PixelRect& clip, const PixelRect& b) override;

    std::uint8_t has_text_colour;  // 0x20 set to 0; Draw: "has its own text colour" (+0x24)
    std::uint8_t unk21[3];
    std::uint32_t text_colour;  // 0x24 Draw's colour when has_text_colour is set (CStaticText::SetTextColor 0x41ca30)
    std::string text;           // 0x28
    std::uint8_t highlighted;   // 0x38 set to 0; highlighted (CStaticText::SetHighlight 0x41ca20)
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
    void SetHighlight(bool highlight);
    void SetTextId(std::uint32_t textId);
    void SetText(const std::string& text);
};

using ChildVector = containers::Vector<CScreenElement*>;
// The mode some of the UI's searches for a child pass (an ordered vector
// ignores it and finds the first equal one from the index on).

// The container of child elements.
struct CScreenGroup : virtual CScreenElement {
    explicit CScreenGroup(const PixelRect& place);       // 0x416c70
    ~CScreenGroup() noexcept(false) override;            // 0x416da0
    virtual void AddChild(CScreenElement* child);        // 0x416f10
    virtual void RemoveChild(CScreenElement* child);     // 0x416fe0
    void SetFocus(CScreenElement* child) override;       // 0x417650
    void KillFocus() override;                           // 0x417680
    void MakeTransparent() override;                     // 0x417be0
    bool WantsMessage(const Message& message) override;  // 0x417100
    bool RouteMessage(Message message) override;         // 0x417130
    // 0x417480
    void Draw(framework::CSurface* surface, const PixelRect& a, const PixelRect& b) override;
    // 0x417460
    void FillBackground(framework::CSurface* surface, const PixelRect& rect) override;
    bool OnMouseMove(Message message) override;                      // 0x4176b0
    void OnShow(bool shown) override;                                // 0x4177f0
    void OnMoved(const PixelRect& rect, PixelPoint delta) override;  // 0x417ab0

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
    void ShowChild(bool show, CScreenElement* child);
};

// A whole screen or menu page.
struct CScreen : CScreenGroup {
    CScreen();                                      // 0x417d10: 800 x 600
    ~CScreen() noexcept(false) override;            // 0x42a750
    bool OnMessage(Message message) override;       // 0x417e70
    bool RouteMessage(Message message) override;    // 0x417f60
    CScreen* GetScreen() override { return this; }  // 0x417f90
    void QueueMessage(Message message) override;    // 0x417fa0

    std::deque<Message> messages;  // 0x7c queued console messages

    bool HasQueuedMessages() const;
    void InitDialogs(framework::CSurface* surface, gfx::CGraphicsData* graphicsData);
    void ProcessQueuedMessage();
};

// A UI element with a tooltip.
struct CControl : virtual CScreenElement {
    explicit CControl(PixelRect place);            // 0x417fe0
    ~CControl() noexcept(false) override;          // 0x4180a0
    virtual void SetEnabled(bool enabled);         // 0x418810
    bool AcceptsFocus() override { return true; }  // 0x418800
    // 0x4187d0
    void Draw(framework::CSurface* surface, const PixelRect& a, const PixelRect& b) override;
    bool OnLButtonDown(Message message) override;  // 0x418380
    bool OnMouseMove(Message message) override;    // 0x418430
    bool OnTimer() override;                       // 0x4183c0
    void OnMouseEnter(Message message) override;   // 0x4184b0
    void OnMouseLeave(Message message) override;   // 0x4184e0
    void OnShow(bool shown) override;              // 0x418520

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
    explicit CGroupControl(PixelRect place);                           // 0x41a5a0
    ~CGroupControl() noexcept(false) override;                         // 0x41e210
    void SetFocus(CScreenElement* child) override;                     // 0x429d70 the group's
    void KillFocus() override { CScreenGroup::KillFocus(); }           // 0x429d90
    bool AcceptsFocus() override { return CControl::AcceptsFocus(); }  // 0x429db0
    void MakeTransparent() override;                                   // 0x429dd0 the group's
    bool WantsMessage(const Message& message) override;                // 0x429df0 the group's
    bool RouteMessage(Message message) override;                       // 0x429e10 the group's
    // 0x42a180 the group's
    void Draw(framework::CSurface* surface, const PixelRect& a, const PixelRect& b) override;
    // 0x429e50 the group's
    void FillBackground(framework::CSurface* surface, const PixelRect& rect) override;
    bool OnLButtonDown(Message message) override;  // 0x429e80 the control's
    bool OnMouseMove(Message message) override;    // 0x429ec0 both
    bool OnTimer() override;                       // 0x429f10 the control's
    void OnMouseEnter(Message message) override;   // 0x429f50 the control's
    void OnMouseLeave(Message message) override;   // 0x429f90 the control's
    void OnParentChanged(bool attached) override;  // 0x429fd0 the element's
    void OnShow(bool shown) override;              // 0x42a000 both
    // 0x42a030 the group's
    void OnMoved(const PixelRect& rect, PixelPoint delta) override;
    void SetEnabled(bool enabled) override;  // 0x41a680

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

// Message types (byte +0 of a Message; re/ui_classes.md).
namespace message_type {
inline constexpr std::uint8_t kKeyDown = 0x01;
inline constexpr std::uint8_t kKeyUp = 0x02;  // probably
inline constexpr std::uint8_t kChar = 0x03;
inline constexpr std::uint8_t kLButtonDown = 0x10;
inline constexpr std::uint8_t kLButtonUp = 0x12;
inline constexpr std::uint8_t kRButtonDown = 0x13;
inline constexpr std::uint8_t kRButtonUp = 0x15;
inline constexpr std::uint8_t kMouseMove = 0x16;
inline constexpr std::uint8_t kMciNotify = 0x20;
inline constexpr std::uint8_t kTimer = 0x30;
inline constexpr std::uint8_t kCommand = 0x40;
}  // namespace message_type

}  // namespace s3re::game::ui
