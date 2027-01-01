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
    return AI_AreaGoodsAmount(goods, agent.area);
}

// The node's buildings of a type.
std::uint16_t NodeCount(B type) { return g_aiPlayerData->building_counts[Value(type)]; }

}  // namespace

S3RE_METHOD(0x00567910, ai::EconomyAgent::TakeAreaSnapshot);
S3RE_FUNCTION(0x0059dcc0, AI_AreaPopulation);

// 0x59dcc0: How many civilians the player has in an economy area (the economy agent's population, and the land
// evaluation's).
std::uint32_t AI_AreaPopulation(std::uint16_t area) { return g_aiWorld->CountAreaSettlersOfClass0(area); }

// 0x567910: Before the economy agent decides what to build, it notes the area's population, carriers, goods in stock
// and buildings per type. A race above 3 leaves the race-specific fields as they are.
void ai::EconomyAgent::TakeAreaSnapshot() {
    const std::uint8_t carrier = kCarrierType;
    carriers = static_cast<std::uint16_t>(AI_CountAreaSettlersOfType(carrier, area));
    const AiAgentData& census = g_aiCensus;
    if (census.settlers_counted != 0) {
        // The census's settlers of the player (the low word).
        population = static_cast<std::uint16_t>(census.all_settlers[g_aiPlayerNumber]);
    } else {
        population = static_cast<std::uint16_t>(AI_AreaPopulation(area));
    }
    logs = GoodsInArea(*this, Good::Log);
    boards = GoodsInArea(*this, Good::Board);
    stones = GoodsInArea(*this, Good::Stone);
    coal = GoodsInArea(*this, Good::Coal);
    iron = GoodsInArea(*this, Good::Iron);
    sulfur = GoodsInArea(*this, Good::Sulfur);

    // 0x5679cf: the buildings every race has.
    woodcutters = NodeCount(B::Woodcutter);
    stonecutters = NodeCount(B::Stonecutter);
    sawmills = NodeCount(B::Sawmill);
    foresters = NodeCount(B::Forester);
    iron_smelters = NodeCount(B::IronSmelter);
    toolsmiths = NodeCount(B::Toolsmith);
    weaponsmiths = NodeCount(B::Weaponsmith);
    gold_smelters = NodeCount(B::GoldSmelter);
    coal_mines = NodeCount(B::CoalMine);
    iron_mines = NodeCount(B::IronMine);
    gold_mines = NodeCount(B::GoldMine);
    fisheries = NodeCount(B::Fishery);
    farms = NodeCount(B::Farm);
    waterworks = NodeCount(B::Waterworks);
    mills = NodeCount(B::Mill);
    bakeries = NodeCount(B::Bakery);
    pig_farms = NodeCount(B::PigFarm);
    slaughterhouses = NodeCount(B::Slaughterhouse);
    donkey_farms = NodeCount(B::DonkeyFarm);
    barracks = NodeCount(B::Barracks);
    harbours = NodeCount(B::Harbour);
    shipyards = NodeCount(B::Shipyard);
    castles = NodeCount(B::Castle);
    large_towers = NodeCount(B::LargeTower);
    marketplaces = NodeCount(B::Marketplace);
    hospitals = NodeCount(B::Hospital);

    // 0x567bac (jump table 0x567de4): the race's own buildings;
    // the fields of the other races' buildings become 0.
    switch (race) {
    case Race::Roman:
        war_workshops = NodeCount(B::CatapultWorkshop);
        small_temples = NodeCount(B::SmallTemple);
        large_temples = NodeCount(B::LargeTemple);
        breweries = 0;
        vineyards = NodeCount(B::Vineyard);
        distilleries = 0;
        meaderies = 0;
        gem_mines = 0;
        powder_makers = 0;
        sulfur_mines = 0;
        rice_farms = 0;
        break;
    case Race::Egyptian:
        war_workshops = NodeCount(B::BallistaWorkshop);
        small_temples = NodeCount(B::Sphinx);
        vineyards = 0;
        large_temples = NodeCount(B::Pyramid);
        distilleries = 0;
        breweries = NodeCount(B::Brewery);
        meaderies = 0;
        gem_mines = NodeCount(B::GemMine);
        powder_makers = 0;
        sulfur_mines = 0;
        rice_farms = 0;
        break;
    case Race::Asian:
        war_workshops = NodeCount(B::CannonWorkshop);
        small_temples = NodeCount(B::SmallPagoda);
        vineyards = 0;
        large_temples = NodeCount(B::LargePagoda);
        breweries = 0;
        meaderies = 0;
        distilleries = NodeCount(B::Distillery);
        gem_mines = 0;
        powder_makers = NodeCount(B::PowderMaker);
        sulfur_mines = NodeCount(B::SulfurMine);
        rice_farms = NodeCount(B::RiceFarm);
        break;
    case Race::Amazon:
        war_workshops = NodeCount(B::LargeGong);
        small_temples = NodeCount(B::AmazonSmallTemple);
        vineyards = 0;
        large_temples = NodeCount(B::AmazonLargeTemple);
        breweries = 0;
        distilleries = 0;
        meaderies = NodeCount(B::Meadery);
        powder_makers = 0;
        gem_mines = NodeCount(B::GemMine);
        rice_farms = 0;
        sulfur_mines = NodeCount(B::AmazonSulfurMine);
        apiaries = NodeCount(B::Apiary);
        laboratories = NodeCount(B::Laboratory);
        break;
    default: break;
    }
}

}  // namespace s3re::game
