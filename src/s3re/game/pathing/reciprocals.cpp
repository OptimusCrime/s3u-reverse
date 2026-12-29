// CGameData::InitReciprocals (0x004a1eb0, was Logic_sub_4a1eb0; Dirk\Pathing.cpp
//   by its place, between nethelp.cpp and Pathing.cpp): () thiscall, from
//   CGameData::CGameData only. world->reciprocal[i] = 0x10000 / i (signed
//   division) for i = 1..767; [0] is left alone. FindPath's direction
//   estimate multiplies by these instead of dividing. EAX not used (it
//   holds 0x10000 / 767 = 85).

#include "game/layout.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::int32_t kOne = 0x10000;  // 1.0 in 16.16 fixed point
constexpr std::int32_t kReciprocals = 768;

}  // namespace

// Purpose: Fills the world's table of reciprocals (65536 / i), used by the
// path finder to avoid divisions.
std::uint32_t __fastcall CGameData_InitReciprocals(CGameData* world, void*) {
    std::int32_t value = 0;
    for (std::int32_t i = 1; i < kReciprocals; ++i) {
        value = kOne / i;
        world->reciprocal[i] = value;
    }
    return static_cast<std::uint32_t>(value);
}

using InitReciprocalsFn = decltype(&CGameData_InitReciprocals);
S3RE_HOOK(0x004a1eb0, CGameData_InitReciprocals, InitReciprocalsFn, Original_CGameData_InitReciprocals,
          CGameData_InitReciprocals);

}  // namespace s3re::game
