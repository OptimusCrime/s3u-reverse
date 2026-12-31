#pragma once

// std::basic_string<unsigned short> (16-bit characters) as compiled into
// S3.EXE by MSVC 6.0: the layout of std::string (string.h) with 16-bit
// characters. The buffer is allocated with the game's operator new as
// (_Res + 2) * 2 bytes: one unused byte, the count byte (0 = unshared,
// 0xFF = frozen), the characters and a terminating zero word; _Ptr points
// 2 bytes into the block, so the count byte is the byte before _Ptr.
// Implemented in wstring.cpp.

#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

// The heap block of a wide string's characters (WString::ptr points at
// `text`): a whole character in front, whose second byte is the count.
struct WStringBlock {
    std::uint8_t unused;
    std::uint8_t references;  // as StringBlock's
    char16_t text[1];
};
inline WStringBlock& WStringBlockOf(char16_t* text) {
    void* const block = text - 1;
    return *static_cast<WStringBlock*>(block);
}

// (Laid out as String in 32 and 64 bits: some code treats both alike.)
struct WString : StandardText<WString, char16_t> {
    char16_t* ptr = nullptr;  // _Ptr: characters, or null when empty
    std::uint32_t len = 0;    // _Len
    std::uint32_t res = 0;    // _Res

    constexpr WString() = default;
    // Of a text (none: empty).
    WString(const char16_t* text) {
        if (text != nullptr) {
            FromWcs(text);
        }
    }
    WString(const WString& other) { AssignSubstr(&other, 0, 0xFFFFFFFFu); }
    WString(WString&& other) noexcept : ptr(other.ptr), len(other.len), res(other.res) { other.Forget(); }
    WString& operator=(const WString& other) { return *AssignSubstr(&other, 0, 0xFFFFFFFFu); }
    WString& operator=(WString&& other) noexcept {
        if (this != &other) {
            TidyFree();
            ptr = other.ptr;
            len = other.len;
            res = other.res;
            other.Forget();
        }
        return *this;
    }
    constexpr ~WString() {
        if (ptr != nullptr) {
            TidyFree();
        }
    }

    // As String's, but the heap block starts a whole character before.
    std::uint8_t& ReferenceCount() const { return WStringBlockOf(ptr).references; }
    void* Block() const { return ptr - 1; }

    // Empty without giving the buffer back (it belongs to another string now).
    void Forget() {
        ptr = nullptr;
        len = 0;
        res = 0;
    }

    WString(const std::u16string& text) : WString(text.data(), text.size()) {}
    WString(const char16_t* text, std::size_t count) { AssignChars(text, static_cast<std::uint32_t>(count)); }
    WString(std::size_t count, char16_t character) { assign(count, character); }

    WString* AssignChars(const char16_t* s, std::uint32_t n);
    WString* AssignRepeat(std::uint32_t n, std::uint32_t ch);
    WString* AssignSubstr(const WString* x, std::uint32_t pos, std::uint32_t n);
    std::int32_t CompareChars(std::uint32_t pos, std::uint32_t n0, const char16_t* s, std::uint32_t count) const;
    void Copy(std::uint32_t n);
    WString* FromWcs(const char16_t* text);
    bool Grow(std::uint32_t n, std::uint32_t trim);
    void Split();
    WString* SubstrConstruct(const WString* x, std::uint32_t pos, std::uint32_t n);
    void Tidy(std::uint32_t built);
    void TidyFree() { Tidy(1); }

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(WString) == 16);
static_assert(sizeof(WString) == sizeof(String) && offsetof(WString, ptr) == offsetof(String, ptr));
static_assert(offsetof(WString, len) == offsetof(String, len) && offsetof(WString, res) == offsetof(String, res));

// _Copy(n) (0x004289e0, with its continuation 0x00428a62).

// _Grow(n, trim) (0x004288a0): false if the string is empty afterwards.

// _Split() (0x00428af0).

// assign(const wstring& x, pos, n) (0x00428400).

// The copy constructor wstring(const wstring& x) (0x00534d30), EAX = this.

// operator+(const wchar_t* text, const wstring& right) (0x005418a0), cdecl,
// the result object first; EAX = result.
WString* WString_ConcatWcsLeft(WString* result, const char16_t* text, const WString* right);

// wstring(const wstring& x, pos, n, const allocator& a) (0x00541410), ret 0x10,
// EAX = this.

// erase(pos, n) (0x00428730), EAX = this.

// wstring(const wchar_t* s, const allocator& a) (0x0053ba60), ret 8,
// EAX = this.

// operator+(const wstring& left, const wchar_t* text) (0x00534e50), cdecl,
// the result object first; EAX = result.
WString* WString_ConcatWcs(WString* result, const WString* left, const char16_t* text);

// operator=(const wstring& x) (0x00523a40), ret 4, EAX = this.

// assign(n, ch) (0x00428610), ret 8, EAX = this (wip/dialog-r9).

// operator+(const wstring& left, const wstring& right) (0x00429600), cdecl,
// the result object first; EAX = result (wip/dialog-r9).
WString* WString_Concat(WString* result, const WString* left, const WString* right);

}  // namespace s3re::msvc6

#include "msvc6/wstring_methods.h"
