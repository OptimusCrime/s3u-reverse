#pragma once

// std::basic_string<unsigned short> (16-bit characters) as compiled into
// S3.EXE by MSVC 6.0: the layout of std::string (string.h) with 16-bit
// characters. The buffer is allocated with the game's operator new as
// (_Res + 2) * 2 bytes: one unused byte, the count byte (0 = unshared,
// 0xFF = frozen), the characters and a terminating zero word; _Ptr points
// 2 bytes into the block, so the count byte is the byte before _Ptr.
// Members are __thiscall in the original, written as __fastcall with a
// dummy EDX (registration.h). Implemented in wstring.cpp.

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
struct WString {
    std::uint8_t allocator;  // empty allocator object, padded to a pointer's alignment
    std::uint8_t pad[3];
    char16_t* ptr;      // _Ptr: characters, or null when empty
    std::uint32_t len;       // _Len
    std::uint32_t res;       // _Res

    // As String's, but the heap block starts a whole character before.
    std::uint8_t& ReferenceCount() const { return WStringBlockOf(ptr).references; }
    void* Block() const { return ptr - 1; }

    // <generated methods: python tools/class_methods.py gen>
    s3re::msvc6::WString* AssignChars(const char16_t* s, std::uint32_t n);
    s3re::msvc6::WString* AssignCopy(const s3re::msvc6::WString* x);
    s3re::msvc6::WString* AssignRepeat(std::uint32_t n, std::uint32_t ch);
    s3re::msvc6::WString* AssignSubstr(const s3re::msvc6::WString* x, std::uint32_t pos, std::uint32_t n);
    std::int32_t CompareChars(std::uint32_t pos, std::uint32_t n0, const char16_t* s, std::uint32_t count) const;
    void Copy(std::uint32_t n);
    s3re::msvc6::WString* CopyConstruct(const s3re::msvc6::WString* x);
    s3re::msvc6::WString* Erase(std::uint32_t pos, std::uint32_t n);
    s3re::msvc6::WString* FromWcs(const char16_t* text, const std::uint8_t* allocator);
    bool Grow(std::uint32_t n, std::uint32_t trim);
    void Split();
    s3re::msvc6::WString* SubstrConstruct(const s3re::msvc6::WString* x, std::uint32_t pos, std::uint32_t n, const std::uint8_t* allocator);
    void Tidy(std::uint32_t built);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(WString) == 16);
static_assert(sizeof(WString) == sizeof(String) && offsetof(WString, ptr) == offsetof(String, ptr));
static_assert(offsetof(WString, len) == offsetof(String, len) && offsetof(WString, res) == offsetof(String, res));

// _Copy(n) (0x004289e0, with its continuation 0x00428a62).
void WString_Copy(WString* self, void* edx, std::uint32_t n);

// _Grow(n, trim) (0x004288a0): false if the string is empty afterwards.
bool WString_Grow(WString* self, void* edx, std::uint32_t n, std::uint32_t trim);

// _Split() (0x00428af0).
void WString_Split(WString* self, void* edx);

// assign(const wstring& x, pos, n) (0x00428400).
WString* WString_AssignSubstr(WString* self, void* edx, const WString* x, std::uint32_t pos,
                              std::uint32_t n);

// The copy constructor wstring(const wstring& x) (0x00534d30), EAX = this.
WString* WString_CopyConstruct(WString* self, void* edx, const WString* x);

// operator+(const wchar_t* text, const wstring& right) (0x005418a0), cdecl,
// the result object first; EAX = result.
WString* WString_ConcatWcsLeft(WString* result, const char16_t* text, const WString* right);

// wstring(const wstring& x, pos, n, const allocator& a) (0x00541410), ret 0x10,
// EAX = this.
WString* WString_SubstrConstruct(WString* self, void* edx, const WString* x, std::uint32_t pos,
                                 std::uint32_t n, const std::uint8_t* allocator);

// erase(pos, n) (0x00428730), EAX = this.
WString* WString_Erase(WString* self, void* edx, std::uint32_t pos, std::uint32_t n);

// wstring(const wchar_t* s, const allocator& a) (0x0053ba60), ret 8,
// EAX = this.
WString* WString_FromWcs(WString* self, void* edx, const char16_t* text, const std::uint8_t* allocator);

// operator+(const wstring& left, const wchar_t* text) (0x00534e50), cdecl,
// the result object first; EAX = result.
WString* WString_ConcatWcs(WString* result, const WString* left, const char16_t* text);

// operator=(const wstring& x) (0x00523a40), ret 4, EAX = this.
WString* WString_AssignCopy(WString* self, void* edx, const WString* x);

// assign(n, ch) (0x00428610), ret 8, EAX = this (wip/dialog-r9).
WString* WString_AssignRepeat(WString* self, void* edx, std::uint32_t n, std::uint32_t ch);

// operator+(const wstring& left, const wstring& right) (0x00429600), cdecl,
// the result object first; EAX = result (wip/dialog-r9).
WString* WString_Concat(WString* result, const WString* left, const WString* right);

}  // namespace s3re::msvc6

#include "msvc6/wstring_methods.h"
