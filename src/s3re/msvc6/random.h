#pragma once

#include <cstdint>

namespace s3re::msvc6 {

// The random numbers that don't decide a game: sounds, effects, the seed of a new game (the simulation has its own:
// CGameData::Random). The sequence of the C runtime the original was built with, one for each thread, seeded with 1.
void SeedRand(std::uint32_t seed);
std::uint32_t Rand();  // 0 to 32767

}  // namespace s3re::msvc6
