// What is computed once after a map (not a savegame) was loaded into a new world: shades, fog of war, minimap, the players'
// info, the start position of the camera, the spells' start prices.

#include "game/call.h"
#include "game/tables.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kCameraNotDrawn = 10000000;
constexpr std::uint32_t kMinimapCycleStart = 63;
constexpr std::uint32_t kSpellsPerRace = 8;

}  // namespace

S3RE_METHOD(0x004fd020, CGameData::InitAfterMapLoad);

// 0x4fd020: Finishes a world built from a map: shades, fog of war, minimap, the players' info and start mana, the
// camera on the local player.
void CGameData::InitAfterMapLoad() {
    InitTileShadesAndMapEdge();
    RebuildFogOfWar();
    RebuildFogOfWar();
    BuildMinimap();
    ClearPlayerListLengths();
    InitPlayerInfo();
    counter_110a57c = 0;
    camera_drawn_x = kCameraNotDrawn;
    camera_drawn_y = kCameraNotDrawn;
    CenterCameraOnLocalPlayer();
    fog_cycle = 0;
    minimap_cycle = kMinimapCycleStart;
    for (layout::Player& player : players) {
        if (player.active == 0) {
            continue;
        }
        std::memset(player.settler_lists, 0, sizeof(player.settler_lists));
        for (std::uint32_t i = 0; i < kSpellsPerRace; ++i) {
            // (The race is not range-checked.)
            const std::uint32_t spell =
                (&g_raceSpells[0][0])[static_cast<std::uint32_t>(player.race) * kSpellsPerRace + i];
            player.spell_mana[i] = static_cast<std::int32_t>((&g_spellInitialMana[0])[spell]);
        }
    }
}

}  // namespace s3re::game
