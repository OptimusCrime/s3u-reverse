#pragma once

// Object layouts of the CScreenElement family of UI classes (Dirk\dialog.cpp;
// screen_element.cpp, ui_static_text.cpp), named after their RTTI classes.
// Only the fields our replacements use are named; unkXX = unknown. See
// screen_element.cpp for what each field does.
//
// CScreenGroup and CControl derive virtually from CScreenElement (RTTI), so
// their objects start with their own vtable and a vbtable pointer, and the
// CScreenElement part (the virtual base) sits behind their own fields; the
// structs below are those non-virtual parts; a displacement correction
// (vtordisp, 4 bytes) comes between an object's last part and the virtual base. Their methods get the address
// of the CScreenElement part as "this" (GroupOf / ControlOf go back).

#include "game/class_types.h"
#include "game/ui/element_virtuals.h"
#include "game/ui/functors.h"
#include "game/ui/ui_message.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/ptr_vector.h"
#include "watcom/value_slist.h"
#include "watcom/value_vectors.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
struct CStaticText;
}

namespace s3re::game::ui {

#pragma pack(push, 1)

// CScreenElement (vtable 0x655a68, 32 slots), 0x20 bytes: a real C++ virtual
// class (docs/virtual_bases_plan.md, vb8). Handlers return AL = handled, all
// of them EAX. The virtual functions with a function of ours are defined by the
// generated methods; a direct call of this class's version is
// element->CScreenElement::Invalidate().
struct CScreenElement {
    S3RE_GAME_HEAP_OPERATORS
    CScreenElement();                                // 0x415610: an empty rectangle
    explicit CScreenElement(const RECT* place);      // 0x415660: leaves flag1f as it was
    CScreenElement(const CScreenElement&) = delete;
    CScreenElement& operator=(const CScreenElement&) = delete;
    virtual ~CScreenElement() noexcept(false);       // 0x4156b0; slot 0: 0x415640
    virtual std::uint32_t SetParent(CScreenGroup* container);                       // slot 1: 0x4157d0
    virtual std::uint32_t OnMessage(Message message);                               // slot 2: 0x415850
    virtual std::uint32_t SetFocus(CScreenElement* child);                          // slot 3: 0x415ba0 a group remembers the child
    virtual std::uint32_t KillFocus();                                              // slot 4: 0x415bd0
    virtual std::uint32_t AcceptsFocus() { return 0; }                              // slot 5: 0x416180
    virtual std::uint32_t SetFlag1F(std::uint32_t flag);                            // slot 6: 0x416c60 probably "transparent"
    virtual std::uint32_t Invalidate();                                             // slot 7: 0x415bf0
    virtual std::uint32_t WantsMessage(const Message* message);                     // slot 8: 0x415890
    virtual std::uint32_t DispatchMessage(Message message);                         // slot 9: 0x4158d0
    virtual std::uint32_t Draw(framework::CSurface* surface, const RECT* a, const RECT* b);  // slot 10: 0x415af0
    virtual std::uint32_t FillBackground(framework::CSurface* surface, const RECT* rect);    // slot 11: 0x415b60
    // The handlers per message type (DispatchMessage); not handled here.
    virtual std::uint32_t OnLButtonDown(Message) { return 0; }                      // slot 12: 0x415c80
    virtual std::uint32_t OnLButtonUp(Message) { return 0; }                        // slot 13: 0x415c80
    virtual std::uint32_t OnMessage13(Message) { return 0; }                        // slot 14: 0x415c80
    virtual std::uint32_t OnMessage15(Message) { return 0; }                        // slot 15: 0x415c80
    virtual std::uint32_t OnMouseMove(Message) { return 0; }                        // slot 16: 0x415c80
    virtual std::uint32_t OnKeyDown(Message) { return 0; }                          // slot 17: 0x415c80
    virtual std::uint32_t OnKeyUp(Message) { return 0; }                            // slot 18: 0x415c80
    virtual std::uint32_t OnChar(Message) { return 0; }                             // slot 19: 0x415c80
    virtual std::uint32_t OnMessage20(Message) { return 0; }                        // slot 20: 0x415c80
    virtual std::uint32_t OnTimer() { return 0; }                                   // slot 21: 0x416180
    virtual std::uint32_t OnCommand(Message) { return 0; }                          // slot 22: 0x415c80
    virtual std::uint32_t OnMouseEnter(Message) { return 0; }                       // slot 23: 0x415c80
    virtual std::uint32_t OnMouseLeave(Message) { return 0; }                       // slot 24: 0x415c80
    virtual std::uint32_t OnFocusChanged(std::uint32_t /*focused*/) { return 0; }   // slot 25: 0x415c90
    virtual std::uint32_t OnParentChanged(std::uint32_t attached);                  // slot 26: 0x415ca0
    // The original's three are empty (shared functions); no caller uses a result.
    virtual std::uint32_t OnShow(std::uint32_t /*shown*/) { return 0; }             // slot 27: 0x582530
    virtual std::uint32_t OnMoved(const RECT* /*rect*/, const std::int32_t* /*delta*/) { return 0; }    // slot 28: 0x45c380
    virtual std::uint32_t OnResized(const RECT* /*rect*/, const std::int32_t* /*delta*/) { return 0; }  // slot 29: 0x45c380
    virtual CScreenGroup* GetScreen();                                              // slot 30: 0x4160d0
    virtual std::uint32_t PostMessage(Message message);                             // slot 31: 0x4160f0

    std::uint32_t background;   // 0x04 fill colour (0x1111 after construction)
    RECT rect;                  // 0x08 screen coordinates
    CScreenGroup* parent;       // 0x18 the container: a CScreenGroup (sub)object
    std::uint8_t has_focus;     // 0x1c
    std::uint8_t mouse_inside;  // 0x1d
    std::uint8_t needs_redraw;  // 0x1e
    std::uint8_t flag1f;        // 0x1f set by vf06; probably "transparent" (no background fill)

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    s3re::game::ui::CScreenElement* ConstructRect(const RECT* rect);
    std::uint32_t ContainsPoint(std::uint32_t x, std::uint32_t y);
    s3re::game::ui::CScreenElement* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void DrawClipped(s3re::game::framework::CSurface* surface, const RECT* clip);
    std::int32_t GetLineHeight(std::uint32_t arg2);
    RECT* IntersectRects(RECT* out, const RECT* a, const RECT* b);
    std::uint32_t IsOffScreen();
    std::uint32_t MoveBy(std::int32_t dx, std::int32_t dy);
    std::uint32_t NeedsRedraw();
    std::uint32_t PostCommand(std::uint32_t a, std::uint32_t b);
    RECT* Rect();
    std::int32_t ReleaseDC(s3re::game::framework::CSurface* surface, s3re::game::ddraw::DeviceContext dc);
    std::uint32_t SetRect(const RECT* rect);
    std::uint32_t TrackMouse(s3re::game::ui::Message message);
    // </generated methods>
};
static_assert(sizeof(CScreenElement) == 0x20);
static_assert(offsetof(CScreenElement, background) == 0x04);
static_assert(offsetof(CScreenElement, rect) == 0x08);
static_assert(offsetof(CScreenElement, parent) == 0x18);
static_assert(offsetof(CScreenElement, flag1f) == 0x1f);

// CStaticControl (vtable 0x6560d8): the base of the labels and pictures.
// Its destructor (0x41d9b0) is ~CScreenElement's (a jump).
struct CStaticControl : CScreenElement {
    explicit CStaticControl(const RECT* place);      // 0x41c3c0
};
static_assert(sizeof(CStaticControl) == 0x20);

// CStaticText (vtable 0x65615c): a static control with a text, 0x44 bytes.
struct CStaticText : CStaticControl {
    CStaticText(const RECT* place, const msvc6::String* label, std::uint32_t font);  // 0x41c3e0
    CStaticText(const RECT* place, std::uint32_t textId, std::uint32_t font);        // 0x41c680
    virtual ~CStaticText() noexcept(false);          // 0x41c580
    std::uint32_t Draw(framework::CSurface* surface, const RECT* clip, const RECT* b) override;  // slot 10: 0x41ca70

    std::uint8_t unk20;         // 0x20 set to 0; Draw: "has its own text colour" (+0x24)
    std::uint8_t unk21[3];
    std::uint32_t text_colour;  // 0x24 Draw's colour when unk20 is set (CStaticText::SetTextColor 0x41ca30)
    msvc6::String text;         // 0x28
    std::uint8_t unk38;         // 0x38 set to 0; highlighted (CStaticText::SetHighlight 0x41ca20)
    std::uint8_t unk39[3];
    // 0x3c the DrawTextA format of Draw (wip/dialog-r10; 0x24 = DT_VCENTER |
    // DT_SINGLELINE when 0 is passed). Was `font` (renamed in wip/dialog-r11).
    std::uint32_t format;
    // 0x40 the Dialog font and colour index of Draw (the iFontType of the
    // original's VERIFY texts; 5 = static text, 6 its highlighted form, 7 a
    // header with a shadow, 0xc a tooltip with a shadow). Was `style`.
    std::uint32_t font_type;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CStaticText* Construct(const RECT* rect, const s3re::msvc6::String* text, std::uint32_t font);
    s3re::game::ui::CStaticText* ConstructTextId(const RECT* rect, std::uint32_t textId, std::uint32_t font);
    void Destroy();
    void SetColor(std::uint32_t colour);
    void SetFontType(std::uint32_t fontType);
    void SetFormat(std::uint32_t format);
    void SetHighlight(std::uint32_t highlight);
    void SetTextId(std::uint32_t textId);
    // </generated methods>
};
static_assert(offsetof(CStaticText, text_colour) == 0x24);
static_assert(offsetof(CStaticText, text) == 0x28);
static_assert(offsetof(CStaticText, unk38) == 0x38);
static_assert(offsetof(CStaticText, format) == 0x3c);
static_assert(offsetof(CStaticText, font_type) == 0x40);
static_assert(sizeof(CStaticText) == 0x44);

// CScreenGroup (the container of child elements; RTTI: virtual base
// CScreenElement at +0x80 in a plain CScreenGroup), its non-virtual part.
// Constructor around 0x416ca0: vtable 0x655b70 (2 slots), the element's
// 0x655aec, vtordisp at +0x7c.
struct CScreenGroup {
    std::uint32_t vtable;          // 0x00 (this-0x80)
    const std::int32_t* vbptr;     // 0x04 (this-0x7c) vbtable leading to the CScreenElement virtual base
    std::uint8_t only_inside;      // 0x08 (this-0x78) 1 after construction; probably "only messages
                                   //      inside"; also picks Draw's clip
    std::uint8_t unk09[3];
    watcom::PointerVector<CScreenElement> children;  // 0x0c (this-0x74) length at this-0x60, its growth step (5) at
                                   //      0x24 (this-0x5c)
    CScreenElement* focus;           // 0x28 (this-0x58) focused child
    std::uint32_t unk2c;           // 0x2c (this-0x54)
    CScreenElement* captured;      // 0x30 (this-0x50) child that captured the input
    // What PushModal saved for PopModal (WCStacks; the last pushed is first).
    msvc6::ObjectBytes<watcom::WCStack<CScreenElement*>> saved_captured;  // 0x34
    msvc6::ObjectBytes<watcom::WCStack<CScreenElement*>> saved_focus;     // 0x4c
    msvc6::ObjectBytes<watcom::WCStack<bool>> saved_added;                // 0x64 PushModal added the child

    GroupVirtuals& GroupVirtual() { return *reinterpret_cast<GroupVirtuals*>(this); }
    // The CScreenElement virtual base (the vbtable's displacement counts
    // from the vbptr).
    CScreenElement* Element() const {
        return reinterpret_cast<CScreenElement*>(reinterpret_cast<std::uintptr_t>(&vbptr) +
                                                 static_cast<std::uintptr_t>(vbptr[1]));
    }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddChild(s3re::game::ui::CScreenElement* child);
    s3re::game::ui::CScreenGroup* Construct(const RECT* rect, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t Draw(s3re::game::framework::CSurface* surface, const RECT* rectA, const RECT* rectB);
    std::uint32_t Draw_42a180(s3re::game::framework::CSurface* surface, const RECT* rectA, const RECT* rectB);
    std::uint32_t FillBackground(s3re::game::framework::CSurface* surface, const RECT* rect);
    std::uint32_t FillBackground_429e50(s3re::game::framework::CSurface* surface, const RECT* rect);
    std::uint32_t HandleMessage(s3re::game::ui::Message message);
    std::uint32_t HandleMessage_429e10(s3re::game::ui::Message message);
    std::uint32_t OnMouseMove(s3re::game::ui::Message message);
    std::uint32_t OnMoved(const RECT* rect, const std::int32_t* delta);
    std::uint32_t OnMoved_42a030(const RECT* rect, const std::int32_t* delta);
    std::uint32_t OnShow(std::uint32_t shown);
    void PopModal(s3re::game::ui::CScreenElement* child);
    void PushModal(s3re::game::ui::CScreenElement* element);
    std::uint32_t RemoveChild(s3re::game::ui::CScreenElement* child);
    std::uint32_t SetFlag1F(std::uint32_t argument);
    std::uint32_t SetFlag1F_429dd0(std::uint32_t argument);
    std::uint32_t ShowChild(std::uint32_t show, s3re::game::ui::CScreenElement* child);
    // </generated methods>
};
static_assert(offsetof(CScreenGroup, vbptr) == 0x80 - 0x7c);
static_assert(offsetof(CScreenGroup, only_inside) == 0x80 - 0x78);
static_assert(offsetof(CScreenGroup, children) == 0x80 - 0x74);
static_assert(offsetof(CScreenGroup, children) + offsetof(watcom::PtrVector, length) == 0x80 - 0x60);
static_assert(offsetof(CScreenGroup, focus) == 0x80 - 0x58);
static_assert(offsetof(CScreenGroup, captured) == 0x80 - 0x50);
static_assert(sizeof(CScreenGroup) == 0x7c);

// CScreen (a whole screen or menu page; RTTI: base CScreenGroup at +0,
// virtual base CScreenElement at +0x98 in a plain CScreen), its non-virtual
// part. Its group part's "this" (+0x80 of the CScreenGroup) is 0x18 bytes
// before its own.
struct CScreen : CScreenGroup {
    msvc6::ObjectBytes<watcom::WCQueue<Message>> messages;  // 0x7c queued console messages

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CScreen* Construct(std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t HandleMessage(s3re::game::ui::Message message);
    std::uint32_t HasQueuedMessages() const;
    void* InitDialogs(s3re::game::framework::CSurface* surface, s3re::game::gfx::CGraphicsData* graphicsData);
    std::uint32_t OnMessage(s3re::game::ui::Message message);
    std::uint32_t PostMessage(s3re::game::ui::Message message);
    void ProcessQueuedMessage();
    // </generated methods>
};
static_assert(sizeof(CScreen) == 0x94);

// CControl (a UI element with a tooltip; RTTI: virtual base CScreenElement
// at +0x3c), its non-virtual part. Constructor around 0x418000: vtable
// 0x655d28 (1 slot), the element's 0x655ca4, vtordisp at +0x38.
// CControl_DeleteTooltip gets the control itself.
struct CControl {
    std::uint32_t vtable;          // 0x00 (this-0x3c)
    const std::int32_t* vbptr;     // 0x04 (this-0x38) vbtable leading to the CScreenElement virtual base
    SenderCallback* timer_functor;   // 0x08 a functor called on every timer tick (CControl::OnTimer 0x4183c0), 0 = none
    std::uint8_t disabled;         // 0x0c = !enabled (CControl::SetEnabled 0x418810)
    std::uint8_t pad0d[3];
    msvc6::String tooltip_text;    // 0x10
    s3re::game::ui::CStaticText* tooltip;         // 0x20 (this-0x1c) the tooltip object
    std::uint32_t last_move_time;  // 0x24 (this-0x18) timeGetTime() of the last mouse movement
    std::uint32_t mouse_x;         // 0x28 (this-0x14)
    std::uint32_t mouse_y;         // 0x2c (this-0x10)
    std::uint32_t tooltip_x;       // 0x30 (this-0xc) where the mouse was when the tooltip opened
    std::uint32_t tooltip_y;       // 0x34 (this-0x8)

    ControlVirtuals& ControlVirtual() { return *reinterpret_cast<ControlVirtuals*>(this); }
    // The CScreenElement virtual base (the vbtable's displacement counts
    // from the vbptr).
    CScreenElement* Element() const {
        return reinterpret_cast<CScreenElement*>(reinterpret_cast<std::uintptr_t>(&vbptr) +
                                                 static_cast<std::uintptr_t>(vbptr[1]));
    }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CControl* Construct(RECT rect, std::uint32_t mostDerived);
    void DeleteTooltip();
    void Destroy();
    std::uint32_t Draw(s3re::game::framework::CSurface* surface, const RECT* a, const RECT* b);
    std::uint32_t OnLButtonDown(s3re::game::ui::Message message);
    std::uint32_t OnMouseEnter(s3re::game::ui::Message message);
    std::uint32_t OnMouseLeave(s3re::game::ui::Message message);
    std::uint32_t OnMouseMove(s3re::game::ui::Message message);
    std::uint32_t OnShow(std::uint32_t shown);
    std::uint32_t OnTimer();
    std::uint32_t SetEnabled(std::uint32_t enabled);
    void SetTooltipTextId(std::uint32_t textId);
    void ShowTooltip();
    // </generated methods>
};
static_assert(offsetof(CControl, vbptr) == 0x3c - 0x38);
static_assert(offsetof(CControl, timer_functor) == 0x08);
static_assert(offsetof(CControl, disabled) == 0x0c);
static_assert(offsetof(CControl, tooltip_text) == 0x10);
static_assert(offsetof(CControl, tooltip) == 0x3c - 0x1c);
static_assert(offsetof(CControl, last_move_time) == 0x3c - 0x18);
static_assert(offsetof(CControl, tooltip_x) == 0x3c - 0xc);
static_assert(sizeof(CControl) == 0x38);

// CGroupControl: a control with children.
struct CGroupControl : CControl, CScreenGroup {
    using CControl::Element;  // both parts lead to the same element
    using CControl::vbptr;
    using CControl::vtable;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CGroupControl* Construct(RECT rect, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t OnLButtonDown(s3re::game::ui::Message message);
    std::uint32_t OnMouseEnter(s3re::game::ui::Message message);
    std::uint32_t OnMouseLeave(s3re::game::ui::Message message);
    std::uint32_t OnMouseMove(s3re::game::ui::Message message);
    std::uint32_t OnShow(std::uint32_t shown);
    void SetEnabled(std::uint32_t enabled);
    std::uint32_t Tick();
    // </generated methods>
};
static_assert(sizeof(CGroupControl) == 0xb4);

// A control as a member of another object: the control, then its virtual
// base, the CScreenElement, after the compiler's displacement correction.
template <typename Control>
struct WithElement : Control {
    std::int32_t vtordisp;
    CScreenElement own_element;
};
static_assert(sizeof(WithElement<CGroupControl>) == 0xd8);

// The element of a dialog or control that may be null.
template <typename Control>
CScreenElement* ElementOrNull(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

#pragma pack(pop)

// CScreenElement's virtual functions, as byte offsets into its vtable (slot
// number * 4; re/ui_classes.md "Virtual slots").
namespace element_slot {
inline constexpr std::uint32_t kDeletingDestructor = 0x00;
inline constexpr std::uint32_t kSetParent = 0x04;
inline constexpr std::uint32_t kOnMessage = 0x08;
inline constexpr std::uint32_t kSetFocus = 0x0c;        // (child): a group remembers it as its focus child
inline constexpr std::uint32_t kKillFocus = 0x10;
inline constexpr std::uint32_t kSetFlag1F = 0x18;
inline constexpr std::uint32_t kInvalidate = 0x1c;
inline constexpr std::uint32_t kWantsMessage = 0x20;    // (const Message*)
inline constexpr std::uint32_t kDispatchMessage = 0x24;  // (Message by value)
inline constexpr std::uint32_t kDraw = 0x28;            // (surface, rect A, rect B)
inline constexpr std::uint32_t kFillBackground = 0x2c;  // (surface, rect)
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

inline CScreenElement* AsElement(void* self) {
    return static_cast<CScreenElement*>(self);
}

// The "this" of a class's destructor and of its functions that override one
// of CScreenElement's: MSVC passes them not the object but the place where
// its virtual base lies in a complete object of exactly that class, which is
// after the object and the displacement correction (vtordisp). In an object
// of a derived class nothing of type CScreenElement need be there, so that
// place has its own pointer type, ElementThis<Object>* (class_types.h; never
// defined, so it can't be dereferenced): those functions take it as `self`
// and start with ObjectFromElement; the methods generated for them
// (tools/class_methods.py, AT_ELEMENT) pass ElementPlace. These two are the
// only conversions between an object and that place.
template <typename Object>
ElementThis<Object>* ElementPlace(Object* object) {
    return reinterpret_cast<ElementThis<Object>*>(reinterpret_cast<std::uintptr_t>(object) + sizeof(Object) +
                                                  sizeof(std::int32_t));
}
template <typename Object>
Object* ObjectFromElement(ElementThis<Object>* self) {
    return reinterpret_cast<Object*>(reinterpret_cast<std::uintptr_t>(self) - sizeof(std::int32_t) - sizeof(Object));
}

}  // namespace s3re::game::ui

#include "game/ui/control_methods.h"
#include "game/ui/group_control_methods.h"
#include "game/ui/screen_element_methods.h"
#include "game/ui/screen_group_methods.h"
#include "game/ui/static_text_methods.h"
#include "game/ui/screen_methods.h"
