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
#include "msvc6/crt_thread_data.h"

#include <cstdint>

namespace s3re::msvc6 {

namespace {

constexpr std::uint32_t kMultiplier = 214013;
constexpr std::uint32_t kIncrement = 2531011;
constexpr std::uint32_t kRandMax = 0x7FFF;

}  // namespace

void __cdecl Crt_srand(std::uint32_t seed);
std::uint32_t __cdecl Crt_rand();

using SrandFn = decltype(&Crt_srand);
S3RE_HOOK(0x0061f7f5, Crt_srand, SrandFn, Original_Crt_srand, Crt_srand);
using RandFn = decltype(&Crt_rand);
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

}  // namespace s3re::msvc6
