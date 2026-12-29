// std::wstring::assign(const wchar_t* s, n) (wip/dialog-r11), the MSVC 6
// library code with _Grow(n, true) inlined; in its own file next to
// wstring.cpp (the other wstring members).
//
// WString::AssignChars (0x004a0f50; ret 8, EAX = this): n above max_size
//   (0x7ffffffd) -> std::_Xlen 0x61e4fa. _Grow(n, true): a shared buffer
//   (count byte not 0 / 0xff) loses a reference and the fields are cleared
//   when n is 0, else _Copy(n) 0x4289e0; otherwise n 0 -> _Tidy(true)
//   0x4286d0; a capacity above 31 or below n -> _Tidy(true), _Copy(n).
//   Then n characters copied one by one from s, length n, the zero. Called
//   by CLogicThread::ProcessEvents and the game-setup code.

#include "game/call.h"
#include "registration.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here.
void Std_Xlen();                                                      // msvc6/std_xthrow.cpp

namespace {

constexpr std::uint32_t kMaxSize = 0x7ffffffd;
constexpr std::uint32_t kMinSize = 31;  // _MIN_SIZE: a capacity above it is trimmed
constexpr std::uint8_t kFrozen = 0xff;

std::uint8_t& Count(char16_t* ptr) { return WStringBlockOf(ptr).references; }

}  // namespace

// Purpose: Sets a wide string to n characters from a buffer.
WString* WString::AssignChars(const char16_t* s, std::uint32_t n) {
    if (n > kMaxSize) {
        Std_Xlen();
    }
    char16_t* ptr = this->ptr;
    const bool shared = ptr != nullptr && Count(ptr) != 0 && Count(ptr) != kFrozen;
    if (shared) {
        if (n == 0) {
            Count(ptr) = static_cast<std::uint8_t>(Count(ptr) - 1);
            this->ptr = nullptr;
            len = 0;
            res = 0;
            return this;
        }
        Copy(n);
    } else {
        if (n == 0) {
            Tidy(1);
            return this;
        }
        if (res > kMinSize || res < n) {
            Tidy(1);
            Copy(n);
        }
    }
    char16_t* to = this->ptr;
    for (std::uint32_t i = 0; i < n; ++i) {
        to[i] = s[i];
    }
    len = n;
    this->ptr[n] = 0;
    return this;
}

S3RE_METHOD(0x004a0f50, WString::AssignChars);

}  // namespace s3re::msvc6
