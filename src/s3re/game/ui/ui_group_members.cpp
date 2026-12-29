// Small members of the container controls (Dirk\dialog.cpp): CScreenGroup's
// destructor and ShowChild, CListBox's layout, the CListView column and
// line records, CImageButton's mouse handlers, CDialog::SetParent.
//
// Classes with a virtual CScreenElement base get, as "this", the address of
// some part of the object; the fields are given relative to it (as in
// ui_control_members.cpp), with the vbptr that leads to the element.
//
// CScreenGroup::~CScreenGroup (0x00416da0, this = the element part, the
//   group's own part 0x80 before it): stores the group's vtable 0x655b70,
//   the element's 0x655aec (through the vbptr this-0x7c) and the vtordisp
//   (displacement - 0x7c, just before the element); then, while the children
//   vector (this-0x74, length this-0x60) is not empty, RemoveChild (slot 1 of
//   the vtable just stored, 0x416fe0) of entry [IndexCheck(0)]; then the
//   destructors of the three Watcom lists (this-0x1c: WCValListBase<bool>
//   0x655bec -> WCIsvSListBase<bool> 0x655be0; this-0x34 and this-0x4c:
//   WCValListBase<CScreenElement*> 0x655bd0 -> 0x655bc4): when the list has
//   entries (+8), the exception hook NoOp 0x59f200 and clearAndDestroy
//   0x60b560; then ~WCIsvListBase 0x60b5a0; and the children vector's
//   (WCBareVectorBase<CScreenElement*> 0x655bb8: with a block, NoOp and
//   operator delete(data); then WCExcept 0x655438). EAX = operator delete's,
//   or 0 without a block.
// CScreenGroup::ShowChild (0x00417090, this = the group's own part): (show,
//   child) ret 8: show: unless the child is in the children vector (this+0xc;
//   its find, slot 0xc (&child, 0, &index), when the vector isn't empty),
//   AddChild (slot 0) it; hide: when it is in there, RemoveChild (slot 1).
//   EAX = the find's (found while showing), AddChild's / RemoveChild's, or
//   0 (hidden, not found).
// CListBox::UpdateLayout (0x0041f550, this = the list box's start): takes the
//   scroll bar (+0xc0, its element through the vbptr +0xc4) out of the group
//   (+0x38; when the children vector +0x44 finds it), then sets the text
//   rectangle +0x3fc..+0x408 from the element's rectangle (vbptr +4) inset by
//   4 (16 on the right when the scroll bar is allowed, +0x3f1, and the items
//   +0x434 don't fit the visible lines +0x414, unsigned); in that case the
//   scroll bar is added again (AddChild). EAX = AddChild's, or the element's
//   displacement (vbtable[1]).
// CListBox::Clear (0x0041f1e0): selection +0x418 = -1, the items (+0x420,
//   WCValVector<String>::resize(0) 0x40a580, length +0x434 = 0); unless the
//   range is fixed (+0x3f0) the range +0x40c = the item count (0); the scroll
//   bar's SetRange 0x41e380(0, range, page +0x414); UpdateLayout. EAX = its.
// CListBox::OnResized (0x004204d0, this = the element, the list box 0x444
//   before it): (rect, delta) ret 8: text top = rect top + 2, bottom = rect
//   bottom - 2, visible lines +0x414 = (bottom - top - 1) / line height
//   +0x3f4 (signed); UpdateLayout. EAX = its.
// CListView::CColumn::CColumn (0x004274a0): index -1, the other seven dwords
//   0. EAX = this.
// CListView::CLine::CLine (0x004276b0): +0 = -1, +4, +8, +0x10 = 0 (+0xc is
//   left alone). EAX = this.
// CListView::CColumn::~CColumn (0x004275e0): the header label +0x1c (when
//   set) deleted through its slot 0 (scalar deleting destructor, flag 1);
//   +0x1c = 0. EAX = the destructor's, or the caller's (unused).
// CListView::CLine::~CLine (0x004277d0): the same for the line's group
//   +0x10, reached through its vbptr (+4) at its element. EAX unused.
// CImageButton::OnMouseEnter (0x0041acf0) / OnMouseLeave (0x0041ad30)
//   (this = the element, the image button 0x60 before it): (message) ret
//   0x14: unless the hover image this-8 is -1, the element's Invalidate
//   (slot 0x1c; through the vbptr this-0x5c); then CControl::OnMouseEnter
//   0x4184b0 (this-0x24) / CButton::OnMouseLeave 0x41ab70 (this-0x10) with
//   the message. EAX = theirs.
// CDialog::SetParent (0x00427d20, this = the element, vbptr this-0xc0):
//   (parent) ret 4: CScreenElement::SetParent 0x4157d0 on the element, then
//   (the vbptr re-read) the element's SetFocus (slot 0xc) with this-0x64
//   (probably the dialog's default control). EAX = SetFocus's.

#include "watcom/vector_base.h"
#include "watcom/isv_slist.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/ptr_vector.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here.
struct IsvSList;
// watcom/isv_slist.cpp
// watcom/ptr_vector.cpp
// watcom/string_vector.cpp
std::uint32_t StringVector_Resize(PtrVector* self, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
std::uint32_t CControl_OnMouseEnter(ui::ElementThis<ui::CControl>* self, ui::Message message);  // ui/screen_element.cpp
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
void WCIsvListBase_Destroy(s3re::watcom::IsvSList* self);
// ui/screen_element.cpp
// ui/ui_group_members.cpp

using namespace ui;

namespace {

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;

constexpr std::int32_t kNoHoverImage = -1;
constexpr std::uint32_t kNoIndex = 0xffffffffu;  // a record of no column or line
constexpr std::int32_t kTextInset = 4;            // the list box's text rectangle inside its frame
constexpr std::int32_t kScrollBarSpace = 16;      // right inset with the scroll bar shown
constexpr std::int32_t kResizedMargin = 2;        // OnResized's vertical margin

// The children vector's find (slot 0xc) of `child`; nonzero when found.
std::uint32_t FindChild(ui::ChildVector& children, CScreenElement* child) {
    std::int32_t index = 0;
    return children.Find(&child, watcom::FindMode::First, &index);
}

}  // namespace

void CScreenGroup_Destroy(ui::ElementThis<ui::CScreenGroup>* self);
std::uint32_t CListBox_OnResized(ui::ElementThis<ui::CListBox>* self, const PixelRect* rect, const std::int32_t* delta);
void CColumn_Destroy(s3re::game::ListColumn* self);
std::uint32_t CImageButton_OnMouseEnter(ui::ElementThis<ui::CImageButton>* self, Message message);
std::uint32_t CImageButton_OnMouseLeave(ui::ElementThis<ui::CImageButton>* self, Message message);
std::uint32_t CButton_OnMouseLeave(ui::ElementThis<CButton>* self, Message message);  // ui/ui_button_scroll.cpp
std::uint32_t CDialog_SetParent(ui::ElementThis<ui::CDialog>* self, ui::CScreenGroup* parent);

S3RE_FUNCTION(0x00416da0, CScreenGroup_Destroy);
S3RE_METHOD(0x00417090, ui::CScreenGroup::ShowChild);
S3RE_METHOD(0x0041f550, ui::CListBox::UpdateLayout);
S3RE_METHOD(0x0041f1e0, ui::CListBox::Clear);
S3RE_FUNCTION(0x004204d0, CListBox_OnResized);
S3RE_METHOD(0x004274a0, ListColumn::ConstructDefault);
S3RE_METHOD(0x004276b0, ListLine::ConstructDefault);
S3RE_FUNCTION(0x004275e0, CColumn_Destroy);
S3RE_METHOD(0x004277d0, ListLine::Destroy);
S3RE_FUNCTION(0x0041acf0, CImageButton_OnMouseEnter);
S3RE_FUNCTION(0x0041ad30, CImageButton_OnMouseLeave);
S3RE_FUNCTION(0x00427d20, CDialog_SetParent);

// Takes every child out, then frees the lists.
ui::CScreenGroup::~CScreenGroup() noexcept(false) {

    while (children->length != 0) {
        ui::CScreenElement* const child = (*children)[children->Plain()->Index(0)];
        RemoveChild(child);
    }

    watcom::DestroyInPlace(saved_added.get());
    watcom::DestroyInPlace(saved_focus.get());
    watcom::DestroyInPlace(saved_captured.get());

    watcom::DestroyInPlace(children.get());
}

S3RE_DESTROY_PART(ui::ElementThis<ui::CScreenGroup>, CScreenGroup_DestroyPart);

// Purpose: Destructor of a container of UI elements (dialogs, screens,
// grouped controls): takes every child out, then frees its lists.
void CScreenGroup_Destroy(ui::ElementThis<ui::CScreenGroup>* self) {
    CScreenGroup_DestroyPart(self);
}

// Purpose: Shows or hides an element in a container: adds it as a child
// unless it is one already, or removes it.
std::uint32_t ui::CScreenGroup::ShowChild(std::uint32_t show,
                                               ui::CScreenElement* child) {
    if (show != 0) {
        if (children->length != 0) {
            if (const std::uint32_t found = FindChild(*this->children, child); found != 0) {
                return found;
            }
        }
        return AddChild(child);
    }
    if (children->length == 0 || FindChild(*this->children, child) == 0) {
        return 0;
    }
    return RemoveChild(child);
}

// Purpose: Lays out a list box: the text area inside its frame, with the
// scroll bar shown only when the items don't fit.
std::uint32_t ui::CListBox::UpdateLayout() {
    CScreenElement* const scrollBar = scroll_bar.Element();
    if (children->length != 0 && FindChild(*this->children, scrollBar) != 0) {
        RemoveChild(scrollBar);
    }
    const bool scrollBarShown =
        scroll_bar_allowed != 0 && items.length > static_cast<std::uint32_t>(visible);
    // (the element is looked up for every field, as in the original)
    text_rect.left = Element()->rect.left + kTextInset;
    text_rect.top = Element()->rect.top + kTextInset;
    text_rect.right = Element()->rect.right - (scrollBarShown ? kScrollBarSpace : kTextInset);
    text_rect.bottom = Element()->rect.bottom - kTextInset;
    if (scrollBarShown) {
        return AddChild(scrollBar);
    }
    return static_cast<std::uint32_t>(Vbtable(this)[1]);
}

// Purpose: Removes all items of a list box.
std::uint32_t ui::CListBox::Clear() {
    selection = -1;  // no selection
    watcom::StringVector_Resize(items.Plain(), 0);
    items.length = 0;
    if (fixed_range == 0) {
        range = items.length;
    }
    scroll_bar.SetRange(0, range, visible);
    return UpdateLayout();
}

// Purpose: Reacts to a list box's new size: how many lines fit, then the
// layout.
std::uint32_t CListBox_OnResized(ui::ElementThis<ui::CListBox>* self, const PixelRect* rect,
                                           const std::int32_t* /*delta*/) {
    auto* const box = ObjectFromElement<CListBox>(self);
    box->text_rect.top = rect->top + kResizedMargin;
    box->text_rect.bottom = rect->bottom - kResizedMargin;
    const auto height = static_cast<std::int32_t>(static_cast<std::uint32_t>(box->text_rect.bottom) -
                                                  static_cast<std::uint32_t>(box->text_rect.top) - 1);
    box->visible = height / static_cast<std::int32_t>(box->line_height);
    return box->UpdateLayout();
}

// Purpose: Default constructor of a list view column record (no index).
s3re::game::ListColumn* ListColumn::ConstructDefault() {
    index = kNoIndex;
    type = 0;
    width = 0;
    image = 0;
    tooltip_text = 0;
    x = 0;
    click_listener = nullptr;
    header = nullptr;
    return this;
}

// Purpose: Default constructor of a list view line record (no index). It
// leaves `hidden` alone.
s3re::game::ListLine* ListLine::ConstructDefault() {
    index = kNoIndex;
    height = 0;
    y = 0;
    cells = nullptr;
    return this;
}

// Purpose: Destructor of a list view column record: deletes its header
// label.
void CColumn_Destroy(ListColumn* column) {
    delete column->header;
    column->header = nullptr;
}

// Purpose: Destructor of a list view line record: deletes the group that
// holds its cells.
void ListLine::Destroy() {
    if (cells != nullptr) {
        delete cells->Element();
    }
    cells = nullptr;
}

namespace {

// The image buttons' hover redraw: unless there is no hover image.
void InvalidateIfHoverImage(CImageButton* button) {
    if (static_cast<std::int32_t>(button->hover) != kNoHoverImage) {
        button->Element()->Invalidate();
    }
}

}  // namespace

// Purpose: The mouse moves onto an image button: redraw it (for the hover
// image), then the control's handling (tooltip timer).
std::uint32_t CImageButton_OnMouseEnter(ui::ElementThis<ui::CImageButton>* self, Message message) {
    auto* const button = ObjectFromElement<CImageButton>(self);
    InvalidateIfHoverImage(button);
    return button->CControl::OnMouseEnter(message);
}

// Purpose: The mouse leaves an image button: redraw it, then the button's
// handling.
std::uint32_t CImageButton_OnMouseLeave(ui::ElementThis<ui::CImageButton>* self, Message message) {
    auto* const button = ObjectFromElement<CImageButton>(self);
    InvalidateIfHoverImage(button);
    return button->CButton::OnMouseLeave(message);
}

// Purpose: Attaches a dialog to its parent, then gives the focus to its
// default control (probably).
std::uint32_t CDialog_SetParent(ui::ElementThis<ui::CDialog>* self, ui::CScreenGroup* parent) {
    auto* const dialog = ObjectFromElement<CDialog>(self);
    dialog->Element()->CScreenElement::SetParent(parent);
    return dialog->Element()->SetFocus(dialog->focus);
}

}  // namespace s3re::game
