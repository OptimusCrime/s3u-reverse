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
void PushPlaceBuilding(game::CLogicThread* self, int player, int x, int y, game::BuildingType type);
// As the building menu's destroy button and its "yes" send it.
void PushDestroyBuilding(game::CLogicThread* self, int player, int building);
// SetHarbourDock or SetShipyardDock, as a click on the water on the dock page.
void PushDock(game::CLogicThread* self, game::CommandId id, int player, int building, int x, int y);

bool OnMap(const game::CGameData* world, int x, int y);

// The next tile minDistance..maxDistance from (homeX, homeY), from ring offset
// `nextOffset` on (moved behind it), where CheckBuildingSite allows the building now.
bool FindSite(game::CGameData* world, int player, game::BuildingType type, int homeX, int homeY, int minDistance,
              int maxDistance, int& nextOffset, int& x, int& y);

// The player's building of that type on the tile, 0 if none.
int SiteBuilding(const game::CGameData* world, int player, game::BuildingType type, int x, int y);

// The nearest open water (terrain 5) within 20 tiles; false if none.
bool FindOpenWater(const game::CGameData* world, int fromX, int fromY, int& x, int& y);

}  // namespace s3re::tooling
