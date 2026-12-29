// Small computer-player helpers that give orders for buildings (computer
// players, session 54; Rainer\CompMapWorkerAgent.cpp, re/computer_players.md).
// The orders go out through the command senders of ai_commands.cpp, which
// are called through their S3.EXE addresses with pointers to the values.
//
//   0x0058e200 AI::OrderPlaceBuilding(const u16* x, const u16* y, stack
//              const u16* type, const u8* player) fastcall, ret 8: passes
//              ECX, EDX and both stack arguments unchanged to
//              AI::SendPlaceBuilding 0x58e6a0; EAX = 1. Caller
//              HOUSE_GROUND_REQUEST_NOTE::PlaceBuilding 0x576430.
//   0x0058ede0 AI::NoSmallTowerNear(x, y, player) fastcall (values; stack
//              player), ret 4: 1 unless AI::HasBuildingNear 0x571d90 finds
//              one of the player's small towers (type 15) within 16 of (x,
//              y); else 0. Caller 0x576430.
//   0x0058e930 AI::ClearToolGoodsSettings(const u16* building) fastcall:
//              for the building's owner (Building::owner of record *building)
//              and area (AI::BuildingArea 0x599610, the whole EAX stored as
//              the area dword) sends AI::SendClearGoodsSetting 0x58e8b0 for
//              the tools shovel, hammer, axe, pickaxe, saw, fishing rod and
//              scythe (goods 12..17, 32); EAX = 1. Caller 0x573890.
//   0x0059c0f0 AI::SetForestersWorking(const u16* area, const u16* player)
//              fastcall, every 71 steps from CComputerPlayer::Step: the
//              player's node of the area (AI::FindNode 0x573be0); none ->
//              EAX = 0. Else working = the area's logs (AI::AreaGoodsAmount
//              0x59dc10, asked first) / 5 < the node's woodcutter count
//              (AiArea::building_counts[2]); every finished forester
//              (type 5) whose area (BuildingArea) is the area gets
//              AI::SendSetBuildingWorking 0x58eac0(player, id, working),
//              except, for an Amazon player (race word 3), a forester with
//              one of the player's apiaries (type 51) within 32. EAX =
//              GetBuilding's end flag (1).

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SendPlaceBuilding(const void* x, const void* y, const void* type, const void* player);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_site_queries.cpp
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp
void __fastcall AI_SendClearGoodsSetting(const void* good, const void* player, const void* area);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp
ai::AiAreaNode** __fastcall AI_FindNode(ai::AiAreaNode** out, std::uint32_t player, std::uint32_t area);  // ai/ai_player_nodes.cpp
void __fastcall AI_SendSetBuildingWorking(const void* player, const void* building, const void* working);  // ai/ai_commands.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kSendPlaceBuilding = 0x0058e6a0;       // AI::SendPlaceBuilding
constexpr std::uintptr_t kSendClearGoodsSetting = 0x0058e8b0;   // AI::SendClearGoodsSetting
constexpr std::uintptr_t kSendSetBuildingWorking = 0x0058eac0;  // AI::SendSetBuildingWorking
constexpr std::uintptr_t kHasBuildingNear = 0x00571d90;         // AI::HasBuildingNear
constexpr std::uintptr_t kBuildingArea = 0x00599610;            // AI::BuildingArea (fastcall, const u16*)
constexpr std::uintptr_t kAreaGoodsAmount = 0x0059dc10;         // AI::AreaGoodsAmount (fastcall, pointers)
constexpr std::uintptr_t kFindNode = 0x00573be0;                // AI::FindNode (fastcall)

using BuildingAreaFn = std::uint32_t(__fastcall*)(const void* building);
using GetBuildingFn = layout::Building*(__fastcall*)(std::uint32_t id, std::uint32_t* error);

constexpr std::uint32_t kSmallTowerDistance = 16;  // NoSmallTowerNear
constexpr std::uint32_t kApiaryDistance = 32;      // SetForestersWorking (Amazons)
constexpr std::uint32_t kLogsPerWoodcutter = 5;

}  // namespace

using ClearToolsFn = std::uint32_t(__fastcall*)(const std::uint16_t* building);
using ForestersFn = std::uint32_t(__fastcall*)(const std::uint16_t* area, const std::uint16_t* player);

std::uint32_t __fastcall AI_OrderPlaceBuilding(const void* x, const void* y, const void* type, const void* player);
std::uint32_t __fastcall AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player);
void __fastcall AI_ClearToolGoodsSettings(const std::uint16_t* building);
void __fastcall AI_SetForestersWorking(const std::uint16_t* area, const std::uint16_t* player);

using OrderPlaceFn = decltype(&AI_OrderPlaceBuilding);
S3RE_HOOK(0x0058e200, AI_OrderPlaceBuilding, OrderPlaceFn, Original_AI_OrderPlaceBuilding, AI_OrderPlaceBuilding);
using NoTowerFn = decltype(&AI_NoSmallTowerNear);
S3RE_HOOK(0x0058ede0, AI_NoSmallTowerNear, NoTowerFn, Original_AI_NoSmallTowerNear, AI_NoSmallTowerNear);
S3RE_HOOK(0x0058e930, AI_ClearToolGoodsSettings, decltype(&AI_ClearToolGoodsSettings), Original_AI_ClearToolGoodsSettings,
          AI_ClearToolGoodsSettings);
S3RE_HOOK(0x0059c0f0, AI_SetForestersWorking, decltype(&AI_SetForestersWorking), Original_AI_SetForestersWorking, AI_SetForestersWorking);

// Purpose: Sends the command that places a computer player's building site
// (the last step of a ground request).
std::uint32_t __fastcall AI_OrderPlaceBuilding(const void* x, const void* y, const void* type, const void* player) {
    S3RE_CALL(kSendPlaceBuilding, AI_SendPlaceBuilding)(x, y, type, player);
    return 1;
}

// Purpose: Whether a place is at least 16 away from all of the computer
// player's small towers (probably so that new towers spread out).
std::uint32_t __fastcall AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player) {
    const std::uint32_t found = S3RE_CALL(kHasBuildingNear, AI_HasBuildingNear)(
        Value(BuildingType::SmallTower), x, y, kSmallTowerDistance, player);
    return found == 0 ? 1 : 0;
}

// Purpose: Clears the computer player's goods settings for the tools in a
// building's area (probably so the toolsmith makes them on demand again).
void __fastcall AI_ClearToolGoodsSettings(const std::uint16_t* building) {
    const CGameData* world = g_aiWorld;
    const std::uint8_t owner = world->buildings[*building].owner;
    const std::uint32_t area = S3RE_CALL(kBuildingArea, AI_BuildingArea)(building);
    constexpr Good kTools[] = {Good::Shovel, Good::Hammer,     Good::Axe,   Good::Pickaxe,
                               Good::Saw,    Good::FishingRod, Good::Scythe};
    for (const Good tool : kTools) {
        const std::uint8_t goods = Value(tool);
        S3RE_CALL(kSendClearGoodsSetting, AI_SendClearGoodsSetting)(&goods, &owner, &area);
    }
}

// Purpose: Lets a computer player's foresters in an area work only while
// the area has few logs for its woodcutters (fewer than 5 per woodcutter);
// an Amazon forester next to an apiary is left alone.
void __fastcall AI_SetForestersWorking(const std::uint16_t* area, const std::uint16_t* player) {
    const CGameData* world = g_aiWorld;
    const auto race = static_cast<std::uint16_t>(world->players[*player].race);
    const std::uint8_t logs = Value(Good::Log);
    const std::uint32_t amount = S3RE_CALL(kAreaGoodsAmount, AI_AreaGoodsAmount)(&logs, area);
    AiAreaNode* node = nullptr;
    const AiAreaNode* found = *S3RE_CALL(kFindNode, AI_FindNode)(&node, *player, *area);
    if (found == nullptr) {
        return;
    }
    const std::uint8_t working =
        amount / kLogsPerWoodcutter < found->value.building_counts[Value(BuildingType::Woodcutter)] ? 1 : 0;
    std::uint32_t end = 0;
    for (std::uint32_t id = 1; end == 0;) {
        const layout::Building* building = ai::BuildingOf(id, &end);
        const std::uint32_t buildingId = id++;
        if (building == nullptr || building->buildup != 0 || building->art != BuildingType::Forester) {
            continue;
        }
        if (static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(buildingId))) != *area) {
            continue;
        }
        const auto owner = static_cast<std::uint8_t>(*player);
        if (race == Value(Race::Amazon) &&
            S3RE_CALL(kHasBuildingNear, AI_HasBuildingNear)(Value(BuildingType::Apiary), building->x, building->y,
                                                                  kApiaryDistance, owner) != 0) {
            continue;
        }
        S3RE_CALL(kSendSetBuildingWorking, AI_SendSetBuildingWorking)(&owner, &buildingId, &working);
    }
}

}  // namespace s3re::game
