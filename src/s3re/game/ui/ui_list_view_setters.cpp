// List view: cell contents, selection, clicks, cell layout, removal of columns and lines.

#include "game/ui/ui_constant_slots.h"
#include "game/ui/ui_static_text.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::uint32_t kKeyColumnMask = 0xffff;
constexpr std::uint32_t kNextLineKey = 0x10000;  // the key step from one line to the next

// The message of the element handlers (5 dwords by value): ui::Message,

void HighlightLine(ui::CListView* self, std::uint32_t column, std::uint32_t on) {
    CellAs<ui::CStaticText>(self, CellKey(static_cast<std::uint32_t>(self->selection), column))->SetHighlight(on);
}

// The cell (if any) and its dictionary entry.
void DeleteCell(ui::CListView* self, std::uint32_t key) { self->cells.Remove(static_cast<std::int32_t>(key)); }

// The first line under y (the line count if none).
std::uint32_t LineUnder(ui::CListView* self, std::int32_t y) {
    std::uint32_t line = 0;
    for (; line < self->lines.size(); ++line) {
        if (y < LineAt(self, line).y) {
            continue;
        }
        const ListLine& entry = LineAt(self, line);
        const auto height = LineAt(self, line).height;
        if (y < height + entry.y) {
            break;
        }
    }
    return line;
}

// Whether the hit column's type (bare, twice) is 0 or 1.
std::uint32_t IsStaticColumn(ui::CListView* self, std::uint32_t column) {
    if (ColumnAt(self, column).type == kStaticTextColumn) {
        return 1;
    }
    return ColumnAt(self, column).type == kStaticImageColumn ? 1 : 0;
}

}  // namespace

// Sets the text of a list view cell (a text button, an edit field or a text label, by the column's type).
void ui::CListView::SetCellText(std::uint32_t line, std::uint32_t column, const std::string* text) {
    const std::uint32_t key = CellKey(line, column);
    if (ColumnAt(this, column).type == kTextImageButtonColumn) {
        CellAs<ui::CTextButton>(this, key)->SetText(text);
        return;
    }
    if (ColumnAt(this, column).type == kEditColumn) {
        CellAs<ui::CEditControl>(this, key)->SetText(text);
        return;
    }
    auto* label = CellAs<ui::CStaticText>(this, key);
    std::string copy = *text;
    CStaticText_SetText(label, copy);
}

// Sets the image of a list view cell (an image or an image button).
void ui::CListView::SetCellImage(std::uint32_t line, std::uint32_t column, std::uint32_t image) {
    const std::uint32_t key = CellKey(line, column);
    if (ColumnAt(this, column).type == kStaticImageColumn) {
        CellAs<ui::CStaticImage>(this, key)->SetImage(image);
        return;
    }
    if (ColumnAt(this, column).type == kImageButtonColumn || ColumnAt(this, column).type == kTextImageButtonColumn) {
        CellAs<ui::CImageButton>(this, key)->SetGfxFile(image);
    }
}

// Sets the frame (probably its colours) of a frame cell of a list view.
void ui::CListView::SetCellFrame(std::uint32_t line, std::uint32_t column, std::uint32_t a, std::uint32_t b,
                                 std::uint32_t c) {
    const std::uint32_t key = CellKey(line, column);
    if (ColumnAt(this, column).type == kStaticFrameColumn) {
        CellAs<ui::CStaticFrame>(this, key)->SetFrame(a, b);
        return;
    }
    if (ColumnAt(this, column).type == kColorIndexedFrameColumn) {
        CellAs<ui::CStaticColorIndexedFrame>(this, key)->SetFrame(a, b, c);
    }
}

// Selects a list view line (highlights its text cells) and tells the selection listener.
void ui::CListView::SetSelection(std::uint32_t line) {
    if (static_cast<std::uint32_t>(selection) != kNoLine) {
        for (std::uint32_t column = 0; column < columns.size(); ++column) {
            if (ColumnAt(this, column).type == kStaticTextColumn) {
                HighlightLine(this, column, 0);
            }
        }
    }
    if (line != kNoLine && LineAt(this, line).hidden != 0) {
        line = kNoLine;
    }
    selection = static_cast<std::int32_t>(line);
    if (no_highlight == 0 && line != kNoLine) {
        for (std::uint32_t column = 0; column < columns.size(); ++column) {
            if (ColumnAt(this, column).type == kStaticTextColumn) {
                HighlightLine(this, column, 1);
            }
        }
    }
    ui::IndexCallback* const listener = selection_listener;
    if (listener != nullptr) {
        listener->Invoke(Element(), static_cast<std::uint32_t>(selection));
    }
}

// Called when a cell of a list view is clicked: tells the list view's and the column's click listeners which line and
// column it was.
void ui::CListView::OnCellClicked(ui::CScreenElement* cell) {
    std::uint32_t line = kNoLine;
    std::uint32_t column = kNoLine;
    for (const auto& [key, element] : cells) {
        if (element.get() == cell) {
            line = static_cast<std::uint32_t>(key >> 16);
            column = static_cast<std::uint32_t>(key) & kKeyColumnMask;
            break;
        }
    }
    ui::CellCallback* const listener = cell_listener;
    if (listener != nullptr) {
        listener->Invoke(Element(), line, column);
    }
    if (ColumnAt(this, column).click_listener != nullptr) {
        ColumnAt(this, column).click_listener->Invoke(Element(), line, column);
    }
}

// Places every cell of a list view at its column and line.
std::uint32_t ui::CListView::LayoutCells() {
    for (std::uint32_t line = 0; line < lines.size(); ++line) {
        PixelRect rect;
        rect.top = LineAt(this, line).y;
        const ListLine& entry = LineAt(this, line);
        rect.bottom = LineAt(this, line).height + entry.y;
        for (std::uint32_t column = 0; column < columns.size(); ++column) {
            rect.left = ColumnAt(this, column).x;
            rect.right = ColumnAt(this, column).width + ColumnAt(this, column).x;
            LookUpCell(this, CellKey(line, column))->SetRect(&rect);
        }
    }
    return lines.size();
}

// Handles a left click on a list view: selects the line under the mouse; true if a text or image cell was hit.
std::uint32_t ui::CListView::OnLButtonDown(ui::Message message) {
    const std::int32_t x = message.x;
    const std::int32_t y = message.y;
    CControl::OnLButtonDown(message);
    if (!PointInside(client, PixelPoint{x, y})) {
        return 0;
    }
    const std::uint32_t line = LineUnder(this, y);
    if (line >= lines.size()) {
        SetSelection(kNoLine);
        return 0;
    }
    std::uint32_t column = 0;
    for (; column < columns.size(); ++column) {
        if (x < ColumnAt(this, column).x) {
            continue;
        }
        const ListColumn& entry = ColumnAt(this, column);
        if (x < ColumnAt(this, column).width + entry.x) {
            break;
        }
    }
    SetSelection(line);
    if (column >= columns.size()) {
        return 0;
    }
    return IsStaticColumn(this, column);
}

// Probably handles a double click on a list view: tells the activate listener which line (or -1) it was; true if a text
// or image cell was hit.
std::uint32_t ui::CListView::OnMessage13(ui::Message message) {
    const std::int32_t x = message.x;
    const std::int32_t y = message.y;
    std::uint32_t result = 0;
    CScreenElement_OnLButtonDown(Element(), message);
    if (!PointInside(client, PixelPoint{x, y})) {
        return result;
    }
    const std::uint32_t line = LineUnder(this, y);
    if (line >= lines.size()) {
        ui::IndexCallback* const listener = activate_listener;
        if (listener != nullptr) {
            listener->Invoke(Element(), kNoLine);
        }
        return result;
    }
    std::uint32_t column = 0;
    for (; column < columns.size(); ++column) {
        if (x < ColumnAt(this, column).x) {
            continue;
        }
        if (x < ColumnAt(this, column).width + ColumnAt(this, column).x) {
            break;
        }
    }
    if (column < columns.size()) {
        result = IsStaticColumn(this, column);
    }
    ui::IndexCallback* const listener = activate_listener;
    if (listener != nullptr) {
        listener->Invoke(Element(), line);
    }
    return result;
}

// Removes a column from a list view (its cells too) and lays the rest out again.
void ui::CListView::RemoveColumn(std::uint32_t column) {
    std::uint32_t key = column;
    for (std::uint32_t line = 0; line < lines.size(); ++line, key += kNextLineKey) {
        DeleteCell(this, key);
    }
    columns.RemoveAt(static_cast<std::int32_t>(column));
    LayoutColumns();
    LayoutCells();
}

// Removes a line from a list view (its cells too), fixes the top line and the selection, and lays the rest out again.
void ui::CListView::RemoveLine(std::uint32_t line) {
    std::uint32_t key = line << 16;
    for (std::uint32_t column = 0; column < columns.size(); ++column, ++key) {
        DeleteCell(this, key);
    }
    auto& top = top_line;
    if (top == static_cast<std::int32_t>(line)) {
        const auto above = static_cast<std::int32_t>(static_cast<std::uint32_t>(top) - 1);
        top = above > 0 ? above : 0;
    }
    if (selection >= static_cast<std::int32_t>(line)) {
        selection = kNoLine;
    }
    ui::CScreenGroup* const cells = LineAt(this, line).cells.get();
    RemoveChild(cells == nullptr ? nullptr : cells->Element());
    lines.RemoveAt(static_cast<std::int32_t>(line));
    LayoutLines();
    LayoutCells();
}

S3RE_METHOD(0x004245c0, ui::CListView::SetCellText);
S3RE_METHOD(0x004248e0, ui::CListView::SetCellImage);
S3RE_METHOD(0x00424ab0, ui::CListView::SetCellFrame);
S3RE_METHOD(0x00426f60, ui::CListView::SetSelection);
S3RE_METHOD(0x00427240, ui::CListView::OnCellClicked);
S3RE_METHOD(0x004258f0, ui::CListView::LayoutCells);
S3RE_METHOD(0x004268d0, ui::CListView::OnLButtonDown);
S3RE_METHOD(0x00426bb0, ui::CListView::OnMessage13);
S3RE_METHOD(0x004242a0, ui::CListView::RemoveColumn);
S3RE_METHOD(0x004243b0, ui::CListView::RemoveLine);

}  // namespace s3re::game
