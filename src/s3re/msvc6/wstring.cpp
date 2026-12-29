// std::wstring (MSVC 6.0, 16-bit characters) members the UI's edit fields
// use, and allocator<char>::deallocate. Layout as std::string (string.h):
// allocator byte, ptr, len, res; the reference count is the byte right
// before ptr, and the block starts 2 bytes before ptr.
//
// WString_Tidy (0x004286d0; std::wstring::_Tidy(bool built)) ret 4: when
//   built and there is a buffer: a shared one (count not 0 and not frozen
//   0xff) loses a reference, else the block (ptr - 2) is freed; then ptr =
//   len = res = 0. void in the library; EAX is left over (AL = the flag or
//   the new count, or operator delete's), so ours returns nothing.
// WString_CompareChars (0x00429980; compare(pos, n0, const wchar_t* s,
//   count)) ret 0x10: std::_Xran 0x61e646 when pos > len; n = min(len - pos,
//   n0), the first min(n, count) characters compared as unsigned 16-bit
//   values (-1 / 1 at the first difference), then the lengths: n < count
//   -1, n > count 1, else 0. A string without buffer reads from address 0
//   (as the original; only reached with len 0, so nothing is read).
// Allocator_Deallocate (0x00486920; allocator<char>::deallocate(p, n))
//   ret 8: operator delete(p); EAX = its.
// WString_Copy (0x004289e0; _Copy(n), ret 4; the code after its try block
//   is the separate Ghidra function 0x00428a62): capacity n | 31 (n itself
//   if that exceeds max_size 0x7ffffffd); operator new((capacity + 2) * 2),
//   the count clamped at 0 while signed and the doubling wrapping; copies
//   min(len, capacity) characters to block + 2; releases the old buffer
//   (shared: one reference less, else operator delete(ptr - 2)); ptr =
//   block + 2, count byte 0, res = capacity, len = min(old len, capacity),
//   terminating zero. The game's operator new returns null instead of
//   throwing; the copy into a null block (a string with text) then faults
//   before anything is released, and the catch (...) (0x428a38) allocates
//   again with "n + 2" words, where n's argument slot already holds the
//   failed block (0x428a33): capacity 0, the string cut to an empty one
//   (as std::string::_Copy 0x402270; ours: __try/__except, 2026-12-10).
//   The code after the catch runs outside the try (MSVC 6's CatchIt moves
//   the EH state past it): one retry, a second fault goes on (seen at
//   runtime, session 72; ours retried for ever before).
//   Byte 0 of the block stays unwritten.
// WString_Grow (0x004288a0; _Grow(n, trim) ret 8, bool in AL): as
//   std::string::_Grow 0x401f80: std::_Xlen 0x61e4fa above 0x7ffffffd; a
//   shared buffer loses a reference and the string is emptied (n 0, false)
//   or gets its own copy (_Copy(n), true); n 0 frees (trim) or truncates the
//   string (false); with trim a capacity above 31 or below n is freed and
//   reallocated, without trim only a capacity below n.
// WString_Split (0x00428af0; _Split()): a shared buffer loses a reference;
//   the string is emptied and gets a copy of the shared text up to its first
//   zero character (wcslen 0x61fe1b, not the length): _Tidy(true) and, for a
//   non-empty text, _Copy(length). The inlined _Grow's shared-buffer branch
//   re-checks the pointer just set to null (dead).
// WString_AssignSubstr (0x00428400; assign(const wstring& x, pos, n) ret
//   0xc, EAX = this): std::_Xran 0x61e646 when pos > x.len; count =
//   min(x.len - pos, n). x == this: erase(pos + count, npos) then erase(0,
//   pos) (inlined; _Split 0x428af0, the word move 0x418cf0, _Grow(.., 0),
//   _Eos). Else a full copy (count > 0 and == x.len) of a buffer whose count
//   byte is below 0xfe is shared (x without buffer: the static empty string
//   0x655dc8, whose count byte 0x655dc7 is then incremented); otherwise the
//   inlined _Grow(count, true) and a copy of the characters.
// WString_CopyConstruct (0x00534d30; wstring(const wstring& x) ret 4, EAX =
//   this; was std::wstring::wstring_copy; wip/logic-r4): the allocator byte
//   from x, ptr = len = res = 0, then the inlined assign(x, 0, npos) (its
//   self-assignment branch can't run for a constructor).
// WString_ConcatWcsLeft (0x005418a0; operator+(const wchar_t*, const
//   wstring&), cdecl with the result first, EAX = result; was
//   std::wstring::concat_wcs_left; wip/logic-r4): a local wstring (allocator
//   byte = the text pointer's low byte, the compiler's empty allocator
//   argument) gets the text (wcslen 0x61fe1b, _Grow(n, true), UI_CopyWords
//   0x418fb0, _Eos) and the inlined append(right): _Xlen when the new length
//   reaches npos, _Grow(len + n, false), the words, length and terminator;
//   then the result is constructed from it (allocator byte copied,
//   assign(local, 0, -1) 0x428400) and the local destroyed (inlined).
// WString_SubstrConstruct (0x00541410; wstring(const wstring& x, pos, n,
//   const allocator&) ret 0x10, EAX = this; was std::wstring::wstring_substr;
//   wip/logic-r4): the allocator byte from the allocator argument, ptr =
//   len = res = 0, then the inlined assign(x, pos, n) (its own _Xran check
//   first; the self-assignment branch can't run for a constructor).
//   ShowTutorialText cuts the lines with it.
// WString_Erase (0x00428730; erase(pos, n) ret 8, EAX = this; wip/logic-r4):
//   std::_Xran when pos > len; then an inlined _Split that differs from
//   0x428af0: a shared buffer loses a reference, the string is emptied,
//   and with _Grow(wcslen(text), true) (wcslen through the CRT's 0x61fe1b)
//   the text is copied back (UI_CopyWords 0x418fb0, _Eos 0x428880); n is
//   clamped to len - pos; for n > 0 the tail moves down (word copy,
//   backwards if the ranges overlap that way, which they can't), _Xlen
//   above 0x7ffffffd, and the inlined _Grow(len - n, false): a shared
//   buffer is emptied for 0 (one reference less, _Tidy(false) 0x4286d0) or
//   copied (_Copy), an own one truncated for 0 or grown (_Copy) when its
//   capacity is below the new length; then len and the terminating zero.

// WString_FromWcs (0x0053ba60; wstring(const wchar_t* s, const allocator&)
//   ret 8, EAX = this; wip/logic-r8): the allocator byte from the argument,
//   ptr = len = res = 0, wcslen 0x61fe1b (_Xlen above 0x7ffffffd), then the
//   inlined _Grow(n, true) of the empty string: _Tidy(true), for n > 0
//   _Copy(n), the words, length and terminator.
// WString_ConcatWcs (0x00534e50; operator+(const wstring&, const wchar_t*),
//   cdecl with the result first, EAX = result; wip/logic-r8): a local copy
//   of the left side (its allocator byte, assign(left, 0, npos)), the
//   inlined append(text) (_Xlen when the new length reaches 2^32 - 1,
//   _Grow(len + n, false), the words), the result assigned from the local
//   (0x428400) and the local freed (inlined).
// WString_AssignCopy (0x00523a40; operator=(const wstring&) ret 4, EAX =
//   this; wip/logic-r8): the inlined assign(x, 0, npos) as in 0x428400,
//   except that the copying branch calls _Grow(n, true) 0x4288a0.
// WString_AssignRepeat (0x00428610; assign(n, ch) ret 8, EAX = this;
//   wip/dialog-r9): std::_Xlen for n == npos (the global 0x655dcc) and for
//   n > 0x7ffffffd; then the inlined _Grow(n, true): a shared buffer loses
//   a reference and the string is emptied (n 0) or gets its own copy
//   (_Copy(n)); an own one: n 0 _Tidy(true) 0x4286d0 and return; a
//   capacity above 31 or below n _Tidy(true) + _Copy(n). Then n copies of
//   the character's low 16 bits, len = n and the terminating zero.
// WString_Concat (0x00429600; operator+(const wstring&, const wstring&),
//   cdecl with the result first, EAX = result; wip/dialog-r9): as
//   WString_ConcatWcs, with the right side's length (min with the literal
//   -1) and its words (or the static empty string's) copied by
//   UI_CopyWords 0x418fb0.
// WString_MaxSize (0x004289d0; max_size(), thiscall, final round s3; was
//   UI_sub_4289d0): mov eax, 7FFFFFFDh; ret (6 bytes, nop padding, which
//   Detours uses). Its one caller is the wstring code at 0x42855a, which
//   throws std::_Xlen above it.

#include "common/word_size.h"
#include "msvc6/catch_match.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/not_in_64bit.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "game/framework/framework_layout.h"

#include "game/call.h"
#include "game/tables.h"

#include "hooks.h"
#include "msvc6/leftover_register.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall std_wstring_Eos(msvc6::WString* self, void* edx, std::uint32_t n);  // framework/framework_small.cpp
char16_t* __fastcall UI_MoveWords(char16_t* to, const char16_t* from,
                                       std::uint32_t count);  // ui/ui_control_members.cpp
char16_t* __fastcall UI_CopyWords_418fb0(char16_t* to, const char16_t* from,
                                             std::uint32_t count);  // framework/framework_small.cpp
}  // namespace s3re::game

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl Std_Xlen();                                                      // msvc6/std_xthrow.cpp
void __cdecl Std_Xran();                                                      // msvc6/std_xthrow.cpp
std::size_t __cdecl Crt_wcslen(const char16_t* text);                          // msvc6/crt_misc.cpp
void __fastcall WString_Tidy(WString* self, void* edx, std::uint32_t built);  // below

namespace {

constexpr std::uint8_t kFrozen = 0xFF;
constexpr std::uint8_t kMaxShared = 0xFE;        // a buffer with this count or more is copied, not shared
constexpr std::uint32_t kMaxSize = 0x7FFFFFFDu;  // max_size() (0x004289d0)
constexpr std::uint32_t kMinSize = 31;

std::uint8_t& RefCount(char16_t* ptr) {
    return WStringBlockOf(ptr).references;
}

void GameXran() {
    S3RE_CALL(0x0061e646, Std_Xran)();
}

void GameXlen() {
    S3RE_CALL(0x0061e4fa, Std_Xlen)();
}

bool IsShared(char16_t* ptr) {
    if (ptr == nullptr) {
        return false;
    }
    const std::uint8_t count = RefCount(ptr);
    return count != 0 && count != kFrozen;
}

// c_str(): the static empty string for a string without buffer.
char16_t* CStr(const WString* s) {
    return s->ptr != nullptr ? s->ptr : game::g_wstringNullBuffer.get();
}

void* BlockOf(char16_t* ptr) {
    return ptr - 1;  // the block starts 2 bytes before the characters
}

void CopyWords(char16_t* to, const char16_t* from, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {
        to[i] = from[i];
    }
}

// The inlined _Tidy(true): one reference less of a shared buffer, else free
// it; then empty.
void ReleaseAndClear(WString* s) {
    if (s->ptr != nullptr) {
        if (IsShared(s->ptr)) {
            --RefCount(s->ptr);
        } else {
            GameOperatorDelete(BlockOf(s->ptr));
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// Calls of the other members through their S3.EXE addresses (ours in the
// game).
void CallTidy(WString* s, std::uint32_t built) {
    s->Tidy(built);
}
void CallCopy(WString* s, std::uint32_t n) {
    s->Copy(n);
}
bool CallGrow(WString* s, std::uint32_t n, std::uint32_t trim) {
    return s->Grow(n, trim);
}
void CallSplit(WString* s) {
    s->Split();
}
void CallEos(WString* s, std::uint32_t n) {
    S3RE_CALL(0x00428880, game::std_wstring_Eos)(s, nullptr, n);
}
// UI_MoveWords 0x418cf0 (fastcall: to, from; count on the stack).
void CallMoveWords(char16_t* to, const char16_t* from, std::uint32_t count) {
    S3RE_CALL(0x00418cf0, game::UI_MoveWords)(to, from, count);
}

// The inlined erase(p0, m) of assign's self-assignment (0x428433..0x428490
// with the _Xran check, `checked`, and 0x428490..0x4284d7 without).
void EraseWords(WString* self, std::uint32_t p0, std::uint32_t m, bool checked) {
    if (checked && self->len < p0) {
        GameXran();
    }
    CallSplit(self);
    const std::uint32_t rest = self->len - p0;
    if (rest < m) {
        m = rest;
    }
    if (m == 0) {
        return;
    }
    CallMoveWords(self->ptr + p0, self->ptr + p0 + m, rest - m);
    const std::uint32_t n = self->len - m;
    if (CallGrow(self, n, 0)) {
        CallEos(self, n);
    }
}

}  // namespace

// Purpose: Releases a wide string's buffer (its destructor and reassignment
// code): drops one reference of a shared buffer, frees an own one.
void __fastcall WString_Tidy(WString* self, void* /*edx*/, std::uint32_t built) {
    if (static_cast<std::uint8_t>(built) != 0 && self->ptr != nullptr) {
        const std::uint8_t count = RefCount(self->ptr);
        if (count != 0 && count != kFrozen) {
            RefCount(self->ptr) = static_cast<std::uint8_t>(count - 1);
        } else {
            GameOperatorDelete(self->Block());
        }
    }
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
}

// Purpose: Compares part of a wide string with wide characters (the edit
// field and the game launch dialog's chat).
std::int32_t __fastcall WString_CompareChars(const WString* self, void* /*edx*/, std::uint32_t pos, std::uint32_t n0,
                                             const char16_t* s, std::uint32_t count) {
    if (self->len < pos) {
        GameXran();
    }
    std::uint32_t n = self->len - pos;
    if (n0 < n) {
        n = n0;
    }
    const std::uint32_t common = n < count ? n : count;
    const char16_t* chars = self->ptr != nullptr ? self->ptr + pos : nullptr;
    for (std::uint32_t i = 0; i < common; ++i) {
        if (chars[i] != s[i]) {
            return chars[i] < s[i] ? -1 : 1;
        }
    }
    if (n < count) {
        return -1;
    }
    return n != count ? 1 : 0;
}

// Purpose: allocator<char>::deallocate: frees a block (the game setup
// dialog's text buffers).
std::uint32_t __fastcall Allocator_Deallocate(void* /*self*/, void* /*edx*/, void* p, std::uint32_t /*n*/) {
    return GameOperatorDelete(p);
}

using WStringTidyFn = decltype(&WString_Tidy);
S3RE_HOOK(0x004286d0, WString_Tidy, WStringTidyFn, Original_WString_Tidy, WString_Tidy);

using WStringMaxSizeFn = void (*)();

// Purpose: Standard wide-string helper: the longest possible text length
// (kMaxSize). The original's instructions, naked (fix wip/l3: a C++ body
// may change ECX, EDX or the flags, which the `mov` leaves).
[[noreturn]] void WString_MaxSize() { NotIn64Bit("WString_MaxSize"); }
static_assert(kMaxSize == 0x7FFFFFFDu);

S3RE_HOOK_NAKED(0x004289d0, WString_MaxSize, WStringMaxSizeFn, Original_WString_MaxSize, WString_MaxSize);

// WString_Destroy (0x00409a50; b2-part2, a start Ghidra missed): the
// out-of-line ~wstring (the eh vector destructor iterators of DrawData's
// and CLogicThread's message lines, unwind funclets): _Tidy(true) inlined.
// EAX not read.

// Purpose: Destructor of a wide string (the console's and the logic
// thread's message lines).
void __fastcall WString_Destroy(WString* self, void* edx) {
    WString_Tidy(self, edx, 1);
}

using WStringDestroyFn = decltype(&WString_Destroy);
S3RE_HOOK(0x00409a50, WString_Destroy, WStringDestroyFn, Original_WString_Destroy, WString_Destroy);
using WStringCompareCharsFn = decltype(&WString_CompareChars);
S3RE_HOOK(0x00429980, WString_CompareChars, WStringCompareCharsFn, Original_WString_CompareChars,
          WString_CompareChars);
using DeallocateFn = decltype(&Allocator_Deallocate);
S3RE_HOOK(0x00486920, Allocator_Deallocate, DeallocateFn, Original_Allocator_Deallocate, Allocator_Deallocate);

S3RE_HOOK(0x004289e0, WString_Copy, WStringCopyFn, Original_WString_Copy, WString_Copy);

namespace {

std::uint32_t CopyBytes(std::uint32_t capacity) {
    std::int32_t words = static_cast<std::int32_t>(capacity + 2);
    if (words < 0) {
        words = 0;  // the allocator's "negative count" check
    }
    return static_cast<std::uint32_t>(words) * 2;
}

// 0x428a62..: the text moved into `block`, the old buffer released.
void MoveInto(WString* self, char16_t* block, std::uint32_t capacity) {
    const std::uint32_t oldLength = self->len;
    if (oldLength > 0) {
        CopyWords(block + 1, self->ptr, oldLength > capacity ? capacity : oldLength);
    }
    ReleaseAndClear(self);
    self->ptr = block + 1;
    RefCount(self->ptr) = 0;
    self->res = capacity;
    const std::uint32_t length = oldLength > capacity ? capacity : oldLength;
    self->len = length;
    self->ptr[length] = 0;
}

constexpr int kCatchAll = 1;  // EXCEPTION_EXECUTE_HANDLER: MSVC 6's catch (...)

// The try block's part after the allocation; false: the catch (...) ran.
bool MoveIntoCatching(WString* self, char16_t* block, std::uint32_t capacity) {
    S3RE_TRY_CATCH {
        MoveInto(self, block, capacity);
    } S3RE_CATCH(kCatchAll) {
        return false;
    } S3RE_CATCH_END
    return true;
}

}  // namespace

// Purpose: Standard wide-string helper: moves the text into a new buffer of
// its own with room for n characters (rounded up to 31).
void __fastcall WString_Copy(WString* self, void* /*edx*/, std::uint32_t n) {
    std::uint32_t capacity = n | kMinSize;
    if (capacity > kMaxSize) {
        capacity = n;
    }
    auto* block = static_cast<char16_t*>(GameOperatorNew(CopyBytes(capacity)));
    if (!MoveIntoCatching(self, block, capacity)) {
        // The catch (...): the failed block's address (0) is the new
        // capacity (header comment). Then the code after the try block,
        // outside it: a second fault goes on to the caller.
        capacity = PointerLeftover(block);
        block = static_cast<char16_t*>(GameOperatorNew(CopyBytes(capacity)));
        MoveInto(self, block, capacity);
    }
}

S3RE_HOOK(0x004288a0, WString_Grow, WStringGrowFn, Original_WString_Grow, WString_Grow);

// Purpose: Standard wide-string helper: before a wide string is overwritten,
// makes sure it has an unshared buffer with room for n characters (or
// empties it for 0).
bool __fastcall WString_Grow(WString* self, void* /*edx*/, std::uint32_t n, std::uint32_t trim) {
    if (n > kMaxSize) {
        GameXlen();
    }
    if (IsShared(self->ptr)) {
        if (n == 0) {
            --RefCount(self->ptr);
            self->ptr = nullptr;
            self->len = 0;
            self->res = 0;
            return false;
        }
        CallCopy(self, n);
        return true;
    }
    const bool trimming = static_cast<std::uint8_t>(trim) != 0;
    if (n == 0) {
        if (trimming) {
            ReleaseAndClear(self);
        } else if (self->ptr != nullptr) {
            self->len = 0;
            self->ptr[0] = 0;
        }
        return false;
    }
    if (trimming) {
        if (self->res > kMinSize || self->res < n) {
            ReleaseAndClear(self);
            CallCopy(self, n);
        }
    } else if (self->res < n) {
        CallCopy(self, n);
    }
    return true;
}

S3RE_HOOK(0x00428af0, WString_Split, WStringSplitFn, Original_WString_Split, WString_Split);

// Purpose: Standard wide-string helper: a wide string that shares its
// buffer with copies gets its own copy of the text before it is changed.
void __fastcall WString_Split(WString* self, void* /*edx*/) {
    if (!IsShared(self->ptr)) {
        return;
    }
    const char16_t* shared = self->ptr;
    --RefCount(self->ptr);
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
    std::uint32_t length = 0;  // wcslen (0x61fe1b)
    while (shared[length] != 0) {
        ++length;
    }
    if (length > kMaxSize) {
        GameXlen();
    }
    CallTidy(self, 1);
    if (length == 0) {
        return;
    }
    CallCopy(self, length);
    CopyWords(self->ptr, shared, length);
    self->len = length;
    self->ptr[length] = 0;
}

S3RE_HOOK(0x00534d30, WString_CopyConstruct, WStringCopyConstructFn, Original_WString_CopyConstruct,
          WString_CopyConstruct);

// Purpose: Standard wide string: the copy constructor (shares the other's
// buffer where it can).
WString* __fastcall WString_CopyConstruct(WString* self, void* /*edx*/, const WString* x) {
    self->allocator = x->allocator;
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
    self->AssignSubstr(x, 0, game::g_wstringNpos);
    return self;
}

S3RE_HOOK(0x005418a0, WString_ConcatWcsLeft, WStringConcatWcsLeftFn, Original_WString_ConcatWcsLeft,
          WString_ConcatWcsLeft);

// Purpose: Standard wide string: text + string as a new string (the chat
// prompt in front of the input).
WString* __cdecl WString_ConcatWcsLeft(WString* result, const char16_t* text, const WString* right) {
    const auto copyWords = S3RE_CALL(0x00418fb0, game::UI_CopyWords_418fb0);
    WString local{};
    local.allocator = msvc6::AllocatorByteFrom(text);
    const auto textLength =
        static_cast<std::uint32_t>(S3RE_CALL(0x0061fe1b, Crt_wcslen)(text));
    if (CallGrow(&local, textLength, 1)) {
        copyWords(local.ptr, text, textLength);
        CallEos(&local, textLength);
    }
    const std::uint32_t n = right->len;  // (min(len, npos) with the literal -1)
    if (0xFFFFFFFFu - local.len <= n) {
        GameXlen();
    }
    if (n > 0) {
        const std::uint32_t length = local.len + n;
        if (CallGrow(&local, length, 0)) {
            copyWords(local.ptr + local.len, CStr(right), n);
            local.len = length;
            local.ptr[length] = 0;
        }
    }
    result->allocator = local.allocator;
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    result->AssignSubstr(&local, 0, 0xFFFFFFFFu);
    if (local.ptr != nullptr) {
        if (IsShared(local.ptr)) {
            --RefCount(local.ptr);
        } else {
            GameOperatorDelete(BlockOf(local.ptr));
        }
    }
    return result;
}

S3RE_HOOK(0x00541410, WString_SubstrConstruct, WStringSubstrConstructFn, Original_WString_SubstrConstruct,
          WString_SubstrConstruct);

// Purpose: Standard wide string: constructs a string from part of another
// (the tutorial text's lines).
WString* __fastcall WString_SubstrConstruct(WString* self, void* /*edx*/, const WString* x, std::uint32_t pos,
                                            std::uint32_t n, const std::uint8_t* allocator) {
    self->allocator = *allocator;
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
    if (x->len < pos) {
        GameXran();
    }
    self->AssignSubstr(x, pos, n);
    return self;
}

S3RE_HOOK(0x00428730, WString_Erase, WStringEraseFn, Original_WString_Erase, WString_Erase);

// Purpose: Standard wide string: removes n characters at pos (the chat
// input's backspace and the message lines).
WString* __fastcall WString_Erase(WString* self, void* /*edx*/, std::uint32_t pos, std::uint32_t n) {
    if (self->len < pos) {
        GameXran();
    }
    char16_t* const shared = self->ptr;
    if (IsShared(shared)) {
        --RefCount(shared);
        self->ptr = nullptr;
        self->len = 0;
        self->res = 0;
        const auto length =
            static_cast<std::uint32_t>(S3RE_CALL(0x0061fe1b, Crt_wcslen)(shared));
        if (CallGrow(self, length, 1)) {
            S3RE_CALL(0x00418fb0, game::UI_CopyWords_418fb0)(self->ptr, shared, length);
            CallEos(self, length);
        }
    }
    const std::uint32_t rest = self->len - pos;
    if (rest < n) {
        n = rest;
    }
    if (n == 0) {
        return self;
    }
    std::uint32_t tail = rest - n;
    const char16_t* from = self->ptr + pos + n;
    char16_t* to = self->ptr + pos;
    if (from < to && to < from + tail) {
        // (backwards; the source lies above the target, so never taken)
        from += tail;
        to += tail;
        while (tail-- > 0) {
            *--to = *--from;
        }
    } else {
        while (tail-- > 0) {
            *to++ = *from++;
        }
    }
    const std::uint32_t length = self->len - n;
    if (length > kMaxSize) {
        GameXlen();
    }
    if (IsShared(self->ptr)) {
        if (length == 0) {
            --RefCount(self->ptr);
            CallTidy(self, 0);
            return self;
        }
        CallCopy(self, length);
    } else if (length == 0) {
        if (self->ptr != nullptr) {
            self->len = 0;
            self->ptr[0] = 0;
        }
        return self;
    } else if (self->res < length) {
        CallCopy(self, length);
    }
    self->len = length;
    self->ptr[length] = 0;
    return self;
}

S3RE_HOOK(0x00428400, WString_AssignSubstr, WStringAssignSubstrFn, Original_WString_AssignSubstr,
          WString_AssignSubstr);

// Purpose: Standard wide string: sets a wide string to (part of) another
// one; a full copy shares the other's buffer instead of copying it. The
// game setup copies the players' 16-bit names with it.
WString* __fastcall WString_AssignSubstr(WString* self, void* /*edx*/, const WString* x, std::uint32_t pos,
                                         std::uint32_t n) {
    if (x->len < pos) {
        GameXran();
    }
    std::uint32_t count = x->len - pos;
    if (n < count) {
        count = n;
    }
    if (self == x) {
        EraseWords(self, pos + count, game::g_wstringNpos, true);
        EraseWords(self, 0, pos, false);
        return self;
    }
    if (count > 0 && count == x->len && RefCount(CStr(x)) < kMaxShared) {
        ReleaseAndClear(self);
        self->ptr = CStr(x);
        self->len = x->len;
        self->res = x->res;
        ++RefCount(self->ptr);
        return self;
    }
    // The inlined _Grow(count, true) (0x428558..0x4285c7).
    if (count > kMaxSize) {
        GameXlen();
    }
    if (IsShared(self->ptr)) {
        if (count == 0) {
            --RefCount(self->ptr);
            CallTidy(self, 0);
            return self;
        }
        CallCopy(self, count);
    } else if (count == 0) {
        CallTidy(self, 1);
        return self;
    } else if (self->res > kMinSize || self->res < count) {
        CallTidy(self, 1);
        CallCopy(self, count);
    }
    CopyWords(self->ptr, CStr(x) + pos, count);
    self->len = count;
    self->ptr[count] = 0;
    return self;
}

namespace {

// wcslen through the CRT's 0x61fe1b, as the original calls it.
std::uint32_t GameWcslen(const char16_t* text) {
    return static_cast<std::uint32_t>(S3RE_CALL(0x0061fe1b, Crt_wcslen)(text));
}

}  // namespace

S3RE_HOOK(0x0053ba60, WString_FromWcs, WStringFromWcsFn, Original_WString_FromWcs, WString_FromWcs);

// Purpose: Standard wide string: constructs a string from a zero-terminated
// wide text (the logic thread's chat and tutorial texts).
WString* __fastcall WString_FromWcs(WString* self, void* /*edx*/, const char16_t* text,
                                    const std::uint8_t* allocator) {
    self->allocator = *allocator;
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;
    const std::uint32_t length = GameWcslen(text);
    if (length > kMaxSize) {
        GameXlen();
    }
    // The inlined _Grow(length, true) of the still empty string (its
    // shared-buffer branch 0x53baa5..0x53bac6 can't run): _Tidy(true), and
    // for a text a new buffer.
    CallTidy(self, 1);
    if (length == 0) {
        return self;
    }
    CallCopy(self, length);
    CopyWords(self->ptr, text, length);
    self->len = length;
    self->ptr[length] = 0;
    return self;
}

S3RE_HOOK(0x00534e50, WString_ConcatWcs, WStringConcatWcsFn, Original_WString_ConcatWcs, WString_ConcatWcs);

// Purpose: Standard wide string: string + text as a new string.
WString* __cdecl WString_ConcatWcs(WString* result, const WString* left, const char16_t* text) {
    WString local{};
    local.allocator = left->allocator;
    local.AssignSubstr(left, 0, game::g_wstringNpos);
    // The inlined append(text).
    const std::uint32_t n = GameWcslen(text);
    if (0xFFFFFFFFu - local.len <= n) {
        GameXlen();
    }
    if (n > 0) {
        const std::uint32_t length = local.len + n;
        if (CallGrow(&local, length, 0)) {
            CopyWords(local.ptr + local.len, text, n);
            local.len = length;
            local.ptr[length] = 0;
        }
    }
    result->allocator = local.allocator;
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    result->AssignSubstr(&local, 0, game::g_wstringNpos);
    if (local.ptr != nullptr) {
        if (IsShared(local.ptr)) {
            --RefCount(local.ptr);
        } else {
            GameOperatorDelete(BlockOf(local.ptr));
        }
    }
    return result;
}

S3RE_HOOK(0x00523a40, WString_AssignCopy, WStringAssignCopyFn, Original_WString_AssignCopy, WString_AssignCopy);

// Purpose: Standard wide string: assignment from another string (shares
// its buffer where it can).
WString* __fastcall WString_AssignCopy(WString* self, void* /*edx*/, const WString* x) {
    // The inlined assign(x, 0, npos).
    std::uint32_t count = x->len;
    if (game::g_wstringNpos < count) {
        count = game::g_wstringNpos;
    }
    if (self == x) {
        EraseWords(self, count, game::g_wstringNpos, true);
        EraseWords(self, 0, 0, false);
        return self;
    }
    if (count > 0 && count == x->len && RefCount(CStr(x)) < kMaxShared) {
        ReleaseAndClear(self);
        self->ptr = CStr(x);
        self->len = x->len;
        self->res = x->res;
        ++RefCount(self->ptr);
        return self;
    }
    if (CallGrow(self, count, 1)) {
        CopyWords(self->ptr, CStr(x), count);
        self->len = count;
        self->ptr[count] = 0;
    }
    return self;
}

S3RE_HOOK(0x00428610, WString_AssignRepeat, WStringAssignRepeatFn, Original_WString_AssignRepeat,
          WString_AssignRepeat);

// Purpose: Standard wide string: assign(n, ch), the string becomes n copies
// of one character (the edit field's password stars, probably).
WString* __fastcall WString_AssignRepeat(WString* self, void* /*edx*/, std::uint32_t n, std::uint32_t ch) {
    if (n == game::g_wstringNpos) {
        GameXlen();
    }
    if (n > kMaxSize) {
        GameXlen();
    }
    // The inlined _Grow(n, true).
    if (IsShared(self->ptr)) {
        if (n == 0) {
            --RefCount(self->ptr);
            self->ptr = nullptr;
            self->len = 0;
            self->res = 0;
            return self;
        }
        CallCopy(self, n);
    } else if (n == 0) {
        CallTidy(self, 1);
        return self;
    } else if (self->res > kMinSize || self->res < n) {
        CallTidy(self, 1);
        CallCopy(self, n);
    }
    char16_t* to = self->ptr;
    for (std::uint32_t i = 0; i < n; ++i) {
        to[i] = static_cast<char16_t>(ch);
    }
    self->len = n;
    self->ptr[n] = 0;
    return self;
}

S3RE_HOOK(0x00429600, WString_Concat, WStringConcatFn, Original_WString_Concat, WString_Concat);

// Purpose: Standard wide string: string + string as a new string.
WString* __cdecl WString_Concat(WString* result, const WString* left, const WString* right) {
    const auto copyWords = S3RE_CALL(0x00418fb0, game::UI_CopyWords_418fb0);  // UI_CopyWords
    WString local{};
    local.allocator = left->allocator;
    local.AssignSubstr(left, 0, game::g_wstringNpos);
    // The inlined append(right): n = min(right.len, npos) with the literal -1.
    const std::uint32_t n = right->len;
    if (0xFFFFFFFFu - local.len <= n) {
        GameXlen();
    }
    if (n > 0) {
        const std::uint32_t length = local.len + n;
        if (CallGrow(&local, length, 0)) {
            copyWords(local.ptr + local.len, CStr(right), n);
            local.len = length;
            local.ptr[length] = 0;
        }
    }
    result->allocator = local.allocator;
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    result->AssignSubstr(&local, 0, game::g_wstringNpos);
    if (local.ptr != nullptr) {
        if (IsShared(local.ptr)) {
            --RefCount(local.ptr);
        } else {
            GameOperatorDelete(BlockOf(local.ptr));
        }
    }
    return result;
}

}  // namespace s3re::msvc6
