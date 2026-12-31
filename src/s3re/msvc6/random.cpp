#include "msvc6/random.h"

namespace s3re::msvc6 {

namespace {
thread_local std::uint32_t t_state = 1;
}  // namespace

void SeedRand(std::uint32_t seed) { t_state = seed; }

std::uint32_t Rand() {
    t_state = t_state * 214013 + 2531011;
    return t_state >> 16 & 0x7fff;
}

}  // namespace s3re::msvc6
