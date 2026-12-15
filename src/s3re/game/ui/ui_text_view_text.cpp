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
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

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

namespace text_view {
constexpr std::int32_t kScrollBar = 0xc0;
constexpr std::int32_t kFirstLine = 0x400;
constexpr std::int32_t kShownLines = 0x404;
constexpr std::int32_t kLineCount = 0x408;
constexpr std::int32_t kText = 0x410;
}  // namespace text_view

std::int32_t Get(std::uintptr_t self, std::int32_t offset) { return Field<std::int32_t>(self, offset); }

std::int32_t Wrapped(std::int32_t a, std::int32_t b) {  // a + b as the original's 32-bit add
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
std::int32_t WrappedSub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

// Reflow and the scroll bar's range.
void ReflowAndRange(std::uintptr_t self) {
    reinterpret_cast<ui::CTextView*>(self)->Reflow();
    CallAt<Thiscall3>(kScrollBarSetRange)(self + text_view::kScrollBar, nullptr,
                                          Field<std::uint32_t>(self, text_view::kFirstLine),
                                          Field<std::uint32_t>(self, text_view::kLineCount),
                                          Field<std::uint32_t>(self, text_view::kShownLines));
}

// ScrollTo(max(0, count - shown + 4)).
void ScrollToEnd(std::uintptr_t self) {
    const std::int32_t target =
        Wrapped(WrappedSub(Get(self, text_view::kLineCount), Get(self, text_view::kShownLines)), kScrollExtra);
    CallAt(kScrollTo)(self, nullptr, target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

bool PastShownLines(std::uintptr_t self) {
    return Get(self, text_view::kLineCount) >= Wrapped(Get(self, text_view::kFirstLine), Get(self, text_view::kShownLines));
}

}  // namespace

using SetTextFn = std::uint32_t(__fastcall*)(ui::CTextView* self, void* edx, const String* text);
using AppendLineFn = std::uint32_t(__fastcall*)(ui::CTextView* self, void* edx, const String* line,
                                                std::uint32_t scroll);

// Purpose: Replaces a text view's text (briefings, descriptions) and shows
// its end when that is out of view.
std::uint32_t __fastcall CTextView_SetText(ui::CTextView* self, void*, const String* text) {
    msvc6::String_AssignSubstr(&Field<String>(reinterpret_cast<std::uintptr_t>(self), text_view::kText), nullptr, text, 0, msvc6::detail::Npos());
    ReflowAndRange(reinterpret_cast<std::uintptr_t>(self));
    if (WrappedSub(Get(reinterpret_cast<std::uintptr_t>(self), text_view::kLineCount), kEndMargin) < Get(reinterpret_cast<std::uintptr_t>(self), text_view::kFirstLine) ||
        PastShownLines(reinterpret_cast<std::uintptr_t>(self))) {
        ScrollToEnd(reinterpret_cast<std::uintptr_t>(self));
    }
    return self->UpdateLayout();
}

// Purpose: Appends a line to a text view (the lobby chat) and keeps
// following the end when it was shown.
std::uint32_t __fastcall CTextView_AppendLine(ui::CTextView* self, void*, const String* line, std::uint32_t scroll) {
    const bool endShown = WrappedSub(Get(reinterpret_cast<std::uintptr_t>(self), text_view::kLineCount), Get(reinterpret_cast<std::uintptr_t>(self), text_view::kFirstLine)) <
                          Get(reinterpret_cast<std::uintptr_t>(self), text_view::kShownLines);
    String& text = Field<String>(reinterpret_cast<std::uintptr_t>(self), text_view::kText);
    String joined{};
    msvc6::String_ConcatString(&joined, &text, line);
    String withSeparator{};
    msvc6::String_ConcatChar(&withSeparator, &joined, static_cast<std::uint8_t>(kLineSeparator));
    msvc6::String_AssignSubstr(&text, nullptr, &withSeparator, 0, msvc6::detail::Npos());
    msvc6::String_Destroy(&withSeparator, nullptr);
    msvc6::String_Destroy(&joined, nullptr);
    ReflowAndRange(reinterpret_cast<std::uintptr_t>(self));
    if (static_cast<std::uint8_t>(scroll) != 0 && endShown) {
        if (WrappedSub(Get(reinterpret_cast<std::uintptr_t>(self), text_view::kLineCount), Get(reinterpret_cast<std::uintptr_t>(self), text_view::kFirstLine)) < kEndMargin ||
            PastShownLines(reinterpret_cast<std::uintptr_t>(self))) {
            ScrollToEnd(reinterpret_cast<std::uintptr_t>(self));
        }
    }
    return self->UpdateLayout();
}

S3RE_HOOK(0x00420890, CTextView_SetText, decltype(&CTextView_SetText), Original_CTextView_SetText, CTextView_SetText);
S3RE_HOOK(0x00420a40, CTextView_AppendLine, decltype(&CTextView_AppendLine), Original_CTextView_AppendLine, CTextView_AppendLine);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the view at kThis with its text and
// the argument (sometimes the text itself, sometimes sharing its buffer)
// in the buffer (count bytes 0, 1, 0xfe, 0xff); line numbers around the
// edges. Reflow, SetRange, ScrollTo and UpdateLayout are recording stubs;
// Reflow changes the line count by its hash. operator new / delete are
// recording stubs too (new: a block in the buffer per call).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kOther = 0x2000;   // the argument string
constexpr std::size_t kChars = 0x2100;   // the text's characters (count byte first)
constexpr std::size_t kChars2 = 0x2200;  // the argument's
constexpr std::size_t kBlocks = 0x2400;  // operator new's blocks
constexpr std::size_t kBlockBytes = 0x100;
constexpr std::uint32_t kOperatorNew = 0x0061efb9;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = call.callee * 2654435761u ^ call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    if (call.callee == kOperatorNew) {  // a new block per call
        return static_cast<std::uint32_t>(kit::Current().base + kBlocks + kBlockBytes * (kit::Current().log->size() % 12));
    }
    if (call.callee == kReflow) {
        static const std::int32_t kCounts[] = {0, 1, 2, 3, 5, 8, 12, 0x7ffffffe, -3};
        Field<std::int32_t>(kit::Current().base + kThis, text_view::kLineCount) = kCounts[(hash >> 5) % 9];
    }
    return hash ^ (hash >> 11);
}

void PutString(test::Rng& r, std::uint8_t* b, std::size_t at, std::size_t chars) {
    static const std::uint8_t kCounts[] = {0, 0, 1, 0xfe, 0xff};
    const std::uint32_t length = r.Below(40);
    b[at] = static_cast<std::uint8_t>(r.Next32());
    if (r.Chance(1, 6)) {
        kit::Put(b, at + 4, 0);
        kit::Put(b, at + 8, 0);
        kit::Put(b, at + 12, 0);
        return;
    }
    b[chars] = kCounts[r.Below(5)];
    for (std::uint32_t i = 0; i < length; ++i) {
        b[chars + 1 + i] = static_cast<std::uint8_t>('a' + r.Below(26));
    }
    b[chars + 1 + length] = 0;
    kit::Link(b, at + 4, chars + 1);
    kit::Put(b, at + 8, length);
    kit::Put(b, at + 12, length + r.Below(40));
}

std::int32_t Edge(test::Rng& r) {
    static const std::int32_t kValues[] = {0, 1, 2, 3, 4, 5, 7, 10, 0x7fffffff, -1, -0x7fffffff - 1};
    return r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32()) : kValues[r.Below(11)];
}

void SetUp(test::Rng& r, std::uint8_t* b) {
    PutString(r, b, kThis + text_view::kText, kChars);
    PutString(r, b, kOther, kChars2);
    if (r.Chance(1, 5)) {  // sharing the text's buffer
        std::memcpy(b + kOther + 4, b + kThis + text_view::kText + 4, 12);
    }
    for (const std::int32_t field : {text_view::kFirstLine, text_view::kShownLines, text_view::kLineCount}) {
        kit::Put(b, kThis + field, static_cast<std::uint32_t>(Edge(r)));
    }
}

struct Members {
    SetTextFn setText = &CTextView_SetText;
    AppendLineFn append = &CTextView_AppendLine;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>();
    stubs.This<kReflow, 0>().This<kScrollBarSetRange, 3>().This<kScrollTo, 1>().This<kUpdateLayout, 0>();
    auto pick = [](std::uintptr_t base, test::Rng& r) {
        return reinterpret_cast<const String*>(base + (r.Chance(1, 6) ? kThis + text_view::kText : kOther));
    };
    kit::Compare(
        ctx, "TextViewSetText", cases, SetUp,
        [&](std::uintptr_t base, test::Rng& r) {
            return Original_CTextView_SetText(reinterpret_cast<ui::CTextView*>(base + kThis), nullptr, pick(base, r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours.setText(reinterpret_cast<ui::CTextView*>(base + kThis), nullptr, pick(base, r));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "TextViewAppendLine", cases, SetUp,
        [&](std::uintptr_t base, test::Rng& r) {
            const String* line = pick(base, r);
            const std::uint32_t scroll = r.Chance(1, 3) ? 0 : r.Next32() | 1;
            return Original_CTextView_AppendLine(reinterpret_cast<ui::CTextView*>(base + kThis), nullptr, line, scroll);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const String* line = pick(base, r);
            const std::uint32_t scroll = r.Chance(1, 3) ? 0 : r.Next32() | 1;
            return ours.append(reinterpret_cast<ui::CTextView*>(base + kThis), nullptr, line, scroll);
        },
        0xffffffffu, &Effect);
}

std::uint32_t __fastcall WrongSetText(ui::CTextView* self, void* edx, const String* text) {
    Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), text_view::kFirstLine) += 1;
    const std::uint32_t eax = CTextView_SetText(self, edx, text);
    Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), text_view::kFirstLine) -= 1;
    return eax;
}
std::uint32_t __fastcall WrongAppend(ui::CTextView* self, void* edx, const String* line, std::uint32_t scroll) {
    return CTextView_AppendLine(self, edx, line, scroll == 0 ? 1 : 0);
}

}  // namespace

S3RE_TEST(UiTextViewText_MatchOriginal) { CompareAll(ctx, Members{}, 2000); }

S3RE_TEST(UiTextViewText_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.setText = &WrongSetText;
        } else {
            wrong.append = &WrongAppend;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong member %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
