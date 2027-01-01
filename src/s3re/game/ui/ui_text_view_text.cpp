// A text view's text: replacing it and appending a line.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, CallAt, Thiscall0..3

constexpr char kLineSeparator = '\n';
constexpr std::int32_t kEndMargin = 3;    // the last lines that count as "at the end"
constexpr std::int32_t kScrollExtra = 4;  // lines past the end scrolled to

std::int32_t Wrapped(std::int32_t a, std::int32_t b) {  // a + b, wrapping around as the original
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
std::int32_t WrappedSub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

// Reflow and the scroll bar's range.
void ReflowAndRange(ui::CTextView* self) {
    self->Reflow();
    self->scroll_bar.SetRange(self->first_line, self->line_count, self->visible_lines);
}

// ScrollTo(max(0, count - shown + 4)).
void ScrollToEnd(ui::CTextView* self) {
    const std::int32_t target = Wrapped(WrappedSub(self->line_count, self->visible_lines), kScrollExtra);
    self->ScrollTo(target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

bool PastShownLines(ui::CTextView* self) { return self->line_count >= Wrapped(self->first_line, self->visible_lines); }

}  // namespace

// Replaces a text view's text (briefings, descriptions) and shows its end when that is out of view.
std::uint32_t ui::CTextView::SetText(const std::string* text) {
    this->text = *text;
    ReflowAndRange(this);
    if (WrappedSub(line_count, kEndMargin) < first_line || PastShownLines(this)) {
        ScrollToEnd(this);
    }
    return UpdateLayout();
}

// Appends a line to a text view (the lobby chat) and keeps following the end when it was shown.
void ui::CTextView::AppendLine(const std::string* line, std::uint32_t scroll) {
    const bool endShown = WrappedSub(line_count, first_line) < visible_lines;
    std::string& text = this->text;
    text += *line;
    text += static_cast<char>(kLineSeparator);
    ReflowAndRange(this);
    if (static_cast<std::uint8_t>(scroll) != 0 && endShown) {
        if (WrappedSub(line_count, first_line) < kEndMargin || PastShownLines(this)) {
            ScrollToEnd(this);
        }
    }
    UpdateLayout();
}

S3RE_METHOD(0x00420890, ui::CTextView::SetText);
S3RE_METHOD(0x00420a40, ui::CTextView::AppendLine);

}  // namespace s3re::game
