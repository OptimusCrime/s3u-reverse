// CTextButton::SetText (0x0041b810; Dirk\dialog.cpp, wip/dialog-r11):
// thiscall (const std::string& text) ret 4: the button's text (+0x5c) =
// text, as std::string::assign(x, 0, npos) inlined (the npos read from
// 0x655390; String_AssignSubstr, ours for 0x401d60, is the same code), then
// Invalidate (the element's slot 7, the element behind the vbptr at +4).
// EAX: Invalidate's.

#include "game/ui/controls_layout.h"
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

namespace {

using namespace ui::list_view;  // NOLINT: Field, ElementOf, Slot, Thiscall0
using msvc6::String;

constexpr std::int32_t kText = 0x5c;
constexpr std::uint32_t kInvalidateSlot = 0x1c;

}  // namespace

// Purpose: Changes a text button's caption and redraws it.
std::uint32_t __fastcall CTextButton_SetText(ui::CTextButton* self, void*, const String* text) {
    msvc6::String_AssignSubstr(&Field<String>(reinterpret_cast<std::uintptr_t>(self), kText), nullptr, text, 0, msvc6::detail::Npos());
    const std::uintptr_t element = ElementOf(reinterpret_cast<std::uintptr_t>(self));
    return Slot<Thiscall0>(element, kInvalidateSlot)(element, nullptr);
}

using SetTextFn = std::uint32_t(__fastcall*)(ui::CTextButton* self, void* edx, const String* text);

S3RE_HOOK(0x0041b810, CTextButton_SetText, decltype(&CTextButton_SetText), Original_CTextButton_SetText, CTextButton_SetText);

#if S3RE_WITH_TESTS
// Tests (game/ui/member_test_kit.h): the button at kThis with its element
// behind the vbptr; its text and the new one (sometimes the same object,
// sometimes sharing a buffer) with their characters in the buffer (count
// bytes 0, 1, 0xfe, 0xff). operator new / delete are recording stubs (a
// new block in the buffer).
namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kOther = 0x0200;   // the argument string
constexpr std::size_t kChars = 0x0300;   // the button text's characters (count byte first)
constexpr std::size_t kChars2 = 0x0400;  // the argument's
constexpr std::size_t kBlock = 0x0600;   // operator new's block
constexpr std::uint32_t kOperatorNew = 0x0061efb9;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (call.callee == kOperatorNew) {
        return static_cast<std::uint32_t>(kit::Current().base + kBlock);
    }
    return call.callee & 0xffff;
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

void SetUp(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kThis + 4, 0x600, 3);
    PutString(r, b, kThis + kText, kChars);
    PutString(r, b, kOther, kChars2);
    if (r.Chance(1, 5)) {  // sharing the button text's buffer
        std::memcpy(b + kOther + 4, b + kThis + kText + 4, 12);
    }
}

void Compare(test::Context& ctx, SetTextFn ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>();
    auto call = [](SetTextFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::size_t at = r.Chance(1, 6) ? kThis + kText : kOther;  // self-assignment sometimes
            return fn(reinterpret_cast<ui::CTextButton*>(base + kThis), nullptr, reinterpret_cast<const String*>(base + at));
        };
    };
    kit::Compare(ctx, "CTextButton::SetText", cases, &SetUp, call(Original_CTextButton_SetText), call(ours),
                 0xffffffffu, &Effect);
}

std::uint32_t __fastcall WrongSetText(ui::CTextButton* self, void* edx, const String* text) {
    const std::uint32_t eax = CTextButton_SetText(self, edx, text);
    Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), kText) ^= 1;  // the allocator byte
    return eax;
}

}  // namespace

S3RE_TEST(UiTextButtonText_MatchOriginal) { Compare(ctx, &CTextButton_SetText, 2000); }

S3RE_TEST(UiTextButtonText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongSetText, 200);
    if (probe.failures() == 0) {
        ctx.Fail(__FILE__, __LINE__, "  wrong SetText not caught");
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
