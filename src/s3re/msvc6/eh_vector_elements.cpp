// Two element constructors the CRT's eh vector constructor iterator
// 0x61ff7f calls for global arrays (StaticInit_7acfa8, StaticInit_7e3688,
// StaticInit_7e7a20 in static_stub_others.cpp). Ghidra's analysis didn't
// create them (re/extra_functions.tsv, rows `manual`).
//
// PlayerScore_ConstructVector (0x005469a0): thiscall, no arguments, returns
//   this: an empty std::vector at +8 of the 0x44-byte per-player score
//   record (allocator byte, then begin / end / capacity = 0).
// AiPairVector_Construct (0x0058f910): thiscall, no arguments, EAX = 0: an
//   empty std::vector (allocator byte at +0, begin / end / capacity = 0).
//
// AiPairVector_Destroy (0x00596540; b2-part2, a start Ghidra missed; the
//   element destructor the atexit stubs 0x58f8f0 / 0x58f970 pass to the
//   CRT's eh vector destructor iterator 0x61f18a): thiscall, EAX = 0:
//   operator delete (0x61e4ef) on begin (also when null), then begin / end
//   / capacity = 0 (the allocator byte stays).
//
// The allocator byte: both push ECX (as stack room for the empty allocator
// object the compiler never initializes) and read its byte 3 back, so the
// byte written is the top byte of `this` (kept).

#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

namespace {

struct EmptyVector {
    std::uint8_t allocator;
    std::uint8_t padding[3];
    void* begin;     // the elements (any type: the layout is the same)
    void* end;
    void* capacity;  // the end of the room
};
static_assert(sizeof(EmptyVector) == 16, "the MSVC 6.0 vector layout");

// The byte the original copies from the stack slot holding ECX (this).
std::uint8_t AllocatorByteOf(const void* self) {
    return static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self) >> 24);
}

void ConstructEmpty(EmptyVector* vector, std::uint8_t allocator) {
    vector->allocator = allocator;
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacity = nullptr;
}

constexpr std::uint32_t kScoreVectorOffset = 8;

}  // namespace

using AiPairVectorConstructFn = std::uint32_t(__fastcall*)(void* self, void* edx);

void* __fastcall PlayerScore_ConstructVector(void* self, void* edx);
std::uint32_t __fastcall AiPairVector_Construct(void* self, void* edx);
std::uint32_t __fastcall AiPairVector_Destroy(void* self, void* edx);

using PlayerScoreConstructFn = decltype(&PlayerScore_ConstructVector);
S3RE_HOOK(0x005469a0, PlayerScore_ConstructVector, PlayerScoreConstructFn, Original_PlayerScore_ConstructVector,
          PlayerScore_ConstructVector);
S3RE_HOOK(0x0058f910, AiPairVector_Construct, decltype(&AiPairVector_Construct), Original_AiPairVector_Construct,
          AiPairVector_Construct);
S3RE_HOOK(0x00596540, AiPairVector_Destroy, decltype(&AiPairVector_Destroy), Original_AiPairVector_Destroy,
          AiPairVector_Destroy);

// Purpose: Constructor of one per-player score record of the table at
// 0x7acfa8 (FinishGame, the savegame): its vector at +8 starts empty.
void* __fastcall PlayerScore_ConstructVector(void* self, void* /*edx*/) {
    auto* vector = reinterpret_cast<EmptyVector*>(static_cast<std::uint8_t*>(self) + kScoreVectorOffset);
    ConstructEmpty(vector, AllocatorByteOf(self));
    return self;
}

// Purpose: Constructor of one of the computer players' per-player vectors
// (0x7e3688 {hunter, target} pairs, 0x7e7a20 catapult ids): empty.
std::uint32_t __fastcall AiPairVector_Construct(void* self, void* /*edx*/) {
    ConstructEmpty(static_cast<EmptyVector*>(self), AllocatorByteOf(self));
    return 0;
}

// Purpose: Destructor of one of the computer players' per-player vectors
// (at program exit): frees its block and leaves it empty.
std::uint32_t __fastcall AiPairVector_Destroy(void* self, void* /*edx*/) {
    auto* const vector = static_cast<EmptyVector*>(self);
    GameOperatorDelete(vector->begin);
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacity = nullptr;
    return 0;
}

#if S3RE_WITH_TESTS
namespace {

void CompareElementConstructors(test::Context& ctx, PlayerScoreConstructFn score, AiPairVectorConstructFn pair,
                                int cases) {
    for (int i = 0; i < cases; ++i) {
        // Static buffers: a stack address's top byte is 0, the DLL's isn't.
        alignas(4) static std::uint8_t a[0x60], b[0x60];
        ctx.rng().Fill(a, sizeof(a));
        // Both on the same address (the byte written depends on it): run the
        // original on `a`, keep the result, then ours on the same bytes.
        std::memcpy(b, a, sizeof(a));
        const std::uint32_t offset = 4 * ctx.rng().Below(4);
        std::uint8_t expected[0x60];
        std::uint32_t eaxA, eaxB;
        if (ctx.rng().Chance(1, 2)) {
            eaxA = reinterpret_cast<std::uint32_t>(Original_PlayerScore_ConstructVector(a + offset, nullptr));
            std::memcpy(expected, a, sizeof(a));
            std::memcpy(a, b, sizeof(a));
            eaxB = reinterpret_cast<std::uint32_t>(score(a + offset, nullptr));
        } else {
            eaxA = Original_AiPairVector_Construct(a + offset, nullptr);
            std::memcpy(expected, a, sizeof(a));
            std::memcpy(a, b, sizeof(a));
            eaxB = pair(a + offset, nullptr);
        }
        if (!S3RE_EXPECT_EQ(eaxA, eaxB) || !S3RE_EXPECT_MEM_EQ(expected, a, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

std::uint32_t __fastcall WrongPair(void* self, void* edx) {
    AiPairVector_Construct(self, edx);
    static_cast<EmptyVector*>(self)->allocator = 0;  // wrong: the original copies a stack byte
    return 0;
}

// The destructor: a random 16-byte vector whose begin is a fresh block of
// the game's heap or null (freed by the run). Compared: EAX and the bytes;
// a block that was not freed shows as a later failure of the heap's own
// checks (S3RE_TEST_HEAPCHECK) and in the emulator spec (delete calls).
bool CompareElementDestructor(test::Context& ctx, AiPairVectorConstructFn destroy, int cases) {
    for (int i = 0; i < cases; ++i) {
        EmptyVector initial;
        ctx.rng().Fill(&initial, sizeof(initial));
        const bool withBlock = ctx.rng().Chance(3, 4);
        EmptyVector a = initial;
        EmptyVector b = initial;
        a.begin = withBlock ? GameOperatorNew(8 + ctx.rng().Below(64)) : nullptr;
        b.begin = withBlock ? GameOperatorNew(8 + ctx.rng().Below(64)) : nullptr;
        const std::uint32_t eaxA = Original_AiPairVector_Destroy(&a, nullptr);
        const std::uint32_t eaxB = destroy(&b, nullptr);
        if (!S3RE_EXPECT_EQ(eaxA, eaxB) || !S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  destructor case %d", i);
            return false;
        }
    }
    return true;
}

std::uint32_t __fastcall WrongDestroy(void* self, void* edx) {
    AiPairVector_Destroy(self, edx);
    static_cast<EmptyVector*>(self)->allocator = 0;  // wrong: the allocator byte stays
    return 0;
}

}  // namespace

S3RE_TEST(EhVectorElements_MatchOriginal) {
    CompareElementDestructor(ctx, &AiPairVector_Destroy, 500);
    CompareElementConstructors(ctx, &PlayerScore_ConstructVector, &AiPairVector_Construct, 2000);
}

S3RE_TEST(EhVectorElements_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareElementConstructors(probe, &PlayerScore_ConstructVector, &WrongPair, 200);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareElementDestructor(probe2, &WrongDestroy, 200);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
