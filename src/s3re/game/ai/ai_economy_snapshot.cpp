// The economy agent's snapshot of its economy area (re/computer_players.md "The economy agent"; EconomyAgent in
// ai_layout.h).

#include "game/ai/ai_economy_snapshot.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

using B = BuildingType;
using Agent = EconomyAgent;

constexpr std::uint8_t kCarrierType = 0;  // SettlerType 0: carriers

std::uint16_t GoodsInArea(const Agent& agent, Good good) {
    const std::uint8_t goods = Value(good);
    return static_cast<std::uint16_t>(AI_AreaGoodsAmount(&goods, &agent.area));
}

// The node's buildings of a type.
std::uint16_t NodeCount(B type) { return g_aiPlayerData->building_counts[Value(type)]; }

}  // namespace

std::uint32_t T_ECONOMY_AGENT_TakeAreaSnapshot(Agent* agent);
std::uint32_t AI_AreaPopulation(const std::uint16_t* area);

S3RE_FUNCTION(0x00567910, T_ECONOMY_AGENT_TakeAreaSnapshot);
S3RE_FUNCTION(0x0059dcc0, AI_AreaPopulation);

// 0x59dcc0: How many civilians the player has in an economy area (the economy agent's population, and the land
// evaluation's).
std::uint32_t AI_AreaPopulation(const std::uint16_t* area) { return g_aiWorld->CountAreaSettlersOfClass0(*area); }

// 0x567910: Before the economy agent decides what to build, it notes the area's population, carriers, goods in stock
// and buildings per type. A race above 3 leaves the race-specific fields as they are.
std::uint32_t T_ECONOMY_AGENT_TakeAreaSnapshot(Agent* agent) {
    const std::uint8_t carrier = kCarrierType;
    agent->carriers = static_cast<std::uint16_t>(AI_CountAreaSettlersOfType(&carrier, &agent->area));
    const AiAgentData& census = g_aiCensus;
    if (census.settlers_counted != 0) {
        // The census's settlers of the player (the low word).
        agent->population = static_cast<std::uint16_t>(census.all_settlers[g_aiPlayerNumber]);
    } else {
        agent->population = static_cast<std::uint16_t>(AI_AreaPopulation(&agent->area));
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
    return 0;
}

}  // namespace s3re::game
