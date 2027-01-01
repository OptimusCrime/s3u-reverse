// The list view's line layout and adding a line.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "game/ui/ui_control_fields.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: the list view's access helpers

constexpr std::int32_t kClientInset = 4;
constexpr std::uint32_t kDefaultHeight = 0xffffffffu;  // AddLine's "use the default line height"

// Shows or hides a line's cells.
void ShowLine(ui::CListView* self, std::uint32_t shown, const ListLine& line) {
    self->ShowChild(shown, line.cells == nullptr ? nullptr : line.cells->Element());
}

}  // namespace

// Places the lines of a list view from its top line down, shows those that fit (and are not hidden), hides the rest,
// and updates the scroll bar.
std::uint32_t ui::CListView::LayoutLines() {
    PixelRect& client = this->client;
    if (headers_shown != 0) {
        client.top = Element()->rect.top + header_height + kClientInset;
    } else {
        client.top = Element()->rect.top + kClientInset;
    }
    client.bottom = Element()->rect.bottom - kClientInset;
    client.left = Element()->rect.left + kClientInset;
    client.right = Element()->rect.right - kClientInset;

    PixelRect r{0, 0, 0, 0};
    const auto topLine = [&] { return static_cast<std::uint32_t>(top_line); };
    for (std::uint32_t line = 0; line < (topLine() < lines.size() ? topLine() : lines.size()); ++line) {
        LineAt(this, line).y = r.top;
        LineAt(this, line).cells->Element()->SetRect(&r);
        ShowLine(this, 0, LineAt(this, line));
    }

    std::uint32_t line = topLine();
    r = PixelRect{client.left, client.top, client.right, client.top};
    auto& visible = visible_lines;
    visible = 0;
    if (client.top <= client.bottom) {
        while (line < lines.size()) {
            r.top = r.bottom;
            r.bottom = LineAt(this, line).height + r.top;
            LineAt(this, line).y = r.top;
            LineAt(this, line).cells->Element()->SetRect(&r);
            const bool hidden = LineAt(this, line).hidden != 0;
            ShowLine(this, hidden ? 0 : 1, LineAt(this, line));
            ++visible;
            ++line;
            if (r.bottom > client.bottom) {
                break;
            }
        }
    }
    for (; line < lines.size(); ++line) {
        ShowLine(this, 0, LineAt(this, line));
    }

    const std::int32_t bottom = client.bottom;
    if (r.bottom < bottom) {
        const auto height = static_cast<std::int32_t>(default_line_height);
        const auto rest =
            static_cast<std::int32_t>(static_cast<std::uint32_t>(bottom) - static_cast<std::uint32_t>(r.bottom) - 1);
        const std::int32_t more = rest / height + 1;
        visible = static_cast<std::int32_t>(static_cast<std::uint32_t>(visible) + static_cast<std::uint32_t>(more));
        r.bottom = static_cast<std::int32_t>(static_cast<std::uint32_t>(r.bottom) +
                                             static_cast<std::uint32_t>(more) * static_cast<std::uint32_t>(height));
    }
    fully_visible_lines = r.bottom <= bottom ? visible : visible - 1;
    return UpdateScrollBar();
}

// Appends a line to a list view (with a cell for every column) and lays the view out again.
void ui::CListView::AddLine(std::uint32_t height, std::uint32_t flag) {
    if (height == kDefaultHeight) {
        height = default_line_height;
    }
    const std::uint32_t newLine = this->lines.size();
    lines.Append(ListLine(newLine, height, flag));
    for (std::uint32_t column = 0; column < columns.size(); ++column) {
        CreateCell(newLine, column);
    }
    LayoutLines();
    LayoutCells();
}

S3RE_METHOD(0x004252c0, ui::CListView::LayoutLines);
S3RE_METHOD(0x004240f0, ui::CListView::AddLine);

}  // namespace s3re::game
