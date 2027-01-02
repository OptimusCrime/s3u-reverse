// world->reciprocal[i] = 0x10000 / i for i = 1..767 ([0] is left alone): FindPath's direction estimate multiplies by these
// instead of dividing.

#include "game/layout.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr int kOne = 0x10000;  // 1.0 in 16.16 fixed point
constexpr int kReciprocals = 768;

}  // namespace

// 0x4a1eb0: Fills the world's table of reciprocals (65536 / i), used by the path finder to avoid divisions.
void CGameData::InitReciprocals() {
    int value = 0;
    for (int i = 1; i < kReciprocals; ++i) {
        value = kOne / i;
        reciprocal[i] = value;
    }
}

S3RE_METHOD(0x004a1eb0, CGameData::InitReciprocals);

}  // namespace s3re::game
