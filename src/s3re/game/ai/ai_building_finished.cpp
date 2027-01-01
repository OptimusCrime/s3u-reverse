// What a computer player does when one of its buildings is finished (Rainer\compGlobs.cpp).

#include "game/ai/ai_building_finished.h"
#include "game/ai/ai_building_orders.h"
#include "game/ai/ai_commands.h"
#include "game/ai/ai_force_production.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_small_helpers.h"
#include "game/ai/ai_work_area_finders.h"
#include "game/ai/ai_work_areas.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::int32_t kComputerControlled = 2;  // Player::active of a computer player
constexpr std::uint32_t kGarrisonOp = 1;
constexpr std::uint8_t kGoods13 = 13;  // the goods the residences ask for (EnsureGoodsSupply)
constexpr std::uint8_t kGoods12 = 12;

// 0x57390d..0x57394c: the owner's records of the building's area.
void UnblockType(std::uint8_t owner, std::uint16_t area, std::uint8_t type) {
    for (AiArea& record : g_aiLandEvaluation->areas[owner]) {
        if (record.area != area) {
            continue;
        }
        record.type_blocked[type] = 0;
        if (record.sites > 0) {
            --record.sites;
        }
    }
}

using WorkAreaFinder = decltype(&AI_FindFarmWorkArea);

// 0x573970.. (and the four like it): the work area the finder picks, sent.
void SendWorkArea(WorkAreaFinder finder, const layout::Building* building, std::uint32_t id, std::uint8_t owner,
                  std::uint16_t x, std::uint16_t y) {
    finder(building, &x, &y);
    const std::uint32_t building16 = id & 0xffff;
    AI_SendSetWorkArea(&building16, &owner, &x, &y);
}

void EnsureSupply(std::uint8_t goods, std::uint8_t owner, const std::uint32_t* area) {
    AI_EnsureGoodsSupply(&goods, &owner, ai::LowWord(*area));
}

// The gem mine replaces the owner's gold industry.
void DestroyGoldIndustry(std::uint8_t owner) {
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* other = ai::BuildingOf(id, &error);
        if (other != nullptr && other->owner == owner &&
            (other->art == BuildingType::GoldMine || other->art == BuildingType::GoldSmelter)) {
            const std::uint32_t building = id;
            AI_SendDestroyBuilding(&building, &owner);
        }
    } while (error == 0);
}

}  // namespace

void AI_OnBuildingFinished(std::uint32_t id);
S3RE_FUNCTION(0x00573890, AI_OnBuildingFinished);

// 0x573890: A computer player's building was finished: its type may be planned again in that area, and some types need
// a follow-up order (a work area, tool settings, goods, a garrison, or tearing down the gold industry for a gem mine).
void AI_OnBuildingFinished(std::uint32_t id) {
    const layout::Building* building = AI_BuildingIfUsed_58e1c0(id);
    if (building == nullptr) {
        DebugLog(texts::kAiFinishedHouseGone);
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
        return AI_BuildingArea(ai::LowWord(building32));
    }();
    UnblockType(owner, static_cast<std::uint16_t>(area), type);
    using B = BuildingType;
    switch (type) {
    case Value(B::Farm): SendWorkArea(&AI_FindFarmWorkArea, building, id, owner, x, y); break;
    case Value(B::Waterworks): SendWorkArea(&AI_FindWaterworksWorkArea, building, id, owner, x, y); break;
    case Value(B::Fishery): SendWorkArea(&AI_FindFisheryWorkArea, building, id, owner, x, y); break;
    case Value(B::RiceFarm): SendWorkArea(&AI_FindRiceFarmWorkArea, building, id, owner, x, y); break;
    case Value(B::Vineyard): SendWorkArea(&AI_FindVineyardWorkArea, building, id, owner, x, y); break;
    case Value(B::Toolsmith): {
        const std::uint32_t building32 = id;
        AI_ClearToolGoodsSettings(ai::LowWord(building32));
        break;
    }
    case Value(B::MediumResidence): EnsureSupply(kGoods13, owner, &area); break;
    case Value(B::LargeResidence):
        EnsureSupply(kGoods13, owner, &area);
        EnsureSupply(kGoods12, owner, &area);
        break;
    case Value(B::LargeTower):
    case Value(B::Castle): {
        AI_SendChangeGarrison(owner, id & 0xffff, kGarrisonOp);
        break;
    }
    case Value(B::GemMine): DestroyGoldIndustry(owner); break;
    default: break;
    }
}

}  // namespace s3re::game
