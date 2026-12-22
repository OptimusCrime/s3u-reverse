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
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/slist_test_stubs.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
// watcom/isv_slist.cpp
// watcom/ptr_vector.cpp
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CControl_OnMouseEnter(ui::ElementThis<ui::CControl>* self, void* edx, ui::Message message);  // ui/screen_element.cpp
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);
// ui/screen_element.cpp
// ui/ui_group_members.cpp
std::uint32_t __fastcall CListBox_UpdateLayout(ui::CListBox* self, void*);

using namespace ui;

namespace {

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;
using MessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, Message message);

constexpr std::uintptr_t kNoOp = 0x0059f200;             // the containers' exception hook (`ret`)
constexpr std::uintptr_t kClearAndDestroy = 0x0060b560;  // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kIsvListDestroy = 0x0060b5a0;   // WCIsvListBase::~WCIsvListBase (ours)
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;  // WCValVector<String>::resize (ours)

constexpr std::int32_t kNoHoverImage = -1;
constexpr std::uint32_t kNoIndex = 0xffffffffu;  // a record of no column or line
constexpr std::int32_t kTextInset = 4;            // the list box's text rectangle inside its frame
constexpr std::int32_t kScrollBarSpace = 16;      // right inset with the scroll bar shown
constexpr std::int32_t kResizedMargin = 2;        // OnResized's vertical margin

// The children vector's find (slot 0xc) of `child`; nonzero when found.
std::uint32_t FindChild(watcom::PointerVector<CScreenElement>& children, const CScreenElement* child) {
    std::uint32_t index = 0;
    return children.Find(&child, 0, &index);
}

}  // namespace

void __fastcall CScreenGroup_Destroy(ui::ElementThis<ui::CScreenGroup>* self, void* edx);
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void* edx, std::uint32_t show,
                                               ui::CScreenElement* child);
std::uint32_t __fastcall CListBox_UpdateLayout(ui::CListBox* self, void* edx);
std::uint32_t __fastcall CListBox_Clear(ui::CListBox* self, void* edx);
std::uint32_t __fastcall CListBox_OnResized(ui::ElementThis<ui::CListBox>* self, void* edx, const RECT* rect, std::uint32_t delta);
s3re::game::ListColumn* __fastcall CColumn_ConstructDefault(s3re::game::ListColumn* self, void* edx);
s3re::game::ListLine* __fastcall CLine_ConstructDefault(s3re::game::ListLine* self, void* edx);
void __fastcall CColumn_Destroy(s3re::game::ListColumn* self, void* edx);
void __fastcall CLine_Destroy(s3re::game::ListLine* self, void* edx);
std::uint32_t __fastcall CImageButton_OnMouseEnter(ui::ElementThis<ui::CImageButton>* self, void* edx, Message message);
std::uint32_t __fastcall CImageButton_OnMouseLeave(ui::ElementThis<ui::CImageButton>* self, void* edx, Message message);
std::uint32_t __fastcall CButton_OnMouseLeave(ui::ElementThis<CButton>* self, void*, Message message);  // ui/ui_button_scroll.cpp
std::uint32_t __fastcall CDialog_SetParent(ui::ElementThis<ui::CDialog>* self, void* edx, ui::CScreenGroup* parent);

using Thiscall0Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using ShowChildFn = std::uint32_t(__fastcall*)(ui::CScreenGroup* self, void* edx, std::uint32_t show, ui::CScreenElement* child);
using ConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_HOOK(0x00416da0, CScreenGroup_Destroy, decltype(&CScreenGroup_Destroy), Original_CScreenGroup_Destroy, CScreenGroup_Destroy);
S3RE_HOOK(0x00417090, CScreenGroup_ShowChild, decltype(&CScreenGroup_ShowChild), Original_CScreenGroup_ShowChild, CScreenGroup_ShowChild);
S3RE_HOOK(0x0041f550, CListBox_UpdateLayout, decltype(&CListBox_UpdateLayout), Original_CListBox_UpdateLayout, CListBox_UpdateLayout);
S3RE_HOOK(0x0041f1e0, CListBox_Clear, decltype(&CListBox_Clear), Original_CListBox_Clear, CListBox_Clear);
using OnResizedFn = decltype(&CListBox_OnResized);
S3RE_HOOK(0x004204d0, CListBox_OnResized, OnResizedFn, Original_CListBox_OnResized, CListBox_OnResized);
S3RE_HOOK(0x004274a0, CColumn_ConstructDefault, decltype(&CColumn_ConstructDefault), Original_CColumn_ConstructDefault,
          CColumn_ConstructDefault);
S3RE_HOOK(0x004276b0, CLine_ConstructDefault, decltype(&CLine_ConstructDefault), Original_CLine_ConstructDefault, CLine_ConstructDefault);
S3RE_HOOK(0x004275e0, CColumn_Destroy,decltype(&CColumn_Destroy), Original_CColumn_Destroy, CColumn_Destroy);
S3RE_HOOK(0x004277d0, CLine_Destroy,decltype(&CLine_Destroy), Original_CLine_Destroy, CLine_Destroy);
S3RE_HOOK(0x0041acf0, CImageButton_OnMouseEnter, decltype(&CImageButton_OnMouseEnter), Original_CImageButton_OnMouseEnter,
          CImageButton_OnMouseEnter);
S3RE_HOOK(0x0041ad30, CImageButton_OnMouseLeave, decltype(&CImageButton_OnMouseLeave), Original_CImageButton_OnMouseLeave,
          CImageButton_OnMouseLeave);
using SetParentFn = decltype(&CDialog_SetParent);
S3RE_HOOK(0x00427d20, CDialog_SetParent, SetParentFn, Original_CDialog_SetParent, CDialog_SetParent);

// Takes every child out, then frees the lists.
ui::CScreenGroup::~CScreenGroup() noexcept(false) {
    S3RE_PART_FUNCTION("@CScreenGroup_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(this, kCScreenGroup);
    S3RE_ORIGINAL_VTABLE(Element(), kCScreenGroup_element);

    while (children.length != 0) {
        ui::CScreenElement* const child = children[children.Index(0)];
        RemoveChild(child);
    }

    watcom::DestroyInPlace(saved_added.get());
    watcom::DestroyInPlace(saved_focus.get());
    watcom::DestroyInPlace(saved_captured.get());

    // The children vector (0x416ec3..0x416ef6).
    children.vtable = vtables::kWCBareVectorBase_CScreenElementP;
    if (children.data != 0) {
        watcom::ErrorHook(&children);
        msvc6::GameOperatorDelete(children.Words());
    }
    children.vtable = vtables::kWCExcept;
}

extern "C" void __fastcall CScreenGroup_DestroyPart(ui::ElementThis<ui::CScreenGroup>* self) noexcept(false);

// Purpose: Destructor of a container of UI elements (dialogs, screens,
// grouped controls): takes every child out, then frees its lists.
void __fastcall CScreenGroup_Destroy(ui::ElementThis<ui::CScreenGroup>* self, void* /*edx*/) {
    CScreenGroup_DestroyPart(self);
}

// Purpose: Shows or hides an element in a container: adds it as a child
// unless it is one already, or removes it.
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void* /*edx*/, std::uint32_t show,
                                               ui::CScreenElement* child) {
    if (show != 0) {
        if (self->children.length != 0) {
            if (const std::uint32_t found = FindChild(self->children, child); found != 0) {
                return found;
            }
        }
        return self->AddChild(child);
    }
    if (self->children.length == 0 || FindChild(self->children, child) == 0) {
        return 0;
    }
    return self->RemoveChild(child);
}

// Purpose: Lays out a list box: the text area inside its frame, with the
// scroll bar shown only when the items don't fit.
std::uint32_t __fastcall CListBox_UpdateLayout(ui::CListBox* self, void* /*edx*/) {
    CScreenElement* const scrollBar = self->scroll_bar.Element();
    if (self->children.length != 0 && FindChild(self->children, scrollBar) != 0) {
        self->RemoveChild(scrollBar);
    }
    const bool scrollBarShown =
        self->scroll_bar_allowed != 0 && self->items.length > static_cast<std::uint32_t>(self->visible);
    // (the element is looked up for every field, as in the original)
    self->text_rect.left = self->Element()->rect.left + kTextInset;
    self->text_rect.top = self->Element()->rect.top + kTextInset;
    self->text_rect.right = self->Element()->rect.right - (scrollBarShown ? kScrollBarSpace : kTextInset);
    self->text_rect.bottom = self->Element()->rect.bottom - kTextInset;
    if (scrollBarShown) {
        return self->AddChild(scrollBar);
    }
    return static_cast<std::uint32_t>(Vbtable(self)[1]);
}

// Purpose: Removes all items of a list box.
std::uint32_t __fastcall CListBox_Clear(ui::CListBox* self, void* /*edx*/) {
    self->selection = -1;  // no selection
    S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(&self->items, nullptr, 0);
    self->items.length = 0;
    if (self->fixed_range == 0) {
        self->range = self->items.length;
    }
    self->scroll_bar.SetRange(0, self->range, self->visible);
    return self->UpdateLayout();
}

// Purpose: Reacts to a list box's new size: how many lines fit, then the
// layout.
std::uint32_t __fastcall CListBox_OnResized(ui::ElementThis<ui::CListBox>* self, void* /*edx*/, const RECT* rect,
                                           std::uint32_t /*delta*/) {
    auto* const box = ObjectFromElement<CListBox>(self);
    box->text_rect.top = rect->top + kResizedMargin;
    box->text_rect.bottom = rect->bottom - kResizedMargin;
    const auto height = static_cast<std::int32_t>(static_cast<std::uint32_t>(box->text_rect.bottom) -
                                                  static_cast<std::uint32_t>(box->text_rect.top) - 1);
    box->visible = height / static_cast<std::int32_t>(box->line_height);
    return box->UpdateLayout();
}

// Purpose: Default constructor of a list view column record (no index).
s3re::game::ListColumn* __fastcall CColumn_ConstructDefault(ListColumn* column, void* /*edx*/) {
    column->index = kNoIndex;
    column->type = 0;
    column->width = 0;
    column->image = 0;
    column->tooltip_text = 0;
    column->x = 0;
    column->click_listener = nullptr;
    column->header = nullptr;
    return column;
}

// Purpose: Default constructor of a list view line record (no index). It
// leaves `hidden` alone.
s3re::game::ListLine* __fastcall CLine_ConstructDefault(ListLine* line, void* /*edx*/) {
    line->index = kNoIndex;
    line->height = 0;
    line->y = 0;
    line->cells = nullptr;
    return line;
}

// Purpose: Destructor of a list view column record: deletes its header
// label.
void __fastcall CColumn_Destroy(ListColumn* column, void* /*edx*/) {
    delete column->header;
    column->header = nullptr;
}

// Purpose: Destructor of a list view line record: deletes the group that
// holds its cells.
void __fastcall CLine_Destroy(ListLine* line, void* /*edx*/) {
    if (line->cells != nullptr) {
        delete line->cells->Element();
    }
    line->cells = nullptr;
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
std::uint32_t __fastcall CImageButton_OnMouseEnter(ui::ElementThis<ui::CImageButton>* self, void* /*edx*/, Message message) {
    auto* const button = ObjectFromElement<CImageButton>(self);
    InvalidateIfHoverImage(button);
    return button->CControl::OnMouseEnter(message);
}

// Purpose: The mouse leaves an image button: redraw it, then the button's
// handling.
std::uint32_t __fastcall CImageButton_OnMouseLeave(ui::ElementThis<ui::CImageButton>* self, void* /*edx*/, Message message) {
    auto* const button = ObjectFromElement<CImageButton>(self);
    InvalidateIfHoverImage(button);
    return button->CButton::OnMouseLeave(message);
}

// Purpose: Attaches a dialog to its parent, then gives the focus to its
// default control (probably).
std::uint32_t __fastcall CDialog_SetParent(ui::ElementThis<ui::CDialog>* self, void* /*edx*/, ui::CScreenGroup* parent) {
    auto* const dialog = ObjectFromElement<CDialog>(self);
    dialog->Element()->CScreenElement::SetParent(parent);
    return dialog->Element()->SetFocus(dialog->focus);
}

#if S3RE_WITH_TESTS
// ui/ui_control_destructors.cpp, tested here with ~CScreenGroup.
void __fastcall CScreen_Destroy(ui::ElementThis<ui::CScreen>* self, void* edx);
extern decltype(&CScreen_Destroy) Original_CScreen_Destroy;
void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void* edx);
extern decltype(&CGroupControl_Destroy) Original_CGroupControl_Destroy;

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Each member runs, original and ours, on one random 0x1800-byte buffer set
// up alike before each (so pointers into it need no translation): `this`
// 0x800 bytes in, vbtables in a table area, objects' vtables pointing at a
// fake vtable whose slots record their calls (ECX and arguments as offsets
// into the buffer; pointer arguments outside it, such as the find's stack
// key, by the value they point at) and return values fixed by the call. The
// S3.EXE callees are CalleeStubs (recorded; RemoveChild takes the last
// child out so the destructor's loop ends). Compared: EAX, the buffer, the
// calls.

namespace {

constexpr std::uint32_t kVectorFindSlot = 0x0c;  // the children vector's find(&value, start, &index)

constexpr std::uintptr_t kElementSetParent = 0x004157d0;     // CScreenElement::SetParent (ours)

constexpr std::uintptr_t kButtonOnMouseLeave = 0x0041ab70;   // CButton::OnMouseLeave (ours)

constexpr std::uintptr_t kControlOnMouseEnter = 0x004184b0;  // CControl::OnMouseEnter (ours)

constexpr std::uintptr_t kUpdateLayout = 0x0041f550;        // CListBox::UpdateLayout (ours)

constexpr std::uintptr_t kScrollSetRange = 0x0041e380;      // CVScrollBar::SetRange (ours)

constexpr std::uintptr_t kRemoveChild = 0x00416fe0;      // CScreenGroup::RemoveChild (slot 1 of 0x655b70)

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: the records' fields
    return *reinterpret_cast<T*>(self + offset);
}

constexpr std::size_t kBytes = 0x1800;
constexpr std::size_t kThis = 0x800;
constexpr std::size_t kTable = 0x1700;

struct Call {
    std::uint32_t what;
    std::uint32_t self;
    std::uint32_t args[5];
    bool operator==(const Call& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }
};

std::uint8_t g_buffer[kBytes];
std::vector<Call>* g_calls = nullptr;

std::uint32_t Rel(std::uint32_t value) {
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_buffer));
    return value - base < kBytes ? 0xbeef0000u + (value - base) : value;
}

template <std::size_t>
using Dword = std::uint32_t;

// A fake vtable slot with sizeof...(I) stack arguments.
template <std::uint32_t Slot, std::size_t... I>
std::uint32_t __fastcall SlotStub(std::uint32_t self, void*, Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    Call call{0x5100 + Slot, Rel(self), {}};
    for (std::size_t i = 0; i < sizeof...(I); ++i) {
        call.args[i] = Rel(values[i]);
    }
    if constexpr (Slot == kVectorFindSlot) {
        // find(&key, start, &index): the key by value (a stack slot of each).
        call.args[0] = Rel(*reinterpret_cast<const std::uint32_t*>(values[0]));
        call.args[2] = *reinterpret_cast<const std::uint32_t*>(values[2]);
    }
    g_calls->push_back(call);
    const std::uint32_t h = (Slot * 7919u + static_cast<std::uint32_t>(g_calls->size()) * 31u) ^ call.self;
    return (h & 3) == 0 ? 0 : h;
}

template <std::uint32_t Slot, std::size_t... I>
std::uintptr_t SlotAddress(std::index_sequence<I...>) {
    return reinterpret_cast<std::uintptr_t>(&SlotStub<Slot, I...>);
}

std::uintptr_t g_fakeVtable[32];

void FillFakeVtable() {
    for (auto& slot : g_fakeVtable) {
        slot = 0;
    }
    g_fakeVtable[0] = SlotAddress<0x00>(std::make_index_sequence<1>{});  // AddChild / deleting destructor
    g_fakeVtable[1] = SlotAddress<0x04>(std::make_index_sequence<1>{});  // RemoveChild
    g_fakeVtable[3] = SlotAddress<0x0c>(std::make_index_sequence<3>{});  // find / SetFocus (1 argument: see below)
    g_fakeVtable[7] = SlotAddress<0x1c>(std::make_index_sequence<0>{});  // Invalidate
}

// SetFocus (slot 0xc of an element) takes one argument: CDialog's test
// uses this vtable instead.
std::uintptr_t g_focusVtable[32];

std::uint32_t FakeVtable() {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_fakeVtable));
}

void Link(std::size_t offset, std::size_t target) {
    const auto p = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_buffer + target));
    std::memcpy(g_buffer + offset, &p, 4);
}

void Put(std::size_t offset, std::uint32_t value) {
    std::memcpy(g_buffer + offset, &value, 4);
}

// A vbptr at buffer offset `at` with its table at kTable + slot and the
// displacement `displacement`.
void VbPtr(std::size_t at, std::size_t slot, std::int32_t displacement) {
    Link(at, kTable + slot);
    std::memcpy(g_buffer + kTable + slot + 4, &displacement, 4);
}

struct Run {
    std::uint32_t eax;
    std::vector<Call> calls;
    std::vector<test::StubCall> stubCalls;
};

template <typename Setup, typename Calls>
bool CompareCases(test::Context& ctx, const char* name, int cases, Setup setup, Calls calls,
                  void (*install)(test::CalleeStubs&)) {
    static std::uint8_t afterOriginal[kBytes];
    FillFakeVtable();
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        Run runs[2];
        {
            test::CalleeStubs stubs;
            install(stubs);
            stubs.SetWorld(reinterpret_cast<CGameData*>(g_buffer));
            for (int side = 0; side < 2; ++side) {
                test::Rng rng(seed);
                setup(rng);
                g_calls = &runs[side].calls;
                runs[side].eax = Rel(calls(side == 0, reinterpret_cast<std::uintptr_t>(g_buffer + kThis), seed));
                runs[side].stubCalls = stubs.Take();
                g_calls = nullptr;
                if (side == 0) {
                    std::memcpy(afterOriginal, g_buffer, kBytes);
                }
            }
        }
        if (!S3RE_EXPECT_EQ(runs[0].eax, runs[1].eax) || !S3RE_EXPECT(runs[0].calls == runs[1].calls) ||
            !S3RE_EXPECT(runs[0].stubCalls == runs[1].stubCalls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, g_buffer, kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", name, i);
            return false;
        }
    }
    return true;
}

void NoStubs(test::CalleeStubs&) {}

// operator delete (cdecl): recorded, nothing freed (the blocks are in the
// buffer).
std::uint32_t __cdecl DeleteRecorder(void* block) {
    g_calls->push_back(Call{0xde1e, Rel(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block))), {}});
    return 0xde1e7e00u;
}

std::uint32_t Fixed(CGameData*, std::uint32_t self, const std::uint32_t* args) {
    return (self * 3) ^ args[0] ^ 0x51ab0000u;
}

// The members (a wrong one replaces ours for the harness check).
struct Members {
    Thiscall0Fn groupDestroy = test::AnyFunction(&CScreenGroup_Destroy);
    Thiscall0Fn screenDestroy = test::AnyFunction(&CScreen_Destroy);
    Thiscall0Fn groupControlDestroy = test::AnyFunction(&CGroupControl_Destroy);
    ShowChildFn showChild = &CScreenGroup_ShowChild;
    Thiscall0Fn updateLayout = reinterpret_cast<Thiscall0Fn>(&CListBox_UpdateLayout);
    Thiscall0Fn listClear = reinterpret_cast<Thiscall0Fn>(&CListBox_Clear);
    OnResizedFn listResized = &CListBox_OnResized;
    ConstructFn columnConstruct = test::AnyFunction(&CColumn_ConstructDefault);
    ConstructFn lineConstruct = test::AnyFunction(&CLine_ConstructDefault);
    Thiscall0Fn columnDestroy = test::AnyFunction(&CColumn_Destroy);
    Thiscall0Fn lineDestroy = test::AnyFunction(&CLine_Destroy);
    MessageFn mouseEnter = test::AnyFunction(&CImageButton_OnMouseEnter);
    MessageFn mouseLeave = test::AnyFunction(&CImageButton_OnMouseLeave);
    SetParentFn setParent = &CDialog_SetParent;
};

Message MessageFrom(std::uint64_t seed) {
    test::Rng rng(seed ^ 0x3e55a6e);
    Message m{};
    rng.Fill(&m, sizeof(m));
    return m;
}

bool CompareAll(test::Context& ctx, const Members& ours, int cases) {
    bool ok = true;

    // The destructors of a group, alone or as a base: the group part's
    // element place is kThis (vbptr at -0x7c, the element 0..12 bytes behind
    // the object's end), its children at -0x74 with 0..4 entries in the
    // buffer.
    auto groupSetup = [](test::Rng& rng, std::int32_t element) {
        rng.Fill(g_buffer, kBytes);
        const std::int32_t displacement = 0x7c + element + 4 * static_cast<std::int32_t>(rng.Below(4));
        VbPtr(kThis - 0x7c, 0, displacement);
        const std::size_t children = kThis - 0x74;
        Link(children + 8, 0x100);
        Put(children + 0xc, 1 + rng.Below(6));
        Put(children + 0x10, rng.Below(6));
        Put(children + 0x14, rng.Below(5));
        if (rng.Chance(1, 5)) {
            Put(children + 8, 0);
            Put(children + 0x14, 0);
        }
        for (std::size_t list : {kThis - 0x1c, kThis - 0x34, kThis - 0x4c}) {
            Put(list + 8, rng.Chance(1, 2) ? 0 : rng.Next32());
        }
        return displacement;
    };
    auto groupStubs = [](test::CalleeStubs& stubs) {
        // RemoveChild: takes the last child out (length - 1).
        stubs.Install<1, kRemoveChild>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            std::uint8_t* buffer = g_buffer;  // the stubs' world
            std::uint32_t length = 0;
            std::memcpy(&length, buffer + kThis - 0x60, 4);
            --length;
            std::memcpy(buffer + kThis - 0x60, &length, 4);
            return args[0] ^ 0x4e40u;
        });
        stubs.Install<0, kClearAndDestroy>();
        stubs.Install<0, kIsvListDestroy>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
            watcom::LeaveDestroyedListBase(world, self);
            return 0u;
        });
        stubs.Install<0, kNoOp>();
    };
    // (they return nothing: EAX not compared)
    auto destroy = [](Thiscall0Fn destructor, std::uintptr_t self) {
        test::ScopedJump deleteJump(msvc6::kOperatorDelete, reinterpret_cast<const void*>(&DeleteRecorder));
        destructor(self, nullptr);
        return 0u;
    };
    ok &= CompareCases(
        ctx, "~CScreenGroup", cases, [&](test::Rng& rng) { groupSetup(rng, 0); },
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return destroy(original ? test::AnyFunction(Original_CScreenGroup_Destroy) : ours.groupDestroy, self);
        },
        groupStubs);

    // ~CScreen: its place 0x18 further on, its message queue in between
    // (0x7c in the object).
    ok &= CompareCases(
        ctx, "~CScreen", cases,
        [&](test::Rng& rng) {
            groupSetup(rng, 0x18);
            Put(kThis - 4 + 8, rng.Chance(1, 2) ? 0 : rng.Next32());
        },
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return destroy(original ? test::AnyFunction(Original_CScreen_Destroy) : ours.screenDestroy, self + 0x18);
        },
        groupStubs);

    // ~CGroupControl: the same place as its group part's; the control part
    // 0xb8 before it, with its own vbptr to the same element, a tooltip (none
    // or a fake) and no tooltip text.
    ok &= CompareCases(
        ctx, "~CGroupControl", cases,
        [&](test::Rng& rng) {
            const std::int32_t displacement = groupSetup(rng, 0);
            constexpr std::size_t kControl = kThis - 0xb8;
            VbPtr(kControl + 4, 8, displacement + 0x38);
            for (const std::size_t word : {0x10, 0x14, 0x18, 0x1c}) {
                Put(kControl + word, 0);
            }
            Put(kControl + 0x20, 0);
            if (rng.Chance(1, 2)) {
                Link(kControl + 0x20, 0x200);
                Put(0x200, FakeVtable());
            }
        },
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return destroy(original ? test::AnyFunction(Original_CGroupControl_Destroy) : ours.groupControlDestroy, self);
        },
        groupStubs);

    // ShowChild: this = kThis (the group's own part), vtable fake, children
    // vector at +0xc (its vtable fake, length 0..2).
    ok &= CompareCases(
        ctx, "CScreenGroup::ShowChild", cases,
        [](test::Rng& rng) {
            rng.Fill(g_buffer, kBytes);
            Put(kThis, FakeVtable());
            Put(kThis + 0xc, FakeVtable());
            Put(kThis + 0xc + 0x14, rng.Below(3));
        },
        [&](bool original, std::uintptr_t self, std::uint64_t seed) {
            const std::uint32_t show = (seed & 1) != 0 ? 0 : static_cast<std::uint32_t>(seed >> 8);
            const std::uint32_t child = static_cast<std::uint32_t>(seed >> 32);
            return original ? Original_CScreenGroup_ShowChild(test::AnyPointer(self), nullptr, show, test::AnyPointer(child))
                            : ours.showChild(test::AnyPointer(self), nullptr, show, test::AnyPointer(child));
        },
        NoStubs);

    // CListBox: this = kThis; vbptrs +4 (element +0x444) and +0xc4 (scroll
    // bar element); group +0x38 and its children vector +0x44 with fake
    // vtables; counts around the visible lines.
    auto listSetup = [](test::Rng& rng) {
        rng.Fill(g_buffer, kBytes);
        VbPtr(kThis + 4, 0, 0x440 + 4 * static_cast<std::int32_t>(rng.Below(3)));
        VbPtr(kThis + 0xc4, 8, 0x200 + 4 * static_cast<std::int32_t>(rng.Below(3)));
        Put(kThis + 0x38, FakeVtable());
        Put(kThis + 0x44, FakeVtable());
        Put(kThis + 0x44 + 0x14, rng.Below(3));
        g_buffer[kThis + 0x3f0] = static_cast<std::uint8_t>(rng.Below(2) * rng.Below(256));
        g_buffer[kThis + 0x3f1] = static_cast<std::uint8_t>(rng.Below(2) * rng.Below(256));
        const std::uint32_t visible = rng.Chance(1, 4) ? rng.Next32() : rng.Below(10);
        Put(kThis + 0x414, visible);
        Put(kThis + 0x434, rng.Chance(1, 4) ? rng.Next32() : visible + rng.Below(5) - 2);
        Put(kThis + 0x3f4, rng.Chance(1, 4) ? (rng.Next32() & 0x7fffffffu) | 1 : 1 + rng.Below(30));
    };
    ok &= CompareCases(
        ctx, "CListBox::UpdateLayout", cases, listSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return original ? Original_CListBox_UpdateLayout(reinterpret_cast<ui::CListBox*>(self), nullptr) : ours.updateLayout(self, nullptr);
        },
        NoStubs);
    ok &= CompareCases(
        ctx, "CListBox::Clear", cases, listSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return original ? Original_CListBox_Clear(reinterpret_cast<ui::CListBox*>(self), nullptr) : ours.listClear(self, nullptr);
        },
        [](test::CalleeStubs& stubs) {
            stubs.Install<1, kStringVectorResize>(&Fixed);
            stubs.Install<3, kScrollSetRange>(&Fixed);
            stubs.Install<0, kUpdateLayout>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
                return self ^ 0x1a70u;
            });
        });
    ok &= CompareCases(
        ctx, "CListBox::OnResized", cases, listSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t seed) {
            test::Rng rng(seed ^ 0x5eed);
            RECT rect{};
            rng.Fill(&rect, sizeof(rect));
            if (rng.Chance(1, 2)) {
                rect.top = rng.Range(-100, 600);
                rect.bottom = rect.top + rng.Range(-20, 400);
            }
            const std::uint32_t delta = rng.Next32();
            return original ? Original_CListBox_OnResized(reinterpret_cast<ui::ElementThis<ui::CListBox>*>(self + 0x444), nullptr, &rect, delta)
                            : ours.listResized(reinterpret_cast<ui::ElementThis<ui::CListBox>*>(self + 0x444), nullptr, &rect, delta);
        },
        [](test::CalleeStubs& stubs) {
            stubs.Install<0, kUpdateLayout>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
                return self ^ 0x1a70u;
            });
        });

    // The column and line records: this = kThis; the header label / the
    // cells group (vbptr +4, element +0x40..) in the buffer, or none.
    auto recordSetup = [](test::Rng& rng) {
        rng.Fill(g_buffer, kBytes);
        Link(kThis + 0x1c, 0x300);
        Put(0x300, FakeVtable());
        Link(kThis + 0x10, 0x400);
        VbPtr(0x404, 16, 0x40 + 4 * static_cast<std::int32_t>(rng.Below(3)));
        for (std::size_t element : {0x444u, 0x448u, 0x44cu}) {
            Put(element, FakeVtable());
        }
        if (rng.Chance(1, 4)) {
            Put(kThis + 0x1c, 0);
        }
        if (rng.Chance(1, 4)) {
            Put(kThis + 0x10, 0);
        }
    };
    ok &= CompareCases(
        ctx, "CColumn::CColumn", cases, recordSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return static_cast<std::uint32_t>(original ? reinterpret_cast<std::uintptr_t>(Original_CColumn_ConstructDefault(reinterpret_cast<s3re::game::ListColumn*>(self), nullptr))
                                                       : ours.columnConstruct(self, nullptr));
        },
        NoStubs);
    ok &= CompareCases(
        ctx, "CLine::CLine", cases, recordSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            return static_cast<std::uint32_t>(original ? reinterpret_cast<std::uintptr_t>(Original_CLine_ConstructDefault(reinterpret_cast<s3re::game::ListLine*>(self), nullptr))
                                                       : ours.lineConstruct(self, nullptr));
        },
        NoStubs);
    // The destructors' EAX without a record is the caller's: compared as 0.
    ok &= CompareCases(
        ctx, "CColumn::~CColumn", cases, recordSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            original ? Original_CColumn_Destroy(reinterpret_cast<s3re::game::ListColumn*>(self), nullptr) : static_cast<void>(ours.columnDestroy(self, nullptr));
            return 0u;
        },
        NoStubs);
    ok &= CompareCases(
        ctx, "CLine::~CLine", cases, recordSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t) {
            original ? Original_CLine_Destroy(reinterpret_cast<s3re::game::ListLine*>(self), nullptr) : static_cast<void>(ours.lineDestroy(self, nullptr));
            return 0u;
        },
        NoStubs);

    // CImageButton: this = kThis (the element), vbptr this-0x5c, hover image
    // this-8 (-1 or not).
    auto buttonSetup = [](test::Rng& rng) {
        rng.Fill(g_buffer, kBytes);
        VbPtr(kThis - 0x5c, 0, 0x5c + 4 * static_cast<std::int32_t>(rng.Below(3)));
        for (std::size_t element : {kThis, kThis + 4, kThis + 8}) {
            Put(element, FakeVtable());
        }
        if (rng.Chance(1, 2)) {
            Put(kThis - 8, 0xFFFFFFFFu);
        }
    };
    auto messageStubs = [](test::CalleeStubs& stubs) {
        stubs.Install<5, kControlOnMouseEnter>(&Fixed);
        stubs.Install<5, kButtonOnMouseLeave>(&Fixed);
    };
    ok &= CompareCases(
        ctx, "CImageButton::OnMouseEnter", cases, buttonSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t seed) {
            const Message m = MessageFrom(seed);
            return original ? Original_CImageButton_OnMouseEnter(reinterpret_cast<ui::ElementThis<ui::CImageButton>*>(self), nullptr, m) : ours.mouseEnter(self, nullptr, m);
        },
        messageStubs);
    ok &= CompareCases(
        ctx, "CImageButton::OnMouseLeave", cases, buttonSetup,
        [&](bool original, std::uintptr_t self, std::uint64_t seed) {
            const Message m = MessageFrom(seed);
            return original ? Original_CImageButton_OnMouseLeave(reinterpret_cast<ui::ElementThis<ui::CImageButton>*>(self), nullptr, m) : ours.mouseLeave(self, nullptr, m);
        },
        messageStubs);

    // CDialog::SetParent: this = kThis (the element), vbptr this-0xc0; the
    // element's vtable has SetFocus (slot 0xc) with one argument. SetParent
    // stubbed; its effect moves the displacement (the original re-reads it).
    ok &= CompareCases(
        ctx, "CDialog::SetParent", cases,
        [](test::Rng& rng) {
            rng.Fill(g_buffer, kBytes);
            VbPtr(kThis - 0xc0, 0, 0xc0 + 4 * static_cast<std::int32_t>(rng.Below(3)));
            for (std::size_t element : {kThis, kThis + 4, kThis + 8, kThis + 12}) {
                Put(element, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_focusVtable)));
            }
        },
        [&](bool original, std::uintptr_t self, std::uint64_t seed) {
            g_focusVtable[3] = SlotAddress<0x10c>(std::make_index_sequence<1>{});  // SetFocus (a label of its own)
            ui::CScreenGroup* const parent = test::AnyPointer(static_cast<std::uint32_t>(seed >> 16));
            return original ? Original_CDialog_SetParent(reinterpret_cast<ui::ElementThis<ui::CDialog>*>(self), nullptr, parent) : ours.setParent(reinterpret_cast<ui::ElementThis<ui::CDialog>*>(self), nullptr, parent);
        },
        [](test::CalleeStubs& stubs) {
            stubs.Install<1, kElementSetParent>([](CGameData*, std::uint32_t self, const std::uint32_t* args) {
                std::uint8_t* buffer = g_buffer;  // the stubs' world
                std::int32_t displacement = 0;
                std::memcpy(&displacement, buffer + kTable + 4, 4);
                displacement += (args[0] & 1) != 0 ? 4 : 0;
                std::memcpy(buffer + kTable + 4, &displacement, 4);
                return self ^ args[0];
            });
        });
    return ok;
}

// Wrong versions for the harness check.
std::uint32_t __fastcall WrongUpdateLayout(std::uintptr_t self, void* edx) {
    const std::uint32_t eax = CListBox_UpdateLayout(reinterpret_cast<ui::CListBox*>(self), edx);
    Field<std::int32_t>(self, 0x404) += Field<std::uint32_t>(self, 0x434) == Field<std::uint32_t>(self, 0x414) ? 1 : 0;
    return eax;
}

std::uint32_t __fastcall WrongShowChild(ui::CScreenGroup* self, void* edx, std::uint32_t show, ui::CScreenElement* child) {
    return CScreenGroup_ShowChild(self, edx, show & 0xff, child);  // wrong: only the low byte of the flag
}

}  // namespace

S3RE_TEST(UiGroupMembers_MatchOriginal) {
    CompareAll(ctx, Members{}, 3000);
}

S3RE_TEST(UiGroupMembers_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Members wrong;
        wrong.updateLayout = test::AnyFunction(&WrongUpdateLayout);
        CompareAll(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 2, /*quiet=*/true);
        Members wrong;
        wrong.showChild = &WrongShowChild;
        CompareAll(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
