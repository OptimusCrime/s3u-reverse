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
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

using StrlenFn = std::size_t(__cdecl*)(const char* s);
using StrcmpFn = int(__cdecl*)(const char* a, const char* b);
using StrncmpFn = int(__cdecl*)(const char* a, const char* b, std::size_t n);
using StrncpyFn = char*(__cdecl*)(char* to, const char* from, std::size_t n);
using StrchrFn = char*(__cdecl*)(const char* s, int c);
using MemsetFn = void*(__cdecl*)(void* to, int c, std::size_t n);
using MemchrFn = void*(__cdecl*)(const void* p, int c, std::size_t n);
using MemmoveFn = void*(__cdecl*)(void* to, const void* from, std::size_t n);

std::size_t __cdecl Crt_strlen(const char* s);
int __cdecl Crt_strcmp(const char* a, const char* b);
int __cdecl Crt_strncmp(const char* a, const char* b, std::size_t n);
char* __cdecl Crt_strncpy(char* to, const char* from, std::size_t n);
char* __cdecl Crt_strchr(const char* s, int c);
char* __cdecl Crt_strrchr(const char* s, int c);
void* __cdecl Crt_memset(void* to, int c, std::size_t n);
void* __cdecl Crt_memchr(const void* p, int c, std::size_t n);
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);

S3RE_HOOK(0x00622c50, Crt_strlen, StrlenFn, Original_Crt_strlen, Crt_strlen);
S3RE_HOOK(0x00624ab0, Crt_strcmp, StrcmpFn, Original_Crt_strcmp, Crt_strcmp);
S3RE_HOOK(0x006213d0, Crt_strncmp, StrncmpFn, Original_Crt_strncmp, Crt_strncmp);
S3RE_HOOK(0x00621a80, Crt_strncpy, StrncpyFn, Original_Crt_strncpy, Crt_strncpy);
S3RE_HOOK(0x0062de10, Crt_strchr, StrchrFn, Original_Crt_strchr, Crt_strchr);
S3RE_HOOK(0x00622aa0, Crt_strrchr, StrchrFn, Original_Crt_strrchr, Crt_strrchr);
S3RE_HOOK(0x00627cd0, Crt_memset, MemsetFn, Original_Crt_memset, Crt_memset);
S3RE_HOOK(0x0061f3b0, Crt_memchr, MemchrFn, Original_Crt_memchr, Crt_memchr);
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random texts and blocks (letters, high bytes, zeros), offsets 0..3
// from an aligned buffer (the originals' alignment paths), lengths up to
// 300 (their dword loops), overlapping moves both ways; compared: the
// result and both buffers with guard bytes.

namespace {

constexpr std::size_t kBuffer = 400;

struct StringOps {
    StrlenFn strlen;
    StrcmpFn strcmp;
    StrncmpFn strncmp;
    StrncpyFn strncpy;
    StrchrFn strchr, strrchr;
    MemsetFn memset;
    MemchrFn memchr;
    MemmoveFn memmove;
};

void FillText(test::Rng& rng, Byte* p, std::size_t size) {
    const Byte alphabet[] = {'a', 'b', 'c', 0x80, 0xff, 0};
    for (std::size_t i = 0; i < size; ++i) {
        p[i] = rng.Chance(1, 40) ? 0 : alphabet[rng.Below(5)];
    }
}

void CompareStrings(test::Context& ctx, const StringOps& candidate, int cases) {
    const StringOps original{Original_Crt_strlen, Original_Crt_strcmp, Original_Crt_strncmp, Original_Crt_strncpy,
                             Original_Crt_strchr, Original_Crt_strrchr, Original_Crt_memset, Original_Crt_memchr,
                             Original_Crt_memmove};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        alignas(16) Byte a[2][kBuffer], b[2][kBuffer];
        FillText(rng, a[0], kBuffer);
        FillText(rng, b[0], kBuffer);
        a[0][kBuffer - 1] = 0;
        b[0][kBuffer - 1] = 0;
        if (rng.Chance(1, 2)) {  // b starts like a
            const std::size_t same = rng.Below(60);
            std::memcpy(b[0], a[0], same);
        }
        std::memcpy(a[1], a[0], kBuffer);
        std::memcpy(b[1], b[0], kBuffer);
        const std::size_t offA = rng.Below(4), offB = rng.Below(4);
        const std::size_t n = rng.Chance(1, 8) ? 0 : rng.Below(rng.Chance(1, 2) ? 16 : 300);
        const int c = rng.Chance(1, 6) ? 0 : static_cast<int>(rng.Chance(1, 2) ? "abc\x80\xff"[rng.Below(5)] : rng.Next32());
        const int op = static_cast<int>(rng.Below(9));
        const bool overlap = rng.Chance(1, 2);
        const std::size_t fromOffset = rng.Below(80);
        std::uintptr_t ra = 0, rb = 0;
        for (int k = 0; k < 2; ++k) {
            const StringOps& ops = k == 0 ? original : candidate;
            char* x = reinterpret_cast<char*>(a[k] + offA);
            char* y = reinterpret_cast<char*>(b[k] + offB);
            std::uintptr_t r = 0;
            switch (op) {
            case 0: r = ops.strlen(x); break;
            case 1: r = static_cast<std::uintptr_t>(ops.strcmp(x, y)); break;
            case 2: r = static_cast<std::uintptr_t>(ops.strncmp(x, y, n)); break;
            case 3: r = reinterpret_cast<std::uintptr_t>(ops.strncpy(x, y, n)) - reinterpret_cast<std::uintptr_t>(a[k]); break;
            case 4: r = reinterpret_cast<std::uintptr_t>(ops.strchr(x, c)); break;
            case 5: r = reinterpret_cast<std::uintptr_t>(ops.strrchr(x, c)); break;
            case 6: r = reinterpret_cast<std::uintptr_t>(ops.memset(x, c, n)) - reinterpret_cast<std::uintptr_t>(a[k]); break;
            case 7: r = reinterpret_cast<std::uintptr_t>(ops.memchr(x, c, n)); break;
            default: {
                // Overlapping (inside a) or not (b to a).
                char* from = overlap ? reinterpret_cast<char*>(a[k] + fromOffset) : y;
                r = reinterpret_cast<std::uintptr_t>(ops.memmove(x, from, n)) - reinterpret_cast<std::uintptr_t>(a[k]);
                break;
            }
            }
            // Pointers into the buffers as offsets (each run has its own copy).
            if (r != 0 && (op == 4 || op == 5 || op == 7)) {
                r -= reinterpret_cast<std::uintptr_t>(a[k]);
            }
            (k == 0 ? ra : rb) = r;
        }
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT_MEM_EQ(a[0], a[1], kBuffer);
        same &= S3RE_EXPECT_MEM_EQ(b[0], b[1], kBuffer);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d n %u offsets %u %u", i, op, static_cast<unsigned>(n),
                     static_cast<unsigned>(offA), static_cast<unsigned>(offB));
            return;
        }
    }
}

int __cdecl WrongStrncmp(const char* a, const char* b, std::size_t n) {
    return Crt_strncmp(a, b, n == 0 ? 0 : n - 1);  // wrong: one byte fewer
}

}  // namespace

S3RE_TEST(CrtStrings_MatchOriginal) {
    CompareStrings(ctx, {&Crt_strlen, &Crt_strcmp, &Crt_strncmp, &Crt_strncpy, &Crt_strchr, &Crt_strrchr, &Crt_memset,
                         &Crt_memchr, &Crt_memmove},
                   40000);
}

S3RE_TEST(CrtStrings_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareStrings(probe, {&Crt_strlen, &Crt_strcmp, &WrongStrncmp, &Crt_strncpy, &Crt_strchr, &Crt_strrchr,
                           &Crt_memset, &Crt_memchr, &Crt_memmove},
                   4000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
