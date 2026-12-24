// Two element constructors the CRT's eh vector constructor iterator
// 0x61ff7f calls for global arrays (StaticInit_7acfa8, StaticInit_7e3688,
// StaticInit_7e7a20 in static_stub_others.cpp). Ghidra's analysis didn't
// create them (re/extra_functions.tsv, rows `manual`).
//
// PlayerInfo_Construct (0x005469a0): thiscall, no arguments, returns this:
//   the player info record's (g_playerInfo, 0x44 bytes) name at +8 starts
//   empty (allocator byte, then pointer / length / room = 0).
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

#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// One of the computer players' per-player vectors (ai::AiHunterVector,
// ai::AiCatapultVector: the original merged their functions).
#pragma pack(push, 1)
struct EmptyVector {
    std::uint8_t allocator;
    std::uint8_t padding[3];
    void* begin;     // the elements (any type: the layout is the same)
    void* end;
    void* capacity;  // the end of the room
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(EmptyVector) == 16, "the MSVC 6.0 vector layout");
static_assert(sizeof(EmptyVector) == sizeof(game::ai::AiHunterVector) &&
                  offsetof(EmptyVector, begin) == offsetof(game::ai::AiHunterVector, begin),
              "another description of the AI's vectors");

using AiPairVectorConstructFn = std::uint32_t(__fastcall*)(EmptyVector* self, void* edx);

game::PlayerInfo* __fastcall PlayerInfo_Construct(game::PlayerInfo* self, void* edx);
std::uint32_t __fastcall AiPairVector_Construct(EmptyVector* self, void* edx);
std::uint32_t __fastcall AiPairVector_Destroy(EmptyVector* self, void* edx);

using PlayerInfoConstructFn = decltype(&PlayerInfo_Construct);
S3RE_HOOK(0x005469a0, PlayerInfo_Construct, PlayerInfoConstructFn, Original_PlayerInfo_Construct,
          PlayerInfo_Construct);
S3RE_HOOK(0x0058f910, AiPairVector_Construct, decltype(&AiPairVector_Construct), Original_AiPairVector_Construct,
          AiPairVector_Construct);
S3RE_HOOK(0x00596540, AiPairVector_Destroy, decltype(&AiPairVector_Destroy), Original_AiPairVector_Destroy,
          AiPairVector_Destroy);

// Purpose: Constructor of one player info record (g_playerInfo; FinishGame,
// the savegame): its name starts empty.
game::PlayerInfo* __fastcall PlayerInfo_Construct(game::PlayerInfo* self, void* /*edx*/) {
    self->name.allocator = AllocatorByteFrom(self, LeftoverByte::High);
    self->name.ptr = nullptr;
    self->name.len = 0;
    self->name.res = 0;
    return self;
}

// Purpose: Constructor of one of the computer players' per-player vectors
// (0x7e3688 {hunter, target} pairs, 0x7e7a20 catapult ids): empty.
std::uint32_t __fastcall AiPairVector_Construct(EmptyVector* self, void* /*edx*/) {
    self->allocator = AllocatorByteFrom(self, LeftoverByte::High);
    self->begin = nullptr;
    self->end = nullptr;
    self->capacity = nullptr;
    return 0;
}

// Purpose: Destructor of one of the computer players' per-player vectors
// (at program exit): frees its block and leaves it empty.
std::uint32_t __fastcall AiPairVector_Destroy(EmptyVector* self, void* /*edx*/) {
    GameOperatorDelete(self->begin);
    self->begin = nullptr;
    self->end = nullptr;
    self->capacity = nullptr;
    return 0;
}

#if S3RE_WITH_TESTS
namespace {

void CompareElementConstructors(test::Context& ctx, PlayerInfoConstructFn score, AiPairVectorConstructFn pair,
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
            eaxA = reinterpret_cast<std::uint32_t>(Original_PlayerInfo_Construct(reinterpret_cast<game::PlayerInfo*>(a + offset), nullptr));
            std::memcpy(expected, a, sizeof(a));
            std::memcpy(a, b, sizeof(a));
            eaxB = reinterpret_cast<std::uint32_t>(score(reinterpret_cast<game::PlayerInfo*>(a + offset), nullptr));
        } else {
            eaxA = Original_AiPairVector_Construct(reinterpret_cast<EmptyVector*>(a + offset), nullptr);
            std::memcpy(expected, a, sizeof(a));
            std::memcpy(a, b, sizeof(a));
            eaxB = pair(reinterpret_cast<EmptyVector*>(a + offset), nullptr);
        }
        if (!S3RE_EXPECT_EQ(eaxA, eaxB) || !S3RE_EXPECT_MEM_EQ(expected, a, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return;
        }
    }
}

std::uint32_t __fastcall WrongPair(EmptyVector* self, void* edx) {
    AiPairVector_Construct(self, edx);
    self->allocator = 0;  // wrong: the original copies a stack byte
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

std::uint32_t __fastcall WrongDestroy(EmptyVector* self, void* edx) {
    AiPairVector_Destroy(self, edx);
    self->allocator = 0;  // wrong: the allocator byte stays
    return 0;
}

}  // namespace

S3RE_TEST(EhVectorElements_MatchOriginal) {
    CompareElementDestructor(ctx, &AiPairVector_Destroy, 500);
    CompareElementConstructors(ctx, &PlayerInfo_Construct, &AiPairVector_Construct, 2000);
}

S3RE_TEST(EhVectorElements_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareElementConstructors(probe, &PlayerInfo_Construct, &WrongPair, 200);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareElementDestructor(probe2, &WrongDestroy, 200);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
