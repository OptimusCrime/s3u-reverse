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

#include "game/call.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_41e270(std::uintptr_t self, void*);
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_4290f0(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_429480(VectorBase* self, void*);
// watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/controls.cpp
std::uint32_t __fastcall CButton_Destroy(std::uintptr_t self, void*);
void __fastcall CControl_Destroy(std::uintptr_t self, void*);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CGroupControl_Destroy(std::uintptr_t self, void*);
std::uint32_t __fastcall CVScrollBar_Destroy(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListView_Clear(std::uintptr_t self, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_Destroy(std::uintptr_t self, void*);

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

constexpr std::ptrdiff_t kGroupControlSize = 0xb8;   // CControl + CScreenGroup before the element
constexpr std::ptrdiff_t kButtonControlPart = 0x10;  // ~CButton gets the element - 0x10
constexpr std::ptrdiff_t kButtonSpacing = 0x80;
constexpr std::uint32_t kStringBytes = 16;
constexpr std::uint8_t kUnshared = 0;
constexpr std::uint8_t kFrozen = 0xff;

template <typename T>
T& Field(std::uintptr_t self, std::ptrdiff_t offset) {  // raw-ok: members before a virtual base, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(function)(self, nullptr);
}

std::uint32_t DestroyGroupControl(std::uintptr_t self) {
    Call0(S3RE_CALL(kScreenGroupDestroy, CScreenGroup_Destroy), self - kGroupControlSize != 0 ? self : 0x80);
    return Call0(S3RE_CALL(kControlDestroy, CControl_Destroy), self - 0x7c);
}

void DestroyButton(std::uintptr_t element) {
    Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - kButtonControlPart);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
}

namespace vector_off {  // Watcom vectors
constexpr std::ptrdiff_t kData = 0x08;
constexpr std::ptrdiff_t kFilled = 0x10;
}  // namespace vector_off

}  // namespace

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

// Purpose: Destructor of a list box: its items, its scroll bar, then the
// control.
std::uint32_t __fastcall CListBox_Destroy(std::uintptr_t self, void*) {
    const std::uintptr_t items = self - 0x24;
    Field<std::uint32_t>(items, 0) = vtables::kWCBareVectorBase_String;
    if (Field<std::uint32_t>(items, vector_off::kData) != 0) {
        Call0(S3RE_CALL(kNoOp, NoOp), items);
        for (std::int32_t i = 0; i < Field<std::int32_t>(items, vector_off::kFilled); ++i) {
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy),
                  Field<std::uint32_t>(items, vector_off::kData) + static_cast<std::uint32_t>(i) * kStringBytes);
        }
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(Field<std::uint32_t>(items, vector_off::kData)));
    }
    Field<std::uint32_t>(items, 0) = vtables::kWCExcept;
    const std::uintptr_t scrollBar = self - 0x90;  // ~CVScrollBar inlined
    for (int k = 0; k < 4; ++k) {
        DestroyButton(scrollBar - 0x5c - k * kButtonSpacing);
    }
    Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), scrollBar - 0x23c);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), scrollBar);
    return DestroyGroupControl(self - 0x38c);
}

// Purpose: Destructor of a dropdown: its list box, its arrow button, its
// edit field, then the control.
std::uint32_t __fastcall CDropdown_Destroy(std::uintptr_t self, void*) {
    const std::uintptr_t listElement = self - 0x60;
    const std::uintptr_t items = listElement - 0x24;
    Field<std::uint32_t>(items, 0) = vtables::kWCValOrderedVector_String;
    Call0(S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_40a280), items);
    const std::uintptr_t scrollBar = listElement - 0x90;
    Call0(S3RE_CALL(kScrollBarDestroy, CVScrollBar_Destroy), scrollBar);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), scrollBar);
    DestroyGroupControl(listElement - 0x38c);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), listElement);
    DestroyButton(self - 0x4c4);
    const std::uintptr_t edit = self - 0x5b4;
    auto*& wide = Field<std::uint8_t*>(edit, 0x50);  // the wide text's buffer (count byte before it)
    if (wide != nullptr) {
        const std::uint8_t count = wide[-1];
        if (count == kUnshared || count == kFrozen) {
            msvc6::GameOperatorDelete(wide - 2);
        } else {
            wide[-1] = static_cast<std::uint8_t>(count - 1);
        }
    }
    wide = nullptr;
    Field<std::uint32_t>(edit, 0x54) = 0;
    Field<std::uint32_t>(edit, 0x58) = 0;
    Call0(S3RE_CALL(kControlDestroy, CControl_Destroy), edit + 0x3c);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), edit + 0x70);
    return DestroyGroupControl(edit);
}

// Purpose: Destructor of a list view (the multi-column lists of the menus):
// its cells, rows, scroll bar, cell dictionary and column/line vectors, then
// the control.
std::uint32_t __fastcall CListView_Destroy(std::uintptr_t self, void*) {
    const std::uintptr_t object = self - 0x59c;
    Field<std::uint32_t>(object, 0) = vtables::kCListView;
    Field<std::uint32_t>(object, 0x38) = vtables::kCListView_group;
    auto displacement = [object] { return Field<const std::int32_t*>(object, 4)[1]; };
    Field<std::uint32_t>(object + 4, displacement()) = vtables::kCListView_element;
    const std::int32_t again = displacement();
    Field<std::int32_t>(object, again) = again - 0x598;  // the vtordisp before the element
    Call0(S3RE_CALL(kListViewClear, CListView_Clear), object);
    const std::uintptr_t rows = self - 0x28;
    Call0(S3RE_CALL(kScreenGroupDestroy, CScreenGroup_Destroy), rows);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), rows);
    const std::uintptr_t scrollBar = self - 0x110;
    DestroyButton(scrollBar - 0x5c);
    Call0(S3RE_CALL(kImageButtonVbaseDestroy, msvc6::CompleteDestructor_41e270), scrollBar - 0x13c);
    Call0(S3RE_CALL(kImageButtonVbaseDestroy, msvc6::CompleteDestructor_41e270), scrollBar - 0x1bc);
    Call0(S3RE_CALL(kImageButtonVbaseDestroy, msvc6::CompleteDestructor_41e270), scrollBar - 0x23c);
    Call0(S3RE_CALL(kGroupControlDestroy, CGroupControl_Destroy), scrollBar - 0x23c);
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), scrollBar);
    const std::uintptr_t cells = self - 0x49c;
    Field<std::uint32_t>(cells, 0) = vtables::kWCSkipListBase_IntScreenElement;
    if (Field<std::uint32_t>(cells, 0x74) != 0) {
        Call0(S3RE_CALL(kNoOp, NoOp), cells);
    }
    Call0(S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear), cells);
    Field<std::uint32_t>(cells, 0) = vtables::kWCExcept;
    const std::uintptr_t lines = self - 0x4b8;
    Field<std::uint32_t>(lines, 0) = vtables::kWCVectorBase_CLine;
    Call0(S3RE_CALL(kLineVectorDestroy, watcom::ElementVectorDestructor_429480), lines);
    const std::uintptr_t columns = self - 0x4d4;
    Field<std::uint32_t>(columns, 0) = vtables::kWCVectorBase_CColumn;
    Call0(S3RE_CALL(kColumnVectorDestroy, watcom::ElementVectorDestructor_4290f0), columns);
    return DestroyGroupControl(self - 0x4e4);
}

S3RE_HOOK(0x00421fc0, CListBox_Destroy, DestroyFn, Original_CListBox_Destroy, CListBox_Destroy);
S3RE_HOOK(0x0042b380, CDropdown_Destroy, DestroyFn, Original_CDropdown_Destroy, CDropdown_Destroy);
S3RE_HOOK(0x00423870, CListView_Destroy, DestroyFn, Original_CListView_Destroy, CListView_Destroy);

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
    const std::size_t items = kThis - 0x24;
    if (r.Chance(1, 4)) {
        kit::Put(b, items + vector_off::kData, 0);
    } else {
        kit::Link(b, items + vector_off::kData, 0x2000);
    }
    kit::Put(b, items + vector_off::kFilled, r.Chance(1, 8) ? r.Next32() | 0x80000000u : r.Below(5));
    const std::size_t wide = kThis - 0x5b4 + 0x50;
    static const std::uint8_t kCounts[] = {0, 0xff, 1, 2, 0xfe};
    if (r.Chance(1, 5)) {
        kit::Put(b, wide, 0);
    } else {
        b[0x2101] = kCounts[r.Below(5)];
        kit::Link(b, wide, 0x2102);
    }
    kit::Link(b, kThis - 0x598, kit::kVbTables);
    kit::Put(b, kit::kVbTables + 4, static_cast<std::uint32_t>(0x598 + 4 * r.Range(-4, 4)));
    kit::Put(b, kThis - 0x49c + 0x74, r.Chance(1, 2) ? 0 : r.Next32());
}

struct Members {
    DestroyFn listBox = &CListBox_Destroy;
    DestroyFn dropdown = &CDropdown_Destroy;
    DestroyFn listView = &CListView_Destroy;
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
        {"~CListBox", Original_CListBox_Destroy, ours.listBox},
        {"~CDropdown", Original_CDropdown_Destroy, ours.dropdown},
        {"~CListView", Original_CListView_Destroy, ours.listView},
    };
    for (const auto& c : all) {
        kit::Compare(
            ctx, c.name, cases, SetUp, [&](std::uintptr_t base, test::Rng&) { return c.original(base + kThis, nullptr); },
            [&](std::uintptr_t base, test::Rng&) { return c.ours(base + kThis, nullptr); });
    }
}

// Wrong: the list box's items left (no ~string calls); the dropdown's wide
// text not released; the list view's vtordisp left out.
std::uint32_t __fastcall WrongListBox(std::uintptr_t self, void* edx) {
    Field<std::int32_t>(self - 0x24, vector_off::kFilled) += 1;
    const std::uint32_t eax = CListBox_Destroy(self, edx);
    Field<std::int32_t>(self - 0x24, vector_off::kFilled) -= 1;
    return eax;
}
std::uint32_t __fastcall WrongDropdown(std::uintptr_t self, void* edx) {
    Field<std::uint32_t>(self - 0x5b4, 0x50) = 0;
    return CDropdown_Destroy(self, edx);
}
std::uint32_t __fastcall WrongListView(std::uintptr_t self, void* edx) {
    const std::uintptr_t object = self - 0x59c;
    const std::int32_t displacement = Field<const std::int32_t*>(object, 4)[1];
    const std::int32_t before = Field<std::int32_t>(object, displacement);
    const std::uint32_t eax = CListView_Destroy(self, edx);
    Field<std::int32_t>(object, displacement) = before;
    return eax;
}

}  // namespace

S3RE_TEST(UiListDestructors_MatchOriginal) { CompareAll(ctx, Members{}, 1500); }

S3RE_TEST(UiListDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.listBox = &WrongListBox;
        } else if (k == 1) {
            wrong.dropdown = &WrongDropdown;
        } else {
            wrong.listView = &WrongListView;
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
