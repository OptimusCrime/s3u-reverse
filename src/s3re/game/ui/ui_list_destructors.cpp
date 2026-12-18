// Destructors of the list controls (Dirk\dialog.cpp, wip/dialog-r12): the
// compiler's chains of member and base destructors, as in
// ui_control_destructors.cpp. "this" is the CScreenElement virtual base
// (what the deleting destructors' thunks pass); every field is relative to
// it. The CGroupControl part at the end: ~CScreenGroup 0x416da0 (on base +
// 0x80 - 0x80, 0x80 for an object at address 0xb8: the compiler's null
// check), then ~CControl 0x4180a0(base - 0x7c). EAX = ~CControl's.
//
// CListBox::~CListBox (0x00421fc0): the item vector (this - 0x24,
//   WCValOrderedVector<String>: vtable WCBareVectorBase<String>; with data
//   (+8) the library's exception hook (empty 0x59f200), ~string 0x401b60 on
//   each of the filled count (+0x10, signed, re-read) entries (16 bytes,
//   data re-read), operator delete(data); then vtable WCExcept), the scroll
//   bar at this - 0x90 (~CVScrollBar inlined: its button elements at -0x5c,
//   -0xdc, -0x15c, -0x1dc (~CButton 0x41a900 on element - 0x10, then
//   ~CScreenElement 0x4156b0), ~CGroupControl 0x41e210 on -0x23c (called),
//   ~CScreenElement on the bar), then the CGroupControl part at this - 0x38c.
// CDropdown::~CDropdown (0x0042b380): the list box member's element is at
//   this - 0x60: its item vector (this - 0x84) gets vtable
//   WCValOrderedVector<String> and its destructor 0x40a280, its scroll bar
//   (this - 0xf0) ~CVScrollBar 0x41f010 and ~CScreenElement, its
//   CGroupControl part (this - 0x3ec), its element; the arrow button
//   (element this - 0x4c4); the edit field (this - 0x5b4): its wide text's
//   _Tidy(true) inlined (+0x50: a count byte of 0 or 0xff frees the block at
//   buffer - 2, otherwise the count is decremented; the fields zeroed),
//   ~CControl on +0x3c, ~CScreenElement on +0x70; then the dropdown's
//   CGroupControl part at this - 0x5b4.
// CListView::~CListView (0x00423870): the vtables of the complete object
//   (this - 0x59c: CListView, +0x38 its group part, the element behind the
//   vbptr at +4) and the vtordisp before the element (element - 4 =
//   displacement - 0x598; the vbtable read again); CListView::Clear 0x423a20
//   on the object; the rows group (this - 0x28: ~CScreenGroup,
//   ~CScreenElement); the scroll bar (this - 0x110: one button as above at
//   -0x5c, then CImageButton's vbase destructor 0x41e270 on -0x13c, -0x1bc,
//   -0x23c, ~CGroupControl on -0x23c, ~CScreenElement on the bar); the cell
//   dictionary (this - 0x49c: vtable WCSkipListBase<int, CScreenElement*>;
//   with entries (+0x74) the exception hook; clear 0x60bd80; vtable
//   WCExcept); the line and column vectors (this - 0x4b8 / - 0x4d4: vtable
//   WCVectorBase<CLine> / <CColumn>, then their destructors 0x429480 /
//   0x4290f0); then the CGroupControl part at this - 0x4e4.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/dialog_destruction.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_41e270(std::uintptr_t self, void*);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_4290f0(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_429480(VectorBase* self, void*);
// watcom/skiplist_ops.cpp
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();

using namespace ui;

namespace {

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

constexpr std::uintptr_t kScreenGroupDestroy = 0x00416da0;    // CScreenGroup::~CScreenGroup (ours)
constexpr std::uintptr_t kControlDestroy = 0x004180a0;        // CControl::~CControl (ours)
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;         // CButton::~CButton (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;        // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kGroupControlDestroy = 0x0041e210;   // CGroupControl::~CGroupControl (ours)
constexpr std::uintptr_t kScrollBarDestroy = 0x0041f010;      // CVScrollBar::~CVScrollBar (ours)
constexpr std::uintptr_t kImageButtonVbaseDestroy = 0x0041e270;  // CImageButton's vbase destructor (ours)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;         // std::string::~string (ours)
constexpr std::uintptr_t kStringVectorDestroy = 0x0040a280;   // WCBareVectorBase<String>'s destructor (ours)
constexpr std::uintptr_t kListViewClear = 0x00423a20;         // CListView::Clear (ours)
constexpr std::uintptr_t kSkipListClear = 0x0060bd80;         // WCSkipNonTempBase::clear
constexpr std::uintptr_t kLineVectorDestroy = 0x00429480;     // WCBareVectorBase<CLine>'s destructor (ours)
constexpr std::uintptr_t kColumnVectorDestroy = 0x004290f0;   // WCBareVectorBase<CColumn>'s destructor (ours)
constexpr std::uintptr_t kNoOp = 0x0059f200;                  // the containers' exception hook (`ret`)

constexpr std::uint8_t kUnshared = 0;
constexpr std::uint8_t kFrozen = 0xff;

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(function)(self, nullptr);
}

watcom::VectorBase* At(const watcom::PtrVector& vector) { return const_cast<watcom::VectorBase*>(static_cast<const watcom::VectorBase *>(&vector)); }

// A scroll bar's button destroyed by one call: ~CImageButton and its element.
void DestroyComplete(WithElement<CImageButton>& button) {
    S3RE_CALL(kImageButtonVbaseDestroy, msvc6::CompleteDestructor_41e270)(reinterpret_cast<std::uintptr_t>(&button), nullptr);
}

}  // namespace

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

// Purpose: Destructor of a list box: its items, its scroll bar, then the
// control.
void __fastcall CListBox_Destroy(ui::ElementThis<ui::CListBox>* self, void*) {
    auto* const box = ObjectFromElement<CListBox>(self);
    watcom::PtrVector& items = box->items;
    items.vtable = vtables::kWCBareVectorBase_String;
    if (items.data != 0) {
        Call0(S3RE_CALL(kNoOp, NoOp), reinterpret_cast<std::uintptr_t>(At(items)));
        for (std::int32_t i = 0; i < items.filled; ++i) {
            reinterpret_cast<msvc6::String*>(items.data)[i].Destroy();
        }
        msvc6::GameOperatorDelete(items.Words());
    }
    items.vtable = vtables::kWCExcept;
    auto& bar = box->scroll_bar;  // ~CVScrollBar inlined
    for (std::size_t k = std::size(bar.buttons); k-- > 0;) {
        DestroyButton(bar.buttons[k].button);
    }
    DestroyGroupControl<CVScrollBar>(&bar);
    bar.own_element.Destroy();
    DestroyGroupAndControl(box);
}

// Purpose: Destructor of a dropdown: its list box, its arrow button, its
// edit field, then the control.
void __fastcall CDropdown_Destroy(ui::ElementThis<CDropdown>* self, void*) {
    auto* const dropdown = ObjectFromElement<CDropdown>(self);
    auto& list = dropdown->list;  // ~CListBox inlined
    list.items.vtable = vtables::kWCValOrderedVector_String;
    S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_40a280)(At(list.items), nullptr);
    DestroyControl(list.scroll_bar);
    DestroyGroupAndControl(&list);
    list.own_element.Destroy();
    DestroyButton(dropdown->arrow);
    auto& edit = dropdown->edit;  // ~CEditControl inlined
    if (edit.text.ptr != nullptr) {
        auto* const count = &edit.text.ReferenceCount();
        if (*count == kUnshared || *count == kFrozen) {
            msvc6::GameOperatorDelete(edit.text.ptr - 1);
        } else {
            --*count;
        }
    }
    edit.text.ptr = nullptr;
    edit.text.len = 0;
    edit.text.res = 0;
    edit.CControl::Destroy();
    edit.own_element.Destroy();
    DestroyGroupAndControl(dropdown);
}

// Purpose: Destructor of a list view (the multi-column lists of the menus):
// its cells, rows, scroll bar, cell dictionary and column/line vectors, then
// the control.
void __fastcall CListView_Destroy(ui::ElementThis<ui::CListView>* self, void*) {
    auto* const view = ObjectFromElement<CListView>(self);
    StoreOwnVtables(view, vtables::kCListView, vtables::kCListView_group, vtables::kCListView_element);
    view->Clear();
    DestroyControl(view->header_group);
    auto& bar = view->scroll_bar;  // ~CVScrollBar inlined
    DestroyButton(bar.buttons[3].button);
    DestroyComplete(bar.buttons[2].button);
    DestroyComplete(bar.buttons[1].button);
    DestroyComplete(bar.buttons[0].button);
    DestroyGroupControl<CVScrollBar>(&bar);
    bar.own_element.Destroy();
    const auto cells = reinterpret_cast<std::uintptr_t>(&view->cells);
    view->cells.vtable = vtables::kWCSkipListBase_IntScreenElement;
    if (view->cells.count != 0) {
        Call0(S3RE_CALL(kNoOp, NoOp), cells);
    }
    watcom::SkipListOf(&view->cells)->Clear();
    view->cells.vtable = vtables::kWCExcept;
    view->lines.vtable = vtables::kWCVectorBase_CLine;
    S3RE_CALL(kLineVectorDestroy, watcom::ElementVectorDestructor_429480)(
        At(view->lines), nullptr);
    view->columns.vtable = vtables::kWCVectorBase_CColumn;
    S3RE_CALL(kColumnVectorDestroy, watcom::ElementVectorDestructor_4290f0)(
        At(view->columns), nullptr);
    DestroyGroupAndControl(view);
}

S3RE_HOOK(0x00421fc0, CListBox_Destroy, decltype(&CListBox_Destroy), Original_CListBox_Destroy, CListBox_Destroy);
S3RE_HOOK(0x0042b380, CDropdown_Destroy, decltype(&CDropdown_Destroy), Original_CDropdown_Destroy, CDropdown_Destroy);
S3RE_HOOK(0x00423870, CListView_Destroy, decltype(&CListView_Destroy), Original_CListView_Destroy, CListView_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis, every destructor
// called a recording stub (operator delete too), the list box's vector
// with data or none and a small (sometimes negative) filled count, the
// edit field's wide text with every kind of count byte, the list view's
// vbptr leading to a displacement near the real one. Compared: EAX, the
// calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;

void SetUp(test::Rng& r, std::uint8_t* b) {
    const auto at = [](const auto& member) { return reinterpret_cast<std::size_t>(&member); };
    const auto* const box = ObjectFromElement(reinterpret_cast<ui::ElementThis<CListBox>*>(kThis));
    const auto* const dropdown = ObjectFromElement(reinterpret_cast<ui::ElementThis<CDropdown>*>(kThis));
    const auto* const view = ObjectFromElement(reinterpret_cast<ui::ElementThis<CListView>*>(kThis));
    if (r.Chance(1, 4)) {
        kit::Put(b, at(box->items.data), 0);
    } else {
        kit::Link(b, at(box->items.data), 0x2000);
    }
    kit::Put(b, at(box->items.filled), r.Chance(1, 8) ? r.Next32() | 0x80000000u : r.Below(5));
    const std::size_t wide = at(dropdown->edit.text.ptr);
    static const std::uint8_t kCounts[] = {0, 0xff, 1, 2, 0xfe};
    if (r.Chance(1, 5)) {
        kit::Put(b, wide, 0);
    } else {
        b[0x2101] = kCounts[r.Below(5)];
        kit::Link(b, wide, 0x2102);
    }
    kit::Link(b, at(view->vbptr), kit::kVbTables);
    kit::Put(b, kit::kVbTables + 4, static_cast<std::uint32_t>(sizeof(CListView) + 4 * r.Range(-4, 4)));
    kit::Put(b, at(view->cells.count), r.Chance(1, 2) ? 0 : r.Next32());
}

struct Members {
    DestroyFn listBox = test::AnyFunction(&CListBox_Destroy);
    DestroyFn dropdown = test::AnyFunction(&CDropdown_Destroy);
    DestroyFn listView = test::AnyFunction(&CListView_Destroy);
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kScreenGroupDestroy, 0>()
        .This<kControlDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kElementDestroy, 0>()
        .This<kGroupControlDestroy, 0>()
        .This<kScrollBarDestroy, 0>()
        .This<kImageButtonVbaseDestroy, 0>()
        .This<kStringDestroy, 0>()
        .This<kStringVectorDestroy, 0>()
        .This<kListViewClear, 0>()
        .This<kSkipListClear, 0>()
        .This<kLineVectorDestroy, 0>()
        .This<kColumnVectorDestroy, 0>()
        .This<kNoOp, 0>()
        .Cdecl<kOperatorDelete, 1>();
    const struct {
        const char* name;
        DestroyFn original;
        DestroyFn ours;
    } all[] = {
        {"~CListBox", test::AnyFunction(Original_CListBox_Destroy), ours.listBox},
        {"~CDropdown", test::AnyFunction(Original_CDropdown_Destroy), ours.dropdown},
        {"~CListView", test::AnyFunction(Original_CListView_Destroy), ours.listView},
    };
    for (const auto& c : all) {
        kit::Compare(
            ctx, c.name, cases, SetUp, [&](std::uintptr_t base, test::Rng&) { return c.original(base + kThis, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return c.ours(base + kThis, nullptr); });
    }
}

// Wrong: the list box's items left (no ~string calls); the dropdown's wide
// text not released; the list view's vtordisp left out.
std::uint32_t __fastcall WrongListBox(ui::ElementThis<CListBox>* self, void* edx) {
    watcom::PtrVector& items = ObjectFromElement<CListBox>(self)->items;
    items.filled += 1;
    CListBox_Destroy(self, edx);
    const std::uint32_t eax = 0;
    items.filled -= 1;
    return eax;
}
std::uint32_t __fastcall WrongDropdown(ui::ElementThis<CDropdown>* self, void* edx) {
    ObjectFromElement<CDropdown>(self)->edit.text.ptr = nullptr;
    CDropdown_Destroy(self, edx);
    return 0;
}
std::uint32_t __fastcall WrongListView(ui::ElementThis<CListView>* self, void* edx) {
    auto* const vtordisp = reinterpret_cast<std::int32_t*>(ObjectFromElement<CListView>(self)->Element()) - 1;
    const std::int32_t before = *vtordisp;
    CListView_Destroy(self, edx);
    const std::uint32_t eax = 0;
    *vtordisp = before;
    return eax;
}

}  // namespace

S3RE_TEST(UiListDestructors_MatchOriginal) { CompareAll(ctx, Members{}, 1500); }

S3RE_TEST(UiListDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.listBox = test::AnyFunction(&WrongListBox);
        } else if (k == 1) {
            wrong.dropdown = test::AnyFunction(&WrongDropdown);
        } else {
            wrong.listView = test::AnyFunction(&WrongListView);
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong destructor %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
