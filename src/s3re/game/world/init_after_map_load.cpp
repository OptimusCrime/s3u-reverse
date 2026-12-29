// CGameData::InitAfterMapLoad (0x004fd020): () thiscall, after a map (not a
// savegame) was loaded into a new world (CLogicThread::OnStart). In order:
// InitTileShadesAndMapEdge 0x519e80, RebuildFogOfWar 0x518e70 twice,
// BuildMinimap 0x4fb650, ClearPlayerListLengths 0x50c9c0, InitPlayerInfo
// 0x4fd0d0; counter_110a57c = 0, camera_drawn_x/y (+0x2d254/+0x2d258) =
// 10,000,000 (so the first frame redraws everything, probably);
// CenterCameraOnLocalPlayer 0x51b6b0; fog_cycle = 0, minimap_cycle = 63;
// then for every active player (active != 0): the 48 settler-list heads
// cleared and spell_mana[i] = g_spellInitialMana[g_raceSpells[race][i]]
// for its eight spells (the race unchecked, as the original). EAX unused.

#include "game/call.h"
#include "game/tables.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

constexpr std::uintptr_t kInitTileShadesAndMapEdge = 0x00519e80;
constexpr std::uintptr_t kRebuildFogOfWar = 0x00518e70;
constexpr std::uintptr_t kBuildMinimap = 0x004fb650;
constexpr std::uintptr_t kClearPlayerListLengths = 0x0050c9c0;
constexpr std::uintptr_t kInitPlayerInfo = 0x004fd0d0;
constexpr std::uintptr_t kCenterCameraOnLocalPlayer = 0x0051b6b0;

constexpr std::int32_t kCameraNotDrawn = 10000000;
constexpr std::uint32_t kMinimapCycleStart = 63;
constexpr std::uint32_t kSpellsPerRace = 8;

}  // namespace

void __fastcall CGameData_InitAfterMapLoad(CGameData* world, void* edx);
using InitAfterMapLoadFn = decltype(&CGameData_InitAfterMapLoad);
S3RE_HOOK(0x004fd020, CGameData_InitAfterMapLoad, InitAfterMapLoadFn, Original_CGameData_InitAfterMapLoad,
          CGameData_InitAfterMapLoad);

// Purpose: Finishes a world built from a map: shades, fog of war, minimap,
// the players' info and start mana, the camera on the local player.
void __fastcall CGameData_InitAfterMapLoad(CGameData* world, void*) {
    world->InitTileShadesAndMapEdge();
    world->RebuildFogOfWar();
    world->RebuildFogOfWar();
    world->BuildMinimap();
    world->ClearPlayerListLengths();
    world->InitPlayerInfo();
    world->counter_110a57c = 0;
    world->camera_drawn_x = kCameraNotDrawn;
    world->camera_drawn_y = kCameraNotDrawn;
    world->CenterCameraOnLocalPlayer();
    world->fog_cycle = 0;
    world->minimap_cycle = kMinimapCycleStart;
    for (layout::Player& player : world->players) {
        if (player.active == 0) {
            continue;
        }
        std::memset(player.settler_lists, 0, sizeof(player.settler_lists));
        for (std::uint32_t i = 0; i < kSpellsPerRace; ++i) {
            // 32-bit index arithmetic, as the original (the race is not checked).
            const std::uint32_t spell =
                (&g_raceSpells[0][0])[static_cast<std::uint32_t>(player.race) * kSpellsPerRace + i];
            player.spell_mana[i] = static_cast<std::int32_t>((&g_spellInitialMana[0])[spell]);
        }
    }
}

}  // namespace s3re::game
