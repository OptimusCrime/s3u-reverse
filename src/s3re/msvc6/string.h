#pragma once

// std::basic_string<char> as compiled into S3.EXE by MSVC 6.0 (Dinkumware STL).
//
// Game objects embed this layout directly, so code that touches game data must
// use it as-is rather than a modern std::string. The buffer is reference
// counted: the byte before _Ptr holds the count (0 = unshared, 0xFF = frozen,
// never shared; copies of a string share its buffer while the count is below
// 0xFE). The buffer is allocated with the game's operator new as _Res + 2
// bytes: count byte, characters, terminating zero.
//
// The functions below are the out-of-line members S3.EXE contains (MSVC 6.0
// inlined most of the others into their callers). Member functions are
// __thiscall in the original; they are written as __fastcall with a dummy EDX
// parameter (see registration.h). Arguments the original reads as bool are passed as
// dwords; only the low byte counts.
//
// Exceptions: where the original calls std::_Xlen (0x61e4fa, "string too
// long") or std::_Xran (0x61e646, "invalid position"), ours calls the same
// game functions, which throw the game's C++ exception. The original's
// exception-handling frames free the temporaries of string_from_cstr,
// string_concat_cstr and operator+ during unwinding; ours have none, so on
// such an error the temporaries leak. That only differs on paths where the
// game is about to report a fatal error.

#include "game/call.h"

#include <cstdint>

namespace s3re::msvc6 {

// The heap block of a string's characters (String::ptr points at `text`).
struct StringBlock {
    std::uint8_t references;  // the other strings that share it (0xff: frozen, never shared)
    char text[1];
};
inline StringBlock& StringBlockOf(char* text) {
    void* const block = text - 1;
    return *static_cast<StringBlock*>(block);
}

struct String {
    std::uint8_t allocator;  // empty allocator object, padded to 4 bytes
    char* ptr;               // _Ptr: characters, or null when empty
    std::uint32_t len;       // _Len: length, excluding the terminating zero
    std::uint32_t res;       // _Res: capacity, excluding the terminating zero

    // The byte before the characters counts the other strings that share the
    // buffer (0xff: frozen); the heap block starts there. Only with a buffer.
    std::uint8_t& ReferenceCount() const { return StringBlockOf(ptr).references; }
    void* Block() const { return ptr - 1; }

    // <generated methods: python tools/class_methods.py gen>
    s3re::msvc6::String* AppendSubstr(const s3re::msvc6::String* x, std::uint32_t pos, std::uint32_t n);
    s3re::msvc6::String* AssignChars(const char* s, std::uint32_t n);
    s3re::msvc6::String* AssignRepeat(std::uint32_t n, std::uint32_t c);
    s3re::msvc6::String* AssignSubstr(const s3re::msvc6::String* x, std::uint32_t pos, std::uint32_t n);
    s3re::msvc6::String* AssignText(const char* s);
    s3re::msvc6::String* AssignTextOrEmpty(const char* s);
    char* At(std::uint32_t pos);
    const char* CStr() const;
    std::int32_t CompareChars(std::uint32_t pos, std::uint32_t n0, const char* s, std::uint32_t count) const;
    std::int32_t Compare(const s3re::msvc6::String* other) const;
    std::int32_t CompareText(const char* s) const;
    void Copy(std::uint32_t n);
    s3re::msvc6::String* Default(const std::uint8_t* allocator);
    void Destroy();
    void Eos(std::uint32_t n);
    s3re::msvc6::String* Erase(std::uint32_t pos, std::uint32_t n);
    std::uint32_t Find(const char* s, std::uint32_t pos, std::uint32_t n) const;
    void Freeze();
    s3re::msvc6::String* FromChars(const char* s, std::uint32_t n);
    s3re::msvc6::String* FromRepeat(std::uint32_t n, std::uint32_t c, const std::uint8_t* allocator);
    s3re::msvc6::String* FromSubstr(const s3re::msvc6::String* x, std::uint32_t pos, std::uint32_t n, const std::uint8_t* allocator);
    s3re::msvc6::String* FromSubstrDefault(const s3re::msvc6::String* x, std::uint32_t pos, std::uint32_t n);
    s3re::msvc6::String* FromText(const char* s, const std::uint8_t* allocator);
    bool Grow(std::uint32_t n, std::uint32_t trim);
    const char* IndexConst(std::uint32_t pos) const;
    std::uint32_t MaxSize() const;
    void Split();
    void Tidy(std::uint32_t built);
    void TidyFree();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(String) == 16, "must match the MSVC 6.0 layout");

// _Eos(n): set the length to n and write the terminating zero (0x00401f60).
void String_Eos(String* self, void* edx, std::uint32_t n);

// _Tidy(built) (0x00402170): release the buffer if `built`, then empty.
void String_Tidy(String* self, void* edx, std::uint32_t built);

// _Tidy(true) without the argument (0x00401d20).
void String_TidyFree(String* self, void* edx);

// max_size() (0x00402260): 0xFFFFFFFD.
std::uint32_t String_MaxSize(const String* self, void* edx);

// _Copy(n) (0x00402270): move the text into a new, unshared buffer of
// capacity n | 31.
void String_Copy(String* self, void* edx, std::uint32_t n);

// _Grow(n, trim) (0x00401f80): make room for n characters in an unshared
// buffer; false if the string is empty afterwards (n == 0).
bool String_Grow(String* self, void* edx, std::uint32_t n, std::uint32_t trim);

// _Split() (0x004020a0): give a shared string its own copy of the text.
void String_Split(String* self, void* edx);

// assign(const char* s, n) (0x004021c0).
String* String_AssignChars(String* self, void* edx, const char* s, std::uint32_t n);

// assign(const string& x, pos, n) (0x00401d60).
String* String_AssignSubstr(String* self, void* edx, const String* x, std::uint32_t pos,
                            std::uint32_t n);

// The destructor (0x00401b60): erase(), then _Tidy(true).
void String_Destroy(String* self, void* edx);

// Constructor from (const char* s, n) (0x00401a10).
String* String_FromChars(String* self, void* edx, const char* s, std::uint32_t n);

// Default constructor with an allocator (0x00407880).
String* String_Default(String* self, void* edx, const std::uint8_t* allocator);

// operator+(const string& left, const char* right) (0x00402380), __cdecl
// with the result object as hidden first argument.
String* String_PlusChars(String* result, const String* left, const char* right);

// Constructs `self` as left + right, or as a copy of left when right is null
// (0x00401c70). A compiler-generated __fastcall helper: ECX = self,
// EDX = left, right on the stack.
String* String_ConcatChars(String* self, const String* left, const char* right);
// The same helper compiled a second time into Dirk\GameParams.cpp's unit
// (0x00437480, byte-identical apart from its addresses).
String* String_ConcatChars2(String* self, const String* left, const char* right);

// --- Batch 22: the other out-of-line members ------------------------------

// string(const string& x, pos, n, const allocator&) (0x004078a0).
String* String_FromSubstr(String* self, void* edx, const String* x, std::uint32_t pos,
                          std::uint32_t n, const std::uint8_t* allocator);

// string(const string& x, pos, n) with the default allocator (0x00408cc0):
// the same as String_FromSubstr, but the allocator byte is the low byte of
// x's address (the compiler let the empty allocator argument share the
// stack slot of x). thiscall, ret 0Ch.
String* String_FromSubstrDefault(String* self, void* edx, const String* x, std::uint32_t pos,
                                 std::uint32_t n);

// string(const char* s, const allocator&) (0x00407a50).
String* String_FromText(String* self, void* edx, const char* s,
                        const std::uint8_t* allocator);

// string(n, c, const allocator&) (0x005f3bf0).
String* String_FromRepeat(String* self, void* edx, std::uint32_t n, std::uint32_t c,
                          const std::uint8_t* allocator);

// erase(pos, n) (0x00407b10).
String* String_Erase(String* self, void* edx, std::uint32_t pos, std::uint32_t n);

// operator=(const char* s) (0x00409a90).
String* String_AssignText(String* self, void* edx, const char* s);

// assign(n, c) (0x0041f430).
String* String_AssignRepeat(String* self, void* edx, std::uint32_t n, std::uint32_t c);

// Assigns s, or the empty text at 0x7a7868 when s is null (0x00413d70).
String* String_AssignTextOrEmpty(String* self, void* edx, const char* s);

// operator[](pos), the non-const one that freezes the buffer (0x004142d0).
char* String_At(String* self, void* edx, std::uint32_t pos);

// operator[](pos) const (0x00414370): c_str() + pos when there is a buffer,
// else the static empty string (pos ignored).
const char* String_IndexConst(const String* self, void* edx, std::uint32_t pos);

// append(x, pos, n) (0x0042f920).
String* String_AppendSubstr(String* self, void* edx, const String* x, std::uint32_t pos, std::uint32_t n);

// _Freeze() (0x00414490).
void String_Freeze(String* self, void* edx);

// operator+(const string&, const string&) (0x00409e60), __cdecl with the
// result object as hidden first argument.
String* String_PlusString(String* result, const String* left, const String* right);

// operator+(const char*, const string&) (0x00409f90).
String* String_CharsPlus(String* result, const char* left, const String* right);

// operator+(const string&, char) (0x00421aa0); the char is passed as a dword.
String* String_PlusChar(String* result, const String* left, std::uint32_t c);

// Compiler-generated __fastcall helpers like String_ConcatChars (ECX = self,
// EDX = left, right on the stack) that construct self from operator+:
// left + right with both strings (0x004077f0), C text + string, or a copy of
// right when the text is null (0x00408e50 and its twin 0x0043d8e0), and
// string + char (0x00420cb0).
String* String_ConcatString(String* self, const String* left, const String* right);

String* String_ConcatCharsLeft(String* self, const char* left, const String* right);
String* String_ConcatCharsLeft2(String* self, const char* left, const String* right);

String* String_ConcatChar(String* self, const String* left, std::uint32_t c);

// result = left + right, the result constructed in place. (The twins
// compiled into other units, String_ConcatChars2 and _ConcatCharsLeft2, are
// called where the original calls them.)
__forceinline String* Join(String* result, const String* left, const char* right) {
    return String_ConcatChars(result, left, right);
}
__forceinline String* Join(String* result, const String* left, const String* right) {
    return String_ConcatString(result, left, right);
}
__forceinline String* Join(String* result, const char* left, const String* right) {
    return String_ConcatCharsLeft(result, left, right);
}

// Helpers for other files that work on embedded strings (not hooks).
namespace detail {
// npos as the original reads it (its static member at 0x655390).
std::uint32_t Npos();
// c_str(): the buffer, or the static empty string at 0x6553a0.
char* CStr(const String* s);
// Drop one reference to a buffer: free it when unshared or frozen.
void Release(char* ptr);
// erase(p0, m) as the compiler inlines it.
void Erase(String* self, std::uint32_t p0, std::uint32_t m);
// Empty the fields (no release).
void Clear(String* s);
// strlen.
std::uint32_t Length(const char* s);
// _Tidy(true) as the compiler inlines it, with the EAX it leaves: 0 without
// a buffer, the buffer pointer with its low byte replaced by the
// decremented count when shared, otherwise what operator delete returned.
// Callers that pass that EAX on (CStaticText::SetText) return it.
std::uint32_t TidyFreeReturningEax(String* s);
}  // namespace detail

}  // namespace s3re::msvc6

#include "msvc6/string_methods.h"
