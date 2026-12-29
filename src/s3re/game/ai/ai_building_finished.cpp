// AI::OnBuildingFinished (0x00573890; Rainer\compGlobs.cpp; computer
// players, session 56): fastcall (building id), called by the land
// evaluation's event processing 0x554980 when a building is finished. EAX is
// not used (0x554980 overwrites it).
//
// A building that no longer exists (AI::BuildingIfUsed 0x58e1c0) only logs
// "RAINER: Haus das fertig sein soll gibt es nicht mehr!". Otherwise, only
// for computer players (Player::active == 2):
// 1. Every node of the owner's area list (CEvaLand::lists) with the
//    building's area (AI::BuildingArea 0x599610): type_blocked[type] = 0
//    and one construction site less (AiArea::sites, not below 0).
// 2. By type (jump table 0x573b8c / 0x573bb8):
//    - farm, waterworks, fishery, rice farm, vineyard: the work area its
//      finder (0x59ac50, 0x59ba90, 0x59b780, 0x59b0a0, 0x59b430) picks,
//      starting from the building's position, is sent (AI::SendSetWorkArea
//      0x58e220);
//    - toolsmith: AI::ClearToolGoodsSettings 0x58e930;
//    - medium residence: AI::EnsureGoodsSupply(13); large residence: (13),
//      then (12);
//    - large tower, castle: AI::SendChangeGarrison(player, building, 1);
//    - gem mine: every gold mine and gold smelter of the owner is torn down
//      (AI::SendDestroyBuilding 0x58e5c0; all buildings through
//      AI::GetBuilding 0x58e170 until its error flag).

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SendSetWorkArea(const void* building, const void* player, const void* xPtr, const void* yPtr);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area);  // ai/ai_force_production.cpp
void __fastcall AI_SendDestroyBuilding(const void* building, const void* player);  // ai/ai_commands.cpp
s3re::game::layout::Building* __fastcall AI_BuildingIfUsed_58e1c0(std::uint32_t id);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp
void __fastcall AI_ClearToolGoodsSettings(const std::uint16_t* building);  // ai/ai_building_orders.cpp
void __fastcall AI_SendChangeGarrison(std::uint32_t op, std::uint32_t building, std::uint32_t third);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_FindFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_areas.cpp
std::uint32_t __fastcall AI_FindFisheryWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindRiceFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindVineyardWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp

namespace {

constexpr std::uintptr_t kBuildingIfUsed = 0x0058e1c0;         // fastcall (id)
constexpr std::uintptr_t kBuildingArea = 0x00599610;           // fastcall (const u16* building)
constexpr std::uintptr_t kFindFarmWorkArea = 0x0059ac50;       // fastcall (building, u16* x; u16* y)
constexpr std::uintptr_t kFindWaterworksWorkArea = 0x0059ba90;
constexpr std::uintptr_t kFindFisheryWorkArea = 0x0059b780;
constexpr std::uintptr_t kFindRiceFarmWorkArea = 0x0059b0a0;
constexpr std::uintptr_t kFindVineyardWorkArea = 0x0059b430;
constexpr std::uintptr_t kSendSetWorkArea = 0x0058e220;        // fastcall (building*, player*; x*, y*)
constexpr std::uintptr_t kClearToolGoodsSettings = 0x0058e930;  // fastcall (const u16* building)
constexpr std::uintptr_t kEnsureGoodsSupply = 0x00573760;      // fastcall (goods*, player*; area*)
constexpr std::uintptr_t kSendChangeGarrison = 0x0058e630;     // fastcall (player, building; op)
constexpr std::uintptr_t kSendDestroyBuilding = 0x0058e5c0;    // fastcall (building*, player*)

constexpr std::int32_t kComputerControlled = 2;  // Player::active of a computer player
constexpr std::uint32_t kGarrisonOp = 1;
constexpr std::uint8_t kGoods13 = 13;  // the goods the residences ask for (EnsureGoodsSupply)
constexpr std::uint8_t kGoods12 = 12;

// 0x57390d..0x57394c: the owner's nodes of the building's area.
void UnblockType(std::uint8_t owner, std::uint16_t area, std::uint8_t type) {
    // (the list head is read from g_aiLandEvaluation again for each step)
    const auto head = [owner] {
        return g_aiLandEvaluation->lists[owner].head;
    };
    for (AiAreaNode* node = head()->next; node != head(); node = node->next) {
        if (node->value.area != area) {
            continue;
        }
        node->value.type_blocked[type] = 0;
        if (node->value.sites > 0) {
            --node->value.sites;
        }
    }
}

using WorkAreaFinder = decltype(&AI_FindFarmWorkArea);

// 0x573970.. (and the four like it): the work area the finder picks, sent.
void SendWorkArea(WorkAreaFinder finder, const layout::Building* building, std::uint32_t id, std::uint8_t owner,
                  std::uint16_t x, std::uint16_t y) {
    finder(building, &x, &y);
    const std::uint32_t building16 = id & 0xffff;
    S3RE_CALL(kSendSetWorkArea, AI_SendSetWorkArea)(&building16, &owner, &x, &y);
}

void EnsureSupply(std::uint8_t goods, std::uint8_t owner, const std::uint32_t* area) {
    using Fn = std::uint32_t(__fastcall*)(const std::uint8_t*, const std::uint8_t*, const void*);
    S3RE_CALL(kEnsureGoodsSupply, AI_EnsureGoodsSupply)(&goods, &owner, ai::LowWord(*area));
}

// 0x573b38..0x573b83: the gem mine replaces the owner's gold industry.
void DestroyGoldIndustry(std::uint8_t owner) {
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        using GetFn = const layout::Building*(__fastcall*)(std::uint32_t, std::uint32_t*);
        const layout::Building* other = ai::BuildingOf(id, &error);
        if (other != nullptr && other->owner == owner &&
            (other->art == BuildingType::GoldMine || other->art == BuildingType::GoldSmelter)) {
            const std::uint32_t building = id;
            S3RE_CALL(kSendDestroyBuilding, AI_SendDestroyBuilding)(&building, &owner);
        }
    } while (error == 0);
}

}  // namespace

void __fastcall AI_OnBuildingFinished(std::uint32_t id);
using FinishedFn = decltype(&AI_OnBuildingFinished);
S3RE_HOOK(0x00573890, AI_OnBuildingFinished, FinishedFn, Original_AI_OnBuildingFinished, AI_OnBuildingFinished);

// Purpose: A computer player's building was finished: its type may be
// planned again in that area, and some types need a follow-up order (a work
// area, tool settings, goods, a garrison, or tearing down the gold industry
// for a gem mine).
void __fastcall AI_OnBuildingFinished(std::uint32_t id) {
    using LookupFn = const layout::Building*(__fastcall*)(std::uint32_t);
    const layout::Building* building = S3RE_CALL(kBuildingIfUsed, AI_BuildingIfUsed_58e1c0)(id);
    if (building == nullptr) {
        GameDebugLog(texts::kAiFinishedHouseGone);
        return;
    }
    const std::uint8_t owner = building->owner;
    if (g_aiWorld.get()->players[owner].active != kComputerControlled) {
        return;
    }
    const std::uint16_t x = building->x;
    const std::uint16_t y = building->y;
    const std::uint8_t type = Value(building->art);
    const std::uint32_t area = [&] {
        const std::uint32_t building32 = id;
        using AreaFn = std::uint32_t(__fastcall*)(const void*);
        return S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(building32));
    }();
    UnblockType(owner, static_cast<std::uint16_t>(area), type);
    using B = BuildingType;
    switch (type) {
    case Value(B::Farm): SendWorkArea(S3RE_CALL(kFindFarmWorkArea, AI_FindFarmWorkArea), building, id, owner, x, y); break;
    case Value(B::Waterworks): SendWorkArea(S3RE_CALL(kFindWaterworksWorkArea, AI_FindWaterworksWorkArea), building, id, owner, x, y); break;
    case Value(B::Fishery): SendWorkArea(S3RE_CALL(kFindFisheryWorkArea, AI_FindFisheryWorkArea), building, id, owner, x, y); break;
    case Value(B::RiceFarm): SendWorkArea(S3RE_CALL(kFindRiceFarmWorkArea, AI_FindRiceFarmWorkArea), building, id, owner, x, y); break;
    case Value(B::Vineyard): SendWorkArea(S3RE_CALL(kFindVineyardWorkArea, AI_FindVineyardWorkArea), building, id, owner, x, y); break;
    case Value(B::Toolsmith): {
        const std::uint32_t building32 = id;
        S3RE_CALL(kClearToolGoodsSettings, AI_ClearToolGoodsSettings)(ai::LowWord(building32));
        break;
    }
    case Value(B::MediumResidence): EnsureSupply(kGoods13, owner, &area); break;
    case Value(B::LargeResidence):
        EnsureSupply(kGoods13, owner, &area);
        EnsureSupply(kGoods12, owner, &area);
        break;
    case Value(B::LargeTower):
    case Value(B::Castle): {
        S3RE_CALL(kSendChangeGarrison, AI_SendChangeGarrison)(owner, id & 0xffff, kGarrisonOp);
        break;
    }
    case Value(B::GemMine): DestroyGoldIndustry(owner); break;
    default: break;
    }
}

}  // namespace s3re::game
