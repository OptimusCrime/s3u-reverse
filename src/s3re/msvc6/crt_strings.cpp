// The statically linked MSVC 6.0 C runtime's string and memory functions
// (hand-written assembly in the CRT: dword-at-a-time scans and copies after
// aligning the pointer). Their results are what the game depends on
// (re/crt_dependencies.md "Memory and strings"); all are cdecl.
//
// strlen 0x622c50, strcmp 0x624ab0 (-1 / 0 / 1 from an unsigned byte
// compare), strncmp 0x6213d0 (the same, over at most n bytes up to s1's
// terminator; 0 for n = 0), strncpy 0x621a80 (zero-pads up to n, returns
// dst), strchr 0x62de10 and strrchr 0x622aa0 (the character as a byte; 0
// finds the terminator), memset 0x627cd0, memchr 0x61f3b0 (byte search,
// null if absent) and memmove 0x61e860 (overlap-safe, returns dst).
//
// The loops are written byte by byte (the original's dword reads past a
// terminator only read, they never change what is returned or written).

#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

using StrchrFn = char*(__cdecl*)(const char* s, int c);

std::size_t __cdecl Crt_strlen(const char* s);
int __cdecl Crt_strcmp(const char* a, const char* b);
int __cdecl Crt_strncmp(const char* a, const char* b, std::size_t n);
char* __cdecl Crt_strncpy(char* to, const char* from, std::size_t n);
char* __cdecl Crt_strchr(const char* s, int c);
char* __cdecl Crt_strrchr(const char* s, int c);
void* __cdecl Crt_memset(void* to, int c, std::size_t n);
void* __cdecl Crt_memchr(const void* p, int c, std::size_t n);
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);

using StrlenFn = decltype(&Crt_strlen);
S3RE_HOOK(0x00622c50, Crt_strlen, StrlenFn, Original_Crt_strlen, Crt_strlen);
using StrcmpFn = decltype(&Crt_strcmp);
S3RE_HOOK(0x00624ab0, Crt_strcmp, StrcmpFn, Original_Crt_strcmp, Crt_strcmp);
using StrncmpFn = decltype(&Crt_strncmp);
S3RE_HOOK(0x006213d0, Crt_strncmp, StrncmpFn, Original_Crt_strncmp, Crt_strncmp);
using StrncpyFn = decltype(&Crt_strncpy);
S3RE_HOOK(0x00621a80, Crt_strncpy, StrncpyFn, Original_Crt_strncpy, Crt_strncpy);
S3RE_HOOK(0x0062de10, Crt_strchr, decltype(&Crt_strchr), Original_Crt_strchr, Crt_strchr);
S3RE_HOOK(0x00622aa0, Crt_strrchr, decltype(&Crt_strrchr), Original_Crt_strrchr, Crt_strrchr);
using MemsetFn = decltype(&Crt_memset);
S3RE_HOOK(0x00627cd0, Crt_memset, MemsetFn, Original_Crt_memset, Crt_memset);
using MemchrFn = decltype(&Crt_memchr);
S3RE_HOOK(0x0061f3b0, Crt_memchr, MemchrFn, Original_Crt_memchr, Crt_memchr);
using MemmoveFn = decltype(&Crt_memmove);
S3RE_HOOK(0x0061e860, Crt_memmove, MemmoveFn, Original_Crt_memmove, Crt_memmove);

namespace {

using Byte = unsigned char;

int CompareBytes(Byte a, Byte b) {
    return a == b ? 0 : (a < b ? -1 : 1);
}

}  // namespace

// Purpose: The length of a C text.
std::size_t __cdecl Crt_strlen(const char* s) {
    std::size_t n = 0;
    while (s[n] != 0) {
        ++n;
    }
    return n;
}

// Purpose: Compares two C texts (unsigned bytes): -1, 0 or 1.
int __cdecl Crt_strcmp(const char* a, const char* b) {
    for (std::size_t i = 0;; ++i) {
        const Byte x = static_cast<Byte>(a[i]);
        const Byte y = static_cast<Byte>(b[i]);
        if (x != y || x == 0) {
            return CompareBytes(x, y);
        }
    }
}

// Purpose: Compares at most n bytes of two C texts: -1, 0 or 1.
int __cdecl Crt_strncmp(const char* a, const char* b, std::size_t n) {
    if (n == 0) {
        return 0;
    }
    // The bytes compared: a's up to and including its terminator, at most n.
    std::size_t count = 0;
    while (count < n && a[count++] != 0) {
    }
    for (std::size_t i = 0; i < count; ++i) {
        const int order = CompareBytes(static_cast<Byte>(a[i]), static_cast<Byte>(b[i]));
        if (order != 0) {
            return order;
        }
    }
    return 0;
}

// Purpose: Copies at most n bytes of a C text, the rest of the n filled
// with zeros.
char* __cdecl Crt_strncpy(char* to, const char* from, std::size_t n) {
    std::size_t i = 0;
    for (; i < n && from[i] != 0; ++i) {
        to[i] = from[i];
    }
    for (; i < n; ++i) {
        to[i] = 0;
    }
    return to;
}

// Purpose: The first occurrence of a character in a C text (the terminator
// for 0), or null.
char* __cdecl Crt_strchr(const char* s, int c) {
    const Byte wanted = static_cast<Byte>(c);
    for (;; ++s) {
        if (static_cast<Byte>(*s) == wanted) {
            return const_cast<char*>(s);
        }
        if (*s == 0) {
            return nullptr;
        }
    }
}

// Purpose: The last occurrence of a character in a C text (the terminator
// for 0), or null.
char* __cdecl Crt_strrchr(const char* s, int c) {
    const Byte wanted = static_cast<Byte>(c);
    const char* found = nullptr;
    for (;; ++s) {
        if (static_cast<Byte>(*s) == wanted) {
            found = s;
        }
        if (*s == 0) {
            return const_cast<char*>(found);
        }
    }
}

// Purpose: Fills n bytes with a byte value.
void* __cdecl Crt_memset(void* to, int c, std::size_t n) {
    volatile Byte* p = static_cast<Byte*>(to);  // (volatile: not turned into a call of our own CRT's memset)
    for (std::size_t i = 0; i < n; ++i) {
        p[i] = static_cast<Byte>(c);
    }
    return to;
}

// Purpose: The first byte of a block with a value, or null.
void* __cdecl Crt_memchr(const void* p, int c, std::size_t n) {
    const Byte* bytes = static_cast<const Byte*>(p);
    for (std::size_t i = 0; i < n; ++i) {
        if (bytes[i] == static_cast<Byte>(c)) {
            return const_cast<Byte*>(bytes + i);
        }
    }
    return nullptr;
}

// Purpose: Copies n bytes; the blocks may overlap.
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n) {
    volatile Byte* d = static_cast<Byte*>(to);
    const Byte* s = static_cast<const Byte*>(from);
    if (d <= s || d >= s + n) {
        for (std::size_t i = 0; i < n; ++i) {
            d[i] = s[i];
        }
    } else {
        for (std::size_t i = n; i-- > 0;) {
            d[i] = s[i];
        }
    }
    return to;
}

}  // namespace s3re::msvc6
