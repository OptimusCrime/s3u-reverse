// Selection and cell lookup of the list controls.

#include "game/ui/ui_dialog_setters.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::int32_t kScrollMargin = 2;  // lines kept visible above a selection scrolled to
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
    const auto target =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(selection) - static_cast<std::uint32_t>(margin));
    scroll(target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

}  // namespace

// The edit field in a list view cell (null if the cell is another control).
ui::CEditControl* ui::CListView::GetCellEdit(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CEditControl>(this, CellKey(line, column));
}

// The text in a list view cell (null if the cell is another control).
ui::CStaticText* ui::CListView::GetCellStaticText(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CStaticText>(this, CellKey(line, column));
}

// The image button in a list view cell (null if the cell is another control).
ui::CImageButton* ui::CListView::GetCellImageButton(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CImageButton>(this, CellKey(line, column));
}

// The sprite frame in a list view cell (null if the cell is another control).
ui::CStaticFrame* ui::CListView::GetCellStaticFrame(std::uint32_t line, std::uint32_t column) {
    return CellAs<ui::CStaticFrame>(this, CellKey(line, column));
}

// The up-down number field in a list view cell (null if the cell is another control).
CUpDown* ui::CListView::GetCellUpDown(std::uint32_t line, std::uint32_t column) {
    return CellAs<CUpDown>(this, CellKey(line, column));
}

// Selects a line of a list view and optionally scrolls it into view.
void ui::CListView::SelectLine(std::uint32_t line, std::uint32_t scroll) {
    SetSelection(line);
    if (static_cast<std::uint8_t>(scroll) != 0) {
        EnsureVisible(selection, top_line, visible_lines, [&](std::uint32_t top) { ScrollTo(top); });
    }
    Element()->Invalidate();
}

// Selects an item of a list box (-1: none) and optionally scrolls it into view.
void ui::CListBox::SetSelection(std::uint32_t index, std::uint32_t ensureVisible) {
    selection = index;
    if (static_cast<std::uint8_t>(ensureVisible) != 0) {
        EnsureVisible(selection, first_visible, visible, [&](std::uint32_t top) { CListBox_ScrollTo(this, top); });
    }
    Element()->Invalidate();
}

// Selects the list box item with the given text (none if it isn't there).
void ui::CListBox::SelectString(const std::string* text, std::uint32_t ensureVisible) {
    SetSelection(static_cast<std::uint32_t>(items.IndexOf(*text)), ensureVisible);  // (kNoSelection: -1)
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
