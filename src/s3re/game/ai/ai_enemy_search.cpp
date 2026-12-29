// The military AI's enemy counts near a tile (computer players A2, session
// 53; Rainer\CompMapWorkerAgent.cpp, re/computer_players.md). Both are
// thiscall on g_aiEnemySearch (0x7e5de4) but never read `this`; they walk
// the idle-settler lists of g_aiMapWorld's players (Player::settler_lists,
// linked through Settler::next, a list ends at an id of 0).
//
//   0x0058a2c0 AI::CountEnemySoldiersNear(x, y, distance, player), ret 0x10:
//              over the players 0..19 other than `player` and not of its
//              team (Player::team; players[player] is not range-checked),
//              the settlers of the nine soldier lists (types 5, 8, 15,
//              30..35, in that order) with TileDistance(x, y, settler x, y)
//              < distance (unsigned). EAX = the count. Callers
//              AI::CastBattleSpells 0x5953b0 (distance 20) and 0x5935b0.
//   0x0058a610 AI::CountEnemyBowmenOnTerritoryNear(x, y, distance, player),
//              ret 0x10: the same over the three bowman lists (types 8, 30,
//              33), counting only bowmen standing on a tile owned by
//              `player` (Tile::owner) within the distance. EAX = the count.
//              Callers AI::SendMoveGroup 0x590c80 (distance 30), 0x592620
//              and 0x58f990.
//
// TileDistance (0x4ff320, stdcall) is called through its S3.EXE address, in
// the original's order.

#include "game/call.h"
#include "game/ai/ai_layout.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;
using layout::kPlayers;

namespace {

constexpr std::uintptr_t kTileDistance = 0x004ff320;  // TileDistance (stdcall)

// The lists 0x58a2c0 walks, in its order.
constexpr SettlerType kSoldierTypes[] = {
    SettlerType::Swordsman1, SettlerType::Bowman1,  SettlerType::Pikeman1,  SettlerType::Bowman2,
    SettlerType::Pikeman2,   SettlerType::Swordsman2, SettlerType::Bowman3, SettlerType::Pikeman3,
    SettlerType::Swordsman3,
};
// The lists 0x58a610 walks.
constexpr SettlerType kBowmanTypes[] = {SettlerType::Bowman1, SettlerType::Bowman2, SettlerType::Bowman3};

const layout::Player& PlayerAt(const CGameData* world, std::uint32_t player) {
    return (&world->players[0])[player];  // (not range-checked)
}

bool IsEnemy(const CGameData* world, std::uint32_t other, std::uint32_t player) {
    return other != player && world->players[other].team != PlayerAt(world, player).team;
}

}  // namespace

using EnemyCountFn = std::int32_t(__fastcall*)(void* self, void* edx, std::uint32_t x, std::uint32_t y,
                                               std::uint32_t distance, std::uint32_t player);

std::int32_t __fastcall AI_CountEnemySoldiersNear(void* self, void* edx, std::uint32_t x, std::uint32_t y,
                                                  std::uint32_t distance, std::uint32_t player);
std::int32_t __fastcall AI_CountEnemyBowmenOnTerritoryNear(void* self, void* edx, std::uint32_t x, std::uint32_t y,
                                                           std::uint32_t distance, std::uint32_t player);

S3RE_HOOK(0x0058a2c0, AI_CountEnemySoldiersNear, decltype(&AI_CountEnemySoldiersNear), Original_AI_CountEnemySoldiersNear,
          AI_CountEnemySoldiersNear);
S3RE_HOOK(0x0058a610, AI_CountEnemyBowmenOnTerritoryNear, decltype(&AI_CountEnemyBowmenOnTerritoryNear),
          Original_AI_CountEnemyBowmenOnTerritoryNear, AI_CountEnemyBowmenOnTerritoryNear);

// Purpose: How many enemy soldiers are near a tile; the military AI uses it
// to decide whether a mage should cast a battle spell.
std::int32_t __fastcall AI_CountEnemySoldiersNear(void* /*self*/, void* /*edx*/, std::uint32_t x, std::uint32_t y,
                                                  std::uint32_t distance, std::uint32_t player) {
    std::int32_t count = 0;
    for (std::uint32_t other = 0; other < kPlayers; ++other) {
        const CGameData* world = g_aiMapWorld;
        if (!IsEnemy(world, other, player)) {
            continue;
        }
        for (const SettlerType type : kSoldierTypes) {
            world = g_aiMapWorld;
            for (std::uint32_t id = world->players[other].settler_lists[Value(type)]; id != 0;) {
                const layout::Settler& settler = world->settlers[id];
                if (S3RE_CALL(kTileDistance, TileDistance)(x, y, settler.x, settler.y) < distance) {
                    ++count;
                }
                world = g_aiMapWorld;
                id = world->settlers[id].next;
            }
        }
    }
    return count;
}

// Purpose: How many enemy bowmen stand on a player's own land near a tile; a
// defending unit group of the military AI stays put while there are any.
std::int32_t __fastcall AI_CountEnemyBowmenOnTerritoryNear(void* /*self*/, void* /*edx*/, std::uint32_t x,
                                                           std::uint32_t y, std::uint32_t distance,
                                                           std::uint32_t player) {
    std::int32_t count = 0;
    for (std::uint32_t other = 0; other < kPlayers; ++other) {
        const CGameData* world = g_aiMapWorld;
        if (!IsEnemy(world, other, player)) {
            continue;
        }
        for (const SettlerType type : kBowmanTypes) {
            world = g_aiMapWorld;
            for (std::uint32_t id = world->players[other].settler_lists[Value(type)]; id != 0;) {
                const layout::Settler& settler = world->settlers[id];
                const std::uint32_t settlerX = settler.x, settlerY = settler.y;
                // (the position is not range-checked)
                if ((&world->tiles[0][0])[settlerX * kMapRowTiles + settlerY].owner == player &&
                    S3RE_CALL(kTileDistance, TileDistance)(x, y, settlerX, settlerY) < distance) {
                    ++count;
                }
                world = g_aiMapWorld;
                id = world->settlers[id].next;
            }
        }
    }
    return count;
}

}  // namespace s3re::game
