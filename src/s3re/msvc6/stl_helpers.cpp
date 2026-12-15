// Two small MSVC 6.0 STL helpers compiled into S3.EXE (libs-r11):
//
//   0x00459650 std::char_traits<char>::move(dst, src, n) cdecl: memmove
//              0x61e860 (dst, src, n); EAX = memmove's (dst). Called by the
//              inlined ~string / erase in 0x459550.
//   0x00596650 std::_Construct(dst, const src*) fastcall: if dst is set, a
//              placement copy of the 8-byte element (two dwords); the vector
//              growth code of 0x5935b0 (the AI's 8-byte element vectors).
// The callers don't use EAX of _Construct (asm_tools eax-use).

#include "game/call.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_strings.cpp).
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);

namespace {

const auto GameMemmove = S3RE_CALL(0x0061e860, Crt_memmove);

}  // namespace

using TraitsMoveFn = void*(__cdecl*)(void* to, const void* from, std::size_t n);
using ConstructFn = void(__fastcall*)(std::uint32_t* to, const std::uint32_t* from);

void* __cdecl CharTraits_Move(void* to, const void* from, std::size_t n);
void __fastcall Construct8(std::uint32_t* to, const std::uint32_t* from);

S3RE_HOOK(0x00459650, CharTraits_Move, TraitsMoveFn, Original_CharTraits_Move, CharTraits_Move);
S3RE_HOOK(0x00596650, Construct8, ConstructFn, Original_Construct8, Construct8);

// Purpose: Moves characters of a string within its buffer (overlap-safe).
void* __cdecl CharTraits_Move(void* to, const void* from, std::size_t n) {
    return GameMemmove(to, from, n);
}

// Purpose: Copies an 8-byte element into new vector storage (placement
// copy construction).
void __fastcall Construct8(std::uint32_t* to, const std::uint32_t* from) {
    if (to != nullptr) {
        to[0] = from[0];
        to[1] = from[1];
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random blocks, overlapping moves both ways, lengths 0..64; null and
// real destinations. Compared: EAX and the buffers.

namespace {

void CompareHelpers(test::Context& ctx, TraitsMoveFn move, ConstructFn construct, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::uint8_t a[96], b[96];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        const std::size_t to = rng.Below(32), from = rng.Below(32), n = rng.Below(65);
        const std::uintptr_t ra = reinterpret_cast<std::uintptr_t>(Original_CharTraits_Move(a + to, a + from, n)) -
                                  reinterpret_cast<std::uintptr_t>(a);
        const std::uintptr_t rb = reinterpret_cast<std::uintptr_t>(move(b + to, b + from, n)) -
                                  reinterpret_cast<std::uintptr_t>(b);
        std::uint32_t ca[3], cb[3], source[2] = {rng.Next32(), rng.Next32()};
        rng.Fill(ca, sizeof(ca));
        std::memcpy(cb, ca, sizeof(ca));
        const bool null = rng.Chance(1, 4);
        Original_Construct8(null ? nullptr : ca, source);
        construct(null ? nullptr : cb, source);
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a)) || !S3RE_EXPECT_MEM_EQ(ca, cb, sizeof(ca))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

void __fastcall WrongConstruct8(std::uint32_t* to, const std::uint32_t* from) {
    if (to != nullptr) {
        to[0] = from[0];  // wrong: the second dword is missing
    }
}

}  // namespace

S3RE_TEST(StlHelpers_MatchOriginal) {
    CompareHelpers(ctx, &CharTraits_Move, &Construct8, 5000);
}

S3RE_TEST(StlHelpers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareHelpers(probe, &CharTraits_Move, &WrongConstruct8, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
