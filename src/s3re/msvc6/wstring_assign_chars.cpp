// std::wstring::assign(const wchar_t* s, n) (wip/dialog-r11), the MSVC 6
// library code with _Grow(n, true) inlined; in its own file next to
// wstring.cpp (the other wstring members).
//
// WString_AssignChars (0x004a0f50; ret 8, EAX = this): n above max_size
//   (0x7ffffffd) -> std::_Xlen 0x61e4fa. _Grow(n, true): a shared buffer
//   (count byte not 0 / 0xff) loses a reference and the fields are cleared
//   when n is 0, else _Copy(n) 0x4289e0; otherwise n 0 -> _Tidy(true)
//   0x4286d0; a capacity above 31 or below n -> _Tidy(true), _Copy(n).
//   Then n characters copied one by one from s, length n, the zero. Called
//   by CLogicThread::ProcessEvents and the game-setup code.

#include "game/call.h"
#include "hooks.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WString_Tidy(WString* self, void* edx, std::uint32_t built);  // msvc6/wstring.cpp
void __cdecl Std_Xlen();                                                      // msvc6/std_xthrow.cpp

namespace {

constexpr std::uintptr_t kTidy = 0x004286d0;  // std::wstring::_Tidy (ours)
constexpr std::uintptr_t kCopy = 0x004289e0;  // std::wstring::_Copy (ours)
constexpr std::uintptr_t kXlen = 0x0061e4fa;  // std::_Xlen (ours)
constexpr std::uint32_t kMaxSize = 0x7ffffffd;
constexpr std::uint32_t kMinSize = 31;  // _MIN_SIZE: a capacity above it is trimmed
constexpr std::uint8_t kFrozen = 0xff;

std::uint8_t& Count(char16_t* ptr) { return WStringBlockOf(ptr).references; }

void Tidy(WString* self) {
    self->Tidy(1);
}
void Copy(WString* self, std::uint32_t n) {
    self->Copy(n);
}

}  // namespace

// Purpose: Sets a wide string to n characters from a buffer.
WString* __fastcall WString_AssignChars(WString* self, void*, const char16_t* s, std::uint32_t n) {
    if (n > kMaxSize) {
        S3RE_CALL(kXlen, Std_Xlen)();
    }
    char16_t* ptr = self->ptr;
    const bool shared = ptr != nullptr && Count(ptr) != 0 && Count(ptr) != kFrozen;
    if (shared) {
        if (n == 0) {
            Count(ptr) = static_cast<std::uint8_t>(Count(ptr) - 1);
            self->ptr = nullptr;
            self->len = 0;
            self->res = 0;
            return self;
        }
        Copy(self, n);
    } else {
        if (n == 0) {
            Tidy(self);
            return self;
        }
        if (self->res > kMinSize || self->res < n) {
            Tidy(self);
            Copy(self, n);
        }
    }
    char16_t* to = self->ptr;
    for (std::uint32_t i = 0; i < n; ++i) {
        to[i] = s[i];
    }
    self->len = n;
    self->ptr[n] = 0;
    return self;
}

using WStringAssignCharsFn = decltype(&WString_AssignChars);
S3RE_HOOK(0x004a0f50, WString_AssignChars, WStringAssignCharsFn, Original_WString_AssignChars, WString_AssignChars);

}  // namespace s3re::msvc6
