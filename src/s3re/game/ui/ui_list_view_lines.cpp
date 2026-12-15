// CListView's line layout and AddLine (Dirk\dialog.cpp, wip/listview-r10).
// Thiscall on the list view's start; fields and operator[] variants
// ("checked", "bare", "ordered"): game/ui/list_view_access.h.
//
// CListView::LayoutLines (0x004252c0): the client rect (+0x4e0) from the
//   element's rect: top + 4 (+ the header height +0x180 with headers shown
//   +0x4f2), bottom - 4, left + 4, right - 4 (written in that order). A
//   rect r = {0, 0, 0, 0}. The lines above the top line (+0x190; while
//   below min(top line, line count), unsigned, both re-read): y (+8;
//   checked) = 0, their group's element (+0x10, behind its vbptr; checked,
//   no null test) SetRect 0x4156e0(r), and the group (ordered; null: 0)
//   hidden in the rows group (+0x38; CScreenGroup::ShowChild 0x417090(0,
//   element)). Then visible lines (+0x188) = 0 and r = {client left,
//   client top, client right, client top}; unless client top > client
//   bottom (signed), from the top line while lines remain: r.top =
//   r.bottom, r.bottom = r.top + height (+4), y = r.top, the group's element
//   SetRect(r) (all ordered), ShowChild(the line's hidden byte +0xc
//   (ordered) ? 0 : 1, the group's element or 0 (bare)), visible + 1,
//   until r.bottom > client bottom (re-read). The lines after: hidden
//   (bare). If r.bottom < client bottom: with the default line height h
//   (+0x184; never 0, it divides), n = (client bottom - r.bottom - 1) / h
//   (signed), visible += n + 1, r.bottom += (n + 1) * h. Fully visible
//   (+0x18c) = visible if r.bottom <= client bottom, else visible - 1.
//   Then UpdateScrollBar 0x425b50; EAX = its result.
// CListView::AddLine (0x004240f0): (height (-1: the default +0x184), flag)
//   ret 8: a CLine temporary (CLine::CLine 0x4276d0(line count, height,
//   flag)) inserted at the end (index = the line count re-read; below 0:
//   0) with WCValOrderedVector<CLine>::insert inlined: a full vector
//   (length == capacity) grows by its step (+0x18; 0: no insert) through
//   the bare resize 0x429b50 (failure: no insert), a length above the new
//   capacity (unsigned) clamped; at the end (index == length) the element
//   copy-constructed (0x4277a0; unless its address is null), otherwise the
//   last one copied one up and the rest assigned (0x427800) one up from
//   length - 2 down to index (signed, data re-read) and the temporary
//   assigned at index; length and filled + 1. The temporary destroyed
//   (~CLine 0x4277d0), then every column's cell created for the line
//   (CreateCell 0x425ca0(first line count, column), count re-read),
//   LayoutLines, LayoutCells. EAX = LayoutCells' (no caller uses it). The
//   original's unwind states for the temporary are left out: nothing
//   between its constructor and destructor throws (the resize returns 0
//   when out of memory; the CLine copy and assignment only move fields).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_group_members.cpp
std::uint32_t __fastcall CLine_Destroy(std::uintptr_t self, void*);
// ui/ui_list_view_cell_create.cpp
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_LayoutLines(ui::CListView* self, void*);
// ui/ui_list_view_setters.cpp

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

S3RE_CODE_CONSTANT std::uintptr_t kElementSetRect = S3RE_CODE(0x004156e0, CScreenElement_SetRect);  // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kGroupShowChild = 0x00417090;  // CScreenGroup::ShowChild (ours)
constexpr std::uintptr_t kUpdateScrollBar = 0x00425b50;  // CListView::UpdateScrollBar (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineConstruct = S3RE_CODE(0x004276d0, CListView_CLine_CLine);   // CListView::CLine::CLine (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineCopy = S3RE_CODE(0x004277a0, CLine_CopyConstruct);        // CLine::CLine(const&) (ours)
S3RE_CODE_CONSTANT std::uintptr_t kLineAssign = S3RE_CODE(0x00427800, CLine_Assign);      // CLine::operator= (ours)
constexpr std::uintptr_t kLineDestroy = 0x004277d0;     // CLine::~CLine (ours)
constexpr std::uintptr_t kCreateCell = 0x00425ca0;      // CListView::CreateCell
constexpr std::uintptr_t kLayoutLines = 0x004252c0;     // CListView::LayoutLines (ours)
constexpr std::uintptr_t kLayoutCells = 0x004258f0;     // CListView::LayoutCells (ours)

constexpr LONG kClientInset = 4;
constexpr std::uint32_t kDefaultHeight = 0xffffffffu;  // AddLine's "use the default line height"
constexpr std::int32_t kVectorStep = 0x18;              // a Watcom vector's growth step

struct LineTemporary {
    std::uint8_t bytes[kLineBytes];
};

const RECT& ElementRect(std::uintptr_t self) {
    return Field<RECT>(ElementOf(self), offsetof(ui::CScreenElement, rect));
}

std::uintptr_t GroupElement(std::uint32_t group) { return VirtualBase(group, off::kElementVbPtr); }

std::uintptr_t GroupElementOrNull(std::uint32_t group) { return group == 0 ? 0 : GroupElement(group); }

void ShowRow(std::uintptr_t self, std::uint32_t shown, std::uintptr_t element) {
    (reinterpret_cast<ui::CScreenGroup*>(self + off::kRowsGroup))
        ->ShowChild(shown, static_cast<std::uint32_t>(element));
}

std::uint32_t Group(std::uintptr_t line) { return Field<std::uint32_t>(line, off::kLineGroup); }

}  // namespace

// Purpose: Places the lines of a list view from its top line down, shows
// those that fit (and are not hidden), hides the rest, and updates the
// scroll bar.
std::uint32_t __fastcall CListView_LayoutLines(ui::CListView* self, void*) {
    RECT& client = Field<RECT>(reinterpret_cast<std::uintptr_t>(self), off::kClientRect);
    if (Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), off::kHeadersShown) != 0) {
        client.top = ElementRect(reinterpret_cast<std::uintptr_t>(self)).top + Field<LONG>(reinterpret_cast<std::uintptr_t>(self), off::kHeaderHeight) + kClientInset;
    } else {
        client.top = ElementRect(reinterpret_cast<std::uintptr_t>(self)).top + kClientInset;
    }
    client.bottom = ElementRect(reinterpret_cast<std::uintptr_t>(self)).bottom - kClientInset;
    client.left = ElementRect(reinterpret_cast<std::uintptr_t>(self)).left + kClientInset;
    client.right = ElementRect(reinterpret_cast<std::uintptr_t>(self)).right - kClientInset;

    RECT r{0, 0, 0, 0};
    auto& topLine = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kTopLine);
    for (std::uint32_t line = 0; line < (topLine < LineCount(reinterpret_cast<std::uintptr_t>(self)) ? topLine : LineCount(reinterpret_cast<std::uintptr_t>(self))); ++line) {
        Field<LONG>(LineChecked(reinterpret_cast<std::uintptr_t>(self), line), off::kLineY) = r.top;
        CallAt(kElementSetRect)(GroupElement(Group(LineChecked(reinterpret_cast<std::uintptr_t>(self), line))), nullptr, Address(&r));
        ShowRow(reinterpret_cast<std::uintptr_t>(self), 0, GroupElementOrNull(Group(LineOrdered(reinterpret_cast<std::uintptr_t>(self), line))));
    }

    std::uint32_t line = topLine;
    r = RECT{client.left, client.top, client.right, client.top};
    auto& visible = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kVisibleLines);
    visible = 0;
    if (client.top <= client.bottom) {
        while (line < LineCount(reinterpret_cast<std::uintptr_t>(self))) {
            r.top = r.bottom;
            r.bottom = Field<LONG>(LineOrdered(reinterpret_cast<std::uintptr_t>(self), line), off::kLineHeight) + r.top;
            Field<LONG>(LineOrdered(reinterpret_cast<std::uintptr_t>(self), line), off::kLineY) = r.top;
            CallAt(kElementSetRect)(GroupElement(Group(LineOrdered(reinterpret_cast<std::uintptr_t>(self), line))), nullptr, Address(&r));
            const bool hidden = Field<std::uint8_t>(LineOrdered(reinterpret_cast<std::uintptr_t>(self), line), off::kLineHidden) != 0;
            ShowRow(reinterpret_cast<std::uintptr_t>(self), hidden ? 0 : 1, GroupElementOrNull(Group(LineBare(reinterpret_cast<std::uintptr_t>(self), line))));
            ++visible;
            ++line;
            if (r.bottom > client.bottom) {
                break;
            }
        }
    }
    for (; line < LineCount(reinterpret_cast<std::uintptr_t>(self)); ++line) {
        ShowRow(reinterpret_cast<std::uintptr_t>(self), 0, GroupElementOrNull(Group(LineBare(reinterpret_cast<std::uintptr_t>(self), line))));
    }

    const LONG bottom = client.bottom;
    if (r.bottom < bottom) {
        const auto height = Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), off::kDefaultLineHeight);
        const auto rest = static_cast<std::int32_t>(static_cast<std::uint32_t>(bottom) -
                                                    static_cast<std::uint32_t>(r.bottom) - 1);
        const std::int32_t more = rest / height + 1;
        visible += static_cast<std::uint32_t>(more);
        r.bottom = static_cast<LONG>(static_cast<std::uint32_t>(r.bottom) +
                                     static_cast<std::uint32_t>(more) * static_cast<std::uint32_t>(height));
    }
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kFullyVisible) = r.bottom <= bottom ? visible : visible - 1;
    return self->UpdateScrollBar();
}

// Purpose: Appends a line to a list view (with a cell for every column) and
// lays the view out again.
std::uint32_t __fastcall CListView_AddLine(ui::CListView* self, void*, std::uint32_t height, std::uint32_t flag) {
    if (height == kDefaultHeight) {
        height = Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kDefaultLineHeight);
    }
    const std::uint32_t newLine = LineCount(reinterpret_cast<std::uintptr_t>(self));
    LineTemporary temporary;
    const std::uint32_t source = Address(&temporary);
    CallAt<Thiscall3>(kLineConstruct)(source, nullptr, newLine, height, flag);

    const std::uintptr_t lines = LinesOf(reinterpret_cast<std::uintptr_t>(self));
    auto& length = Field<std::uint32_t>(lines, off::kVectorLength);
    auto index = static_cast<std::int32_t>(LineCount(reinterpret_cast<std::uintptr_t>(self)));
    if (index < 0) {
        index = 0;
    }
    bool room = true;
    if (length == Field<std::uint32_t>(lines, off::kVectorCapacity)) {
        const auto step = Field<std::uint32_t>(lines, kVectorStep);
        const std::uint32_t capacity = step + Field<std::uint32_t>(lines, off::kVectorCapacity);
        room = step != 0 && CallAt(kLineBareResize)(lines, nullptr, capacity) != 0;
        if (room && length > capacity) {
            length = capacity;
        }
    }
    if (room) {
        const std::uint32_t count = length;
        const auto data = [&] { return Field<std::uint32_t>(lines, off::kVectorData); };
        if (static_cast<std::uint32_t>(index) == count) {
            const std::uint32_t at = data() + static_cast<std::uint32_t>(index) * kLineBytes;
            if (at != 0) {
                CallAt(kLineCopy)(at, nullptr, source);
            }
        } else {
            const std::uint32_t end = data() + count * kLineBytes;
            if (end != 0) {
                CallAt(kLineCopy)(end, nullptr, end - kLineBytes);
            }
            for (auto k = static_cast<std::int32_t>(length - 2); k >= index; --k) {
                const std::uint32_t at = data() + static_cast<std::uint32_t>(k) * kLineBytes;
                CallAt(kLineAssign)(at + kLineBytes, nullptr, at);
            }
            CallAt(kLineAssign)(data() + static_cast<std::uint32_t>(index) * kLineBytes, nullptr, source);
        }
        ++length;
        ++Field<std::uint32_t>(lines, off::kVectorFilled);
    }
    S3RE_CALL(kLineDestroy, CLine_Destroy)(source, nullptr);
    for (std::uint32_t column = 0; column < ColumnCount(reinterpret_cast<std::uintptr_t>(self)); ++column) {
        self->CreateCell(newLine, column);
    }
    self->LayoutLines();
    return self->LayoutCells();
}

using LayoutFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx);
using AddLineFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t height, std::uint32_t flag);

S3RE_HOOK(0x004252c0, CListView_LayoutLines, decltype(&CListView_LayoutLines), Original_CListView_LayoutLines, CListView_LayoutLines);
S3RE_HOOK(0x004240f0, CListView_AddLine, decltype(&CListView_AddLine), Original_CListView_AddLine, CListView_AddLine);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the list view at kThis, its element
// behind the vbptr +4, the line vector (fake vtable, data in the buffer),
// line groups with a vbptr; every callee a recording stub (the CLine
// constructor writes its fields, so the temporary's bytes are defined).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kLineData = 0x0400;  // 8 lines of 0x14 bytes (and room after)
constexpr std::size_t kGroup = 0x0600;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    if (call.callee == kLineBareResize || call.callee == kLineOrderedResize) {
        return hash % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kLineIndexCheck) {
        return hash % 8;
    }
    return hash ^ (hash >> 9);
}

std::uint32_t __fastcall LineConstructStub(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t flag) {
    const std::uint32_t values[3] = {a, b, flag};
    auto* line = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(self));
    std::memset(line, 0, kLineBytes);
    std::memcpy(line, &a, 4);
    std::memcpy(line + 4, &b, 4);
    line[off::kLineHidden] = static_cast<std::uint8_t>(flag);
    kit::Record(kLineConstruct, self, values, 3);
    return self;
}

std::uint32_t Small(test::Rng& r, std::int32_t low, std::int32_t high) {
    return static_cast<std::uint32_t>(r.Chance(1, 10) ? static_cast<std::int32_t>(r.Next32()) : r.Range(low, high));
}

void ListView(test::Rng& r, std::uint8_t* b) {
    const std::size_t lines = kThis + off::kLines;
    kit::FakeObject(b, lines);
    kit::Link(b, lines + off::kVectorData, kLineData);
    const std::uint32_t length = r.Chance(1, 3) ? 0 : r.Below(8);
    kit::Put(b, lines + off::kVectorCapacity, r.Chance(1, 3) ? length : r.Below(9));
    kit::Put(b, lines + off::kVectorLength, length);
    kit::Put(b, lines + kVectorStep, r.Chance(1, 3) ? 0 : r.Chance(1, 4) ? 0xffffffffu : r.Below(4));  // -1: the capacity wraps
    for (int k = 0; k < 8; ++k) {
        const std::size_t line = kLineData + kLineBytes * k;
        kit::Put(b, line + off::kLineHeight, Small(r, 1, 40));
        b[line + off::kLineHidden] = static_cast<std::uint8_t>(r.Chance(1, 4) ? 1 + r.Below(2) : 0);
        kit::Link(b, line + off::kLineGroup, kGroup);  // never null (CLine's constructor throws then)
    }
    kit::VbPtr(b, kGroup + 4, 0x40, 1);
    const std::size_t element = kit::VbPtr(b, kThis + off::kElementVbPtr, 0x600, 0);
    for (int k = 0; k < 4; ++k) {
        kit::Put(b, element + 8 + 4 * k, static_cast<std::uint32_t>(k % 2 == 0 ? r.Range(-20, 100)
                                                                              : r.Range(-20, 300)));
    }
    kit::Put(b, kThis + off::kTopLine, Small(r, 0, 6));
    kit::Put(b, kThis + off::kHeaderHeight, Small(r, 0, 30));
    b[kThis + off::kHeadersShown] = static_cast<std::uint8_t>(r.Below(3));
    kit::Put(b, kThis + off::kDefaultLineHeight, static_cast<std::uint32_t>(r.Chance(1, 2) ? r.Range(1, 30)
                                                                                       : r.Range(-30, -1)));
    kit::Put(b, kThis + off::kColumnCount, r.Below(4));
}

struct Members {
    LayoutFn layout = &CListView_LayoutLines;
    AddLineFn add = &CListView_AddLine;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kLineIndexCheck, 1>()
        .This<kLineBareResize, 1>()
        .This<kLineOrderedResize, 1>()
        .This<kElementSetRect, 1>()
        .This<kGroupShowChild, 2>()
        .This<kUpdateScrollBar, 0>()
        .This<kLineCopy, 1>()
        .This<kLineAssign, 1>()
        .This<kLineDestroy, 0>()
        .This<kCreateCell, 2>()
        .This<kLayoutCells, 0>();
    test::ScopedJump construct(kLineConstruct, reinterpret_cast<const void*>(&LineConstructStub));
    kit::Compare(
        ctx, "LayoutLines", cases, ListView,
        [&](std::uintptr_t base, test::Rng&) { return Original_CListView_LayoutLines(reinterpret_cast<ui::CListView*>(base + kThis), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours.layout(reinterpret_cast<ui::CListView*>(base + kThis), nullptr); }, 0xffffffffu, &Effect);
    {
        kit::Stubs layout;
        layout.This<kLayoutLines, 0>();
        kit::Compare(
            ctx, "AddLine", cases, ListView,
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t height = r.Chance(1, 3) ? kDefaultHeight : r.Next32();
                return Original_CListView_AddLine(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, height, r.Next32());
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t height = r.Chance(1, 3) ? kDefaultHeight : r.Next32();
                return ours.add(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, height, r.Next32());
            },
            0xffffffffu, &Effect);
    }
}

std::uint32_t __fastcall WrongLayout(ui::CListView* self, void* edx) {
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kTopLine) += 1;  // starts one line later
    const std::uint32_t result = CListView_LayoutLines(self, edx);
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kTopLine) -= 1;
    return result;
}
std::uint32_t __fastcall WrongAdd(ui::CListView* self, void* edx, std::uint32_t height, std::uint32_t flag) {
    return CListView_AddLine(self, edx, height, flag & 0xff);  // the flag as a byte
}

}  // namespace

S3RE_TEST(UiListViewLines_MatchOriginal) {
    CompareAll(ctx, Members{}, 600);
}

S3RE_TEST(UiListViewLines_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.layout = &WrongLayout;
        } else {
            wrong.add = &WrongAdd;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong member %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
