// List view cells by column, and the scroll bar's layout.

#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::int32_t kClientInset = 4;
constexpr std::int32_t kScrollBarWidth = 12;
constexpr std::int32_t kClientRightWithBar = 16;  // the client's right edge, inset from the right with a scroll bar

}  // namespace

// Sets the range and value of the up-down field in a list view cell.
void ui::CListView::SetCellUpDown(std::uint32_t line, std::uint32_t column, std::uint32_t minimum,
                                  std::uint32_t maximum, std::uint32_t value) {
    if (ColumnAt(this, column).type != kUpDownColumn) {
        return;
    }
    auto* const spinner = CellAs<CUpDown>(this, CellKey(line, column));
    spinner->SetRange(static_cast<std::int32_t>(minimum), static_cast<std::int32_t>(maximum));
    spinner->SetValue(static_cast<std::int32_t>(value));
}

// Sets the progress shown in a list view cell (e.g. a player's loading progress).
void ui::CListView::SetCellProgress(std::uint32_t line, std::uint32_t column, std::uint32_t maximum,
                                    std::uint32_t value) {
    if (ColumnAt(this, column).type != kProgressColumn) {
        return;
    }
    CellAs<ui::CProgressBar>(this, CellKey(line, column))->SetProgress(maximum, value);
}

// Gives a list view column (its header and every cell) a tooltip text.
void ui::CListView::SetColumnTooltip(std::uint32_t column, std::uint32_t textId) {
    ColumnAt(this, column).SetTooltipTextId(textId);
    std::uint32_t key = column;
    for (std::uint32_t line = 0; line < lines.size(); ++line, key += 0x10000) {
        CellAs<ui::CControl>(this, key)->SetTooltipTextId(textId);
    }
}

// Shows the list view's scroll bar only when not all lines fit, and sizes the client area to match.
void ui::CListView::UpdateScrollBar() {
    scroll_bar.SetRange(top_line, static_cast<std::int32_t>(lines.size()), fully_visible_lines);
    const PixelRect& rect = Element()->rect;
    const std::int32_t top = rect.top + (headers_shown != 0 ? header_height : 0);
    const bool allFit = lines.size() <= static_cast<std::uint32_t>(fully_visible_lines) && top_line <= 0;
    client.left = rect.left + kClientInset;
    client.top = top + kClientInset;
    client.right = rect.right - (allFit ? kClientInset : kClientRightWithBar);
    client.bottom = rect.bottom - kClientInset;
    if (!allFit) {
        scroll_bar.Element()->SetRect({rect.right - kScrollBarWidth, top, rect.right, rect.bottom});
    }
    scroll_bar_shown = allFit ? 0 : 1;
    ShowChild(scroll_bar_shown, scroll_bar.Element());
}

// Places the column headers of a list view left to right.
void ui::CListView::LayoutColumns() {
    const PixelRect& client = this->client;
    std::int32_t x = client.left;
    if (x > client.right) {
        return;
    }
    for (std::uint32_t i = 0; i < columns.size(); ++i) {
        const std::int32_t start = x;
        x += ColumnAt(this, i).width;
        ListColumn& column = ColumnAt(this, i);
        const auto height = static_cast<std::uint32_t>(header_height);
        const std::int32_t top = Element()->rect.top;
        column.SetPosition(static_cast<std::uint32_t>(start), static_cast<std::uint32_t>(top), height);
        if (x > client.right) {
            break;
        }
    }
}

// Sets the text colour of a list view cell (not for the column types 2 and 4).
void ui::CListView::SetCellTextColor(std::uint32_t line, std::uint32_t column, std::uint32_t colour) {
    if (ColumnAt(this, column).type == kTextImageButtonColumn) {
        return;
    }
    if (ColumnAt(this, column).type == kEditColumn) {
        return;
    }
    CellAs<ui::CStaticText>(this, CellKey(line, column))->SetColor(colour);
}

S3RE_METHOD(0x00424780, ui::CListView::SetCellTextColor);

S3RE_METHOD(0x00425150, ui::CListView::LayoutColumns);
S3RE_METHOD(0x00424c70, ui::CListView::SetCellUpDown);
S3RE_METHOD(0x00424d70, ui::CListView::SetCellProgress);
S3RE_METHOD(0x00423fe0, ui::CListView::SetColumnTooltip);
S3RE_METHOD(0x00425b50, ui::CListView::UpdateScrollBar);

}  // namespace s3re::game
