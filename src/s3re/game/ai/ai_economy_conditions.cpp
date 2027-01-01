// The economy agent's building conditions (re/computer_players.md "The economy agent"). Each run of the agent takes a
// snapshot of the current node's area (EconomyAgent in ai_layout.h: population, goods in stock, buildings per type) and
// then calls one condition per building type that isn't waiting or blocked. A condition that finds the type missing asks
// for it with a priority; the highest per type is kept.

#include "game/ai/ai_building_queries.h"
#include "game/ai/ai_economy_conditions.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "msvc6/truncate.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

using B = BuildingType;
using Agent = EconomyAgent;

constexpr std::uint32_t kAnyPlace = 0xffffffff;  // as x and y
constexpr std::size_t kStages = 4;               // population stages 0..3

// Asks for a building type with a priority (the agent doesn't choose a place).
void Request(B type, std::uint32_t priority) { AI_RecordBestCandidate(Value(type), priority, kAnyPlace, kAnyPlace); }

// The computer player's finished buildings of a type in the agent's area.
std::uint16_t FinishedInArea(const Agent& agent, B type) {
    return static_cast<std::uint16_t>(AI_CountBuildings(g_aiPlayerNumber, Value(type), agent.area));
}

// Units of a goods type on the piles of the agent's area.
std::uint32_t GoodsInArea(const Agent& agent, Good good) {
    const std::uint8_t goods = Value(good);
    return AI_AreaGoodsAmount(&goods, &agent.area);
}

std::uint16_t PopulationStage(std::uint16_t population) {
    for (std::uint16_t stage = 0; stage + 1 < kStages; ++stage) {
        if (population < g_aiPopulationStages[stage + 1]) {
            return stage;
        }
    }
    return kStages - 1;
}

// How many buildings of a kind the agent wants for its population (whose stage is stored): wanted[stage] + (population -
// stage start) * slope, the slopes in reverse order (g_aiWanted*Slopes). In double, in the original's order.
std::uint32_t WantedForPopulation(Agent& agent, const float* slopes, const std::uint8_t* wanted) {
    const std::uint16_t stage = PopulationStage(agent.population);
    agent.stage = stage;
    const std::int32_t above = agent.population - g_aiPopulationStages[stage];
    const double slope = slopes[kStages - 1 - stage];
    return static_cast<std::uint32_t>(
        msvc6::Truncated(static_cast<double>(above) * slope + static_cast<double>(wanted[stage])));
}

// The priority for a ratio "have * 100 / wanted": the fewer, the higher.
std::uint32_t PriorityForRatio(std::int32_t ratio, const std::uint32_t (&priorities)[5]) {
    constexpr std::int32_t kBelow[5] = {10, 30, 50, 70, 100};
    for (std::size_t i = 0; i < 5; ++i) {
        if (ratio < kBelow[i]) {
            return priorities[i];
        }
    }
    return 0;
}

// The three population limits of T_ECONOMY_AGENT::ConsiderRiceFarm / T_ECONOMY_AGENT::ConsiderApiary /
// T_ECONOMY_AGENT::ConsiderDrinkBuilding: above stages[4] / 4 (500), stages[3] / 2 (250) and stages[2] (100).
enum class Crowd { Small, Medium, Large, Huge };
Crowd CrowdOf(std::uint16_t population) {
    if (population > static_cast<std::uint16_t>(g_aiPopulationStages[4] >> 2)) {
        return Crowd::Huge;
    }
    if (population > static_cast<std::uint16_t>(g_aiPopulationStages[3] >> 1)) {
        return Crowd::Large;
    }
    if (population > g_aiPopulationStages[2]) {
        return Crowd::Medium;
    }
    return Crowd::Small;
}

// The priority ladder of the mine and smelter conditions for "have * 100 /
// wanted" (0x568c72..0x568cb6): 10000 below 10 % down to 500 below 100 %.
// No wanted count (its low word is 0): 0. Stores the ratio.
std::uint16_t MineSupplyPriority(Agent& agent, std::uint16_t have, std::uint32_t wanted) {
    const auto wanted16 = static_cast<std::uint16_t>(wanted);
    if (wanted16 == 0) {
        return 0;
    }
    const std::int32_t ratio = have * 100 / wanted16;
    agent.stock_ratio = ratio;
    return static_cast<std::uint16_t>(PriorityForRatio(ratio, {10000, 5000, 2000, 1000, 500}));
}

// Coal mine and iron mine: the goods in stock against the demand of their users; a higher priority replaces `supply`. The
// result is stored in last_priority and requested.
void RequestMine(Agent& agent, B type, std::uint16_t supply, std::int32_t users, std::uint16_t mines,
                 std::uint16_t stock) {
    const std::int32_t demand = (users * 2 - mines) * 20 - stock;
    std::uint16_t priority = supply;
    if (demand > 0) {
        const std::int32_t ratio = stock * 100 / demand;
        agent.stock_ratio = ratio;
        const auto shortage = static_cast<std::uint16_t>(PriorityForRatio(ratio, {50000, 20000, 10000, 5000, 1000}));
        if (shortage > supply) {
            priority = shortage;
        }
    }
    agent.last_priority = priority;
    Request(type, priority);
}

}  // namespace

void T_ECONOMY_AGENT_ConsiderSawmill(Agent* agent);
void T_ECONOMY_AGENT_ConsiderWoodcutter(Agent* agent);
void T_ECONOMY_AGENT_ConsiderStonecutter(Agent* agent);
void T_ECONOMY_AGENT_ConsiderForester(Agent* agent);
void T_ECONOMY_AGENT_ConsiderCoalMine(Agent* agent);
void T_ECONOMY_AGENT_ConsiderIronMine(Agent* agent);
void T_ECONOMY_AGENT_ConsiderIronSmelter(Agent* agent);
void T_ECONOMY_AGENT_ConsiderToolsmith(Agent* agent);
void T_ECONOMY_AGENT_ConsiderWeaponsmith(Agent* agent);
void T_ECONOMY_AGENT_ConsiderRiceFarm(Agent* agent);
void T_ECONOMY_AGENT_ConsiderFishery(Agent* agent);
void T_ECONOMY_AGENT_ConsiderFarm(Agent* agent);
void T_ECONOMY_AGENT_ConsiderMill(Agent* agent);
void T_ECONOMY_AGENT_ConsiderBakery(Agent* agent);
void T_ECONOMY_AGENT_ConsiderPigFarm(Agent* agent);
void T_ECONOMY_AGENT_ConsiderSlaughterhouse(Agent* agent);
void T_ECONOMY_AGENT_ConsiderWaterworks(Agent* agent);
void T_ECONOMY_AGENT_ConsiderBarracks(Agent* agent);
void T_ECONOMY_AGENT_ConsiderGoldMine(Agent* agent);
void T_ECONOMY_AGENT_ConsiderGoldSmelter(Agent* agent);
void T_ECONOMY_AGENT_ConsiderStorehouse(Agent* agent);
void T_ECONOMY_AGENT_ConsiderHospital(Agent* agent);
void T_ECONOMY_AGENT_ConsiderGemMine(Agent* agent);
void T_ECONOMY_AGENT_ConsiderSulfurMine(Agent* agent);
void T_ECONOMY_AGENT_ConsiderPowderMaker(Agent* agent);
void T_ECONOMY_AGENT_ConsiderCharcoalBurner(Agent* agent);
void T_ECONOMY_AGENT_ConsiderSmallTemple(Agent* agent);
void T_ECONOMY_AGENT_ConsiderLargeTemple(Agent* agent);
void T_ECONOMY_AGENT_ConsiderApiary(Agent* agent);
void T_ECONOMY_AGENT_ConsiderDrinkBuilding(Agent* agent);

S3RE_FUNCTION(0x00567e00, T_ECONOMY_AGENT_ConsiderWoodcutter);
S3RE_FUNCTION(0x00568420, T_ECONOMY_AGENT_ConsiderStonecutter);
S3RE_FUNCTION(0x00568250, T_ECONOMY_AGENT_ConsiderSawmill);
S3RE_FUNCTION(0x005682b0, T_ECONOMY_AGENT_ConsiderForester);
S3RE_FUNCTION(0x00568bc0, T_ECONOMY_AGENT_ConsiderCoalMine);
S3RE_FUNCTION(0x00568d80, T_ECONOMY_AGENT_ConsiderIronMine);
S3RE_FUNCTION(0x00568f40, T_ECONOMY_AGENT_ConsiderIronSmelter);
S3RE_FUNCTION(0x00569160, T_ECONOMY_AGENT_ConsiderToolsmith);
S3RE_FUNCTION(0x005691b0, T_ECONOMY_AGENT_ConsiderWeaponsmith);
S3RE_FUNCTION(0x00569330, T_ECONOMY_AGENT_ConsiderRiceFarm);
S3RE_FUNCTION(0x005693c0, T_ECONOMY_AGENT_ConsiderFishery);
S3RE_FUNCTION(0x00569430, T_ECONOMY_AGENT_ConsiderFarm);
S3RE_FUNCTION(0x00569490, T_ECONOMY_AGENT_ConsiderMill);
S3RE_FUNCTION(0x005694f0, T_ECONOMY_AGENT_ConsiderBakery);
S3RE_FUNCTION(0x00569520, T_ECONOMY_AGENT_ConsiderPigFarm);
S3RE_FUNCTION(0x00569590, T_ECONOMY_AGENT_ConsiderSlaughterhouse);
S3RE_FUNCTION(0x005695e0, T_ECONOMY_AGENT_ConsiderWaterworks);
S3RE_FUNCTION(0x00569640, T_ECONOMY_AGENT_ConsiderBarracks);
S3RE_FUNCTION(0x005696d0, T_ECONOMY_AGENT_ConsiderGoldMine);
S3RE_FUNCTION(0x00569860, T_ECONOMY_AGENT_ConsiderGoldSmelter);
S3RE_FUNCTION(0x00569900, T_ECONOMY_AGENT_ConsiderStorehouse);
S3RE_FUNCTION(0x005699d0, T_ECONOMY_AGENT_ConsiderHospital);
S3RE_FUNCTION(0x00569a00, T_ECONOMY_AGENT_ConsiderGemMine);
S3RE_FUNCTION(0x00569a30, T_ECONOMY_AGENT_ConsiderSulfurMine);
S3RE_FUNCTION(0x00569aa0, T_ECONOMY_AGENT_ConsiderPowderMaker);
S3RE_FUNCTION(0x00569b00, T_ECONOMY_AGENT_ConsiderCharcoalBurner);
S3RE_FUNCTION(0x00569b30, T_ECONOMY_AGENT_ConsiderSmallTemple);
S3RE_FUNCTION(0x00569c00, T_ECONOMY_AGENT_ConsiderLargeTemple);
S3RE_FUNCTION(0x00569c90, T_ECONOMY_AGENT_ConsiderApiary);
S3RE_FUNCTION(0x00569d20, T_ECONOMY_AGENT_ConsiderDrinkBuilding);

namespace {

// The woodcutter and stonecutter conditions share their shape. Per race (0..3; others keep the default slope 0.0) and
// population stage, two lines "start value + (population - stage start) * slope" (in double, in this order) give the
// wanted cutters and the wanted stock. The cutters per wanted cutters and the stock per wanted stock give two priorities;
// the higher one is stored in last_priority. If the stock's is higher but there are already enough cutters, it is
// lowered: by 65000 per cutter beyond the wanted (one race: Asians for the woodcutter, Egyptians for the stonecutter) or
// by 65000 (the other races; a race above 3: by 0).
struct CutterCurves {
    const float (*slopes)[4];     // [3 - race] cutters, [7 - race] stock, each [3 - stage]
    const std::uint8_t* cutters;  // wanted cutters at the stage start, [race * 5 + stage]
    const std::uint8_t* stock;    // wanted stock at the stage start
    Race surplusRace;             // lowered per surplus cutter
    bool stockDivisorIsWord;      // woodcutter: the wanted stock's low word; stonecutter: the whole dword
};

void ConsiderCutters(Agent& agent, B type, const CutterCurves& curves, std::uint16_t cutters, std::int32_t stock) {
    const std::uint16_t population = agent.population;
    const std::uint16_t stage = PopulationStage(population);
    float cutterSlope = g_aiDefaultSlope;
    float stockSlope = g_aiDefaultSlope;
    if (static_cast<std::uint32_t>(agent.race) <= 3) {
        cutterSlope = curves.slopes[3 - Value(agent.race)][kStages - 1 - stage];
        stockSlope = curves.slopes[7 - Value(agent.race)][kStages - 1 - stage];
    }
    agent.stage = stage;
    const std::int32_t index = Value(agent.race) * 5 + stage;  // (not range-checked)
    const std::int32_t above = population - g_aiPopulationStages[stage];
    const auto wantedCutters = static_cast<std::uint16_t>(
        msvc6::Truncated(static_cast<double>(above) * cutterSlope + static_cast<double>(curves.cutters[index])));
    std::uint32_t cutterPriority = 0;
    if (wantedCutters != 0) {
        const std::int32_t ratio = cutters * 100 / wantedCutters;
        agent.stock_ratio = ratio;
        cutterPriority = PriorityForRatio(ratio, {65000, 55000, 45000, 25000, 10000});
    }
    const std::uint32_t wantedStock = static_cast<std::uint32_t>(
        msvc6::Truncated(static_cast<double>(above) * stockSlope + static_cast<double>(curves.stock[index])));
    std::uint32_t stockPriority = 0;
    const std::int32_t divisor =
        curves.stockDivisorIsWord ? static_cast<std::uint16_t>(wantedStock) : static_cast<std::int32_t>(wantedStock);
    if (divisor > 0) {
        const std::int32_t ratio = stock * 100 / divisor;
        agent.stock_ratio = ratio;
        stockPriority = PriorityForRatio(ratio, {65000, 45000, 35000, 15000, 5000});
    }
    const auto cutterWord = static_cast<std::uint16_t>(cutterPriority);
    const auto stockWord = static_cast<std::uint16_t>(stockPriority);
    agent.last_priority = stockWord > cutterWord ? stockWord : cutterWord;
    if (stockWord > cutterWord && cutters >= wantedCutters) {
        std::int32_t lower = 0;
        if (static_cast<std::uint32_t>(agent.race) <= 3) {
            lower = agent.race == curves.surplusRace
                        ? static_cast<std::int32_t>(65000u * static_cast<std::uint32_t>(cutters - wantedCutters))
                        : 65000;
        }
        const auto priority = static_cast<std::int32_t>(agent.last_priority);
        agent.last_priority = priority > lower ? static_cast<std::uint32_t>(priority - lower) : 0;
    }
    Request(type, static_cast<std::uint16_t>(agent.last_priority));
}

}  // namespace

// 0x567e00: Asks for woodcutters by the population (per race and stage) and by the wood in stock.
void T_ECONOMY_AGENT_ConsiderWoodcutter(Agent* agent) {
    const CutterCurves curves{g_aiWoodcutterSlopes.get(), &g_aiWantedWoodcutters.get()[0][0],
                              &g_aiWantedWoodStock.get()[0][0], Race::Asian, true};
    ConsiderCutters(*agent, B::Woodcutter, curves, agent->woodcutters, agent->boards + agent->logs);
}

// 0x568420: Asks for a stonecutter (at once if the area has none), else by the population (per race and stage) and by
// the stones in stock.
void T_ECONOMY_AGENT_ConsiderStonecutter(Agent* agent) {
    if (agent->stonecutters == 0) {
        Request(B::Stonecutter, 65000);
        return;
    }
    // (0x65a8c8: g_aiWantedGoldMines is the Roman row of this per-race table.)
    const CutterCurves curves{g_aiStonecutterSlopes.get(), g_aiWantedGoldMines.get(), &g_aiWantedStoneStock.get()[0][0],
                              Race::Egyptian, false};
    ConsiderCutters(*agent, B::Stonecutter, curves, agent->stonecutters, agent->stones);
}

// 0x568250: Asks for a sawmill when the area has none or too few for its woodcutters (one per three).
void T_ECONOMY_AGENT_ConsiderSawmill(Agent* agent) {
    if (agent->sawmills == 0) {
        Request(B::Sawmill, 65000);
        return;
    }
    if ((agent->woodcutters + 2) / 3 - agent->sawmills > 0) {
        Request(B::Sawmill, g_aiBuildPriorityCaps[Value(B::Sawmill)]);
    }
}

// What the original grades for a race above 3: a large number (the address of the agent).
constexpr std::int32_t kAddressAsSurplus = 1000000;

// 0x5682b0: Asks for a forester, the more urgently the more the woodcutters outnumber the foresters (and the less wood
// is in stock).
void T_ECONOMY_AGENT_ConsiderForester(Agent* agent) {
    const std::int32_t woodcutters = agent->woodcutters;
    const std::int32_t foresters = agent->foresters;
    std::int32_t surplus;
    switch (agent->race) {
    case Race::Roman: surplus = woodcutters * 100 - foresters * 250; break;
    case Race::Egyptian: surplus = (woodcutters - 3 * foresters) * 100; break;
    case Race::Asian:
    case Race::Amazon: surplus = (woodcutters - 2 * foresters) * 100; break;
    default: surplus = kAddressAsSurplus; break;
    }
    if (static_cast<std::uint32_t>(agent->race) <= 3) {
        surplus -= agent->boards;
        surplus -= agent->logs;
    }
    const std::uint32_t cap = g_aiBuildPriorityCaps[Value(B::Forester)];
    std::uint32_t priority = 0;
    if (surplus > 80) {
        priority = cap;
    } else if (surplus > 60) {
        priority = cap / 2;
    } else if (surplus > 40) {
        priority = cap / 3;
    } else if (surplus > 20) {
        priority = cap / 4;
    } else if (surplus > 0) {
        priority = cap / 6;
    }
    agent->last_priority = priority;
    Request(B::Forester, priority);
}

// 0x568bc0: Asks for coal mines, the more urgently the fewer there are for the population and the less coal is left for
// the smelters and smiths.
void T_ECONOMY_AGENT_ConsiderCoalMine(Agent* agent) {
    // The gold mine tables serve all mines.
    const std::uint32_t wanted = WantedForPopulation(*agent, g_aiWantedGoldMineSlopes.get(), g_aiWantedGoldMines.get());
    const std::uint16_t supply = MineSupplyPriority(*agent, agent->coal_mines, wanted);
    const std::int32_t users = agent->powder_makers + agent->distilleries + agent->gold_smelters + agent->weaponsmiths +
                               agent->toolsmiths + agent->iron_smelters;
    RequestMine(*agent, B::CoalMine, supply, users, agent->coal_mines, agent->coal);
}

// 0x568d80: Asks for iron mines, the more urgently the fewer there are for the population and the less iron is left for
// the smiths.
void T_ECONOMY_AGENT_ConsiderIronMine(Agent* agent) {
    agent->ore = static_cast<std::uint16_t>(GoodsInArea(*agent, Good::Iron));
    const std::uint32_t wanted = WantedForPopulation(*agent, g_aiWantedGoldMineSlopes.get(), g_aiWantedGoldMines.get());
    const std::uint16_t supply = MineSupplyPriority(*agent, agent->iron_mines, wanted);
    const std::int32_t users = agent->weaponsmiths + agent->toolsmiths;
    RequestMine(*agent, B::IronMine, supply, users, agent->iron_mines, agent->ore);
}

// 0x568f40: Asks for iron smelters once coal and iron ore are there: the first at once, more by the population and by
// the number of smiths.
void T_ECONOMY_AGENT_ConsiderIronSmelter(Agent* agent) {
    constexpr std::uint16_t kEnoughStock = 10;
    const auto ore = static_cast<std::uint16_t>(GoodsInArea(*agent, Good::IronOre));
    agent->ore = ore;
    if (agent->coal_mines == 0 && agent->coal == 0) {
        return;
    }
    if (agent->iron_mines == 0 && ore == 0) {
        return;
    }
    const std::uint16_t smelters = agent->iron_smelters;
    if (smelters == 0) {
        Request(B::IronSmelter, 30000);
        return;
    }
    if (agent->coal <= kEnoughStock || ore <= kEnoughStock) {
        return;
    }
    const std::uint32_t wanted =
        WantedForPopulation(*agent, g_aiWantedWeaponsmithSlopes.get(), g_aiWantedWeaponsmiths.get());
    const std::uint16_t forPopulation = MineSupplyPriority(*agent, smelters, wanted);
    // 0x5690aa..0x569126: one smelter per two smiths.
    const auto smiths = static_cast<std::uint16_t>((agent->weaponsmiths + agent->toolsmiths + 1) / 2);
    std::uint16_t forSmiths = 0;
    if (smiths != 0) {
        const std::int32_t ratio = smelters * 100 / smiths;
        agent->stock_ratio = ratio;
        forSmiths = static_cast<std::uint16_t>(PriorityForRatio(ratio, {40000, 20000, 10000, 5000, 1000}));
    }
    const std::uint16_t priority = forPopulation > forSmiths ? forPopulation : forSmiths;
    agent->last_priority = priority;
    Request(B::IronSmelter, priority);
}

// 0x569160: Asks for the first toolsmith once coal and iron are available (and none is already being built).
void T_ECONOMY_AGENT_ConsiderToolsmith(Agent* agent) {
    if (g_aiPlayerData->best[kOrderedCandidates + Value(B::Toolsmith)].score != 0 || agent->toolsmiths != 0) {
        return;
    }
    if (agent->coal_mines == 0 && agent->coal == 0) {
        return;
    }
    if (agent->iron_smelters == 0 && agent->iron == 0) {
        return;
    }
    Request(B::Toolsmith, 35000);
}

// 0x5691b0: Asks for weaponsmiths: the first once coal, iron and a toolsmith are there, more as the population grows.
void T_ECONOMY_AGENT_ConsiderWeaponsmith(Agent* agent) {
    if (agent->coal_mines == 0 && agent->coal == 0) {
        return;
    }
    if (agent->iron_smelters == 0 && agent->iron == 0) {
        return;
    }
    if (FinishedInArea(*agent, B::Toolsmith) == 0) {
        return;
    }
    const std::uint16_t weaponsmiths = agent->weaponsmiths;
    if (weaponsmiths == 0) {
        Request(B::Weaponsmith, 30000);
        return;
    }
    if (agent->iron <= 4 || agent->coal <= 10) {
        return;
    }
    const auto wanted = static_cast<std::int16_t>(
        WantedForPopulation(*agent, g_aiWantedWeaponsmithSlopes.get(), g_aiWantedWeaponsmiths.get()));
    std::uint32_t priority = 0;
    if (wanted - 1 > 0) {
        const std::int32_t ratio = weaponsmiths * 100 / wanted;
        agent->stock_ratio = ratio;
        priority = PriorityForRatio(ratio, {40000, 20000, 10000, 5000, 2000});
    }
    Request(B::Weaponsmith, priority);
}

namespace {

// Up to `limits` buildings by the population: fewer than limits[0] above 500 settlers, [1] above 250, [2] above 100;
// with `enough` the supply the building needs.
struct CrowdRule {
    std::uint16_t limits[3];
    std::uint32_t priorities[3];
};

bool WantsMore(Crowd crowd, std::uint16_t have, const std::uint16_t (&limits)[3], std::size_t* level) {
    switch (crowd) {
    case Crowd::Huge: *level = 0; break;
    case Crowd::Large: *level = 1; break;
    case Crowd::Medium: *level = 2; break;
    default: return false;
    }
    return have < limits[*level];
}

}  // namespace

// 0x569330: Asks for rice farms (Asian) as the population grows: up to 6.
void T_ECONOMY_AGENT_ConsiderRiceFarm(Agent* agent) {
    std::size_t level = 0;
    if (WantsMore(CrowdOf(agent->population), agent->rice_farms, {6, 4, 2}, &level)) {
        Request(B::RiceFarm, 35000);
    }
}

// 0x569c90: Asks for apiaries (Amazon) as the population grows: up to 6.
void T_ECONOMY_AGENT_ConsiderApiary(Agent* agent) {
    std::size_t level = 0;
    if (WantsMore(CrowdOf(agent->population), agent->apiaries, {6, 4, 2}, &level)) {
        Request(B::Apiary, 35000);
    }
}

// 0x569d20: Asks for the race's drink building (wine, beer, rice liquor, mead; the offerings for the temples) as the
// population grows, when the farms that feed it are there.
void T_ECONOMY_AGENT_ConsiderDrinkBuilding(Agent* agent) {
    constexpr std::uint32_t kPriorities[3] = {15000, 25000, 35000};
    const Crowd crowd = CrowdOf(agent->population);
    std::size_t level = 0;
    switch (agent->race) {
    case Race::Roman:
        if (WantsMore(crowd, agent->vineyards, {6, 4, 2}, &level)) {
            Request(B::Vineyard, kPriorities[level]);
        }
        return;
    case Race::Egyptian: {
        // Farms needed: more than 6 / 4 / 2.
        constexpr std::uint16_t kFarms[3] = {6, 4, 2};
        if (WantsMore(crowd, agent->breweries, {4, 3, 2}, &level) && agent->farms > kFarms[level]) {
            Request(B::Brewery, kPriorities[level]);
        }
        return;
    }
    case Race::Asian: {
        constexpr std::uint16_t kRiceFarms[3] = {4, 2, 0};
        if (WantsMore(crowd, agent->distilleries, {4, 3, 2}, &level) && agent->rice_farms > kRiceFarms[level]) {
            Request(B::Distillery, kPriorities[level]);
        }
        return;
    }
    case Race::Amazon: {
        constexpr std::uint16_t kApiaries[3] = {4, 2, 0};
        if (WantsMore(crowd, agent->meaderies, {4, 3, 2}, &level) && agent->apiaries > kApiaries[level]) {
            Request(B::Meadery, kPriorities[level]);
        }
        return;
    }
    }
}

// 0x5693c0: Asks for fisheries (food for the mines): one at least, then one per two mines.
void T_ECONOMY_AGENT_ConsiderFishery(Agent* agent) {
    if (g_aiPlayerData->site_trees[kFishSiteTree].empty()) {
        return;
    }
    if (agent->fisheries == 0) {
        Request(B::Fishery, 30000);
    }
    const std::int32_t mines = agent->gold_mines + agent->iron_mines + agent->coal_mines;
    if ((mines + 1) / 2 - agent->fisheries > 0) {
        Request(B::Fishery, 30000);
    }
}

// 0x569430: Asks for farms (grain for the mines' food): one per three mines.
void T_ECONOMY_AGENT_ConsiderFarm(Agent* agent) {
    const std::int32_t mines =
        agent->gem_mines + agent->sulfur_mines + agent->gold_mines + agent->iron_mines + agent->coal_mines;
    if ((mines + 1) / 3 - agent->farms > 0) {
        Request(B::Farm, 30000);
    }
}

// 0x569490: Asks for a mill when the area's farms have grain left over (more finished farms than buildings that use
// grain).
void T_ECONOMY_AGENT_ConsiderMill(Agent* agent) {
    const std::int32_t farms = FinishedInArea(*agent, B::Farm);
    if (farms - agent->donkey_farms - agent->breweries - agent->pig_farms - agent->mills > 0) {
        Request(B::Mill, 25000);
    }
}

// 0x5694f0: Asks for bakeries: two per mill.
void T_ECONOMY_AGENT_ConsiderBakery(Agent* agent) {
    if (2 * agent->mills - agent->bakeries > 0) {
        Request(B::Bakery, 20000);
    }
}

// 0x569520: Asks for a pig farm when there are iron mines to feed and the area's farms have grain left over (a pig farm
// counts twice).
void T_ECONOMY_AGENT_ConsiderPigFarm(Agent* agent) {
    if (agent->iron_mines == 0) {
        return;
    }
    const std::int32_t farms = FinishedInArea(*agent, B::Farm);
    if (farms - 2 * agent->pig_farms - agent->donkey_farms - agent->breweries - agent->mills > 0) {
        Request(B::PigFarm, 40000);
    }
}

// 0x569590: Asks for slaughterhouses: one per two finished pig farms.
void T_ECONOMY_AGENT_ConsiderSlaughterhouse(Agent* agent) {
    const std::int32_t pigFarms = FinishedInArea(*agent, B::PigFarm);
    if ((pigFarms + 1) / 2 - agent->slaughterhouses > 0) {
        Request(B::Slaughterhouse, 30000);
    }
}

// 0x5695e0: Asks for waterworks: one per two buildings that use water.
void T_ECONOMY_AGENT_ConsiderWaterworks(Agent* agent) {
    const std::int32_t users =
        agent->meaderies + agent->donkey_farms + agent->breweries + agent->pig_farms + agent->bakeries;
    if ((users + 1) / 2 - agent->waterworks > 0) {
        Request(B::Waterworks, 40000);
    }
}

// 0x569640: Asks for barracks: one per three weaponsmiths, or the first one once more than 5 weapons of a kind lie in
// stock.
void T_ECONOMY_AGENT_ConsiderBarracks(Agent* agent) {
    constexpr std::uint32_t kWeaponsInStock = 5;
    if ((agent->weaponsmiths + 2) / 3 - agent->barracks <= 0) {
        if (agent->barracks != 0) {
            return;
        }
        if (GoodsInArea(*agent, Good::Sword) <= kWeaponsInStock && GoodsInArea(*agent, Good::Bow) <= kWeaponsInStock &&
            GoodsInArea(*agent, Good::Spear) <= kWeaponsInStock) {
            return;
        }
    }
    Request(B::Barracks, 40000);
}

// 0x5696d0: Asks for gold mines once the military economy runs (barracks, coal and iron mines), more as the population
// grows.
void T_ECONOMY_AGENT_ConsiderGoldMine(Agent* agent) {
    if (agent->barracks == 0 || agent->coal_mines == 0 || agent->iron_mines == 0) {
        return;
    }
    if (agent->race != Race::Amazon && agent->gem_mines != 0) {
        return;
    }
    const auto wanted = static_cast<std::uint16_t>(
        WantedForPopulation(*agent, g_aiWantedGoldMineSlopes.get(), g_aiWantedGoldMines.get()));
    std::uint32_t priority = 0;
    if (wanted != 0) {
        const std::int32_t ratio = agent->gold_mines * 100 / wanted;
        agent->stock_ratio = ratio;
        priority = PriorityForRatio(ratio, {10000, 5000, 2000, 1000, 500});
    }
    Request(B::GoldMine, priority);
}

// 0x569860: Asks for gold smelters when iron smelting runs and coal and gold are there: the first, then one per three
// gold mines.
void T_ECONOMY_AGENT_ConsiderGoldSmelter(Agent* agent) {
    if (agent->iron_smelters == 0) {
        return;
    }
    const auto ore = static_cast<std::uint16_t>(GoodsInArea(*agent, Good::GoldOre));
    agent->gold_ore = ore;
    if (agent->coal_mines == 0 && agent->coal == 0) {
        return;
    }
    if (agent->gold_mines == 0 && ore == 0) {
        return;
    }
    if (agent->gem_mines != 0) {
        return;
    }
    if (agent->gold_smelters == 0) {
        Request(B::GoldSmelter, 35000);
    } else if (agent->gold_mines / 3 - agent->gold_smelters > 0) {
        Request(B::GoldSmelter, 20000);
    }
}

// 0x569900: Asks for a storehouse: the first one once the economy has valuable goods (gold, gems, weapons), another
// when the area's storehouses have few piles.
void T_ECONOMY_AGENT_ConsiderStorehouse(Agent* agent) {
    constexpr std::uint16_t kFewPiles = 3;
    const std::uint16_t storehouses = g_aiPlayerData->building_counts[Value(B::Storehouse)];
    const std::uint16_t finished = FinishedInArea(*agent, B::Storehouse);
    if (storehouses > finished) {
        return;  // one is still being built
    }
    if ((agent->gold_smelters != 0 || agent->gem_mines != 0 || agent->weaponsmiths != 0) && storehouses == 0) {
        Request(B::Storehouse, 45000);
        return;
    }
    if (finished == 0) {
        return;
    }
    // The storehouse piles among the area's piles.
    const CGameData* world = g_aiWorld;
    std::uint16_t piles = 0;
    for (std::uint16_t pile = world->areas[agent->area].pile_list; pile != 0; pile = world->piles[pile].next) {
        if (world->piles[pile].art == PileKind::Storehouse) {
            ++piles;
        }
    }
    if (piles <= kFewPiles) {
        Request(B::Storehouse, 40000);
    }
}

// 0x5699d0: Asks for a hospital once there are barracks.
void T_ECONOMY_AGENT_ConsiderHospital(Agent* agent) {
    if (agent->hospitals == 0 && agent->barracks != 0) {
        Request(B::Hospital, 20000);
    }
}

// 0x569a00: Asks for a gem mine once barracks, coal and iron mines are there.
void T_ECONOMY_AGENT_ConsiderGemMine(Agent* agent) {
    if (agent->barracks != 0 && agent->coal_mines != 0 && agent->iron_mines != 0) {
        Request(B::GemMine, 20000);
    }
}

// 0x569a30: Asks for sulfur mines (Asian: two per cannon workshop; Amazon: two per laboratory).
void T_ECONOMY_AGENT_ConsiderSulfurMine(Agent* agent) {
    switch (agent->race) {
    case Race::Asian:
        if (2 * agent->war_workshops - agent->sulfur_mines > 0) {
            Request(B::SulfurMine, 20000);
        }
        return;
    case Race::Amazon:
        if (2 * agent->laboratories - agent->sulfur_mines > 0) {
            Request(B::AmazonSulfurMine, 20000);
        }
        return;
    default: return;
    }
}

// 0x569aa0: Asks for powder makers (Asian; gunpowder for the cannons): one per two cannon workshops, when sulfur and
// coal are there.
void T_ECONOMY_AGENT_ConsiderPowderMaker(Agent* agent) {
    if (agent->race != Race::Asian) {
        return;
    }
    const std::uint16_t workshops = agent->war_workshops;
    if (workshops == 0) {
        return;
    }
    if (agent->sulfur_mines == 0 && agent->sulfur == 0) {
        return;
    }
    if (agent->coal_mines == 0 && agent->coal == 0) {
        return;
    }
    if ((workshops + 1) / 2 - agent->powder_makers > 0) {
        Request(B::PowderMaker, 20000);
    }
}

// 0x569b00: Asks for a charcoal burner when logs pile up and coal is short.
void T_ECONOMY_AGENT_ConsiderCharcoalBurner(Agent* agent) {
    constexpr std::uint16_t kManyLogs = 50;
    constexpr std::uint16_t kLittleCoal = 20;
    if (agent->logs > kManyLogs && agent->coal < kLittleCoal) {
        Request(B::CharcoalBurner, 20000);
    }
}

// 0x569b30: Asks for the race's small temple: one per drink building (whose drink is its offering).
void T_ECONOMY_AGENT_ConsiderSmallTemple(Agent* agent) {
    const std::int32_t temples = agent->small_temples;
    switch (agent->race) {
    case Race::Roman:
        if (agent->vineyards - temples > 0) {
            Request(B::SmallTemple, 35000);
        }
        return;
    case Race::Egyptian:
        if (agent->breweries - temples > 0) {
            Request(B::Sphinx, 45000);
        }
        return;
    case Race::Asian:
        if (agent->distilleries - temples > 0) {
            Request(B::SmallPagoda, 35000);
        }
        return;
    case Race::Amazon:
        if (agent->meaderies - temples > 0) {
            Request(B::AmazonSmallTemple, 35000);
        }
        return;
    }
}

// 0x569c00: Asks for the race's large temple once a small one stands.
void T_ECONOMY_AGENT_ConsiderLargeTemple(Agent* agent) {
    if (agent->small_temples == 0 || agent->large_temples != 0) {
        return;
    }
    switch (agent->race) {
    case Race::Roman: Request(B::LargeTemple, 35000); return;
    case Race::Egyptian: Request(B::Pyramid, 35000); return;
    case Race::Asian: Request(B::LargePagoda, 35000); return;
    case Race::Amazon: Request(B::AmazonLargeTemple, 35000); return;
    }
}

// ---------------------------------------------------------------------------
// 0x568890: the residences
// ---------------------------------------------------------------------------

void T_ECONOMY_AGENT_ConsiderResidences(Agent* agent);

S3RE_FUNCTION(0x00568890, T_ECONOMY_AGENT_ConsiderResidences);

namespace {

constexpr std::size_t kTextBytes = 256;

constexpr B kResidences[] = {B::SmallResidence, B::MediumResidence, B::LargeResidence};

// Whether the agent's area has a construction site of a type.
bool HasSiteOfType(Agent& agent, B type) {
    const std::uint8_t typeByte = Value(type);
    return static_cast<std::uint16_t>(AI_CountSitesOfType(&g_aiPlayerNumber.get(), &typeByte, &agent.area)) != 0;
}

// The carriers wanted for the population: the stage's start value plus (population - stage start) times the stage's slope,
// in double and in this order; the low word is kept.
std::uint16_t WantedCarriers(Agent& agent) {
    const std::uint16_t population = agent.population;
    const std::uint16_t stage = PopulationStage(population);
    agent.stage = stage;
    std::memcpy(&agent.residence_slope, &g_aiResidenceSlopes.get()[kStages - 1 - stage], sizeof(float));
    const std::int32_t above = population - g_aiPopulationStages[stage];
    const double product = static_cast<double>(above) * static_cast<double>(agent.residence_slope);
    return static_cast<std::uint16_t>(msvc6::Truncated(product + static_cast<double>(g_aiWantedCarriers[stage])));
}

// The size by the population stage and a draw 0..99;
// stages 0..2 log their number.
B ResidenceFor(std::uint16_t population, std::uint32_t draw) {
    if (population < g_aiPopulationStages[1]) {
        DebugLog(texts::kAiResidentialStage1);
        return B::MediumResidence;
    }
    if (population < g_aiPopulationStages[2]) {
        DebugLog(texts::kAiResidentialStage2);
        return draw < 15 ? B::SmallResidence : B::MediumResidence;
    }
    if (population < g_aiPopulationStages[3]) {
        DebugLog(texts::kAiResidentialStage3);
        return draw < 10 ? B::SmallResidence : draw < 60 ? B::MediumResidence : B::LargeResidence;
    }
    return draw < 5 ? B::SmallResidence : draw < 15 ? B::MediumResidence : B::LargeResidence;
}

}  // namespace

// 0x568890: Asks for a residence (for more carriers) when the area has fewer carriers than its population wants, or the
// player has surplus carriers; the size is drawn at random, larger ones as the population grows. Nothing while a site
// of any residence exists in the area; without a priority there is no draw.
void T_ECONOMY_AGENT_ConsiderResidences(Agent* agent) {
    for (B type : kResidences) {
        if (HasSiteOfType(*agent, type)) {
            return;
        }
    }
    const std::uint16_t wanted = WantedCarriers(*agent);
    agent->wanted_carriers = wanted;
    agent->last_priority = 0;
    if (wanted != 0) {
        const std::int32_t ratio = agent->carriers * 100 / wanted;
        agent->stock_ratio = ratio;
        agent->last_priority = PriorityForRatio(ratio, {65000, 65000, 45000, 35000, 15000});
    }
    if (agent->last_priority == 0) {
        const CGameData* world = g_aiWorld;
        // (the player number is not range-checked)
        if ((&world->players[0])[g_aiPlayerNumber].surplus_carriers != 0) {
            agent->last_priority = 45000;
        }
    }
    if (static_cast<std::int32_t>(agent->last_priority) <= 0) {
        for (B type : kResidences) {
            Request(type, 0);
        }
        return;
    }
    const std::uint32_t draw = static_cast<std::uint32_t>(g_aiWorld->Random() & 0xffff) % 100;
    char text[kTextBytes];
    msvc6::Sprintf(text, texts::kAiResidentialRandom.c_str(), draw);
    DebugLog(text);
    const B type = ResidenceFor(agent->population, draw);
    Request(type, static_cast<std::uint16_t>(agent->last_priority));
}

}  // namespace s3re::game
