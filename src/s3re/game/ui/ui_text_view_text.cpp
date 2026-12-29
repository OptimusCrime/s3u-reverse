// A text view's text: replacing it and appending a line (Dirk\dialog.cpp,
// wip/dialog-r12). Both thiscall; layout in re/ui_classes.md (CTextView:
// scroll bar +0xc0, first shown line +0x400, shown lines +0x404, line count
// +0x408, text +0x410).
//
// CTextView::SetText (0x00420890): (const std::string&) ret 4: text =
//   argument (operator=, i.e. assign(x, 0, npos) 0x401d60 inlined; ours
//   calls it), Reflow 0x420eb0, the scroll bar SetRange 0x41e380(first,
//   count, shown); when count - 3 < first or count >= first + shown (signed,
//   wrapped sums): ScrollTo 0x420d60(max(0, count - shown + 4)); then
//   UpdateLayout 0x420d90. EAX = UpdateLayout's.
// CTextView::AppendLine (0x00420a40): (const std::string& line, bool
//   scroll) ret 8: whether the end was shown before (count - first <
//   shown, signed); text = text + line + '\n' (string_concat_string
//   0x4077f0, string_concat_char 0x420cb0 with 10, assign 0x401d60; both
//   temporaries' destructors inlined as ~string 0x401b60), Reflow, SetRange
//   as above; when asked and the end was shown: when count - first < 3 or
//   count >= first + shown, ScrollTo as above; UpdateLayout. EAX = its.
//   (The lobby chat.)

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_text_reflow.cpp
// ui/ui_text_view_layout.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, CallAt, Thiscall0..3
using msvc6::String;

constexpr std::uintptr_t kReflow = 0x00420eb0;          // CTextView::Reflow (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollBarSetRange = S3RE_CODE(0x0041e380, CVScrollBar_SetRange);  // CVScrollBar::SetRange (ours)
S3RE_CODE_CONSTANT std::uintptr_t kScrollTo = S3RE_CODE(0x00420d60, CTextView_ScrollTo);        // CTextView::ScrollTo (ours)
constexpr std::uintptr_t kUpdateLayout = 0x00420d90;    // CTextView::UpdateLayout (ours)

constexpr char kLineSeparator = '\n';
constexpr std::int32_t kEndMargin = 3;      // the last lines that count as "at the end"
constexpr std::int32_t kScrollExtra = 4;    // lines past the end scrolled to

std::int32_t Wrapped(std::int32_t a, std::int32_t b) {  // a + b as the original's 32-bit add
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
    const std::int32_t target =
        Wrapped(WrappedSub(self->line_count, self->visible_lines), kScrollExtra);
    self->ScrollTo(target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

bool PastShownLines(ui::CTextView* self) {
    return self->line_count >= Wrapped(self->first_line, self->visible_lines);
}

}  // namespace

using SetTextFn = std::uint32_t(__fastcall*)(ui::CTextView* self, void* edx, const String* text);
using AppendLineFn = std::uint32_t(__fastcall*)(ui::CTextView* self, void* edx, const String* line,
                                                std::uint32_t scroll);

// Purpose: Replaces a text view's text (briefings, descriptions) and shows
// its end when that is out of view.
std::uint32_t __fastcall CTextView_SetText(ui::CTextView* self, void*, const String* text) {
    msvc6::String_AssignSubstr(&self->text, nullptr, text, 0, msvc6::detail::Npos());
    ReflowAndRange(self);
    if (WrappedSub(self->line_count, kEndMargin) < self->first_line || PastShownLines(self)) {
        ScrollToEnd(self);
    }
    return self->UpdateLayout();
}

// Purpose: Appends a line to a text view (the lobby chat) and keeps
// following the end when it was shown.
void __fastcall CTextView_AppendLine(ui::CTextView* self, void*, const String* line, std::uint32_t scroll) {
    const bool endShown = WrappedSub(self->line_count, self->first_line) <
                          self->visible_lines;
    String& text = self->text;
    String joined{};
    msvc6::String_ConcatString(&joined, &text, line);
    String withSeparator{};
    msvc6::String_ConcatChar(&withSeparator, &joined, static_cast<std::uint8_t>(kLineSeparator));
    msvc6::String_AssignSubstr(&text, nullptr, &withSeparator, 0, msvc6::detail::Npos());
    msvc6::String_Destroy(&withSeparator, nullptr);
    msvc6::String_Destroy(&joined, nullptr);
    ReflowAndRange(self);
    if (static_cast<std::uint8_t>(scroll) != 0 && endShown) {
        if (WrappedSub(self->line_count, self->first_line) < kEndMargin || PastShownLines(self)) {
            ScrollToEnd(self);
        }
    }
    self->UpdateLayout();
}

S3RE_HOOK(0x00420890, CTextView_SetText, decltype(&CTextView_SetText), Original_CTextView_SetText, CTextView_SetText);
S3RE_HOOK(0x00420a40, CTextView_AppendLine,decltype(&CTextView_AppendLine), Original_CTextView_AppendLine, CTextView_AppendLine);

}  // namespace s3re::game
