// List view: cell contents, selection, clicks, cell layout, removal of columns and lines.

#include "game/ui/controls_layout.h"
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

void HighlightLine(ui::CListView* self, int column, int on) {
    CellAs<ui::CStaticText>(self, CellKey(self->selection, column))->SetHighlight(on);
}

// The first line under y (the line count if none).
int LineUnder(ui::CListView* self, int y) {
    int line = 0;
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
bool IsStaticColumn(ui::CListView* self, int column) {
    if (ColumnAt(self, column).type == kStaticTextColumn) {
        return true;
    }
    return ColumnAt(self, column).type == kStaticImageColumn;
}

}  // namespace

// Sets the text of a list view cell (a text button, an edit field or a text label, by the column's type).
void ui::CListView::SetCellText(int line, int column, const std::string& text) {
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
    label->SetText(text);
}

// Sets the image of a list view cell (an image or an image button).
void ui::CListView::SetCellImage(int line, int column, int image) {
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
void ui::CListView::SetCellFrame(int line, int column, int a, int b, int c) {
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
void ui::CListView::SetSelection(int line) {
    if (selection != kNoLine) {
        for (int column = 0; column < columns.size(); ++column) {
            if (ColumnAt(this, column).type == kStaticTextColumn) {
                HighlightLine(this, column, 0);
            }
        }
    }
    if (line != kNoLine && LineAt(this, line).hidden != 0) {
        line = kNoLine;
    }
    selection = line;
    if (no_highlight == 0 && line != kNoLine) {
        for (int column = 0; column < columns.size(); ++column) {
            if (ColumnAt(this, column).type == kStaticTextColumn) {
                HighlightLine(this, column, 1);
            }
        }
    }
    ui::IndexCallback* const listener = selection_listener;
    if (listener != nullptr) {
        listener->Invoke(Element(), selection);
    }
}

// Called when a cell of a list view is clicked: tells the list view's and the column's click listeners which line and
// column it was.
void ui::CListView::OnCellClicked(ui::CScreenElement* cell) {
    int line = kNoLine;
    int column = kNoLine;
    for (const auto& [key, element] : cells) {
        if (element.get() == cell) {
            line = key >> 16;
            column = key & kKeyColumnMask;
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
void ui::CListView::LayoutCells() {
    for (int line = 0; line < lines.size(); ++line) {
        PixelRect rect;
        rect.top = LineAt(this, line).y;
        const ListLine& entry = LineAt(this, line);
        rect.bottom = LineAt(this, line).height + entry.y;
        for (int column = 0; column < columns.size(); ++column) {
            rect.left = ColumnAt(this, column).x;
            rect.right = ColumnAt(this, column).width + ColumnAt(this, column).x;
            LookUpCell(this, CellKey(line, column))->SetRect(rect);
        }
    }
    lines.size();
}

// Handles a left click on a list view: selects the line under the mouse; true if a text or image cell was hit.
bool ui::CListView::OnLButtonDown(ui::Message message) {
    const int x = message.x;
    const int y = message.y;
    CControl::OnLButtonDown(message);
    if (!PointInside(client, PixelPoint{x, y})) {
        return false;
    }
    const int line = LineUnder(this, y);
    if (line >= lines.size()) {
        SetSelection(kNoLine);
        return false;
    }
    int column = 0;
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
        return false;
    }
    return IsStaticColumn(this, column);
}

// Handles a right click on a list view: tells the activate listener which line (or -1) it was; true if a text
// or image cell was hit.
bool ui::CListView::OnRButtonDown(ui::Message message) {
    const int x = message.x;
    const int y = message.y;
    bool result = false;
    if (!PointInside(client, PixelPoint{x, y})) {
        return result;
    }
    const int line = LineUnder(this, y);
    if (line >= lines.size()) {
        ui::IndexCallback* const listener = activate_listener;
        if (listener != nullptr) {
            listener->Invoke(Element(), kNoLine);
        }
        return result;
    }
    int column = 0;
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
void ui::CListView::RemoveColumn(int column) {
    std::uint32_t key = column;
    for (int line = 0; line < lines.size(); ++line, key += kNextLineKey) {
        cells.Remove(static_cast<int>(key));
    }
    columns.RemoveAt(column);
    LayoutColumns();
    LayoutCells();
}

// Removes a line from a list view (its cells too), fixes the top line and the selection, and lays the rest out again.
void ui::CListView::RemoveLine(int line) {
    std::uint32_t key = line << 16;
    for (int column = 0; column < columns.size(); ++column, ++key) {
        cells.Remove(static_cast<int>(key));
    }
    auto& top = top_line;
    if (top == line) {
        const int above = top - 1;
        top = above > 0 ? above : 0;
    }
    if (selection >= line) {
        selection = kNoLine;
    }
    ui::CScreenGroup* const cells = LineAt(this, line).cells.get();
    RemoveChild(cells == nullptr ? nullptr : cells->Element());
    lines.RemoveAt(line);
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
S3RE_METHOD(0x00426bb0, ui::CListView::OnRButtonDown);
S3RE_METHOD(0x004242a0, ui::CListView::RemoveColumn);
S3RE_METHOD(0x004243b0, ui::CListView::RemoveLine);

}  // namespace s3re::game
