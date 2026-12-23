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
#include "game/ui/built_control_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_41e270(s3re::game::ui::CImageButton* self, void*);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
// watcom/skiplist_ops.cpp
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();

using namespace ui;

// Its items; then the scroll bar and the control, by their destructors.
ui::CListBox::~CListBox() noexcept(false) {
    S3RE_PART_FUNCTION("@CListBox_DestroyPart@4");
    watcom::DestroyInPlace(Items());
}

// The list box, the arrow button, the edit field, then the control, by their
// destructors.
CDropdown::~CDropdown() noexcept(false) {
    S3RE_PART_FUNCTION("@CDropdown_DestroyPart@4");
}

extern "C" void __fastcall CListBox_DestroyPart(ui::ElementThis<ui::CListBox>* self) noexcept(false);
extern "C" void __fastcall CDropdown_DestroyPart(ui::ElementThis<CDropdown>* self) noexcept(false);

// Purpose: Destructor of a list box: its items, its scroll bar, then the
// control.
void __fastcall CListBox_Destroy(ui::ElementThis<ui::CListBox>* self, void*) {
    CListBox_DestroyPart(self);
}

// Purpose: Destructor of a dropdown: its list box, its arrow button, its
// edit field, then the control.
void __fastcall CDropdown_Destroy(ui::ElementThis<CDropdown>* self, void*) {
    CDropdown_DestroyPart(self);
}

// Its cells; then the header group, the scroll bar, the cell dictionary, the
// line and column vectors and the control, by their destructors.
ui::CListView::~CListView() noexcept(false) {
    S3RE_PART_FUNCTION("@CListView_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(this, kCListView);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCListView_group);
    S3RE_ORIGINAL_VTABLE(Element(), kCListView_element);
    Clear();
}

extern "C" void __fastcall CListView_DestroyPart(ui::ElementThis<ui::CListView>* self) noexcept(false);

// Purpose: Destructor of a list view (the multi-column lists of the menus):
// its cells, rows, scroll bar, cell dictionary and column/line vectors, then
// the control.
void __fastcall CListView_Destroy(ui::ElementThis<ui::CListView>* self, void*) {
    CListView_DestroyPart(self);
}

S3RE_HOOK(0x00421fc0, CListBox_Destroy, decltype(&CListBox_Destroy), Original_CListBox_Destroy, CListBox_Destroy);
S3RE_HOOK(0x0042b380, CDropdown_Destroy, decltype(&CDropdown_Destroy), Original_CDropdown_Destroy, CDropdown_Destroy);
S3RE_HOOK(0x00423870, CListView_Destroy, decltype(&CListView_Destroy), Original_CListView_Destroy, CListView_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_control_test_kit.h): `this` at kThis; the list box's
// and the list view's vectors with a small (sometimes negative) filled count,
// the edit field's wide text with every kind of count byte. Compared: the
// buffer and the calls (operator delete, the tooltips' destructors, the list
// view's Clear and its dictionary's, cells' and columns' destructors).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

// The destructors of real C++ classes: the control built for real
// (built_control_test_kit.h), its bases and members destroyed for real.
struct BuiltMembers {
    decltype(&CListBox_Destroy) listBox = &CListBox_Destroy;
    decltype(&CDropdown_Destroy) dropdown = &CDropdown_Destroy;
    decltype(&CListView_Destroy) listView = &CListView_Destroy;
};

// A list box and up to four items (the string slots from `slot` on).
void MakeListBox(test::Rng& r, std::uint8_t* b, CListBox& box, const RECT* place, std::size_t slot) {
    kit::BuildBases(&box, place, vbtables::kCListBox, vbtables::kCListBox_group);
    kit::MakeTooltip(r, b, box, slot);
    kit::MakeScrollBar(r, b, box.scroll_bar, place, slot + 1);
    auto* const items = ::new (box.Items()) CListBox::ItemVector();
    const std::int32_t count = r.Range(0, 4);
    for (std::int32_t k = 0; k < count; ++k) {
        items->data[k].allocator = 0;
        kit::MakeString(r, b, items->data[k], slot + 6 + static_cast<std::size_t>(k));
    }
    items->filled = r.Chance(1, 8) ? -1 : count;  // a negative count: no items
    items->length = static_cast<std::uint32_t>(count);
}

template <typename Control, typename Build>
void CompareBuilt(test::Context& ctx, const char* name, void(__fastcall* original)(ui::ElementThis<Control>*, void*),
                  void(__fastcall* ours)(ui::ElementThis<Control>*, void*), int cases, Build build) {
    auto destroy = [](void(__fastcall* fn)(ui::ElementThis<Control>*, void*)) {
        return [fn](std::uintptr_t base, test::Rng&) {
            fn(ui::ElementPlace(reinterpret_cast<Control*>(base + kThis)), nullptr);
        };
    };
    kit::Compare(
        ctx, name, cases,
        [&](test::Rng& r, std::uint8_t* b) {
            const RECT* const place = kit::StartBuilding(r, b);
            build(r, b, reinterpret_cast<Control*>(b + kThis), place);
        },
        destroy(original), destroy(ours));
}

void CompareAllBuilt(test::Context& ctx, const BuiltMembers& ours, int cases) {
    const kit::BuiltControls built;
    CompareBuilt<CListBox>(ctx, "~CListBox", Original_CListBox_Destroy, ours.listBox, cases,
                           [](test::Rng& r, std::uint8_t* b, CListBox* box, const RECT* place) {
                               MakeListBox(r, b, *box, place, 0);
                           });
    CompareBuilt<CDropdown>(ctx, "~CDropdown", Original_CDropdown_Destroy, ours.dropdown, cases,
                            [](test::Rng& r, std::uint8_t* b, CDropdown* dropdown, const RECT* place) {
                                kit::BuildBases(dropdown, place, vbtables::kCDropdown, vbtables::kCDropdown_group);
                                kit::MakeTooltip(r, b, *dropdown, 10);
                                dropdown->arrow.Construct(place, 0, 1, 2, 3, 4, 1);
                                kit::MakeTooltip(r, b, dropdown->arrow, 11);
                                ::new (&dropdown->edit) CEditControl(*place, &kNoCaption);
                                kit::MakeTooltip(r, b, dropdown->edit, 12);
                                kit::MakeWideString(r, b, dropdown->edit.text, 13);
                                MakeListBox(r, b, dropdown->list, place, 0);
                            });
    kit::Stubs stubs;
    stubs.This<0x00423a20, 0>()  // CListView::Clear
        .This<0x0060bd80, 0>()   // WCSkipNonTempBase::clear
        .This<0x004277d0, 0>()   // ~CLine
        .This<0x004275e0, 0>();  // ~CColumn
    CompareBuilt<CListView>(ctx, "~CListView", Original_CListView_Destroy, ours.listView, cases,
                            [](test::Rng& r, std::uint8_t* b, CListView* view, const RECT* place) {
                                kit::BuildBases(view, place, vbtables::kCListView, vbtables::kCListView_group);
                                kit::MakeTooltip(r, b, *view, 0);
                                const auto filled = [&] { return r.Chance(1, 8) ? -1 : r.Range(0, 4); };
                                (::new (&view->columns) ColumnVector())->filled = filled();
                                (::new (&view->lines) LineVector())->filled = filled();
                                (::new (&view->cells) CellDict(3, 8))->count = r.Chance(1, 2) ? 0 : r.Next32();
                                kit::MakeScrollBar(r, b, view->scroll_bar, place, 1);
                                view->header_group.Construct(place, 1);
                            });
}

// Wrong: a list box's last item left; a dropdown's wide text not released;
// a list view's lines left.
void __fastcall WrongListBox(ui::ElementThis<CListBox>* self, void* edx) {
    ObjectFromElement<CListBox>(self)->items.filled -= 1;
    CListBox_Destroy(self, edx);
    ObjectFromElement<CListBox>(self)->items.filled += 1;
}
void __fastcall WrongDropdown(ui::ElementThis<CDropdown>* self, void* edx) {
    ObjectFromElement<CDropdown>(self)->edit.text.ptr = nullptr;
    CDropdown_Destroy(self, edx);
}
void __fastcall WrongListView(ui::ElementThis<CListView>* self, void* edx) {
    ObjectFromElement<CListView>(self)->lines.filled = 0;
    CListView_Destroy(self, edx);
}

}  // namespace

S3RE_TEST(UiListDestructors_MatchOriginal) {
    CompareAllBuilt(ctx, BuiltMembers{}, 700);
}

S3RE_TEST(UiListDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        BuiltMembers wrongBuilt;
        if (k == 0) {
            wrongBuilt.listBox = &WrongListBox;
        } else if (k == 1) {
            wrongBuilt.dropdown = &WrongDropdown;
        } else {
            wrongBuilt.listView = &WrongListView;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAllBuilt(probe, wrongBuilt, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong destructor %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
