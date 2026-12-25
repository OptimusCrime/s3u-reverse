#pragma once

// Object layouts of the CScreenElement family of UI classes (Dirk\dialog.cpp;
// screen_element.cpp, ui_static_text.cpp), named after their RTTI classes.
// Only the fields our replacements use are named; unkXX = unknown. See
// screen_element.cpp for what each field does.
//
// CScreenGroup and CControl derive virtually from CScreenElement (RTTI): real
// C++ classes with a virtual base (msvc6/virtual_base.h,
// docs/virtual_bases_plan.md). An object starts with its own vtable and a
// vbtable pointer; the CScreenElement part sits at the end of the complete
// object, behind a displacement correction (vtordisp, 4 bytes). The offsets
// "this-0x.." below count from the CScreenElement part, which the overrides
// of its virtual functions get as "this". The classes below them are still
// built and destroyed by hand (dialog_builder.h, group_control_construction.h).

#include "game/class_types.h"
#include "game/ui/functors.h"
#include "game/ui/ui_message.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "msvc6/virtual_class.h"
#include "watcom/ptr_vector.h"
#include "watcom/value_slist.h"
#include "watcom/value_vector.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
struct CStaticText;
}

namespace s3re::game::ui {

// CScreenElement (vtable 0x655a68, 32 slots), 0x20 bytes: a real C++ virtual
// class (docs/virtual_bases_plan.md, vb8). Handlers return AL = handled, all
// of them EAX. The virtual functions with a function of ours are defined by the
// generated methods; a direct call of this class's version is
// element->CScreenElement::Invalidate().
struct CScreenElement {
    S3RE_GAME_HEAP_OPERATORS
    // FromMostDerived: built as a virtual base (S3RE_ORIGINAL_VBTABLE). No
    // delegating constructors: they store the compiler's vtable again.
    explicit CScreenElement(msvc6::FromMostDerived = {});                            // 0x415610: an empty rectangle
    CScreenElement(msvc6::FromMostDerived, const PixelRect* place);                       // 0x415660: leaves flag1f as it was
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
    virtual std::uint32_t RouteMessage(Message message);                         // slot 9: 0x4158d0
    virtual std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b);  // slot 10: 0x415af0
    virtual std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect);    // slot 11: 0x415b60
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
    virtual std::uint32_t OnMoved(const PixelRect* /*rect*/, const std::int32_t* /*delta*/) { return 0; }    // slot 28: 0x45c380
    virtual std::uint32_t OnResized(const PixelRect* /*rect*/, const std::int32_t* /*delta*/) { return 0; }  // slot 29: 0x45c380
    virtual CScreenGroup* GetScreen();                                              // slot 30: 0x4160d0
    virtual std::uint32_t QueueMessage(Message message);                             // slot 31: 0x4160f0

    std::uint32_t background;   // 0x04 fill colour (0x1111 after construction)
    PixelRect rect;                  // 0x08 screen coordinates
    CScreenGroup* parent;       // 0x18 the container: a CScreenGroup (sub)object
    std::uint8_t has_focus;     // 0x1c
    std::uint8_t mouse_inside;  // 0x1d
    std::uint8_t needs_redraw;  // 0x1e
    std::uint8_t flag1f;        // 0x1f set by vf06; probably "transparent" (no background fill)

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    s3re::game::ui::CScreenElement* ConstructRect(const s3re::PixelRect* rect);
    std::uint32_t ContainsPoint(std::uint32_t x, std::uint32_t y);
    s3re::game::ui::CScreenElement* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    void DrawClipped(s3re::game::framework::CSurface* surface, const s3re::PixelRect* clip);
    s3re::game::ddraw::DeviceContext GetClippedDC(s3re::game::framework::CSurface* surface, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
    std::int32_t GetLineHeight(std::uint32_t arg2);
    s3re::PixelRect* IntersectRects(s3re::PixelRect* out, const s3re::PixelRect* a, const s3re::PixelRect* b);
    std::uint32_t IsOffScreen();
    std::uint32_t MoveBy(std::int32_t dx, std::int32_t dy);
    std::uint32_t NeedsRedraw();
    std::uint32_t PostCommand(std::uint32_t a, std::uint32_t b);
    s3re::PixelRect* Rect();
    std::int32_t ReleaseDC(s3re::game::framework::CSurface* surface, s3re::game::ddraw::DeviceContext dc);
    std::uint32_t SetRect(const s3re::PixelRect* rect);
    std::uint32_t TrackMouse(s3re::game::ui::Message message);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CScreenElement) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(CScreenElement, background) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CScreenElement, rect) == 0x08);
static_assert(sizeof(void*) != 4 || offsetof(CScreenElement, parent) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(CScreenElement, flag1f) == 0x1f);

// CStaticControl (vtable 0x6560d8): the base of the labels and pictures.
// Its destructor (0x41d9b0) is ~CScreenElement's (a jump).
struct CStaticControl : CScreenElement {
    explicit CStaticControl(const PixelRect* place);      // 0x41c3c0
};
static_assert(sizeof(void*) != 4 || sizeof(CStaticControl) == 0x20);

// CStaticText (vtable 0x65615c): a static control with a text, 0x44 bytes.
struct CStaticText : CStaticControl {
    CStaticText(const PixelRect* place, const msvc6::String* label, std::uint32_t font);  // 0x41c3e0
    CStaticText(const PixelRect* place, std::uint32_t textId, std::uint32_t font);        // 0x41c680
    virtual ~CStaticText() noexcept(false);          // 0x41c580
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;  // slot 10: 0x41ca70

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
    s3re::game::ui::CStaticText* Construct(const s3re::PixelRect* rect, const s3re::msvc6::String* text, std::uint32_t font);
    s3re::game::ui::CStaticText* ConstructTextId(const s3re::PixelRect* rect, std::uint32_t textId, std::uint32_t font);
    void Destroy();
    void SetColor(std::uint32_t colour);
    void SetFontType(std::uint32_t fontType);
    void SetFormat(std::uint32_t format);
    void SetHighlight(std::uint32_t highlight);
    void SetTextId(std::uint32_t textId);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CStaticText, text_colour) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(CStaticText, text) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(CStaticText, unk38) == 0x38);
static_assert(sizeof(void*) != 4 || offsetof(CStaticText, format) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(CStaticText, font_type) == 0x40);
static_assert(sizeof(void*) != 4 || sizeof(CStaticText) == 0x44);

using ChildVector = watcom::WCValOrderedVector<CScreenElement*>;
// The mode some of the UI's searches for a child pass (an ordered vector
// ignores it and finds the first equal one from the index on).
inline constexpr watcom::FindMode kFindChildMode{1};

// CScreenGroup (the container of child elements; RTTI: virtual base
// CScreenElement at +0x80 in a plain CScreenGroup): vtable 0x655b70 (2
// slots), the element's 0x655aec, vbptr at +0x04, vtordisp at +0x7c.
struct CScreenGroup : virtual CScreenElement {
    explicit CScreenGroup(const PixelRect* place);        // 0x416c70
    virtual ~CScreenGroup() noexcept(false);         // 0x416da0
    virtual std::uint32_t AddChild(CScreenElement* child);     // own slot 0: 0x416f10
    virtual std::uint32_t RemoveChild(CScreenElement* child);  // own slot 1: 0x416fe0
    std::uint32_t SetFocus(CScreenElement* child) override;    // slot 3: 0x417650
    std::uint32_t KillFocus() override;                        // slot 4: 0x417680
    std::uint32_t SetFlag1F(std::uint32_t flag) override;      // slot 6: 0x417be0
    std::uint32_t WantsMessage(const Message* message) override;  // slot 8: 0x417100
    std::uint32_t RouteMessage(Message message) override;      // slot 9: 0x417130
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) override;  // slot 10: 0x417480
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;    // slot 11: 0x417460
    std::uint32_t OnMouseMove(Message message) override;       // slot 16: 0x4176b0
    std::uint32_t OnShow(std::uint32_t shown) override;        // slot 27: 0x4177f0
    std::uint32_t OnMoved(const PixelRect* rect, const std::int32_t* delta) override;  // slot 28: 0x417ab0

    std::uint8_t only_inside;      // 0x08 (this-0x78) 1 after construction; probably "only messages
                                   //      inside"; also picks Draw's clip
    std::uint8_t unk09[3];
    msvc6::ObjectBytes<ChildVector> children;  // 0x0c (this-0x74)
    CScreenElement* focus;           // 0x28 (this-0x58) focused child
    std::uint32_t unk2c;           // 0x2c (this-0x54)
    CScreenElement* captured;      // 0x30 (this-0x50) child that captured the input
    // What PushModal saved for PopModal (WCStacks; the last pushed is first).
    msvc6::ObjectBytes<watcom::WCStack<CScreenElement*>> saved_captured;  // 0x34
    msvc6::ObjectBytes<watcom::WCStack<CScreenElement*>> saved_focus;     // 0x4c
    msvc6::ObjectBytes<watcom::WCStack<bool>> saved_added;                // 0x64 PushModal added the child

    // The CScreenElement virtual base.
    CScreenElement* Element() const {
        return const_cast<CScreenElement*>(&static_cast<const CScreenElement&>(*this));
    }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CScreenGroup* Construct(const s3re::PixelRect* rect, std::uint32_t mostDerived);
    void Destroy();
    void PopModal(s3re::game::ui::CScreenElement* child);
    void PushModal(s3re::game::ui::CScreenElement* element);
    std::uint32_t ShowChild(std::uint32_t show, s3re::game::ui::CScreenElement* child);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CScreenGroup, only_inside) == 0x80 - 0x78);
static_assert(sizeof(void*) != 4 || offsetof(CScreenGroup, children) == 0x80 - 0x74);
static_assert(sizeof(void*) != 4 || offsetof(CScreenGroup, children) + offsetof(ChildVector, length) == 0x80 - 0x60);
static_assert(sizeof(void*) != 4 || offsetof(CScreenGroup, focus) == 0x80 - 0x58);
static_assert(sizeof(void*) != 4 || offsetof(CScreenGroup, captured) == 0x80 - 0x50);
static_assert(sizeof(void*) != 4 || sizeof(CScreenGroup) == 0xa0);

// CScreen (a whole screen or menu page; RTTI: base CScreenGroup at +0,
// virtual base CScreenElement at +0x98 in a plain CScreen): vtables 0x655c80
// and the element's 0x655bfc. The place its group part's functions get as
// "this" (+0x80 of the CScreenGroup) is 0x18 bytes before its own.
struct CScreen : CScreenGroup {
    CScreen();                                       // 0x417d10: 800 x 600
    virtual ~CScreen() noexcept(false);              // 0x42a750
    std::uint32_t OnMessage(Message message) override;        // slot 2: 0x417e70
    std::uint32_t RouteMessage(Message message) override;  // slot 9: 0x417f60
    CScreenGroup* GetScreen() override { return this; }       // slot 30: 0x417f90
    std::uint32_t QueueMessage(Message message) override;      // slot 31: 0x417fa0

    msvc6::ObjectBytes<watcom::WCQueue<Message>> messages;  // 0x7c queued console messages

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CScreen* Construct(std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t HasQueuedMessages() const;
    void* InitDialogs(s3re::game::framework::CSurface* surface, s3re::game::gfx::CGraphicsData* graphicsData);
    void ProcessQueuedMessage();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CScreen) == 0xb8);

// CControl (a UI element with a tooltip; RTTI: virtual base CScreenElement
// at +0x3c): vtable 0x655d28 (1 slot), the element's 0x655ca4, vbptr at
// +0x04, vtordisp at +0x38. CControl_DeleteTooltip gets the control itself.
struct CControl : virtual CScreenElement {
    explicit CControl(PixelRect place);                   // 0x417fe0
    virtual ~CControl() noexcept(false);             // 0x4180a0
    virtual std::uint32_t SetEnabled(std::uint32_t enabled);   // own slot 0: 0x418810
    std::uint32_t AcceptsFocus() override { return 1; }        // slot 5: 0x418800
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) override;  // slot 10: 0x4187d0
    std::uint32_t OnLButtonDown(Message message) override;     // slot 12: 0x418380
    std::uint32_t OnMouseMove(Message message) override;       // slot 16: 0x418430
    std::uint32_t OnTimer() override;                          // slot 21: 0x4183c0
    std::uint32_t OnMouseEnter(Message message) override;      // slot 23: 0x4184b0
    std::uint32_t OnMouseLeave(Message message) override;      // slot 24: 0x4184e0
    std::uint32_t OnShow(std::uint32_t shown) override;        // slot 27: 0x418520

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

    // The CScreenElement virtual base.
    CScreenElement* Element() const {
        return const_cast<CScreenElement*>(&static_cast<const CScreenElement&>(*this));
    }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CControl* Construct(s3re::PixelRect rect, std::uint32_t mostDerived);
    void DeleteTooltip();
    void Destroy();
    void SetTooltipTextId(std::uint32_t textId);
    void ShowTooltip();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CControl, timer_functor) == 0x08);
static_assert(sizeof(void*) != 4 || offsetof(CControl, disabled) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(CControl, tooltip_text) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(CControl, tooltip) == 0x3c - 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(CControl, last_move_time) == 0x3c - 0x18);
static_assert(sizeof(void*) != 4 || offsetof(CControl, tooltip_x) == 0x3c - 0xc);
static_assert(sizeof(void*) != 4 || sizeof(CControl) == 0x5c);

// CGroupControl: a control with children: vtables 0x655e64, the group
// part's 0x655e58 (+0x38) and the element's 0x655dd4 (+0xb8). Both parts
// override some of the element's functions, so it overrides them all, by the
// part named or by both.
#pragma warning(suppress : 4250)  // the parts' other functions are inherited by dominance, as meant
struct CGroupControl : CControl, CScreenGroup {
    explicit CGroupControl(PixelRect place);              // 0x41a5a0
    virtual ~CGroupControl() noexcept(false);        // 0x41e210
    std::uint32_t SetFocus(CScreenElement* child) override;       // slot 3: 0x429d70 the group's
    std::uint32_t KillFocus() override { return CScreenGroup::KillFocus(); }     // slot 4: 0x429d90
    std::uint32_t AcceptsFocus() override { return CControl::AcceptsFocus(); }   // slot 5: 0x429db0
    std::uint32_t SetFlag1F(std::uint32_t flag) override;         // slot 6: 0x429dd0 the group's
    std::uint32_t WantsMessage(const Message* message) override;  // slot 8: 0x429df0 the group's
    std::uint32_t RouteMessage(Message message) override;      // slot 9: 0x429e10 the group's
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) override;  // slot 10: 0x42a180 the group's
    std::uint32_t FillBackground(framework::CSurface* surface, const PixelRect* rect) override;    // slot 11: 0x429e50 the group's
    std::uint32_t OnLButtonDown(Message message) override;        // slot 12: 0x429e80 the control's
    std::uint32_t OnMouseMove(Message message) override;          // slot 16: 0x429ec0 both
    std::uint32_t OnTimer() override;                             // slot 21: 0x429f10 the control's
    std::uint32_t OnMouseEnter(Message message) override;         // slot 23: 0x429f50 the control's
    std::uint32_t OnMouseLeave(Message message) override;         // slot 24: 0x429f90 the control's
    std::uint32_t OnParentChanged(std::uint32_t attached) override;  // slot 26: 0x429fd0 the element's
    std::uint32_t OnShow(std::uint32_t shown) override;           // slot 27: 0x42a000 both
    std::uint32_t OnMoved(const PixelRect* rect, const std::int32_t* delta) override;  // slot 28: 0x42a030 the group's
    std::uint32_t SetEnabled(std::uint32_t enabled) override;     // the control's own slot 0: 0x41a680

    using CControl::Element;  // both parts lead to the same element

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::ui::CGroupControl* Construct(s3re::PixelRect rect, std::uint32_t mostDerived);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CGroupControl) == 0xd8);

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

#if S3RE_WITH_TESTS
inline CScreenElement* AsElement(void* self) {
    return static_cast<CScreenElement*>(self);
}
#endif

// The "this" of a class's destructor and of its functions that override one
// of CScreenElement's: MSVC passes them not the object but the place where
// its virtual base lies in a complete object of exactly that class, at its
// end. In an object of a derived class nothing of type CScreenElement need be
// there, so that place has its own pointer type, ElementThis<Object>*
// (class_types.h; never defined, so it can't be dereferenced): those
// functions take it as `self` and start with ObjectFromElement; the methods
// generated for them (tools/class_methods.py, AT_ELEMENT) pass ElementPlace.
// These two are the only conversions between an object and that place.
template <typename Object>
ElementThis<Object>* ElementPlace(Object* object) {
    return reinterpret_cast<ElementThis<Object>*>(reinterpret_cast<std::uintptr_t>(object) + sizeof(Object) -
                                                  sizeof(CScreenElement));
}
template <typename Object>
Object* ObjectFromElement(ElementThis<Object>* self) {
    return reinterpret_cast<Object*>(reinterpret_cast<std::uintptr_t>(self) + sizeof(CScreenElement) - sizeof(Object));
}

// The element of an object known to be complete (a member, a new object):
// found by its place, as the compiler does there, not through the vbtable.
template <typename Object>
CScreenElement& CompleteElement(Object& object) {
#ifdef S3RE_PORTABLE  // (other compilers may lay it out otherwise)
    return object;
#else
    return *reinterpret_cast<CScreenElement*>(ElementPlace(&object));
#endif
}

// The vbtable pointer of a control or group: what the original's functions
// leave in EAX after they looked up the element with it, or its displacement
// (entry 1). For CGroupControl and below, the control part's.
template <typename Object>
const std::int32_t* Vbtable(const Object* object) {
#ifdef S3RE_PORTABLE  // (nobody reads what is left in EAX, and other compilers have no such table)
    static constexpr std::int32_t kNoTable[2] = {};
    static_cast<void>(object);
    return kNoTable;
#else
    return RawAt<const std::int32_t*>(object, kVbptrOffset);
#endif
}

// The displacement the compiler stores in front of the element (a virtual
// base) while its object is being constructed: the vtordisp.
inline std::int32_t* VtordispOf(CScreenElement* element) { return reinterpret_cast<std::int32_t*>(element) - 1; }

#if S3RE_WITH_TESTS
// The objects the tests build by hand: the vbtable pointer stored.
template <typename Object>
void StoreVbptr(Object* object, std::uint32_t vbtable) {
    msvc6::StoreVtableWord(reinterpret_cast<std::uint8_t*>(object) + kVbptrOffset, vbtable);
}
template <typename Object>
void StoreVbptr(Object* object, const std::int32_t* vbtable) {
    StoreVbptr(object, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(vbtable)));
}
#endif

}  // namespace s3re::game::ui

#include "game/ui/control_methods.h"
#include "game/ui/group_control_methods.h"
#include "game/ui/screen_element_methods.h"
#include "game/ui/screen_group_methods.h"
#include "game/ui/static_text_methods.h"
#include "game/ui/screen_methods.h"
