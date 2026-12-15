// An edit field's text and maximum length (Dirk\dialog.cpp, wip/dialog-r12).
// The text is a std::wstring at +0x4c (msvc6/wstring.h); this = the edit
// control's start, its CScreenElement behind the vbptr at +4.
//
// CEditControl::SetTextW (0x00418d40): thiscall (const std::wstring& text)
//   ret 4. When the text differs (compare(0, length, text's characters (the
//   static empty string 0x655dc8 without buffer), text's length) 0x429980
//   is not 0): text member = text (assign(x, 0, npos) 0x428400, npos from
//   0x655dcc); longer than the maximum length (+0x68, unsigned): only the
//   LAST maximum characters stay (a local tmp.assign(text member, length -
//   maximum, -1), then text member = tmp (0x428400 again), the local's
//   destructor inlined: a count byte 0 or 0xff frees the block (ptr - 2),
//   otherwise one reference less); the cursor (+0x60) = the length, the
//   first visible character (+0x5c) = 0, ScrollToCursor 0x419630 and the
//   element's Invalidate (slot 7). EAX: Invalidate's; an equal text 0 (the
//   compare's). The local's allocator byte is the low byte of the argument
//   (the compiler's empty allocator in the argument's slot).
// CEditControl::SetMaxLength (0x00418e50): thiscall (n) ret 4. An unchanged
//   maximum does nothing; otherwise +0x68 = n and a text longer than n
//   keeps its LAST n characters: a local tmp.assign(text, length - n, -1)
//   0x428400 (allocator byte: n's low byte), then text = tmp as the inlined
//   operator= (assign(tmp, 0, npos): its self-assignment branch can't run
//   for a local; a whole buffer with a count byte below 0xfe is shared:
//   _Tidy(true) 0x4286d0, the pointer, length and capacity taken, the count
//   byte incremented; otherwise _Grow(count, true) 0x4288a0 and, when it
//   returns true, the characters copied by UI_CopyWords 0x418fb0, the length
//   and the terminating zero), then the local's destructor inlined. Void:
//   every caller overwrites EAX (asm_tools eax-use: 14 of 14).

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/wstring.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/wstring.cpp
WString* __fastcall WString_AssignSubstr(WString* self, void*, const WString* x, std::uint32_t pos, std::uint32_t n);
bool __fastcall WString_Grow(WString* self, void*, std::uint32_t n, std::uint32_t trim);
std::int32_t __fastcall WString_CompareChars(const WString* self, void*, std::uint32_t pos, std::uint32_t n0,
                                             const std::uint16_t* s, std::uint32_t count);
void __fastcall WString_Tidy(WString* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall UI_CopyWords_418fb0(std::uint16_t* to, const std::uint16_t* from, std::uint32_t count);
// ui/ui_edit_text.cpp
std::int32_t __fastcall CEditControl_ScrollToCursor(std::uintptr_t self, void*);

namespace {

using namespace ui::list_view;  // NOLINT: Field, ElementOf, Slot, Thiscall0
using msvc6::WString;

constexpr std::int32_t kText = 0x4c;
constexpr std::int32_t kFirstVisible = 0x5c;
constexpr std::int32_t kCursor = 0x60;
constexpr std::int32_t kMaxLength = 0x68;
constexpr std::uint32_t kInvalidateSlot = 0x1c;
constexpr std::uint32_t kWholeRest = 0xffffffffu;  // the literal -1 of the local's assign

constexpr std::uintptr_t kCompareChars = 0x00429980;    // std::wstring::compare(pos, n0, s, count) (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00428400;    // std::wstring::assign(x, pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x004286d0;            // std::wstring::_Tidy (ours)
constexpr std::uintptr_t kGrow = 0x004288a0;            // std::wstring::_Grow (ours)
constexpr std::uintptr_t kCopyWords = 0x00418fb0;       // UI_CopyWords (ours; fastcall to, from; count)
constexpr std::uintptr_t kScrollToCursor = 0x00419630;  // CEditControl::ScrollToCursor (ours)

constexpr std::uint8_t kFrozen = 0xff;
constexpr std::uint8_t kMaxShared = 0xfe;  // a buffer with this count or more is copied, not shared

std::uint8_t& CountByte(std::uint16_t* ptr) {
    return reinterpret_cast<std::uint8_t*>(ptr)[-1];
}

std::uint16_t* CharsOf(const WString& s) {
    return s.ptr != nullptr ? s.ptr : g_wstringNullBuffer.get();
}

void AssignSubstr(WString* self, const WString* x, std::uint32_t pos, std::uint32_t n) {
    S3RE_CALL(kAssignSubstr, msvc6::WString_AssignSubstr)(self, nullptr, x, pos, n);
}

// The local's ~wstring, inlined.
void DestroyLocal(WString& local) {
    if (local.ptr == nullptr) {
        return;
    }
    const std::uint8_t count = CountByte(local.ptr);
    if (count == 0 || count == kFrozen) {
        msvc6::GameOperatorDelete(reinterpret_cast<std::uint8_t*>(local.ptr) - 2);
    } else {
        CountByte(local.ptr) = static_cast<std::uint8_t>(count - 1);
    }
}

// A local wide string as the compiler builds it: the allocator byte from the
// argument's stack slot, no buffer.
WString EmptyLocal(std::uint32_t allocatorSlot) {
    WString local{};
    local.allocator = static_cast<std::uint8_t>(allocatorSlot);
    return local;
}

// text = local, the inlined operator= of SetMaxLength (0x418eb0..0x418f5c).
void AssignFromLocal(WString& text, WString& local) {
    std::uint32_t count = local.len;
    if (g_wstringNpos < count) {
        count = g_wstringNpos;
    }
    if (count > 0 && count == local.len && CountByte(CharsOf(local)) < kMaxShared) {
        S3RE_CALL(kTidy, msvc6::WString_Tidy)(&text, nullptr, 1);
        text.ptr = CharsOf(local);
        text.len = local.len;
        text.res = local.res;
        ++CountByte(text.ptr);
        return;
    }
    if (S3RE_CALL(kGrow, msvc6::WString_Grow)(&text, nullptr, count, 1)) {
        S3RE_CALL(kCopyWords, UI_CopyWords_418fb0)(text.ptr, CharsOf(local), count);
        text.len = count;
        text.ptr[count] = 0;
    }
}

}  // namespace

// Purpose: Sets an edit field's (wide) text, cut to its maximum length, and
// puts the cursor at the end.
std::uint32_t __fastcall CEditControl_SetTextW(std::uintptr_t self, void*, const WString* text) {
    WString& current = Field<WString>(self, kText);
    if (S3RE_CALL(kCompareChars, msvc6::WString_CompareChars)(&current, nullptr, 0, current.len, CharsOf(*text),
                                                              text->len) == 0) {
        return 0;
    }
    AssignSubstr(&current, text, 0, g_wstringNpos);
    const std::uint32_t maximum = Field<std::uint32_t>(self, kMaxLength);
    if (current.len > maximum) {
        WString tail = EmptyLocal(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(text)));
        AssignSubstr(&tail, &current, current.len - maximum, kWholeRest);
        AssignSubstr(&current, &tail, 0, g_wstringNpos);
        DestroyLocal(tail);
    }
    Field<std::uint32_t>(self, kCursor) = current.len;
    Field<std::uint32_t>(self, kFirstVisible) = 0;
    S3RE_CALL(kScrollToCursor, CEditControl_ScrollToCursor)(self, nullptr);
    const std::uintptr_t element = ElementOf(self);
    return Slot<Thiscall0>(element, kInvalidateSlot)(element, nullptr);
}

// Purpose: Sets how many characters an edit field takes (player names, the
// logon dialog); a longer text keeps its last characters.
void __fastcall CEditControl_SetMaxLength(std::uintptr_t self, void*, std::uint32_t n) {
    std::uint32_t& maximum = Field<std::uint32_t>(self, kMaxLength);
    if (maximum == n) {
        return;
    }
    maximum = n;
    WString& text = Field<WString>(self, kText);
    if (text.len <= n) {
        return;
    }
    WString tail = EmptyLocal(n);
    AssignSubstr(&tail, &text, text.len - n, kWholeRest);
    AssignFromLocal(text, tail);
    DestroyLocal(tail);
}

using SetTextWFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, const WString* text);
using SetMaxLengthFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t n);

S3RE_HOOK(0x00418d40, CEditControl_SetTextW, SetTextWFn, Original_CEditControl_SetTextW, CEditControl_SetTextW);
S3RE_HOOK(0x00418e50, CEditControl_SetMaxLength, SetMaxLengthFn, Original_CEditControl_SetMaxLength,
          CEditControl_SetMaxLength);

#if S3RE_WITH_TESTS
// Tests (game/ui/member_test_kit.h): the control at kThis with its element
// behind the vbptr; its text and the argument (sometimes the text itself,
// sometimes sharing its buffer) with their characters in the buffer (count
// bytes 0, 1, 0xfd, 0xfe, 0xff); maximum lengths around the lengths.
// operator new / delete and ScrollToCursor are recording stubs (each new
// returns the next 0x100-byte block of the buffer); the wide string members
// run (ours).
namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kOther = 0x0200;   // the argument string
constexpr std::size_t kChars = 0x0300;   // the text's block (count byte at +1)
constexpr std::size_t kChars2 = 0x0400;  // the argument's
constexpr std::size_t kBlocks = 0x0800;  // operator new's blocks

std::uint32_t EditEffect(const kit::Call& call, const std::uint32_t*) {
    if (call.callee == msvc6::kOperatorNew) {
        std::uint32_t news = 0;
        for (const kit::Call& c : *kit::Current().log) {
            news += c.callee == msvc6::kOperatorNew ? 1 : 0;
        }
        return static_cast<std::uint32_t>(kit::Current().base + kBlocks + 0x100 * (news - 1));
    }
    return call.callee & 0xffff;
}

std::uint32_t PutWide(test::Rng& r, std::uint8_t* b, std::size_t at, std::size_t block) {
    static const std::uint8_t kCounts[] = {0, 0, 1, 0xfd, 0xfe, 0xff};
    const std::uint32_t length = r.Below(24);
    if (r.Chance(1, 8)) {
        kit::Put(b, at + 4, 0);
        kit::Put(b, at + 8, 0);
        kit::Put(b, at + 12, 0);
        return 0;
    }
    b[block + 1] = kCounts[r.Below(6)];
    for (std::uint32_t i = 0; i < length; ++i) {
        const auto c = static_cast<std::uint16_t>(r.Chance(1, 2) ? 'a' + r.Below(3) : r.Next32());
        std::memcpy(b + block + 2 + 2 * i, &c, 2);
    }
    std::memset(b + block + 2 + 2 * length, 0, 2);
    kit::Link(b, at + 4, block + 2);
    kit::Put(b, at + 8, length);
    kit::Put(b, at + 12, length + r.Below(40));
    return length;
}

void EditSetUp(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kThis + 4, 0x600, 3);
    const std::uint32_t length = PutWide(r, b, kThis + kText, kChars);
    PutWide(r, b, kOther, kChars2);
    if (r.Chance(1, 5)) {  // sharing the text's buffer
        std::memcpy(b + kOther + 4, b + kThis + kText + 4, 12);
    }
    const std::uint32_t maxima[] = {0, 1, 3, length, length + 1, r.Below(30), 0xffffffffu, r.Next32()};
    kit::Put(b, kThis + kMaxLength, maxima[r.Below(8)]);
}

struct EditFns {
    SetTextWFn setText = &CEditControl_SetTextW;
    SetMaxLengthFn setMaxLength = &CEditControl_SetMaxLength;
};

void CompareEdit(test::Context& ctx, const EditFns& ours, int cases) {
    kit::Stubs stubs;
    stubs.Cdecl<msvc6::kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>().This<kScrollToCursor, 0>();
    auto setText = [](SetTextWFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::size_t at = r.Chance(1, 8) ? kThis + kText : kOther;
            return fn(base + kThis, nullptr, reinterpret_cast<const WString*>(base + at));
        };
    };
    kit::Compare(ctx, "CEditControl::SetTextW", cases, &EditSetUp, setText(Original_CEditControl_SetTextW),
                 setText(ours.setText), 0xffffffffu, &EditEffect);
    auto setMax = [](SetMaxLengthFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t n =
                r.Chance(1, 6) ? *reinterpret_cast<const std::uint32_t*>(base + kThis + kMaxLength) : r.Below(30);
            fn(base + kThis, nullptr, n);
            return 0u;
        };
    };
    kit::Compare(ctx, "CEditControl::SetMaxLength", cases, &EditSetUp, setMax(Original_CEditControl_SetMaxLength),
                 setMax(ours.setMaxLength), 0, &EditEffect);
}

// Wrong: keeps the FIRST n characters.
void __fastcall WrongEditSetMaxLength(std::uintptr_t self, void*, std::uint32_t n) {
    std::uint32_t& maximum = Field<std::uint32_t>(self, kMaxLength);
    if (maximum == n) {
        return;
    }
    maximum = n;
    WString& text = Field<WString>(self, kText);
    if (text.len > n) {
        WString head = EmptyLocal(n);
        AssignSubstr(&head, &text, 0, n);
        AssignFromLocal(text, head);
        DestroyLocal(head);
    }
}

// Wrong: the cursor stays where it was.
std::uint32_t __fastcall WrongEditSetTextW(std::uintptr_t self, void* edx, const WString* text) {
    const std::uint32_t cursor = Field<std::uint32_t>(self, kCursor);
    const std::uint32_t eax = CEditControl_SetTextW(self, edx, text);
    Field<std::uint32_t>(self, kCursor) = cursor;
    return eax;
}

}  // namespace

S3RE_TEST(UiEditSetters_MatchOriginal) { CompareEdit(ctx, EditFns{}, 3000); }

S3RE_TEST(UiEditSetters_ComparisonDetectsWrongImplementation) {
    EditFns wrong;
    wrong.setText = &WrongEditSetTextW;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareEdit(probe, wrong, 300);
    EditFns wrong2;
    wrong2.setMaxLength = &WrongEditSetMaxLength;
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareEdit(probe2, wrong2, 300);
    if (probe.failures() == 0 || probe2.failures() == 0) {
        ctx.Fail(__FILE__, __LINE__, "  wrong SetTextW / SetMaxLength not caught");
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
