// Expiry of map effects (the table at world+0x14d2bc8, see map_effects.cpp
// and map_effect_spawns.cpp).
//
// MapEffect::IsExpired (0x005440c0): thiscall on a record, (tick) -> AL:
//   duration (int16 +0x4) != -1: tick >= start_tick + duration (signed);
//   duration == -1 (an open-ended effect): tick >= start_tick + 15. Only AL
//   is defined (the upper bytes hold the duration or start + 15; the one
//   caller tests AL). ret 4.
// MapEffects::ExpireSome (0x00545d40): thiscall on the table, (tick): for
//   block_count_16 cells (signed loop), cursor expire_cursor += 1, back to 1 when
//   it reaches blocks_x * blocks_y + 1 (signed); every effect of that cell
//   list that IsExpired is unlinked (Unlink 0x545e40) and reset (Reset
//   0x543fd0). So the whole map is checked every 16 calls. UpdateEnvironment
//   calls it at the end of every step with g_gameTick. ret 4, EAX not used.

#include "game/call.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall MapEffect_Reset(layout::MapEffect* self, void*);  // environment/map_effect_spawns.cpp
// environment/map_effect_spawns.cpp
std::uint32_t __fastcall MapEffects_Unlink(layout::MapEffectTable* self, void*, std::uint32_t slot);

namespace {

using layout::MapEffect;
using layout::MapEffectTable;

constexpr std::uintptr_t kIsExpired = 0x005440c0;
constexpr std::uintptr_t kUnlink = 0x00545e40;
constexpr std::uintptr_t kReset = 0x00543fd0;

}  // namespace

// Purpose: Whether a map effect (e.g. an arrow or smoke) has run its time and should be removed.
std::uint32_t __fastcall MapEffect_IsExpired(MapEffect* self, void*, std::uint32_t tick) {
    // 32-bit wrapping sums, compared signed.
    const auto now = static_cast<std::int32_t>(tick);
    if (self->duration != -1) {
        const auto end = static_cast<std::int32_t>(self->start_tick + static_cast<std::uint32_t>(std::int32_t{self->duration}));
        return now >= end ? 1 : 0;
    }
    return now >= static_cast<std::int32_t>(self->start_tick + 15) ? 1 : 0;
}

// Purpose: Removes finished map effects, checking a sixteenth of the map's blocks per step.
void __fastcall MapEffects_ExpireSome(MapEffectTable* self, void*, std::uint32_t tick) {
    const auto isExpired = S3RE_CALL(kIsExpired, MapEffect_IsExpired);
    const auto unlink = S3RE_CALL(kUnlink, MapEffects_Unlink);
    const auto reset = S3RE_CALL(kReset, MapEffect_Reset);
    for (std::int32_t n = 0; n < self->block_count_16; ++n) {
        const std::int32_t cursor = static_cast<std::int32_t>(self->expire_cursor) + 1;
        self->expire_cursor = static_cast<std::uint32_t>(cursor);
        if (cursor >= self->blocks_x * self->blocks_y + 1) {
            self->expire_cursor = 1;
        }
        std::uint32_t slot = self->cell_heads[self->expire_cursor];
        while (slot != 0) {
            MapEffect& record = self->records[slot];
            if ((isExpired(&record, nullptr, tick) & 0xff) != 0) {
                const std::uint32_t next = record.next;
                unlink(self, nullptr, slot);
                reset(&record, nullptr);
                slot = next;
            } else {
                slot = record.next;
            }
        }
    }
}

using IsExpiredFn = decltype(&MapEffect_IsExpired);
S3RE_HOOK(0x005440c0, MapEffect_IsExpired, IsExpiredFn, Original_MapEffect_IsExpired, MapEffect_IsExpired);
using ExpireFn = decltype(&MapEffects_ExpireSome);
S3RE_HOOK(0x00545d40, MapEffects_ExpireSome, ExpireFn, Original_MapEffects_ExpireSome, MapEffects_ExpireSome);

}  // namespace s3re::game
