// Selection and cell lookup of the list controls (Dirk\dialog.cpp,
// wip/dialog-r8). All thiscall; layouts in re/ui_classes.md.
//
// CListView::GetCellEdit / GetCellStaticText / GetCellImageButton /
//   GetCellStaticFrame / GetCellUpDown (0x00424eb0 / 0x00424f10 /
//   0x00424f70 / 0x00424fd0 / 0x00425030): (line, col) ret 8: the cell
//   lookup of CListView::GetCell 0x424e60 inlined (key line << 16 + col at
//   +0x178, base_find 0x60bab0, else base_insert 0x60bbe0; both failing
//   reads address 0), then dynamic_cast from CScreenElement to the class
//   (__RTDynamicCast 0x61f9f0(cell, 0, CScreenElement, class, 0), the
//   CRT's). EAX = the cast's.
// CListView::SelectLine (0x00425090): (line, bool scrollIntoView) ret 8:
//   CListView::SetSelection 0x426f60(line); if asked and the selection
//   (+0x194) is not -1 and not within [top (+0x190), top + visible lines
//   (+0x188)) (signed; the sum wraps): ScrollTo 0x425110(max(0, selection -
//   min(visible, 2))) (the sign of the wrapped difference decides). Then
//   Invalidate through the vbptr +4. EAX = Invalidate's.
// CListBox::SetSelection (0x0041f3b0): (index, bool ensureVisible) ret 8:
//   +0x418 = index, then the same as SelectLine with top +0x410, visible
//   +0x414 and the scroll call 0x420d60 (the folded CTextView::ScrollTo:
//   the list box's scroll bar is at +0xc0 too).
// CListBox::SelectString (0x0041f4f0): (const string&, bool) ret 8: with
//   items (+0x434, the vector +0x420's entry count): the vector's find
//   (slot 3: (string, 1, &index)); found: SetSelection 0x41f3b0(index,
//   bool), otherwise (or without items) SetSelection(-1, bool). EAX = its.

#include "watcom/vector_base.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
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
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListView_ScrollTo(ui::CListView* self, void*, std::uint32_t line);
// ui/ui_list_selection.cpp
void __fastcall CListBox_SetSelection(ui::CListBox* self, void*, std::uint32_t index,
                                               std::uint32_t ensureVisible);
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetSelection(ui::CListView* self, void*, std::uint32_t line);

// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListBox_ScrollTo(ui::CListBox* self, void*, std::uint32_t line);

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::uintptr_t kListViewSetSelection = 0x00426f60;  // CListView::SetSelection
constexpr std::uintptr_t kListViewScrollTo = 0x00425110;  // CListView::ScrollTo (ours)
constexpr std::uintptr_t kListBoxScrollTo = 0x00420d60;   // CTextView::ScrollTo (ours), folded with the list box's
constexpr std::uintptr_t kListBoxSetSelection = 0x0041f3b0;  // CListBox::SetSelection (ours)

constexpr std::uint32_t kVectorFind = 0x0c;  // WCValOrderedVector slot 3: find(value, occurrence, &index)
constexpr std::int32_t kScrollMargin = 2;    // lines kept visible above a selection scrolled to
constexpr std::int32_t kNoSelection = -1;

// The scroll-into-view rule of the list box and list view selections.
template <typename Scroll>
void EnsureVisible(std::int32_t selection, const std::int32_t& firstLine, const std::int32_t& visibleLines,
                   Scroll scroll) {
    if (selection == kNoSelection) {
        return;
    }
    const std::int32_t top = firstLine;
    const std::int32_t visible = visibleLines;
    const auto end = static_cast<std::int32_t>(static_cast<std::uint32_t>(top) + static_cast<std::uint32_t>(visible));
    if (selection >= top && selection < end) {
        return;
    }
    const std::int32_t margin = visible > kScrollMargin ? kScrollMargin : visible;
    // The original tests the sign of the wrapped difference.
    const auto target = static_cast<std::int32_t>(static_cast<std::uint32_t>(selection) - static_cast<std::uint32_t>(margin));
    scroll(target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

}  // namespace

using CellFn = std::uint32_t(__fastcall*)(ui::CListView* self, void* edx, std::uint32_t line, std::uint32_t column);
using SelectFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t index, std::uint32_t flag);

// Purpose: The edit field in a list view cell (null if the cell is another control).
ui::CEditControl* __fastcall CListView_GetCellEdit(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CEditControl>(self, CellKey(line, column), type_descriptor::kCEditControl);
}

// Purpose: The text in a list view cell (null if the cell is another control).
ui::CStaticText* __fastcall CListView_GetCellStaticText(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CStaticText>(self, CellKey(line, column), type_descriptor::kCStaticText);
}

// Purpose: The image button in a list view cell (null if the cell is another control).
ui::CImageButton* __fastcall CListView_GetCellImageButton(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CImageButton>(self, CellKey(line, column), type_descriptor::kCImageButton);
}

// Purpose: The sprite frame in a list view cell (null if the cell is another control).
ui::CStaticFrame* __fastcall CListView_GetCellStaticFrame(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CStaticFrame>(self, CellKey(line, column), type_descriptor::kCStaticFrame);
}

// Purpose: The up-down number field in a list view cell (null if the cell is another control).
CUpDown* __fastcall CListView_GetCellUpDown(ui::CListView* self, void*, std::uint32_t line, std::uint32_t column) {
    return CellAs<CUpDown>(self, CellKey(line, column), type_descriptor::kCUpDown);
}

// Purpose: Selects a line of a list view and optionally scrolls it into view.
void __fastcall CListView_SelectLine(ui::CListView* self, void*, std::uint32_t line, std::uint32_t scroll) {
    self->SetSelection(line);
    if (static_cast<std::uint8_t>(scroll) != 0) {
        EnsureVisible(self->selection, self->top_line, self->visible_lines,
                      [&](std::uint32_t top) { self->ScrollTo(top); });
    }
    self->Element()->Invalidate();
}

// Purpose: Selects an item of a list box (-1: none) and optionally scrolls it into view.
void __fastcall CListBox_SetSelection(ui::CListBox* self, void*, std::uint32_t index,
                                               std::uint32_t ensureVisible) {
    self->selection = index;
    if (static_cast<std::uint8_t>(ensureVisible) != 0) {
        EnsureVisible(self->selection, self->first_visible, self->visible,
                      [&](std::uint32_t top) { S3RE_CALL(kListBoxScrollTo, CListBox_ScrollTo)(self, nullptr, top); });
    }
    self->Element()->Invalidate();
}

// Purpose: Selects the list box item with the given text (none if it isn't there).
void __fastcall CListBox_SelectString(ui::CListBox* self, void*, const msvc6::String* text,
                                               std::uint32_t ensureVisible) {
    std::uint32_t index = 0;
    std::uint32_t found = 0;
    if (self->items.length != 0) {
        found = watcom::StringVectorOf(&self->items)->Find(text, 1, &index);
    }
    const std::uint32_t selection = found != 0 ? index : static_cast<std::uint32_t>(kNoSelection);
    self->SetSelection(selection, ensureVisible);
}

S3RE_HOOK(0x00424eb0, CListView_GetCellEdit, decltype(&CListView_GetCellEdit), Original_CListView_GetCellEdit, CListView_GetCellEdit);
S3RE_HOOK(0x00424f10, CListView_GetCellStaticText, decltype(&CListView_GetCellStaticText), Original_CListView_GetCellStaticText,
          CListView_GetCellStaticText);
S3RE_HOOK(0x00424f70, CListView_GetCellImageButton, decltype(&CListView_GetCellImageButton), Original_CListView_GetCellImageButton,
          CListView_GetCellImageButton);
S3RE_HOOK(0x00424fd0, CListView_GetCellStaticFrame, decltype(&CListView_GetCellStaticFrame), Original_CListView_GetCellStaticFrame,
          CListView_GetCellStaticFrame);
S3RE_HOOK(0x00425030, CListView_GetCellUpDown, decltype(&CListView_GetCellUpDown), Original_CListView_GetCellUpDown, CListView_GetCellUpDown);
S3RE_HOOK(0x00425090, CListView_SelectLine,decltype(&CListView_SelectLine), Original_CListView_SelectLine, CListView_SelectLine);
S3RE_HOOK(0x0041f3b0, CListBox_SetSelection,decltype(&CListBox_SetSelection), Original_CListBox_SetSelection, CListBox_SetSelection);
S3RE_HOOK(0x0041f4f0, CListBox_SelectString,decltype(&CListBox_SelectString), Original_CListBox_SelectString, CListBox_SelectString);

}  // namespace s3re::game
