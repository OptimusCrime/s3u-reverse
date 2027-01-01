// Adding columns to a list view.

#include "game/ui/screen_element.h"
#include "game/strings.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::uint32_t kAnyLanguage = 0xffffffffu;  // TextAddress' second argument

std::uint32_t InsertColumn(ui::CListView* self, const std::string* caption, std::uint32_t type, std::uint32_t width,
                           std::uint32_t a) {
    const std::uint32_t index = self->columns.size();
    self->columns.Append(ListColumn(index, caption, type, width, a));
    return index;
}

// From the listener on (the common tail).
void FinishColumn(ui::CListView* self, std::uint32_t index, ui::CellCallback* listener) {
    ColumnAt(self, index).click_listener = listener;
    for (std::uint32_t line = 0; line < self->lines.size(); ++line) {
        self->CreateCell(line, index);
    }
    if (self->headers_shown != 0) {
        ui::CScreenElement* const header = ColumnAt(self, index).header.get();
        self->header_group.AddChild(header);
    }
    self->LayoutColumns();
    self->LayoutCells();
}

}  // namespace

// Appends a column without a caption to a list view (a cell in every line, its header if headers are shown).
void ui::CListView::AddColumn(std::uint32_t type, std::uint32_t width, std::uint32_t a,
                              s3re::game::ui::CellCallback* listener) {
    const std::string caption;
    const std::uint32_t index = InsertColumn(this, &caption, type, width, a);
    FinishColumn(this, index, listener);
}

// Appends a column with a caption (a text id) to a list view.
void ui::CListView::AddColumnWithTextId(std::uint32_t textId, std::uint32_t type, std::uint32_t width, std::uint32_t a,
                                        s3re::game::ui::CellCallback* listener) {
    const std::string caption = OrEmpty(Dialog_GraphicsData()->TextAddress(textId, kAnyLanguage));
    const std::uint32_t index = InsertColumn(this, &caption, type, width, a);
    FinishColumn(this, index, listener);
}

S3RE_METHOD(0x00423ab0, ui::CListView::AddColumn);
S3RE_METHOD(0x00423d30, ui::CListView::AddColumnWithTextId);

}  // namespace s3re::game
