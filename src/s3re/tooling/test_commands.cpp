#include "tooling/test_commands.h"

#include "game/call.h"
#include "game/enums/terrain.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/typed_fields.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::tooling {

namespace {

using game::Value;
using U = std::uint32_t;

S3RE_CODE_CONSTANT std::uintptr_t kPush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);              // MessageQueue::Push
S3RE_CODE_CONSTANT std::uintptr_t kCheckBuildingSite = S3RE_CODE(0x004d99e0, CGameData_CheckBuildingSite);  // CGameData::CheckBuildingSite(x, y, type, player, mode)
constexpr U kCheckOnly = 0;
constexpr U kSignal = 1;
constexpr U kSearchOffsets = 3000;
constexpr U kDockOffsets = 1300;  // ring offsets up to distance 20

std::uint8_t High(U word) { return static_cast<std::uint8_t>(word >> 8); }
std::uint8_t Low(U word) { return static_cast<std::uint8_t>(word); }

void SetHeader(std::uint8_t (&message)[kTestCommandBytes], game::CommandId id) {
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(id);
    message[2] = kTestCommandBytes;
}

}  // namespace

void PushCommand(game::CLogicThread* self, const std::uint8_t (&message)[kTestCommandBytes]) {
    using Fn = void(__fastcall*)(void* queue, void* edx, const std::uint8_t* dwords, U count, U signal);
    reinterpret_cast<Fn>(kPush)(self->toNet, nullptr, message, kTestCommandBytes / 4, kSignal);
}

void PushPlaceBuilding(game::CLogicThread* self, U player, U x, U y, game::BuildingType type) {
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

void PushDestroyBuilding(game::CLogicThread* self, U player, U building) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    SetHeader(message, game::CommandId::DestroyBuilding);
    message[4] = High(building);
    message[5] = Low(building);
    message[6] = Low(player);
    PushCommand(self, message);
}

void PushDock(game::CLogicThread* self, game::CommandId id, U player, U building, U x, U y) {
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

bool OnMap(const game::CGameData* world, std::int32_t x, std::int32_t y) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    return x >= 0 && y >= 0 && x < size && y < size;
}

bool FindSite(game::CGameData* world, U player, game::BuildingType type, U homeX, U homeY, std::int32_t minDistance,
              std::int32_t maxDistance, U& nextOffset, U& x, U& y) {
    using CheckFn = U(__fastcall*)(game::CGameData*, void*, U, U, U, U, U);
    for (U i = nextOffset; i < kSearchOffsets; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        if (offset.distance < minDistance || offset.distance > maxDistance) {
            continue;
        }
        const std::int32_t siteX = static_cast<std::int32_t>(homeX) + offset.dx;
        const std::int32_t siteY = static_cast<std::int32_t>(homeY) + offset.dy;
        if (!OnMap(world, siteX, siteY)) {
            continue;
        }
        const U earthClass = reinterpret_cast<CheckFn>(kCheckBuildingSite)(
            world, nullptr, static_cast<U>(siteX), static_cast<U>(siteY), Value(type), player, kCheckOnly);
        if ((earthClass & 0xff) == 0) {
            continue;
        }
        nextOffset = i + 1;
        x = static_cast<U>(siteX);
        y = static_cast<U>(siteY);
        return true;
    }
    return false;
}

U SiteBuilding(const game::CGameData* world, U player, game::BuildingType type, U x, U y) {
    const game::layout::Tile& tile = world->tiles[x][y];
    if ((tile.flags & game::layout::kTileHasBuilding) == 0) {
        return 0;
    }
    const game::layout::Building& building = world->buildings[tile.object_number];
    return game::TypeOf(building) == type && building.owner == player ? U{tile.object_number} : 0;
}

bool FindOpenWater(const game::CGameData* world, U fromX, U fromY, U& x, U& y) {
    for (U i = 0; i < kDockOffsets; ++i) {
        const std::int32_t waterX = static_cast<std::int32_t>(fromX) + world->offsets[i].dx;
        const std::int32_t waterY = static_cast<std::int32_t>(fromY) + world->offsets[i].dy;
        if (OnMap(world, waterX, waterY) && world->tiles[waterX][waterY].terrain == game::kTerrainWater5) {
            x = static_cast<U>(waterX);
            y = static_cast<U>(waterY);
            return true;
        }
    }
    return false;
}

}  // namespace s3re::tooling
