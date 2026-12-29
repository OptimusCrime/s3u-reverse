// The T_ECONOMY_AGENT's snapshot of its economy area (computer players A2;
// re/computer_players.md "The economy agent"; EconomyAgent in ai_layout.h).
//
//   0x00567910 T_ECONOMY_AGENT::TakeAreaSnapshot() thiscall on the agent,
//              first step of its run 0x567890: carriers (settlers of type 0
//              in the area, AI_CountAreaSettlersOfType); the population
//              (once the census has counted the settlers, the census's
//              per-player figure, else AI::AreaPopulation); logs, boards,
//              stones, coal, iron and sulfur on the area's piles
//              (AI_AreaGoodsAmount); and the node's buildings per type
//              (g_aiPlayerData->value.building_counts): the common ones, then by
//              race the war machine workshop, the temples, the drink
//              building and the race-only buildings (0 for the other
//              races); a race above 3 leaves the race-specific fields as
//              they are. EAX is not used by the caller.
//   0x0059dcc0 AI::AreaPopulation(const u16* area) fastcall:
//              CGameData::CountAreaSettlersOfClass0(g_aiWorld, *area)
//              (0x50e750); EAX = its result.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area);  // ai/ai_map_queries.cpp

namespace {

using B = BuildingType;
using Agent = EconomyAgent;

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kCountAreaSettlersOfType = 0x0059dc70;    // AI_CountAreaSettlersOfType
constexpr std::uintptr_t kAreaGoodsAmount = 0x0059dc10;            // AI_AreaGoodsAmount
constexpr std::uintptr_t kAreaPopulation = 0x0059dcc0;             // AI::AreaPopulation

constexpr std::uint8_t kCarrierType = 0;  // SettlerType 0: carriers

std::uint16_t GoodsInArea(const Agent& agent, Good good) {
    const std::uint8_t goods = Value(good);
    return static_cast<std::uint16_t>(S3RE_CALL(kAreaGoodsAmount, AI_AreaGoodsAmount)(&goods, &agent.area));
}

// The node's buildings of a type (g_aiPlayerData is re-read each time, as
// in the original).
std::uint16_t NodeCount(B type) {
    return g_aiPlayerData.get()->value.building_counts[Value(type)];
}

}  // namespace

std::uint32_t __fastcall T_ECONOMY_AGENT_TakeAreaSnapshot(Agent* agent, void* edx);
std::uint32_t __fastcall AI_AreaPopulation(const std::uint16_t* area);

using SnapshotFn = decltype(&T_ECONOMY_AGENT_TakeAreaSnapshot);
S3RE_HOOK(0x00567910, T_ECONOMY_AGENT_TakeAreaSnapshot, SnapshotFn, Original_T_ECONOMY_AGENT_TakeAreaSnapshot,
          T_ECONOMY_AGENT_TakeAreaSnapshot);
using AreaPopulationFn = decltype(&AI_AreaPopulation);
S3RE_HOOK(0x0059dcc0, AI_AreaPopulation, AreaPopulationFn, Original_AI_AreaPopulation, AI_AreaPopulation);

// Purpose: How many civilians the player has in an economy area (the
// economy agent's population, and the land evaluation's).
std::uint32_t __fastcall AI_AreaPopulation(const std::uint16_t* area) {
    return g_aiWorld->CountAreaSettlersOfClass0(*area);
}

// Purpose: Before the economy agent decides what to build, it notes the
// area's population, carriers, goods in stock and buildings per type.
std::uint32_t __fastcall T_ECONOMY_AGENT_TakeAreaSnapshot(Agent* agent, void* /*edx*/) {
    const std::uint8_t carrier = kCarrierType;
    agent->carriers = static_cast<std::uint16_t>(S3RE_CALL(kCountAreaSettlersOfType, AI_CountAreaSettlersOfType)(&carrier, &agent->area));
    const AiAgentData& census = g_aiCensus;
    if (census.settlers_counted != 0) {
        // The census's settlers of the player (the low word).
        agent->population = static_cast<std::uint16_t>(census.all_settlers[g_aiPlayerNumber]);
    } else {
        agent->population = static_cast<std::uint16_t>(S3RE_CALL(kAreaPopulation, AI_AreaPopulation)(&agent->area));
    }
    agent->logs = GoodsInArea(*agent, Good::Log);
    agent->boards = GoodsInArea(*agent, Good::Board);
    agent->stones = GoodsInArea(*agent, Good::Stone);
    agent->coal = GoodsInArea(*agent, Good::Coal);
    agent->iron = GoodsInArea(*agent, Good::Iron);
    agent->sulfur = GoodsInArea(*agent, Good::Sulfur);

    // 0x5679cf..0x567b98: the buildings every race has.
    agent->woodcutters = NodeCount(B::Woodcutter);
    agent->stonecutters = NodeCount(B::Stonecutter);
    agent->sawmills = NodeCount(B::Sawmill);
    agent->foresters = NodeCount(B::Forester);
    agent->iron_smelters = NodeCount(B::IronSmelter);
    agent->toolsmiths = NodeCount(B::Toolsmith);
    agent->weaponsmiths = NodeCount(B::Weaponsmith);
    agent->gold_smelters = NodeCount(B::GoldSmelter);
    agent->coal_mines = NodeCount(B::CoalMine);
    agent->iron_mines = NodeCount(B::IronMine);
    agent->gold_mines = NodeCount(B::GoldMine);
    agent->fisheries = NodeCount(B::Fishery);
    agent->farms = NodeCount(B::Farm);
    agent->waterworks = NodeCount(B::Waterworks);
    agent->mills = NodeCount(B::Mill);
    agent->bakeries = NodeCount(B::Bakery);
    agent->pig_farms = NodeCount(B::PigFarm);
    agent->slaughterhouses = NodeCount(B::Slaughterhouse);
    agent->donkey_farms = NodeCount(B::DonkeyFarm);
    agent->barracks = NodeCount(B::Barracks);
    agent->harbours = NodeCount(B::Harbour);
    agent->shipyards = NodeCount(B::Shipyard);
    agent->castles = NodeCount(B::Castle);
    agent->large_towers = NodeCount(B::LargeTower);
    agent->marketplaces = NodeCount(B::Marketplace);
    agent->hospitals = NodeCount(B::Hospital);

    // 0x567bac..0x567dd5 (jump table 0x567de4): the race's own buildings;
    // the fields of the other races' buildings become 0.
    switch (agent->race) {
    case Race::Roman:
        agent->war_workshops = NodeCount(B::CatapultWorkshop);
        agent->small_temples = NodeCount(B::SmallTemple);
        agent->large_temples = NodeCount(B::LargeTemple);
        agent->breweries = 0;
        agent->vineyards = NodeCount(B::Vineyard);
        agent->distilleries = 0;
        agent->meaderies = 0;
        agent->gem_mines = 0;
        agent->powder_makers = 0;
        agent->sulfur_mines = 0;
        agent->rice_farms = 0;
        break;
    case Race::Egyptian:
        agent->war_workshops = NodeCount(B::BallistaWorkshop);
        agent->small_temples = NodeCount(B::Sphinx);
        agent->vineyards = 0;
        agent->large_temples = NodeCount(B::Pyramid);
        agent->distilleries = 0;
        agent->breweries = NodeCount(B::Brewery);
        agent->meaderies = 0;
        agent->gem_mines = NodeCount(B::GemMine);
        agent->powder_makers = 0;
        agent->sulfur_mines = 0;
        agent->rice_farms = 0;
        break;
    case Race::Asian:
        agent->war_workshops = NodeCount(B::CannonWorkshop);
        agent->small_temples = NodeCount(B::SmallPagoda);
        agent->vineyards = 0;
        agent->large_temples = NodeCount(B::LargePagoda);
        agent->breweries = 0;
        agent->meaderies = 0;
        agent->distilleries = NodeCount(B::Distillery);
        agent->gem_mines = 0;
        agent->powder_makers = NodeCount(B::PowderMaker);
        agent->sulfur_mines = NodeCount(B::SulfurMine);
        agent->rice_farms = NodeCount(B::RiceFarm);
        break;
    case Race::Amazon:
        agent->war_workshops = NodeCount(B::LargeGong);
        agent->small_temples = NodeCount(B::AmazonSmallTemple);
        agent->vineyards = 0;
        agent->large_temples = NodeCount(B::AmazonLargeTemple);
        agent->breweries = 0;
        agent->distilleries = 0;
        agent->meaderies = NodeCount(B::Meadery);
        agent->powder_makers = 0;
        agent->gem_mines = NodeCount(B::GemMine);
        agent->rice_farms = 0;
        agent->sulfur_mines = NodeCount(B::AmazonSulfurMine);
        agent->apiaries = NodeCount(B::Apiary);
        agent->laboratories = NodeCount(B::Laboratory);
        break;
    default: break;
    }
    return 0;  // EAX: not used by the caller (0x567890)
}

}  // namespace s3re::game
