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
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
char16_t* __fastcall UI_CopyWords_418fb0(char16_t* to, const char16_t* from, std::uint32_t count);
// ui/ui_edit_text.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, ElementOf, Slot, Thiscall0
using msvc6::WString;

constexpr std::int32_t kText = 0x4c;
constexpr std::int32_t kMaxLength = 0x68;
constexpr std::uint32_t kWholeRest = 0xffffffffu;  // the literal -1 of the local's assign

constexpr std::uintptr_t kCopyWords = 0x00418fb0;       // UI_CopyWords (ours; fastcall to, from; count)
constexpr std::uintptr_t kScrollToCursor = 0x00419630;  // CEditControl::ScrollToCursor (ours)

constexpr std::uint8_t kFrozen = 0xff;
constexpr std::uint8_t kMaxShared = 0xfe;  // a buffer with this count or more is copied, not shared

char16_t* CharsOf(const WString& s) {
    return s.ptr != nullptr ? s.ptr : g_wstringNullBuffer.get();
}

void AssignSubstr(WString* self, const WString* x, std::uint32_t pos, std::uint32_t n) {
    self->AssignSubstr(x, pos, n);
}

// The local's ~wstring, inlined.
void DestroyLocal(WString& local) {
    if (local.ptr == nullptr) {
        return;
    }
    const std::uint8_t count = local.ReferenceCount();
    if (count == 0 || count == kFrozen) {
        msvc6::GameOperatorDelete(local.Block());
    } else {
        local.ReferenceCount() = static_cast<std::uint8_t>(count - 1);
    }
}

// A local wide string as the compiler builds it: the allocator byte from the
// argument's stack slot, no buffer.
WString EmptyLocal(std::uint8_t allocatorByte) {
    WString local{};
    local.allocator = allocatorByte;
    return local;
}

// text = local, the inlined operator= of SetMaxLength (0x418eb0..0x418f5c).
void AssignFromLocal(WString& text, WString& local) {
    std::uint32_t count = local.len;
    if (g_wstringNpos < count) {
        count = g_wstringNpos;
    }
    if (count > 0 && count == local.len && local.ReferenceCount() < kMaxShared) {
        text.Tidy(1);
        text.ptr = CharsOf(local);
        text.len = local.len;
        text.res = local.res;
        ++text.ReferenceCount();
        return;
    }
    if (text.Grow(count, 1)) {
        S3RE_CALL(kCopyWords, UI_CopyWords_418fb0)(text.ptr, CharsOf(local), count);
        text.len = count;
        text.ptr[count] = 0;
    }
}

}  // namespace

// Purpose: Sets an edit field's (wide) text, cut to its maximum length, and
// puts the cursor at the end.
std::uint32_t __fastcall CEditControl_SetTextW(ui::CEditControl* self, void*, const WString* text) {
    WString& current = self->text;
    if (current.CompareChars(0, current.len, CharsOf(*text),
                                                              text->len) == 0) {
        return 0;
    }
    AssignSubstr(&current, text, 0, g_wstringNpos);
    const std::uint32_t maximum = self->max_length;
    if (current.len > maximum) {
        WString tail = EmptyLocal(msvc6::AllocatorByteFrom(text));
        AssignSubstr(&tail, &current, current.len - maximum, kWholeRest);
        AssignSubstr(&current, &tail, 0, g_wstringNpos);
        DestroyLocal(tail);
    }
    self->cursor = current.len;
    self->first_visible = 0;
    self->ScrollToCursor();
    ui::CScreenElement* const element = self->Element();
    return element->Invalidate();
}

// Purpose: Sets how many characters an edit field takes (player names, the
// logon dialog); a longer text keeps its last characters.
void __fastcall CEditControl_SetMaxLength(ui::CEditControl* self, void*, std::uint32_t n) {
    std::uint32_t& maximum = self->max_length;
    if (maximum == n) {
        return;
    }
    maximum = n;
    WString& text = self->text;
    if (text.len <= n) {
        return;
    }
    WString tail = EmptyLocal(static_cast<std::uint8_t>(n));
    AssignSubstr(&tail, &text, text.len - n, kWholeRest);
    AssignFromLocal(text, tail);
    DestroyLocal(tail);
}

using SetTextWFn = std::uint32_t(__fastcall*)(ui::CEditControl* self, void* edx, const WString* text);
using SetMaxLengthFn = void(__fastcall*)(ui::CEditControl* self, void* edx, std::uint32_t n);

S3RE_HOOK(0x00418d40, CEditControl_SetTextW, decltype(&CEditControl_SetTextW), Original_CEditControl_SetTextW, CEditControl_SetTextW);
S3RE_HOOK(0x00418e50, CEditControl_SetMaxLength, decltype(&CEditControl_SetMaxLength), Original_CEditControl_SetMaxLength,
          CEditControl_SetMaxLength);

}  // namespace s3re::game
