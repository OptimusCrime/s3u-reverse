// CListView cell setters by column and the scroll bar layout (Dirk\dialog.cpp,
// wip/dialog-r8). All thiscall on the list view (its start; vbptr +4 to the
// CScreenElement part). Layouts in re/ui_classes.md.
//
// The column vector (+0xc8, WCValOrderedVector<CColumn>, entries of 0x20
// bytes, type at +4) is indexed with the Watcom operator[] check inlined
// (ColumnIndex below; the library's error hooks are the empty function
// 0x59f200, so they are not called here): in range (0 <= i <= length - 1,
// signed) i; out of range on a non-empty vector 0 or length - 1; on an
// empty one: with capacity 0 resize(1) (WCBareVectorBase<CColumn>::resize
// 0x429a80; on failure index 0 at once), else / then length clamped to 1,
// the vector's slot 1 with 0, length = 1, index 0.
//
// CListView::SetCellUpDown (0x00424c70): (line, col, min, max, value) ret
//   0x14: if the column's type is 6: the cell (CListView::GetCell's lookup
//   inlined: key line << 16 + col at +0x178, base_find 0x60bab0 / base_insert
//   0x60bbe0, both failing reads address 0) dynamic_cast to CUpDown, then
//   CUpDown::SetRange 0x422bf0(min, max) and SetValue 0x422b90(value) on
//   it (no null check). EAX is not used by any caller (left out).
// CListView::SetCellProgress (0x00424d70): (line, col, maximum, value) ret
//   0x10: the same for type 7 and CProgressBar::SetProgress 0x423160(maximum,
//   value). EAX not used.
// CListView::SetColumnTooltip (0x00423fe0): (col, textId) ret 8: the
//   column's tooltip id (CColumn::SetTooltipTextId 0x4276a0), then for every
//   line (count +0xf8 re-read each time) the cell (key (line << 16) + col)
//   dynamic_cast to CControl gets CControl::SetTooltipTextId 0x418330(id).
//   EAX not used.
// CListView::UpdateScrollBar (0x00425b50): CVScrollBar::SetRange 0x41e380
//   (top line +0x190, line count +0xf8, fully visible +0x18c) on the scroll
//   bar (+0x198); y = the element's top, plus the header height (+0x180)
//   with headers shown (+0x4f2). All lines fit (count <= fully visible,
//   unsigned) and top <= 0 (signed): client rect (+0x4e0) = {left + 4, y + 4,
//   right - 4, bottom - 4}, scroll bar hidden (+0x4f0 = 0). Otherwise the
//   client's right is right - 16, the bar placed at {right - 12, y, right,
//   bottom} (CScreenElement::SetRect 0x4156e0 on its element, vbptr +0x19c)
//   and shown (+0x4f0 = 1). Then CScreenGroup::ShowChild 0x417090 on the
//   rows group (+0x38) with (shown, the bar's element). The element's rect
//   is read and the client rect written in the original's order. EAX =
//   ShowChild's.
// CListView::LayoutColumns (0x00425150): x = the client's left (+0x4e0);
//   unless x > the client's right (+0x4e8, signed, re-read): for each column
//   (count +0xdc, unsigned) its header placed (CColumn::SetPosition 0x427650
//   (x, the element's top, header height +0x180)) and x += its width (+8),
//   until x passes the right edge. Both accesses of a column go through the
//   operator[] check (width first). EAX not used.
// CListView::SetCellTextColor (0x00424780; wip/dialog-r9): (line, col,
//   colour) ret 0xc: unless the column's type (looked up twice, each with
//   the operator[] check) is 4 or 2: the cell (key (line << 16) + col)
//   dynamic_cast to CStaticText gets CStaticText::SetColor 0x41ca30(colour)
//   (no null check). EAX not used by its 8 callers.

#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "watcom/vector_base.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*, std::uint32_t key);
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*, std::uint32_t key);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
// ui/ui_control_members.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_group_members.cpp
// ui/ui_list_items.cpp
std::uint32_t __fastcall CProgressBar_SetProgress(s3re::game::ui::CProgressBar* self, void*, std::uint32_t maximum,
                                                  std::uint32_t value);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCBareVectorBase_CColumn_resize(watcom::VectorBase* self, void*, std::uint32_t n);

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::uintptr_t kUpDownSetRange = 0x00422bf0;     // CUpDown::SetRange (ours)
constexpr std::uintptr_t kUpDownSetValue = 0x00422b90;     // CUpDown::SetValue (ours)
constexpr std::uintptr_t kProgressSetProgress = 0x00423160;  // CProgressBar::SetProgress
constexpr std::uintptr_t kColumnSetTooltip = 0x004276a0;   // CListView::CColumn::SetTooltipTextId (ours)
constexpr std::uintptr_t kControlSetTooltip = 0x00418330;  // CControl::SetTooltipTextId (ours)
constexpr std::uintptr_t kScrollSetRange = 0x0041e380;     // CVScrollBar::SetRange (ours)
constexpr std::uintptr_t kElementSetRect = 0x004156e0;     // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kGroupShowChild = 0x00417090;     // CScreenGroup::ShowChild (ours)
constexpr std::uintptr_t kColumnSetPosition = 0x00427650;  // CListView::CColumn::SetPosition (ours)
constexpr std::uintptr_t kStaticTextSetColor = 0x0041ca30;  // CStaticText::SetColor (ours)

constexpr LONG kClientInset = 4;
constexpr LONG kScrollBarWidth = 12;
constexpr LONG kClientRightWithBar = 16;  // the client's right edge, inset from the right with a scroll bar

}  // namespace

using SetUpDownFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                                      std::uint32_t minimum, std::uint32_t maximum, std::uint32_t value);
using SetProgressFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                                        std::uint32_t maximum, std::uint32_t value);
using SetTooltipFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t column, std::uint32_t textId);
using UpdateFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx);

// Purpose: Sets the range and value of the up-down field in a list view cell.
void __fastcall CListView_SetCellUpDown(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                        std::uint32_t minimum, std::uint32_t maximum, std::uint32_t value) {
    if (ColumnBare(self, column).type != kUpDownColumn) {
        return;
    }
    auto* const spinner = CellAs<CUpDown>(self, CellKey(line, column), type_descriptor::kCUpDown);
    spinner->SetRange(static_cast<std::int32_t>(minimum), static_cast<std::int32_t>(maximum));
    spinner->SetValue(static_cast<std::int32_t>(value));
}

// Purpose: Sets the progress shown in a list view cell (e.g. a player's loading progress).
void __fastcall CListView_SetCellProgress(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                          std::uint32_t maximum, std::uint32_t value) {
    if (ColumnBare(self, column).type != kProgressColumn) {
        return;
    }
    CellAs<ui::CProgressBar>(self, CellKey(line, column), type_descriptor::kCProgressBar)->SetProgress(maximum, value);
}

// Purpose: Gives a list view column (its header and every cell) a tooltip text.
void __fastcall CListView_SetColumnTooltip(ui::CListView* self, void*, std::uint32_t column, std::uint32_t textId) {
    ColumnBare(self, column).SetTooltipTextId(textId);
    std::uint32_t key = column;
    for (std::uint32_t line = 0; line < self->lines.length; ++line, key += 0x10000) {
        CellAs<ui::CControl>(self, key, type_descriptor::kCControl)->SetTooltipTextId(textId);
    }
}

// Purpose: Shows the list view's scroll bar only when not all lines fit,
// and sizes the client area to match.
std::uint32_t __fastcall CListView_UpdateScrollBar(ui::CListView* self, void*) {
    const LONG elementTop = self->Element()->rect.top;
    self->scroll_bar.SetRange(self->top_line, static_cast<std::int32_t>(self->lines.length), self->fully_visible_lines);
    LONG y = elementTop;
    if (self->headers_shown != 0) {
        y += static_cast<LONG>(self->header_height);
    }
    // The element's rect, read afresh each time (as the original).
    auto rect = [&]() -> const RECT& { return self->Element()->rect; };
    RECT& client = self->client;
    const bool allFit =
        self->lines.length <= static_cast<std::uint32_t>(self->fully_visible_lines) && self->top_line <= 0;
    const LONG left = rect().left;
    client.top = y + kClientInset;
    client.left = left + kClientInset;
    if (allFit) {
        client.right = rect().right - kClientInset;
        const LONG bottom = rect().bottom;
        self->scroll_bar_shown = 0;
        client.bottom = bottom - kClientInset;
    } else {
        client.right = rect().right - kClientRightWithBar;
        client.bottom = rect().bottom - kClientInset;
        const LONG right = rect().right;
        const LONG bottom = rect().bottom;
        const RECT bar{right - kScrollBarWidth, y, right, bottom};
        self->scroll_bar.Element()->SetRect(&bar);
        self->scroll_bar_shown = 1;
    }
    return self->ShowChild(self->scroll_bar_shown, self->scroll_bar.Element());
}

// Purpose: Places the column headers of a list view left to right.
void __fastcall CListView_LayoutColumns(ui::CListView* self, void*) {
    const RECT& client = self->client;
    LONG x = client.left;
    if (x > client.right) {
        return;
    }
    for (std::uint32_t i = 0; i < self->columns.length; ++i) {
        const LONG start = x;
        x += ColumnBare(self, i).width;
        ListColumn& column = ColumnBare(self, i);
        const auto height = static_cast<std::uint32_t>(self->header_height);
        const LONG top = self->Element()->rect.top;
        column.SetPosition(static_cast<std::uint32_t>(start), static_cast<std::uint32_t>(top), height);
        if (x > client.right) {
            break;
        }
    }
}

// Purpose: Sets the text colour of a list view cell (not for the column
// types 2 and 4).
void __fastcall CListView_SetCellTextColor(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column,
                                           std::uint32_t colour) {
    if (ColumnBare(self, column).type == kTextImageButtonColumn) {
        return;
    }
    if (ColumnBare(self, column).type == kEditColumn) {
        return;
    }
    CellAs<ui::CStaticText>(self, CellKey(line, column), type_descriptor::kCStaticText)->SetColor(colour);
}

using SetColourFn = void(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                                      std::uint32_t colour);
S3RE_HOOK(0x00424780, CListView_SetCellTextColor, decltype(&CListView_SetCellTextColor), Original_CListView_SetCellTextColor,
          CListView_SetCellTextColor);

using LayoutFn = void(__fastcall*)(ui::CListView* self, void* edx);
S3RE_HOOK(0x00425150, CListView_LayoutColumns, decltype(&CListView_LayoutColumns), Original_CListView_LayoutColumns, CListView_LayoutColumns);
S3RE_HOOK(0x00424c70, CListView_SetCellUpDown, decltype(&CListView_SetCellUpDown), Original_CListView_SetCellUpDown, CListView_SetCellUpDown);
S3RE_HOOK(0x00424d70, CListView_SetCellProgress, decltype(&CListView_SetCellProgress), Original_CListView_SetCellProgress,
          CListView_SetCellProgress);
S3RE_HOOK(0x00423fe0, CListView_SetColumnTooltip, decltype(&CListView_SetColumnTooltip), Original_CListView_SetColumnTooltip,
          CListView_SetColumnTooltip);
S3RE_HOOK(0x00425b50, CListView_UpdateScrollBar, decltype(&CListView_UpdateScrollBar), Original_CListView_UpdateScrollBar,
          CListView_UpdateScrollBar);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h)
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::int32_t kScrollBarVbPtr = 0x19c;
constexpr std::size_t kLinks = 0x2c00;
constexpr std::size_t kColumnData = 0x2000;  // 8 columns of 0x20 bytes

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= call.self;
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    if (call.callee == kSkipFind) {
        return hash % 3 == 0 ? 0 : base + kLinks + 4 * (hash % 8);
    }
    if (call.callee == kSkipInsert) {
        return base + kLinks + 0x40;
    }
    if (call.callee == kColumnBareResize) {
        return hash % 3 == 0 ? 0 : 1;
    }
    return hash ^ (hash >> 9);
}

// The column vector: fake vtable, data in the buffer, small lengths and
// capacities (often 0), column types 5..8.
void Columns(test::Rng& r, std::uint8_t* b) {
    const std::size_t v = kThis + off::kColumns;
    kit::FakeObject(b, v);
    kit::Link(b, v + 8, kColumnData);
    kit::Put(b, v + 0x0c, r.Chance(1, 2) ? 0 : r.Below(8));
    kit::Put(b, v + 0x14, r.Chance(1, 3) ? 0 : r.Below(8));
    for (int k = 0; k < 8; ++k) {
        kit::Put(b, kColumnData + kColumnBytes * k + off::kColumnType, 5 + r.Below(4));
    }
    kit::Put(b, kThis + off::kLineCount, r.Below(5));
}

std::uint32_t Index(test::Rng& r) {
    return static_cast<std::uint32_t>(r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32()) : r.Range(-2, 9));
}

// UpdateScrollBar: the element (vbptr +4) and the bar's element (vbptr
// +0x19c) inside the buffer; small rect, counts and top lines.
void ScrollBarObject(test::Rng& r, std::uint8_t* b) {
    const std::size_t element = kit::VbPtr(b, kThis + 4, 0x600, 0);
    kit::VbPtr(b, kThis + kScrollBarVbPtr, 0x500, 1);
    for (int k = 0; k < 4; ++k) {
        kit::Put(b, element + 8 + 4 * k, static_cast<std::uint32_t>(r.Range(-20, 300)));
    }
    kit::Put(b, kThis + off::kLineCount, r.Chance(1, 8) ? r.Next32() : r.Below(12));
    kit::Put(b, kThis + off::kFullyVisible, r.Chance(1, 8) ? r.Next32() : r.Below(12));
    kit::Put(b, kThis + off::kTopLine, static_cast<std::uint32_t>(r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32())
                                                                                   : r.Range(-2, 3)));
    b[kThis + off::kHeadersShown] = static_cast<std::uint8_t>(r.Below(3));
}

struct Members {
    SetUpDownFn upDown = &CListView_SetCellUpDown;
    SetProgressFn progress = &CListView_SetCellProgress;
    SetTooltipFn tooltip = &CListView_SetColumnTooltip;
    UpdateFn update = &CListView_UpdateScrollBar;
    LayoutFn layout = &CListView_LayoutColumns;
    SetColourFn colour = &CListView_SetCellTextColor;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kSkipFind, 1>()
        .This<kSkipInsert, 1>()
        .Cdecl<kDynamicCast, 5>()
        .This<kColumnBareResize, 1>()
        .This<kUpDownSetRange, 2>()
        .This<kUpDownSetValue, 1>()
        .This<kProgressSetProgress, 2>()
        .This<kColumnSetTooltip, 1>()
        .This<kControlSetTooltip, 1>()
        .This<kScrollSetRange, 3>()
        .This<kElementSetRect, 1>()
        .This<kGroupShowChild, 2>()
        .This<kColumnSetPosition, 3>()
        .This<kStaticTextSetColor, 1>();
    const SetUpDownFn originalUpDown = Original_CListView_SetCellUpDown;
    kit::Compare(
        ctx, "SetCellUpDown", cases, Columns,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r), a = r.Next32(), c = r.Next32();
            originalUpDown(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, a, c, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r), a = r.Next32(), c = r.Next32();
            ours.upDown(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, a, c, r.Next32());
            return 0u;
        },
        0, &Effect);
    // SetCellTextColor: column types 1..5 (sometimes 2 or 4).
    kit::Compare(
        ctx, "SetCellTextColor", cases,
        [](test::Rng& r, std::uint8_t* b) {
            Columns(r, b);
            for (int k = 0; k < 8; ++k) {
                kit::Put(b, kColumnData + kColumnBytes * k + off::kColumnType, 1 + r.Below(5));
            }
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r);
            Original_CListView_SetCellTextColor(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r);
            ours.colour(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, r.Next32());
            return 0u;
        },
        0, &Effect);
    const SetProgressFn originalProgress = Original_CListView_SetCellProgress;
    kit::Compare(
        ctx, "SetCellProgress", cases, Columns,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r), a = r.Next32();
            originalProgress(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, a, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t line = r.Below(4), column = Index(r), a = r.Next32();
            ours.progress(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, line, column, a, r.Next32());
            return 0u;
        },
        0, &Effect);
    const SetTooltipFn originalTooltip = Original_CListView_SetColumnTooltip;
    kit::Compare(
        ctx, "SetColumnTooltip", cases, Columns,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t column = Index(r);
            originalTooltip(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, column, r.Next32());
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t column = Index(r);
            ours.tooltip(reinterpret_cast<ui::CListView*>(base + kThis), nullptr, column, r.Next32());
            return 0u;
        },
        0, &Effect);
    kit::Compare(
        ctx, "UpdateScrollBar", cases, ScrollBarObject,
        [&](std::uintptr_t base, test::Rng&) { return Original_CListView_UpdateScrollBar(reinterpret_cast<ui::CListView*>(base + kThis), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours.update(reinterpret_cast<ui::CListView*>(base + kThis), nullptr); }, 0xffffffffu, &Effect);
    // LayoutColumns: the column vector as above, widths small (sometimes
    // negative), the client's left and right small, the element behind its vbptr.
    kit::Compare(
        ctx, "LayoutColumns", cases,
        [](test::Rng& r, std::uint8_t* b) {
            Columns(r, b);
            kit::VbPtr(b, kThis + 4, 0x600, 0);
            for (int k = 0; k < 8; ++k) {
                kit::Put(b, kColumnData + kColumnBytes * k + off::kColumnWidth, static_cast<std::uint32_t>(r.Range(-5, 60)));
            }
            kit::Put(b, kThis + off::kClientRect, static_cast<std::uint32_t>(r.Range(-10, 50)));
            kit::Put(b, kThis + off::kClientRect + 8, static_cast<std::uint32_t>(r.Range(-10, 200)));
        },
        [&](std::uintptr_t base, test::Rng&) {
            Original_CListView_LayoutColumns(reinterpret_cast<ui::CListView*>(base + kThis), nullptr);
            return 0u;
        },
        [&](std::uintptr_t base, test::Rng&) {
            ours.layout(reinterpret_cast<ui::CListView*>(base + kThis), nullptr);
            return 0u;
        },
        0, &Effect);
}

void __fastcall WrongUpDown(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                            std::uint32_t minimum, std::uint32_t maximum, std::uint32_t value) {
    CListView_SetCellUpDown(self, edx, line, column, maximum, minimum, value);  // range swapped
}
void __fastcall WrongTooltip(ui::CListView* self, void* edx, std::uint32_t column, std::uint32_t textId) {
    // Without the column's own tooltip.
    std::uint32_t key = column;
    for (std::uint32_t line = 0; line < self->lines.length; ++line, key += 0x10000) {
        CellAs<ui::CControl>(self, key, type_descriptor::kCControl)->SetTooltipTextId(textId);
    }
    (void)edx;
}
void __fastcall WrongLayout(ui::CListView* self, void* edx) {
    self->client.right += 1;  // one more pixel of room
    CListView_LayoutColumns(self, edx);
    self->client.right -= 1;
}
void __fastcall WrongColour(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column,
                            std::uint32_t colour) {
    CListView_SetCellTextColor(self, edx, column, line, colour);  // line and column swapped
}
std::uint32_t __fastcall WrongUpdate(ui::CListView* self, void* edx) {
    const std::uint32_t result = CListView_UpdateScrollBar(self, edx);
    self->client.right -= 1;
    return result;
}

}  // namespace

S3RE_TEST(UiListViewCells_MatchOriginal) {
    CompareAll(ctx, Members{}, 600);
}

S3RE_TEST(UiListViewCells_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        if (k == 4) {
            wrong.colour = &WrongColour;
        } else if (k == 3) {
            wrong.layout = &WrongLayout;
        } else if (k == 0) {
            wrong.upDown = &WrongUpDown;
        } else if (k == 1) {
            wrong.tooltip = &WrongTooltip;
        } else {
            wrong.update = &WrongUpdate;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
