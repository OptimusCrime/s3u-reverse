// The MSVC 6.0 C runtime's rand() and srand() (cdecl). The state is per
// thread: the CRT's per-thread data block (_getptd 0x0062293a, through
// TlsGetValue; allocated on a thread's first use) holds it at +0x14
// (`_holdrand`). Not the simulation's RNG (CGameData::Random); the game
// uses rand for sound variants, spell effects and its menus.
//
// srand (0x0061f7f5): (seed) -> stores the seed. Callers don't use EAX
//   (asm_tools eax-use: GameSettings::GameSettings and
//   Menus::CDrawThread::OnStart).
// rand  (0x0061f802): () -> the next value 0..32767 of the linear
//   congruential generator state * 214013 + 2531011, bits 16..30.

#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>

namespace s3re::msvc6 {

namespace {

// The CRT's per-thread data (only the field used here).
#pragma pack(push, 1)
struct ThreadData {
    std::uint8_t unknown00[0x14];
    std::uint32_t holdrand;  // +0x14
};
#pragma pack(pop)
static_assert(offsetof(ThreadData, holdrand) == 0x14);

using GetPtdFn = ThreadData*(__cdecl*)();
const auto CrtGetPtd = reinterpret_cast<GetPtdFn>(0x0062293a);  // _getptd

constexpr std::uint32_t kMultiplier = 214013;
constexpr std::uint32_t kIncrement = 2531011;
constexpr std::uint32_t kRandMax = 0x7FFF;

}  // namespace

using SrandFn = void(__cdecl*)(std::uint32_t seed);
using RandFn = std::uint32_t(__cdecl*)();

void __cdecl Crt_srand(std::uint32_t seed);
std::uint32_t __cdecl Crt_rand();

S3RE_HOOK(0x0061f7f5, Crt_srand, SrandFn, Original_Crt_srand, Crt_srand);
S3RE_HOOK(0x0061f802, Crt_rand, RandFn, Original_Crt_rand, Crt_rand);

// Purpose: Seeds the calling thread's rand() (C runtime srand).
void __cdecl Crt_srand(std::uint32_t seed) {
    CrtGetPtd()->holdrand = seed;
}

// Purpose: The next pseudo-random number 0..32767 of the calling thread
// (C runtime rand).
std::uint32_t __cdecl Crt_rand() {
    ThreadData* data = CrtGetPtd();
    data->holdrand = data->holdrand * kMultiplier + kIncrement;
    return (data->holdrand >> 16) & kRandMax;
}

// ---------------------------------------------------------------------------
// Tests: random seeds, then a few rand() calls each, alternating the
// original and ours from the same seed; compared: every value and the
// state left behind. The thread's real state is restored afterwards.

namespace {

void CompareRandom(test::Context& ctx, SrandFn srand, RandFn rand, int cases) {
    ThreadData* data = CrtGetPtd();
    const std::uint32_t saved = data->holdrand;
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t seed = ctx.rng().Next32();
        const int calls = 1 + static_cast<int>(ctx.rng().Below(8));
        Original_Crt_srand(seed);
        std::uint32_t expected[8];
        for (int c = 0; c < calls; ++c) {
            expected[c] = Original_Crt_rand();
        }
        const std::uint32_t expectedState = data->holdrand;
        data->holdrand = ~seed;
        srand(seed);
        for (int c = 0; c < calls; ++c) {
            const std::uint32_t value = rand();
            if (!S3RE_EXPECT_EQ(expected[c], value)) {
                ctx.Fail(__FILE__, __LINE__, "  case %d: seed %08x call %d", i, seed, c);
                data->holdrand = saved;
                return;
            }
        }
        if (!S3RE_EXPECT_EQ(expectedState, data->holdrand)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: seed %08x state", i, seed);
            break;
        }
    }
    data->holdrand = saved;
}

std::uint32_t __cdecl WrongRand() {
    ThreadData* data = CrtGetPtd();
    data->holdrand = data->holdrand * kMultiplier + kIncrement;
    return (data->holdrand >> 16) & 0xFFFF;  // wrong: bit 31 kept
}

}  // namespace

S3RE_TEST(CrtRandom_MatchOriginal) {
    CompareRandom(ctx, &Crt_srand, &Crt_rand, 20000);
}

S3RE_TEST(CrtRandom_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareRandom(probe, &Crt_srand, &WrongRand, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::msvc6
