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
// parameter (see hooks.h). Arguments the original reads as bool are passed as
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
    const char* Refcnt(const char* text) const;
    void Split();
    void Tidy(std::uint32_t built);
    void TidyFree();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(String) == 16, "must match the MSVC 6.0 layout");

// _Eos(n): set the length to n and write the terminating zero (0x00401f60).
using StringEosFn = void(__fastcall*)(String* self, void* edx, std::uint32_t n);
void __fastcall String_Eos(String* self, void* edx, std::uint32_t n);
extern StringEosFn Original_String_Eos;

// _Tidy(built) (0x00402170): release the buffer if `built`, then empty.
using StringTidyFn = void(__fastcall*)(String* self, void* edx, std::uint32_t built);
void __fastcall String_Tidy(String* self, void* edx, std::uint32_t built);
extern StringTidyFn Original_String_Tidy;

// _Tidy(true) without the argument (0x00401d20).
using StringTidyFreeFn = void(__fastcall*)(String* self, void* edx);
void __fastcall String_TidyFree(String* self, void* edx);
extern StringTidyFreeFn Original_String_TidyFree;

// max_size() (0x00402260): 0xFFFFFFFD.
using StringMaxSizeFn = std::uint32_t(__fastcall*)(const String* self, void* edx);
std::uint32_t __fastcall String_MaxSize(const String* self, void* edx);
extern StringMaxSizeFn Original_String_MaxSize;

// _Copy(n) (0x00402270): move the text into a new, unshared buffer of
// capacity n | 31.
using StringCopyFn = void(__fastcall*)(String* self, void* edx, std::uint32_t n);
void __fastcall String_Copy(String* self, void* edx, std::uint32_t n);
extern StringCopyFn Original_String_Copy;

// _Grow(n, trim) (0x00401f80): make room for n characters in an unshared
// buffer; false if the string is empty afterwards (n == 0).
using StringGrowFn = bool(__fastcall*)(String* self, void* edx, std::uint32_t n, std::uint32_t trim);
bool __fastcall String_Grow(String* self, void* edx, std::uint32_t n, std::uint32_t trim);
extern StringGrowFn Original_String_Grow;

// _Split() (0x004020a0): give a shared string its own copy of the text.
using StringSplitFn = void(__fastcall*)(String* self, void* edx);
void __fastcall String_Split(String* self, void* edx);
extern StringSplitFn Original_String_Split;

// assign(const char* s, n) (0x004021c0).
using StringAssignCharsFn = String*(__fastcall*)(String* self, void* edx, const char* s, std::uint32_t n);
String* __fastcall String_AssignChars(String* self, void* edx, const char* s, std::uint32_t n);
extern StringAssignCharsFn Original_String_AssignChars;

// assign(const string& x, pos, n) (0x00401d60).
using StringAssignSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* x,
                                                  std::uint32_t pos, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void* edx, const String* x, std::uint32_t pos,
                                       std::uint32_t n);
extern StringAssignSubstrFn Original_String_AssignSubstr;

// The destructor (0x00401b60): erase(), then _Tidy(true).
using StringDestroyFn = void(__fastcall*)(String* self, void* edx);
void __fastcall String_Destroy(String* self, void* edx);
extern StringDestroyFn Original_String_Destroy;

// Constructor from (const char* s, n) (0x00401a10).
using StringFromCharsFn = String*(__fastcall*)(String* self, void* edx, const char* s, std::uint32_t n);
String* __fastcall String_FromChars(String* self, void* edx, const char* s, std::uint32_t n);
extern StringFromCharsFn Original_String_FromChars;

// Default constructor with an allocator (0x00407880).
using StringDefaultFn = String*(__fastcall*)(String* self, void* edx, const std::uint8_t* allocator);
String* __fastcall String_Default(String* self, void* edx, const std::uint8_t* allocator);
extern StringDefaultFn Original_String_Default;

// operator+(const string& left, const char* right) (0x00402380), __cdecl
// with the result object as hidden first argument.
using StringPlusCharsFn = String*(__cdecl*)(String* result, const String* left, const char* right);
String* __cdecl String_PlusChars(String* result, const String* left, const char* right);
extern StringPlusCharsFn Original_String_PlusChars;

// Constructs `self` as left + right, or as a copy of left when right is null
// (0x00401c70). A compiler-generated __fastcall helper: ECX = self,
// EDX = left, right on the stack.
using StringConcatCharsFn = String*(__fastcall*)(String* self, const String* left, const char* right);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
extern StringConcatCharsFn Original_String_ConcatChars;
// The same helper compiled a second time into Dirk\GameParams.cpp's unit
// (0x00437480, byte-identical apart from its addresses).
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
extern StringConcatCharsFn Original_String_ConcatChars2;

// --- Batch 22: the other out-of-line members ------------------------------

// string(const string& x, pos, n, const allocator&) (0x004078a0).
using StringFromSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* x,
                                                std::uint32_t pos, std::uint32_t n,
                                                const std::uint8_t* allocator);
String* __fastcall String_FromSubstr(String* self, void* edx, const String* x, std::uint32_t pos,
                                     std::uint32_t n, const std::uint8_t* allocator);
extern StringFromSubstrFn Original_String_FromSubstr;

// string(const string& x, pos, n) with the default allocator (0x00408cc0):
// the same as String_FromSubstr, but the allocator byte is the low byte of
// x's address (the compiler let the empty allocator argument share the
// stack slot of x). thiscall, ret 0Ch.
using StringFromSubstrDefaultFn = String*(__fastcall*)(String* self, void* edx, const String* x,
                                                       std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstrDefault(String* self, void* edx, const String* x, std::uint32_t pos,
                                            std::uint32_t n);
extern StringFromSubstrDefaultFn Original_String_FromSubstrDefault;

// string(const char* s, const allocator&) (0x00407a50).
using StringFromTextFn = String*(__fastcall*)(String* self, void* edx, const char* s,
                                              const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void* edx, const char* s,
                                   const std::uint8_t* allocator);
extern StringFromTextFn Original_String_FromText;

// string(n, c, const allocator&) (0x005f3bf0).
using StringFromRepeatFn = String*(__fastcall*)(String* self, void* edx, std::uint32_t n,
                                                std::uint32_t c, const std::uint8_t* allocator);
String* __fastcall String_FromRepeat(String* self, void* edx, std::uint32_t n, std::uint32_t c,
                                     const std::uint8_t* allocator);
extern StringFromRepeatFn Original_String_FromRepeat;

// erase(pos, n) (0x00407b10).
using StringEraseFn = String*(__fastcall*)(String* self, void* edx, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void* edx, std::uint32_t pos, std::uint32_t n);
extern StringEraseFn Original_String_Erase;

// operator=(const char* s) (0x00409a90).
using StringAssignTextFn = String*(__fastcall*)(String* self, void* edx, const char* s);
String* __fastcall String_AssignText(String* self, void* edx, const char* s);
extern StringAssignTextFn Original_String_AssignText;

// assign(n, c) (0x0041f430).
using StringAssignRepeatFn = String*(__fastcall*)(String* self, void* edx, std::uint32_t n,
                                                  std::uint32_t c);
String* __fastcall String_AssignRepeat(String* self, void* edx, std::uint32_t n, std::uint32_t c);
extern StringAssignRepeatFn Original_String_AssignRepeat;

// Assigns s, or the empty text at 0x7a7868 when s is null (0x00413d70).
using StringAssignTextOrEmptyFn = String*(__fastcall*)(String* self, void* edx, const char* s);
String* __fastcall String_AssignTextOrEmpty(String* self, void* edx, const char* s);
extern StringAssignTextOrEmptyFn Original_String_AssignTextOrEmpty;

// operator[](pos), the non-const one that freezes the buffer (0x004142d0).
using StringAtFn = char*(__fastcall*)(String* self, void* edx, std::uint32_t pos);
char* __fastcall String_At(String* self, void* edx, std::uint32_t pos);
extern StringAtFn Original_String_At;

// operator[](pos) const (0x00414370): c_str() + pos when there is a buffer,
// else the static empty string (pos ignored).
using StringIndexConstFn = const char*(__fastcall*)(const String* self, void* edx, std::uint32_t pos);
const char* __fastcall String_IndexConst(const String* self, void* edx, std::uint32_t pos);
extern StringIndexConstFn Original_String_IndexConst;

// append(x, pos, n) (0x0042f920).
using StringAppendSubstrFn = String*(__fastcall*)(String* self, void* edx, const String* x, std::uint32_t pos,
                                                  std::uint32_t n);
String* __fastcall String_AppendSubstr(String* self, void* edx, const String* x, std::uint32_t pos, std::uint32_t n);
extern StringAppendSubstrFn Original_String_AppendSubstr;

// _Freeze() (0x00414490).
using StringFreezeFn = void(__fastcall*)(String* self, void* edx);
void __fastcall String_Freeze(String* self, void* edx);
extern StringFreezeFn Original_String_Freeze;

// operator+(const string&, const string&) (0x00409e60), __cdecl with the
// result object as hidden first argument.
using StringPlusStringFn = String*(__cdecl*)(String* result, const String* left, const String* right);
String* __cdecl String_PlusString(String* result, const String* left, const String* right);
extern StringPlusStringFn Original_String_PlusString;

// operator+(const char*, const string&) (0x00409f90).
using StringCharsPlusFn = String*(__cdecl*)(String* result, const char* left, const String* right);
String* __cdecl String_CharsPlus(String* result, const char* left, const String* right);
extern StringCharsPlusFn Original_String_CharsPlus;

// operator+(const string&, char) (0x00421aa0); the char is passed as a dword.
using StringPlusCharFn = String*(__cdecl*)(String* result, const String* left, std::uint32_t c);
String* __cdecl String_PlusChar(String* result, const String* left, std::uint32_t c);
extern StringPlusCharFn Original_String_PlusChar;

// Compiler-generated __fastcall helpers like String_ConcatChars (ECX = self,
// EDX = left, right on the stack) that construct self from operator+:
// left + right with both strings (0x004077f0), C text + string, or a copy of
// right when the text is null (0x00408e50 and its twin 0x0043d8e0), and
// string + char (0x00420cb0).
using StringConcatStringFn = String*(__fastcall*)(String* self, const String* left, const String* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
extern StringConcatStringFn Original_String_ConcatString;

using StringConcatCharsLeftFn = String*(__fastcall*)(String* self, const char* left, const String* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
extern StringConcatCharsLeftFn Original_String_ConcatCharsLeft;
String* __fastcall String_ConcatCharsLeft2(String* self, const char* left, const String* right);
extern StringConcatCharsLeftFn Original_String_ConcatCharsLeft2;

using StringConcatCharFn = String*(__fastcall*)(String* self, const String* left, std::uint32_t c);
String* __fastcall String_ConcatChar(String* self, const String* left, std::uint32_t c);
extern StringConcatCharFn Original_String_ConcatChar;

// result = left + right, the result constructed in place. (The twins
// compiled into other units, String_ConcatChars2 and _ConcatCharsLeft2, are
// called where the original calls them.)
__forceinline String* Join(String* result, const String* left, const char* right) {
    return S3RE_CALL(0x00401c70, String_ConcatChars)(result, left, right);
}
__forceinline String* Join(String* result, const String* left, const String* right) {
    return S3RE_CALL(0x004077f0, String_ConcatString)(result, left, right);
}
__forceinline String* Join(String* result, const char* left, const String* right) {
    return S3RE_CALL(0x00408e50, String_ConcatCharsLeft)(result, left, right);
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
