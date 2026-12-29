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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_rtti.cpp
void* Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                       const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// ui/ui_dialog_setters.cpp
std::uint32_t CListView_ScrollTo(ui::CListView* self, std::uint32_t line);
// ui/ui_list_selection.cpp
// ui/ui_list_view_setters.cpp

// ui/ui_dialog_setters.cpp
std::uint32_t CListBox_ScrollTo(ui::CListBox* self, std::uint32_t line);

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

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

// Purpose: The edit field in a list view cell (null if the cell is another control).
ui::CEditControl* ui::CListView::GetCellEdit(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CEditControl>(this, CellKey(line, column), type_descriptor::kCEditControl);
}

// Purpose: The text in a list view cell (null if the cell is another control).
ui::CStaticText* ui::CListView::GetCellStaticText(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CStaticText>(this, CellKey(line, column), type_descriptor::kCStaticText);
}

// Purpose: The image button in a list view cell (null if the cell is another control).
ui::CImageButton* ui::CListView::GetCellImageButton(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CImageButton>(this, CellKey(line, column), type_descriptor::kCImageButton);
}

// Purpose: The sprite frame in a list view cell (null if the cell is another control).
ui::CStaticFrame* ui::CListView::GetCellStaticFrame(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CStaticFrame>(this, CellKey(line, column), type_descriptor::kCStaticFrame);
}

// Purpose: The up-down number field in a list view cell (null if the cell is another control).
CUpDown* ui::CListView::GetCellUpDown(std::uint32_t line, std::uint32_t column) {
    return CellAs<CUpDown>(this, CellKey(line, column), type_descriptor::kCUpDown);
}

// Purpose: Selects a line of a list view and optionally scrolls it into view.
void ui::CListView::SelectLine(std::uint32_t line, std::uint32_t scroll) {
    SetSelection(line);
    if (static_cast<std::uint8_t>(scroll) != 0) {
        EnsureVisible(selection, top_line, visible_lines,
                      [&](std::uint32_t top) { ScrollTo(top); });
    }
    Element()->Invalidate();
}

// Purpose: Selects an item of a list box (-1: none) and optionally scrolls it into view.
void ui::CListBox::SetSelection(std::uint32_t index,
                                               std::uint32_t ensureVisible) {
    selection = index;
    if (static_cast<std::uint8_t>(ensureVisible) != 0) {
        EnsureVisible(selection, first_visible, visible,
                      [&](std::uint32_t top) { CListBox_ScrollTo(this, top); });
    }
    Element()->Invalidate();
}

// Purpose: Selects the list box item with the given text (none if it isn't there).
void ui::CListBox::SelectString(const msvc6::String* text,
                                               std::uint32_t ensureVisible) {
    std::uint32_t index = 0;
    std::uint32_t found = 0;
    if (items.length != 0) {
        found = watcom::StringVectorOf(&items)->Find(text, 1, &index);
    }
    const std::uint32_t selection = found != 0 ? index : static_cast<std::uint32_t>(kNoSelection);
    SetSelection(selection, ensureVisible);
}

S3RE_METHOD(0x00424eb0, ui::CListView::GetCellEdit);
S3RE_METHOD(0x00424f10, ui::CListView::GetCellStaticText);
S3RE_METHOD(0x00424f70, ui::CListView::GetCellImageButton);
S3RE_METHOD(0x00424fd0, ui::CListView::GetCellStaticFrame);
S3RE_METHOD(0x00425030, ui::CListView::GetCellUpDown);
S3RE_METHOD(0x00425090, ui::CListView::SelectLine);
S3RE_METHOD(0x0041f3b0, ui::CListBox::SetSelection);
S3RE_METHOD(0x0041f4f0, ui::CListBox::SelectString);

}  // namespace s3re::game
