#pragma once

#include "game/enums/buildings.h"
#include "game/enums/commands.h"

#include <cstdint>

namespace s3re::game {
struct CGameData;
struct CLogicThread;
}  // namespace s3re::game

// What the scripted tests of a running game (trade_test.cpp,
// workshop_test.cpp) share: the commands a player's clicks send, pushed on
// the logic thread's queue to the network thread (+0x3c4) like the UI's (so
// the recorder records them), and searches in the world, in the order of its
// ring offsets.
namespace s3re::tooling {

constexpr std::uint8_t kTestCommandBytes = 12;

// A finished message (its type, id and size are in bytes 0..2).
void PushCommand(game::CLogicThread* self, const std::uint8_t* message, std::uint32_t bytes = kTestCommandBytes);
// As the build menu sends it.
void PushPlaceBuilding(game::CLogicThread* self, std::uint32_t player, std::uint32_t x, std::uint32_t y,
                       game::BuildingType type);
// As the building menu's destroy button and its "yes" send it.
void PushDestroyBuilding(game::CLogicThread* self, std::uint32_t player, std::uint32_t building);
// SetHarbourDock or SetShipyardDock, as a click on the water on the dock page.
void PushDock(game::CLogicThread* self, game::CommandId id, std::uint32_t player, std::uint32_t building,
              std::uint32_t x, std::uint32_t y);

bool OnMap(const game::CGameData* world, std::int32_t x, std::int32_t y);

// The next tile minDistance..maxDistance from (homeX, homeY), from ring offset
// `nextOffset` on (moved behind it), where CheckBuildingSite allows the building now.
bool FindSite(game::CGameData* world, std::uint32_t player, game::BuildingType type, std::uint32_t homeX,
              std::uint32_t homeY, std::int32_t minDistance, std::int32_t maxDistance, std::uint32_t& nextOffset,
              std::uint32_t& x, std::uint32_t& y);

// The player's building of that type on the tile, 0 if none.
std::uint32_t SiteBuilding(const game::CGameData* world, std::uint32_t player, game::BuildingType type, std::uint32_t x,
                           std::uint32_t y);

// The nearest open water (terrain 5) within 20 tiles; false if none.
bool FindOpenWater(const game::CGameData* world, std::uint32_t fromX, std::uint32_t fromY, std::uint32_t& x,
                   std::uint32_t& y);

}  // namespace s3re::tooling
