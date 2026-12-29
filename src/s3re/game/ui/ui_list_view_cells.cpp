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
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"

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
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
// ui/ui_control_members.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_group_members.cpp
// ui/ui_list_items.cpp
void __fastcall CProgressBar_SetProgress(s3re::game::ui::CProgressBar* self, void*, std::uint32_t maximum,
                                                  std::uint32_t value);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCBareVectorBase_CColumn_resize(ColumnVector* self, void*, std::uint32_t n);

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

constexpr std::int32_t kClientInset = 4;
constexpr std::int32_t kScrollBarWidth = 12;
constexpr std::int32_t kClientRightWithBar = 16;  // the client's right edge, inset from the right with a scroll bar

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
    const std::int32_t elementTop = self->Element()->rect.top;
    self->scroll_bar.SetRange(self->top_line, static_cast<std::int32_t>(self->lines.length), self->fully_visible_lines);
    std::int32_t y = elementTop;
    if (self->headers_shown != 0) {
        y += static_cast<std::int32_t>(self->header_height);
    }
    // The element's rect, read afresh each time (as the original).
    auto rect = [&]() -> const PixelRect& { return self->Element()->rect; };
    PixelRect& client = self->client;
    const bool allFit =
        self->lines.length <= static_cast<std::uint32_t>(self->fully_visible_lines) && self->top_line <= 0;
    const std::int32_t left = rect().left;
    client.top = y + kClientInset;
    client.left = left + kClientInset;
    if (allFit) {
        client.right = rect().right - kClientInset;
        const std::int32_t bottom = rect().bottom;
        self->scroll_bar_shown = 0;
        client.bottom = bottom - kClientInset;
    } else {
        client.right = rect().right - kClientRightWithBar;
        client.bottom = rect().bottom - kClientInset;
        const std::int32_t right = rect().right;
        const std::int32_t bottom = rect().bottom;
        const PixelRect bar{right - kScrollBarWidth, y, right, bottom};
        self->scroll_bar.Element()->SetRect(&bar);
        self->scroll_bar_shown = 1;
    }
    return self->ShowChild(self->scroll_bar_shown, self->scroll_bar.Element());
}

// Purpose: Places the column headers of a list view left to right.
void __fastcall CListView_LayoutColumns(ui::CListView* self, void*) {
    const PixelRect& client = self->client;
    std::int32_t x = client.left;
    if (x > client.right) {
        return;
    }
    for (std::uint32_t i = 0; i < self->columns.length; ++i) {
        const std::int32_t start = x;
        x += ColumnBare(self, i).width;
        ListColumn& column = ColumnBare(self, i);
        const auto height = static_cast<std::uint32_t>(self->header_height);
        const std::int32_t top = self->Element()->rect.top;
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

}  // namespace s3re::game
