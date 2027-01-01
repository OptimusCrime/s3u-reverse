// The military AI's enemy counts near a tile (Rainer\CompMapWorkerAgent.cpp, re/computer_players.md).

#include "game/ai/ai_enemy_search.h"
#include "game/call.h"
#include "game/ai/ai_layout.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;
using layout::kPlayers;

namespace {

// The lists AI::CountEnemySoldiersNear walks, in its order.
constexpr SettlerType kSoldierTypes[] = {
    SettlerType::Swordsman1, SettlerType::Bowman1,  SettlerType::Pikeman1,
    SettlerType::Bowman2,    SettlerType::Pikeman2, SettlerType::Swordsman2,
    SettlerType::Bowman3,    SettlerType::Pikeman3, SettlerType::Swordsman3,
};
// The lists AI::CountEnemyBowmenOnTerritoryNear walks.
constexpr SettlerType kBowmanTypes[] = {SettlerType::Bowman1, SettlerType::Bowman2, SettlerType::Bowman3};

const layout::Player& PlayerAt(const CGameData* world, std::uint32_t player) {
    return (&world->players[0])[player];  // (not range-checked)
}

bool IsEnemy(const CGameData* world, std::uint32_t other, std::uint32_t player) {
    return other != player && world->players[other].team != PlayerAt(world, player).team;
}

}  // namespace

std::int32_t AI_CountEnemySoldiersNear(void* self, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                       std::uint32_t player);
std::int32_t AI_CountEnemyBowmenOnTerritoryNear(void* self, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                                std::uint32_t player);

S3RE_FUNCTION(0x0058a2c0, AI_CountEnemySoldiersNear);
S3RE_FUNCTION(0x0058a610, AI_CountEnemyBowmenOnTerritoryNear);

// 0x58a2c0: How many enemy soldiers are near a tile; the military AI uses it to decide whether a mage should cast a
// battle spell.
std::int32_t AI_CountEnemySoldiersNear(void* /*self*/, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                       std::uint32_t player) {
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
                if (TileDistance(x, y, settler.x, settler.y) < distance) {
                    ++count;
                }
                world = g_aiMapWorld;
                id = world->settlers[id].next;
            }
        }
    }
    return count;
}

// 0x58a610: How many enemy bowmen stand on a player's own land near a tile; a defending unit group of the military AI
// stays put while there are any.
std::int32_t AI_CountEnemyBowmenOnTerritoryNear(void* /*self*/, std::uint32_t x, std::uint32_t y,
                                                std::uint32_t distance, std::uint32_t player) {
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
                    TileDistance(x, y, settlerX, settlerY) < distance) {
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
