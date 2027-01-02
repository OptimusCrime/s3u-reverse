#include "tooling/test_commands.h"

#include "game/enums/terrain.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "tooling/wrapped.h"

#include <cstdint>

namespace s3re::tooling {

namespace {

using game::Value;

constexpr int kCheckOnly = 0;
constexpr int kSignal = 1;
constexpr int kSearchOffsets = 3000;
constexpr int kDockOffsets = 1300;  // ring offsets up to distance 20

std::uint8_t High(int word) { return static_cast<std::uint8_t>(word >> 8); }
std::uint8_t Low(int word) { return static_cast<std::uint8_t>(word); }

void SetHeader(std::uint8_t (&message)[kTestCommandBytes], game::CommandId id) {
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(id);
    message[2] = kTestCommandBytes;
}

}  // namespace

void PushCommand(game::CLogicThread* self, const std::uint8_t* message, std::uint32_t bytes) {
    replay::Hooked_MessageQueue_Push(self->toNet, message, bytes / 4, kSignal);
}

void PushPlaceBuilding(game::CLogicThread* self, int player, int x, int y, game::BuildingType type) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    SetHeader(message, game::CommandId::PlaceBuilding);
    message[4] = High(x);
    message[5] = Low(x);
    message[6] = High(y);
    message[7] = Low(y);
    message[8] = 0;
    message[9] = static_cast<std::uint8_t>(Value(type));
    message[10] = Low(player);
    PushCommand(self, message);
}

void PushDestroyBuilding(game::CLogicThread* self, int player, int building) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    SetHeader(message, game::CommandId::DestroyBuilding);
    message[4] = High(building);
    message[5] = Low(building);
    message[6] = Low(player);
    PushCommand(self, message);
}

void PushDock(game::CLogicThread* self, game::CommandId id, int player, int building, int x, int y) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    SetHeader(message, id);
    message[4] = High(x);
    message[5] = Low(x);
    message[6] = High(y);
    message[7] = Low(y);
    message[8] = High(building);
    message[9] = Low(building);
    message[10] = Low(player);
    PushCommand(self, message);
}

bool OnMap(const game::CGameData* world, int x, int y) {
    const auto size = static_cast<int>(world->map_size);
    return x >= 0 && y >= 0 && x < size && y < size;
}

bool FindSite(game::CGameData* world, int player, game::BuildingType type, int homeX, int homeY, int minDistance,
              int maxDistance, int& nextOffset, int& x, int& y) {
    for (int i = nextOffset; i < kSearchOffsets; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        if (offset.distance < minDistance || offset.distance > maxDistance) {
            continue;
        }
        const int siteX = homeX + offset.dx;
        const int siteY = homeY + offset.dy;
        if (!OnMap(world, siteX, siteY)) {
            continue;
        }
        const int earthClass = world->CheckBuildingSite(siteX, siteY, Value(type), player, kCheckOnly);
        if ((earthClass & 0xff) == 0) {
            continue;
        }
        nextOffset = i + 1;
        x = siteX;
        y = siteY;
        return true;
    }
    return false;
}

int SiteBuilding(const game::CGameData* world, int player, game::BuildingType type, int x, int y) {
    const game::layout::Tile& tile = world->tiles[x][y];
    if ((tile.flags & game::layout::kTileHasBuilding) == 0) {
        return 0;
    }
    const game::layout::Building& building = world->buildings[tile.object_number];
    return building.art == type && building.owner == player ? std::uint32_t{tile.object_number} : 0;
}

bool FindOpenWater(const game::CGameData* world, int fromX, int fromY, int& x, int& y) {
    for (int i = 0; i < kDockOffsets; ++i) {
        const int waterX = fromX + world->offsets[i].dx;
        const int waterY = fromY + world->offsets[i].dy;
        if (OnMap(world, waterX, waterY) && world->tiles[waterX][waterY].terrain == game::kTerrainWater5) {
            x = waterX;
            y = waterY;
            return true;
        }
    }
    return false;
}

}  // namespace s3re::tooling
