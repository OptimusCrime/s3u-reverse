// The T_ECONOMY_AGENT's building conditions (computer players A2;
// re/computer_players.md "The economy agent").
//
// Each run of the economy agent (0x567890) takes a snapshot of the current
// node's area into the agent (0x567910: population, goods in stock,
// buildings of the node per type; EconomyAgent in ai_layout.h) and then
// calls one condition per building type from 0x56a1a0 (skipping a type
// while its countdown AiArea::candidate_values[type] runs or
// type_blocked[type] is set). A condition that finds the type missing
// asks for it with AI::RecordBestCandidate (0x58ec50; type, priority, and
// the position -1, -1: any place), which keeps the highest priority per
// type and restarts the type's countdown. All are thiscall on the agent,
// without arguments; EAX is not used by 0x56a1a0.
//
//   0x00568250 Sawmill: none -> 65000; else (woodcutters + 2) / 3 >
//              sawmills -> g_aiBuildPriorityCaps[Sawmill].
//   0x005682b0 Forester: per race a surplus of woodcutters over foresters
//              (Roman wc * 100 - f * 250, Egyptian (wc - 3 f) * 100,
//              Asian and Amazon (wc - 2 f) * 100) minus boards and logs in
//              stock, graded > 80 / 60 / 40 / 20 / 0 into the cap of
//              Forester / 2 / 3 / 4 / 6 / 0 (also stored in
//              last_priority). For a race above 3 the original grades
//              the agent's own address (a stack leftover; reproduced).
//   0x00568bc0 CoalMine: the higher (16-bit) of two priorities: coal mines
//              per the population's wanted mines (the gold mine tables,
//              graded 10000 / 5000 / 2000 / 1000 / 500) and coal in stock
//              per the demand (2 * coal users - mines) * 20 (graded
//              50000 / 20000 / 10000 / 5000 / 1000, only below 100 %).
//              Each ratio goes to stock_ratio, the result to last_priority.
//   0x00568d80 IronMine: the same with iron mines, the iron (goods 11) in
//              stock (stored in `ore`) and the toolsmiths and weaponsmiths
//              as the users.
//   0x00568f40 IronSmelter: needs coal (mines or stock) and ore (mines or
//              iron ore in stock, stored in `ore`); none -> 30000; else
//              with more than 10 coal and ore, the higher of smelters per
//              the wanted weaponsmiths (graded as the mines) and smelters
//              per half the smiths (40000 / 20000 / 10000 / 5000 / 1000).
//   0x00569160 Toolsmith: no toolsmith order taken (best[57 + Toolsmith])
//              and no toolsmith, with coal (mines or stock) and iron
//              (smelters or stock) -> 35000.
//   0x005691b0 Weaponsmith: with coal and iron (mines/smelters or stock)
//              and a finished toolsmith in the area (AI_CountBuildings):
//              none -> 30000; else with iron > 4 and coal > 10 in stock,
//              graded by weaponsmiths * 100 / wanted (WantedForPopulation).
//   0x00569330 RiceFarm, 0x00569c90 Apiary: by population (> 500, > 250,
//              > 100) fewer than 6 / 4 / 2 -> 35000.
//   0x00569d20 per race the drink building (vineyard, brewery, distillery,
//              meadery): by population fewer than 6 / 4 / 2 (Roman) or
//              4 / 3 / 2 with enough farms / rice farms / apiaries ->
//              15000 / 25000 / 35000.
//   0x005693c0 Fishery (needs AiArea::site_trees[7].size): none -> 30000, and
//              (mines + 1) / 2 > fisheries -> 30000 (both calls can happen).
//   0x00569430 Farm: (all mines + 1) / 3 > farms -> 30000.
//   0x00569490 Mill: finished farms in the area > their consumers (donkey
//              farms, breweries, pig farms, mills) -> 25000.
//   0x005694f0 Bakery: 2 * mills > bakeries -> 20000.
//   0x00569520 PigFarm: with iron mines, finished farms > 2 * pig farms +
//              the other consumers -> 40000.
//   0x00569590 Slaughterhouse: (finished pig farms + 1) / 2 >
//              slaughterhouses -> 30000.
//   0x005695e0 Waterworks: (water consumers + 1) / 2 > waterworks -> 40000.
//   0x00569640 Barracks: (weaponsmiths + 2) / 3 > barracks, or none and
//              more than 5 swords, bows or spears in stock -> 40000.
//   0x005696d0 GoldMine: with barracks, coal and iron mines (and no gem
//              mines unless Amazon), graded by gold mines * 100 / wanted.
//   0x00569860 GoldSmelter: with iron smelters, coal, gold (mines or ore,
//              ore stored in gold_ore) and no gem mines: none -> 35000,
//              gold mines / 3 > smelters -> 20000.
//   0x00569900 Storehouse: unless the node has more storehouses than are
//              finished in the area: none yet with gold smelters, gem
//              mines or weaponsmiths -> 45000; else with a finished one and
//              at most 3 storehouse piles in the area -> 40000.
//   0x005699d0 Hospital: none, with barracks -> 20000.
//   0x00569a00 GemMine: with barracks, coal and iron mines -> 20000.
//   0x00569a30 sulfur mines: Asian 2 * cannon workshops, Amazon 2 *
//              laboratories > sulfur mines -> 20000.
//   0x00569aa0 PowderMaker (Asian): with a workshop, sulfur and coal,
//              (workshops + 1) / 2 > powder makers -> 20000.
//   0x00569b00 CharcoalBurner: more than 50 logs and less than 20 coal ->
//              20000.
//   0x00569b30 the race's small temple: more drink buildings than small
//              temples -> 35000 (Egyptian sphinx 45000).
//   0x00569c00 the race's large temple: a small one and no large one ->
//              35000.
//   0x00568890 Residences (small, medium, large): nothing while a site of
//              any of them exists in the area (AI::CountSitesOfType); the
//              carriers wanted for the population (g_aiWantedCarriers +
//              (population - stage start) * g_aiResidenceSlopes, x87 done
//              in double; stored in wanted_carriers, the slope in
//              residence_slope); carriers * 100 / wanted graded 65000 /
//              65000 / 45000 / 35000 / 15000 into last_priority; 45000
//              instead of 0 while the player has surplus carriers. Then
//              Random % 100 (DebugLog "RAINER - RESIDENTIAL random wert =
//              %u" through sprintf) picks the size by population stage
//              (stage 0 medium; 1: small below 15, else medium; 2: small
//              below 10, medium below 60, else large; 3: small below 5,
//              medium below 15, else large; DebugLog "Stufe 1/2/3" in
//              stages 0..2). Priority 0: all three get 0, without a draw.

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
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/world_buffer.h"
#include "msvc6/format.h"
#include "msvc6/leftover_register.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_CountSitesOfType(const std::uint8_t* player, const std::uint8_t* type, const std::uint16_t* area);  // ai/ai_building_queries.cpp
std::uint32_t __fastcall AI_RecordBestCandidate(std::uint32_t index, std::uint32_t score, std::uint32_t a, std::uint32_t b);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_CountBuildings(std::uint32_t player, std::uint32_t type, std::uint32_t area);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp

namespace {

using B = BuildingType;
using Agent = EconomyAgent;

// Callees, called through their S3.EXE addresses (verified replacements;
// the tests and emulator specs run the same callees for both sides).
constexpr std::uintptr_t kRecordBestCandidate = 0x0058ec50;  // AI::RecordBestCandidate
constexpr std::uintptr_t kCountBuildings = 0x0059dac0;       // AI_CountBuildings
constexpr std::uintptr_t kAreaGoodsAmount = 0x0059dc10;      // AI_AreaGoodsAmount

constexpr std::uint32_t kAnyPlace = 0xffffffff;  // the position arguments (-1, -1)
constexpr std::size_t kStages = 4;               // population stages 0..3

// Asks for a building type with a priority (the agent doesn't choose a place).
void Request(B type, std::uint32_t priority) {
    S3RE_CALL(kRecordBestCandidate, AI_RecordBestCandidate)(Value(type), priority, kAnyPlace, kAnyPlace);
}

// The computer player's finished buildings of a type in the agent's area
// (AX of AI_CountBuildings).
std::uint16_t FinishedInArea(const Agent& agent, B type) {
    return static_cast<std::uint16_t>(
        S3RE_CALL(kCountBuildings, AI_CountBuildings)(g_aiPlayerNumber, Value(type), agent.area));
}

// Units of a goods type on the piles of the agent's area.
std::uint32_t GoodsInArea(const Agent& agent, Good good) {
    const std::uint8_t goods = Value(good);
    return S3RE_CALL(kAreaGoodsAmount, AI_AreaGoodsAmount)(&goods, &agent.area);
}

std::uint16_t PopulationStage(std::uint16_t population) {
    for (std::uint16_t stage = 0; stage + 1 < kStages; ++stage) {
        if (population < g_aiPopulationStages[stage + 1]) {
            return stage;
        }
    }
    return kStages - 1;
}

// The CRT's _ftol (0x61fe98): truncation through a 64-bit integer, EAX is
// the low dword ("integer indefinite", i.e. 0, for NaN and out of range).
std::uint32_t Ftol(double value) {
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0)) {
        return 0;
    }
    return static_cast<std::uint32_t>(static_cast<std::int64_t>(value));
}

// How many buildings of a kind the agent wants for its population (stored
// as agent.stage): wanted[stage] + (population - stage start) * slope, the
// slopes in reverse order (g_aiWanted*Slopes). The x87 code runs at the
// thread's default 53-bit precision; the product (a 17-bit integer times
// a float) is exact there and in double, so double arithmetic in the
// original order gives the same value. EAX of _ftol.
std::uint32_t WantedForPopulation(Agent& agent, const float* slopes, const std::uint8_t* wanted) {
    const std::uint16_t stage = PopulationStage(agent.population);
    agent.stage = stage;
    const std::int32_t above = agent.population - g_aiPopulationStages[stage];
    const double slope = slopes[kStages - 1 - stage];
    return Ftol(static_cast<double>(above) * slope + static_cast<double>(wanted[stage]));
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

// The three population limits of 0x569330 / 0x569c90 / 0x569d20: above
// stages[4] / 4 (500), stages[3] / 2 (250) and stages[2] (100).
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

// Coal mine and iron mine (0x568cba.., 0x568e94..): the goods in stock
// against the demand of their users; a higher priority replaces `supply`.
// The result is stored in last_priority and requested.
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

using ConditionFn = void(__fastcall*)(Agent* agent, void* edx);

void __fastcall T_ECONOMY_AGENT_ConsiderSawmill(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderWoodcutter(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderStonecutter(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderForester(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderCoalMine(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderIronMine(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderIronSmelter(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderToolsmith(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderWeaponsmith(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderRiceFarm(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderFishery(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderFarm(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderMill(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderBakery(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderPigFarm(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderSlaughterhouse(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderWaterworks(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderBarracks(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderGoldMine(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderGoldSmelter(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderStorehouse(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderHospital(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderGemMine(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderSulfurMine(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderPowderMaker(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderCharcoalBurner(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderSmallTemple(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderLargeTemple(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderApiary(Agent* agent, void* edx);
void __fastcall T_ECONOMY_AGENT_ConsiderDrinkBuilding(Agent* agent, void* edx);

S3RE_HOOK(0x00567e00, T_ECONOMY_AGENT_ConsiderWoodcutter, decltype(&T_ECONOMY_AGENT_ConsiderWoodcutter), Original_T_ECONOMY_AGENT_ConsiderWoodcutter,
          T_ECONOMY_AGENT_ConsiderWoodcutter);
S3RE_HOOK(0x00568420, T_ECONOMY_AGENT_ConsiderStonecutter, decltype(&T_ECONOMY_AGENT_ConsiderStonecutter), Original_T_ECONOMY_AGENT_ConsiderStonecutter,
          T_ECONOMY_AGENT_ConsiderStonecutter);
S3RE_HOOK(0x00568250, T_ECONOMY_AGENT_ConsiderSawmill, decltype(&T_ECONOMY_AGENT_ConsiderSawmill), Original_T_ECONOMY_AGENT_ConsiderSawmill,
          T_ECONOMY_AGENT_ConsiderSawmill);
S3RE_HOOK(0x005682b0, T_ECONOMY_AGENT_ConsiderForester, decltype(&T_ECONOMY_AGENT_ConsiderForester), Original_T_ECONOMY_AGENT_ConsiderForester,
          T_ECONOMY_AGENT_ConsiderForester);
S3RE_HOOK(0x00568bc0, T_ECONOMY_AGENT_ConsiderCoalMine, decltype(&T_ECONOMY_AGENT_ConsiderCoalMine), Original_T_ECONOMY_AGENT_ConsiderCoalMine,
          T_ECONOMY_AGENT_ConsiderCoalMine);
S3RE_HOOK(0x00568d80, T_ECONOMY_AGENT_ConsiderIronMine, decltype(&T_ECONOMY_AGENT_ConsiderIronMine), Original_T_ECONOMY_AGENT_ConsiderIronMine,
          T_ECONOMY_AGENT_ConsiderIronMine);
S3RE_HOOK(0x00568f40, T_ECONOMY_AGENT_ConsiderIronSmelter, decltype(&T_ECONOMY_AGENT_ConsiderIronSmelter), Original_T_ECONOMY_AGENT_ConsiderIronSmelter,
          T_ECONOMY_AGENT_ConsiderIronSmelter);
S3RE_HOOK(0x00569160, T_ECONOMY_AGENT_ConsiderToolsmith, decltype(&T_ECONOMY_AGENT_ConsiderToolsmith), Original_T_ECONOMY_AGENT_ConsiderToolsmith,
          T_ECONOMY_AGENT_ConsiderToolsmith);
S3RE_HOOK(0x005691b0, T_ECONOMY_AGENT_ConsiderWeaponsmith, decltype(&T_ECONOMY_AGENT_ConsiderWeaponsmith), Original_T_ECONOMY_AGENT_ConsiderWeaponsmith,
          T_ECONOMY_AGENT_ConsiderWeaponsmith);
S3RE_HOOK(0x00569330, T_ECONOMY_AGENT_ConsiderRiceFarm, decltype(&T_ECONOMY_AGENT_ConsiderRiceFarm), Original_T_ECONOMY_AGENT_ConsiderRiceFarm,
          T_ECONOMY_AGENT_ConsiderRiceFarm);
S3RE_HOOK(0x005693c0, T_ECONOMY_AGENT_ConsiderFishery, decltype(&T_ECONOMY_AGENT_ConsiderFishery), Original_T_ECONOMY_AGENT_ConsiderFishery,
          T_ECONOMY_AGENT_ConsiderFishery);
S3RE_HOOK(0x00569430, T_ECONOMY_AGENT_ConsiderFarm, decltype(&T_ECONOMY_AGENT_ConsiderFarm), Original_T_ECONOMY_AGENT_ConsiderFarm,
          T_ECONOMY_AGENT_ConsiderFarm);
S3RE_HOOK(0x00569490, T_ECONOMY_AGENT_ConsiderMill, decltype(&T_ECONOMY_AGENT_ConsiderMill), Original_T_ECONOMY_AGENT_ConsiderMill,
          T_ECONOMY_AGENT_ConsiderMill);
S3RE_HOOK(0x005694f0, T_ECONOMY_AGENT_ConsiderBakery, decltype(&T_ECONOMY_AGENT_ConsiderBakery), Original_T_ECONOMY_AGENT_ConsiderBakery,
          T_ECONOMY_AGENT_ConsiderBakery);
S3RE_HOOK(0x00569520, T_ECONOMY_AGENT_ConsiderPigFarm, decltype(&T_ECONOMY_AGENT_ConsiderPigFarm), Original_T_ECONOMY_AGENT_ConsiderPigFarm,
          T_ECONOMY_AGENT_ConsiderPigFarm);
S3RE_HOOK(0x00569590, T_ECONOMY_AGENT_ConsiderSlaughterhouse, decltype(&T_ECONOMY_AGENT_ConsiderSlaughterhouse), Original_T_ECONOMY_AGENT_ConsiderSlaughterhouse,
          T_ECONOMY_AGENT_ConsiderSlaughterhouse);
S3RE_HOOK(0x005695e0, T_ECONOMY_AGENT_ConsiderWaterworks, decltype(&T_ECONOMY_AGENT_ConsiderWaterworks), Original_T_ECONOMY_AGENT_ConsiderWaterworks,
          T_ECONOMY_AGENT_ConsiderWaterworks);
S3RE_HOOK(0x00569640, T_ECONOMY_AGENT_ConsiderBarracks, decltype(&T_ECONOMY_AGENT_ConsiderBarracks), Original_T_ECONOMY_AGENT_ConsiderBarracks,
          T_ECONOMY_AGENT_ConsiderBarracks);
S3RE_HOOK(0x005696d0, T_ECONOMY_AGENT_ConsiderGoldMine, decltype(&T_ECONOMY_AGENT_ConsiderGoldMine), Original_T_ECONOMY_AGENT_ConsiderGoldMine,
          T_ECONOMY_AGENT_ConsiderGoldMine);
S3RE_HOOK(0x00569860, T_ECONOMY_AGENT_ConsiderGoldSmelter, decltype(&T_ECONOMY_AGENT_ConsiderGoldSmelter), Original_T_ECONOMY_AGENT_ConsiderGoldSmelter,
          T_ECONOMY_AGENT_ConsiderGoldSmelter);
S3RE_HOOK(0x00569900, T_ECONOMY_AGENT_ConsiderStorehouse, decltype(&T_ECONOMY_AGENT_ConsiderStorehouse), Original_T_ECONOMY_AGENT_ConsiderStorehouse,
          T_ECONOMY_AGENT_ConsiderStorehouse);
S3RE_HOOK(0x005699d0, T_ECONOMY_AGENT_ConsiderHospital, decltype(&T_ECONOMY_AGENT_ConsiderHospital), Original_T_ECONOMY_AGENT_ConsiderHospital,
          T_ECONOMY_AGENT_ConsiderHospital);
S3RE_HOOK(0x00569a00, T_ECONOMY_AGENT_ConsiderGemMine, decltype(&T_ECONOMY_AGENT_ConsiderGemMine), Original_T_ECONOMY_AGENT_ConsiderGemMine,
          T_ECONOMY_AGENT_ConsiderGemMine);
S3RE_HOOK(0x00569a30, T_ECONOMY_AGENT_ConsiderSulfurMine, decltype(&T_ECONOMY_AGENT_ConsiderSulfurMine), Original_T_ECONOMY_AGENT_ConsiderSulfurMine,
          T_ECONOMY_AGENT_ConsiderSulfurMine);
S3RE_HOOK(0x00569aa0, T_ECONOMY_AGENT_ConsiderPowderMaker, decltype(&T_ECONOMY_AGENT_ConsiderPowderMaker), Original_T_ECONOMY_AGENT_ConsiderPowderMaker,
          T_ECONOMY_AGENT_ConsiderPowderMaker);
S3RE_HOOK(0x00569b00, T_ECONOMY_AGENT_ConsiderCharcoalBurner, decltype(&T_ECONOMY_AGENT_ConsiderCharcoalBurner), Original_T_ECONOMY_AGENT_ConsiderCharcoalBurner,
          T_ECONOMY_AGENT_ConsiderCharcoalBurner);
S3RE_HOOK(0x00569b30, T_ECONOMY_AGENT_ConsiderSmallTemple, decltype(&T_ECONOMY_AGENT_ConsiderSmallTemple), Original_T_ECONOMY_AGENT_ConsiderSmallTemple,
          T_ECONOMY_AGENT_ConsiderSmallTemple);
S3RE_HOOK(0x00569c00, T_ECONOMY_AGENT_ConsiderLargeTemple, decltype(&T_ECONOMY_AGENT_ConsiderLargeTemple), Original_T_ECONOMY_AGENT_ConsiderLargeTemple,
          T_ECONOMY_AGENT_ConsiderLargeTemple);
S3RE_HOOK(0x00569c90, T_ECONOMY_AGENT_ConsiderApiary, decltype(&T_ECONOMY_AGENT_ConsiderApiary), Original_T_ECONOMY_AGENT_ConsiderApiary,
          T_ECONOMY_AGENT_ConsiderApiary);
S3RE_HOOK(0x00569d20, T_ECONOMY_AGENT_ConsiderDrinkBuilding, decltype(&T_ECONOMY_AGENT_ConsiderDrinkBuilding), Original_T_ECONOMY_AGENT_ConsiderDrinkBuilding,
          T_ECONOMY_AGENT_ConsiderDrinkBuilding);

namespace {

// 0x567e00 / 0x568420: the woodcutter and stonecutter conditions share
// their shape. Per race (0..3; other races keep the default slope 0.0 of
// g_aiDefaultSlope) and population stage, two x87 lines "start value +
// (population - stage start) * slope" (in double, original order; the
// product of a 17-bit integer and a float is exact) give the wanted
// cutters and the wanted stock. The cutters per wanted cutters and the
// stock per wanted stock give two priorities; the higher one is stored in
// last_priority. If the stock's is higher but there are already enough
// cutters, it is lowered: by 65000 per cutter beyond the wanted (one race:
// Asians for the woodcutter, Egyptians for the stonecutter) or by 65000
// (the other races; a race above 3: by 0).
struct CutterCurves {
    const float (*slopes)[4];       // [3 - race] cutters, [7 - race] stock, each [3 - stage]
    const std::uint8_t* cutters;    // wanted cutters at the stage start, [race * 5 + stage]
    const std::uint8_t* stock;      // wanted stock at the stage start
    Race surplusRace;               // lowered per surplus cutter
    bool stockDivisorIsWord;        // woodcutter: the wanted stock's low word; stonecutter: the whole dword
};

void ConsiderCutters(Agent& agent, B type, const CutterCurves& curves, std::uint16_t cutters, std::int32_t stock) {
    const std::uint16_t population = agent.population;
    const std::uint16_t stage = PopulationStage(population);
    float cutterSlope = g_aiDefaultSlope;
    float stockSlope = g_aiDefaultSlope;
    if (static_cast<std::uint32_t>(agent.race) <= 3) {
        cutterSlope = curves.slopes[3 - agent.race][kStages - 1 - stage];
        stockSlope = curves.slopes[7 - agent.race][kStages - 1 - stage];
    }
    agent.stage = stage;
    const std::int32_t index = agent.race * 5 + stage;  // (not range-checked)
    const std::int32_t above = population - g_aiPopulationStages[stage];
    const auto wantedCutters = static_cast<std::uint16_t>(
        Ftol(static_cast<double>(above) * cutterSlope + static_cast<double>(curves.cutters[index])));
    std::uint32_t cutterPriority = 0;
    if (wantedCutters != 0) {
        const std::int32_t ratio = cutters * 100 / wantedCutters;
        agent.stock_ratio = ratio;
        cutterPriority = PriorityForRatio(ratio, {65000, 55000, 45000, 25000, 10000});
    }
    const std::uint32_t wantedStock =
        Ftol(static_cast<double>(above) * stockSlope + static_cast<double>(curves.stock[index]));
    std::uint32_t stockPriority = 0;
    const std::int32_t divisor = curves.stockDivisorIsWord ? static_cast<std::uint16_t>(wantedStock)
                                                           : static_cast<std::int32_t>(wantedStock);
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
            lower = static_cast<Race>(agent.race) == curves.surplusRace
                        ? static_cast<std::int32_t>(65000u * static_cast<std::uint32_t>(cutters - wantedCutters))
                        : 65000;
        }
        const auto priority = static_cast<std::int32_t>(agent.last_priority);
        agent.last_priority = priority > lower ? static_cast<std::uint32_t>(priority - lower) : 0;
    }
    Request(type, static_cast<std::uint16_t>(agent.last_priority));
}

}  // namespace

// Purpose: Asks for woodcutters by the population (per race and stage) and
// by the wood in stock.
void __fastcall T_ECONOMY_AGENT_ConsiderWoodcutter(Agent* agent, void* /*edx*/) {
    const CutterCurves curves{g_aiWoodcutterSlopes.get(), &g_aiWantedWoodcutters.get()[0][0],
                              &g_aiWantedWoodStock.get()[0][0], Race::Asian, true};
    ConsiderCutters(*agent, B::Woodcutter, curves, agent->woodcutters, agent->boards + agent->logs);
}

// Purpose: Asks for a stonecutter (at once if the area has none), else by
// the population (per race and stage) and by the stones in stock.
void __fastcall T_ECONOMY_AGENT_ConsiderStonecutter(Agent* agent, void* /*edx*/) {
    if (agent->stonecutters == 0) {
        Request(B::Stonecutter, 65000);
        return;
    }
    // (0x65a8c8: g_aiWantedGoldMines is the Roman row of this per-race table.)
    const CutterCurves curves{g_aiStonecutterSlopes.get(), g_aiWantedGoldMines.get(), &g_aiWantedStoneStock.get()[0][0],
                              Race::Egyptian, false};
    ConsiderCutters(*agent, B::Stonecutter, curves, agent->stonecutters, agent->stones);
}

// Purpose: Asks for a sawmill when the area has none or too few for its
// woodcutters (one per three).
void __fastcall T_ECONOMY_AGENT_ConsiderSawmill(Agent* agent, void* /*edx*/) {
    if (agent->sawmills == 0) {
        Request(B::Sawmill, 65000);
        return;
    }
    if ((agent->woodcutters + 2) / 3 - agent->sawmills > 0) {
        Request(B::Sawmill, g_aiBuildPriorityCaps[Value(B::Sawmill)]);
    }
}

// Purpose: Asks for a forester, the more urgently the more the woodcutters
// outnumber the foresters (and the less wood is in stock).
void __fastcall T_ECONOMY_AGENT_ConsiderForester(Agent* agent, void* /*edx*/) {
    const std::int32_t woodcutters = agent->woodcutters;
    const std::int32_t foresters = agent->foresters;
    std::int32_t surplus;
    switch (static_cast<Race>(agent->race)) {
    case Race::Roman: surplus = woodcutters * 100 - foresters * 250; break;
    case Race::Egyptian: surplus = (woodcutters - 3 * foresters) * 100; break;
    case Race::Asian:
    case Race::Amazon: surplus = (woodcutters - 2 * foresters) * 100; break;
    default:
        // Quirk: past the jump table the original reads its stack slot that
        // holds the pushed ECX, i.e. it grades the agent's address.
        surplus = static_cast<std::int32_t>(msvc6::PointerLeftover(agent));
        break;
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

// Purpose: Asks for coal mines, the more urgently the fewer there are for
// the population and the less coal is left for the smelters and smiths.
void __fastcall T_ECONOMY_AGENT_ConsiderCoalMine(Agent* agent, void* /*edx*/) {
    // The gold mine tables serve all mines.
    const std::uint32_t wanted =
        WantedForPopulation(*agent, g_aiWantedGoldMineSlopes.get(), g_aiWantedGoldMines.get());
    const std::uint16_t supply = MineSupplyPriority(*agent, agent->coal_mines, wanted);
    const std::int32_t users = agent->powder_makers + agent->distilleries + agent->gold_smelters +
                               agent->weaponsmiths + agent->toolsmiths + agent->iron_smelters;
    RequestMine(*agent, B::CoalMine, supply, users, agent->coal_mines, agent->coal);
}

// Purpose: Asks for iron mines, the more urgently the fewer there are for
// the population and the less iron is left for the smiths.
void __fastcall T_ECONOMY_AGENT_ConsiderIronMine(Agent* agent, void* /*edx*/) {
    agent->ore = static_cast<std::uint16_t>(GoodsInArea(*agent, Good::Iron));
    const std::uint32_t wanted =
        WantedForPopulation(*agent, g_aiWantedGoldMineSlopes.get(), g_aiWantedGoldMines.get());
    const std::uint16_t supply = MineSupplyPriority(*agent, agent->iron_mines, wanted);
    const std::int32_t users = agent->weaponsmiths + agent->toolsmiths;
    RequestMine(*agent, B::IronMine, supply, users, agent->iron_mines, agent->ore);
}

// Purpose: Asks for iron smelters once coal and iron ore are there: the
// first at once, more by the population and by the number of smiths.
void __fastcall T_ECONOMY_AGENT_ConsiderIronSmelter(Agent* agent, void* /*edx*/) {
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

// Purpose: Asks for the first toolsmith once coal and iron are available
// (and none is already being built).
void __fastcall T_ECONOMY_AGENT_ConsiderToolsmith(Agent* agent, void* /*edx*/) {
    if (g_aiPlayerData.get()->value.best[kOrderedCandidates + Value(B::Toolsmith)].score != 0 ||
        agent->toolsmiths != 0) {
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

// Purpose: Asks for weaponsmiths: the first once coal, iron and a
// toolsmith are there, more as the population grows.
void __fastcall T_ECONOMY_AGENT_ConsiderWeaponsmith(Agent* agent, void* /*edx*/) {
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

// Up to `limits` buildings by the population (0x569330 / 0x569c90 /
// 0x569d20): fewer than limits[0] above 500 settlers, [1] above 250, [2]
// above 100; with `enough` the supply the building needs.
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

// Purpose: Asks for rice farms (Asian) as the population grows: up to 6.
void __fastcall T_ECONOMY_AGENT_ConsiderRiceFarm(Agent* agent, void* /*edx*/) {
    std::size_t level = 0;
    if (WantsMore(CrowdOf(agent->population), agent->rice_farms, {6, 4, 2}, &level)) {
        Request(B::RiceFarm, 35000);
    }
}

// Purpose: Asks for apiaries (Amazon) as the population grows: up to 6.
void __fastcall T_ECONOMY_AGENT_ConsiderApiary(Agent* agent, void* /*edx*/) {
    std::size_t level = 0;
    if (WantsMore(CrowdOf(agent->population), agent->apiaries, {6, 4, 2}, &level)) {
        Request(B::Apiary, 35000);
    }
}

// Purpose: Asks for the race's drink building (wine, beer, rice liquor,
// mead; the offerings for the temples) as the population grows, when the
// farms that feed it are there.
void __fastcall T_ECONOMY_AGENT_ConsiderDrinkBuilding(Agent* agent, void* /*edx*/) {
    constexpr std::uint32_t kPriorities[3] = {15000, 25000, 35000};
    const Crowd crowd = CrowdOf(agent->population);
    std::size_t level = 0;
    switch (static_cast<Race>(agent->race)) {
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

// Purpose: Asks for fisheries (food for the mines): one at least, then one
// per two mines.
void __fastcall T_ECONOMY_AGENT_ConsiderFishery(Agent* agent, void* /*edx*/) {
    if (g_aiPlayerData.get()->value.site_trees[kFishSiteTree].size == 0) {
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

// Purpose: Asks for farms (grain for the mines' food): one per three mines.
void __fastcall T_ECONOMY_AGENT_ConsiderFarm(Agent* agent, void* /*edx*/) {
    const std::int32_t mines =
        agent->gem_mines + agent->sulfur_mines + agent->gold_mines + agent->iron_mines + agent->coal_mines;
    if ((mines + 1) / 3 - agent->farms > 0) {
        Request(B::Farm, 30000);
    }
}

// Purpose: Asks for a mill when the area's farms have grain left over
// (more finished farms than buildings that use grain).
void __fastcall T_ECONOMY_AGENT_ConsiderMill(Agent* agent, void* /*edx*/) {
    const std::int32_t farms = FinishedInArea(*agent, B::Farm);
    if (farms - agent->donkey_farms - agent->breweries - agent->pig_farms - agent->mills > 0) {
        Request(B::Mill, 25000);
    }
}

// Purpose: Asks for bakeries: two per mill.
void __fastcall T_ECONOMY_AGENT_ConsiderBakery(Agent* agent, void* /*edx*/) {
    if (2 * agent->mills - agent->bakeries > 0) {
        Request(B::Bakery, 20000);
    }
}

// Purpose: Asks for a pig farm when there are iron mines to feed and the
// area's farms have grain left over (a pig farm counts twice).
void __fastcall T_ECONOMY_AGENT_ConsiderPigFarm(Agent* agent, void* /*edx*/) {
    if (agent->iron_mines == 0) {
        return;
    }
    const std::int32_t farms = FinishedInArea(*agent, B::Farm);
    if (farms - 2 * agent->pig_farms - agent->donkey_farms - agent->breweries - agent->mills > 0) {
        Request(B::PigFarm, 40000);
    }
}

// Purpose: Asks for slaughterhouses: one per two finished pig farms.
void __fastcall T_ECONOMY_AGENT_ConsiderSlaughterhouse(Agent* agent, void* /*edx*/) {
    const std::int32_t pigFarms = FinishedInArea(*agent, B::PigFarm);
    if ((pigFarms + 1) / 2 - agent->slaughterhouses > 0) {
        Request(B::Slaughterhouse, 30000);
    }
}

// Purpose: Asks for waterworks: one per two buildings that use water.
void __fastcall T_ECONOMY_AGENT_ConsiderWaterworks(Agent* agent, void* /*edx*/) {
    const std::int32_t users =
        agent->meaderies + agent->donkey_farms + agent->breweries + agent->pig_farms + agent->bakeries;
    if ((users + 1) / 2 - agent->waterworks > 0) {
        Request(B::Waterworks, 40000);
    }
}

// Purpose: Asks for barracks: one per three weaponsmiths, or the first one
// once more than 5 weapons of a kind lie in stock.
void __fastcall T_ECONOMY_AGENT_ConsiderBarracks(Agent* agent, void* /*edx*/) {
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

// Purpose: Asks for gold mines once the military economy runs (barracks,
// coal and iron mines), more as the population grows.
void __fastcall T_ECONOMY_AGENT_ConsiderGoldMine(Agent* agent, void* /*edx*/) {
    if (agent->barracks == 0 || agent->coal_mines == 0 || agent->iron_mines == 0) {
        return;
    }
    if (static_cast<Race>(agent->race) != Race::Amazon && agent->gem_mines != 0) {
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

// Purpose: Asks for gold smelters when iron smelting runs and coal and gold
// are there: the first, then one per three gold mines.
void __fastcall T_ECONOMY_AGENT_ConsiderGoldSmelter(Agent* agent, void* /*edx*/) {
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

// Purpose: Asks for a storehouse: the first one once the economy has
// valuable goods (gold, gems, weapons), another when the area's
// storehouses have few piles.
void __fastcall T_ECONOMY_AGENT_ConsiderStorehouse(Agent* agent, void* /*edx*/) {
    constexpr std::uint16_t kFewPiles = 3;
    const std::uint16_t storehouses = g_aiPlayerData.get()->value.building_counts[Value(B::Storehouse)];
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
    // The storehouse piles among the area's piles (0x569960..0x5699b0).
    const CGameData* world = g_aiWorld;
    std::uint16_t piles = 0;
    for (std::uint16_t pile = world->areas[agent->area].pile_list; pile != 0; pile = world->piles[pile].next) {
        if (world->piles[pile].art == Value(PileKind::Storehouse)) {
            ++piles;
        }
    }
    if (piles <= kFewPiles) {
        Request(B::Storehouse, 40000);
    }
}

// Purpose: Asks for a hospital once there are barracks.
void __fastcall T_ECONOMY_AGENT_ConsiderHospital(Agent* agent, void* /*edx*/) {
    if (agent->hospitals == 0 && agent->barracks != 0) {
        Request(B::Hospital, 20000);
    }
}

// Purpose: Asks for a gem mine once barracks, coal and iron mines are
// there.
void __fastcall T_ECONOMY_AGENT_ConsiderGemMine(Agent* agent, void* /*edx*/) {
    if (agent->barracks != 0 && agent->coal_mines != 0 && agent->iron_mines != 0) {
        Request(B::GemMine, 20000);
    }
}

// Purpose: Asks for sulfur mines (Asian: two per cannon workshop; Amazon:
// two per laboratory).
void __fastcall T_ECONOMY_AGENT_ConsiderSulfurMine(Agent* agent, void* /*edx*/) {
    switch (static_cast<Race>(agent->race)) {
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

// Purpose: Asks for powder makers (Asian; gunpowder for the cannons): one
// per two cannon workshops, when sulfur and coal are there.
void __fastcall T_ECONOMY_AGENT_ConsiderPowderMaker(Agent* agent, void* /*edx*/) {
    if (static_cast<Race>(agent->race) != Race::Asian) {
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

// Purpose: Asks for a charcoal burner when logs pile up and coal is short.
void __fastcall T_ECONOMY_AGENT_ConsiderCharcoalBurner(Agent* agent, void* /*edx*/) {
    constexpr std::uint16_t kManyLogs = 50;
    constexpr std::uint16_t kLittleCoal = 20;
    if (agent->logs > kManyLogs && agent->coal < kLittleCoal) {
        Request(B::CharcoalBurner, 20000);
    }
}

// Purpose: Asks for the race's small temple: one per drink building (whose
// drink is its offering).
void __fastcall T_ECONOMY_AGENT_ConsiderSmallTemple(Agent* agent, void* /*edx*/) {
    const std::int32_t temples = agent->small_temples;
    switch (static_cast<Race>(agent->race)) {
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

// Purpose: Asks for the race's large temple once a small one stands.
void __fastcall T_ECONOMY_AGENT_ConsiderLargeTemple(Agent* agent, void* /*edx*/) {
    if (agent->small_temples == 0 || agent->large_temples != 0) {
        return;
    }
    switch (static_cast<Race>(agent->race)) {
    case Race::Roman: Request(B::LargeTemple, 35000);
    return;
    case Race::Egyptian: Request(B::Pyramid, 35000);
    return;
    case Race::Asian: Request(B::LargePagoda, 35000);
    return;
    case Race::Amazon: Request(B::AmazonLargeTemple, 35000);
    return;
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Both sides get the same random agent (0xa0 bytes plus guard bytes), the
// same random AiAreaNode (g_aiPlayerData) and a world pair (g_aiWorld)
// with a few buildings for AI_CountBuildings and short pile lists in the
// agent's area for AI_AreaGoodsAmount and the storehouse count. The
// callees are the hooked S3.EXE addresses for both sides.

namespace {

constexpr std::size_t kConditions = 30;
constexpr std::size_t kAgentBytes = sizeof(Agent) + 16;
constexpr std::size_t kDataBytes = sizeof(AiAreaNode);
constexpr std::uint32_t kMapSize = 400;

struct Conditions {
    ConditionFn fn[kConditions];
};

Conditions OriginalConditions() {
    return {{Original_T_ECONOMY_AGENT_ConsiderSawmill,       Original_T_ECONOMY_AGENT_ConsiderForester,
             Original_T_ECONOMY_AGENT_ConsiderToolsmith,     Original_T_ECONOMY_AGENT_ConsiderWeaponsmith,
             Original_T_ECONOMY_AGENT_ConsiderRiceFarm,      Original_T_ECONOMY_AGENT_ConsiderFishery,
             Original_T_ECONOMY_AGENT_ConsiderFarm,          Original_T_ECONOMY_AGENT_ConsiderMill,
             Original_T_ECONOMY_AGENT_ConsiderBakery,        Original_T_ECONOMY_AGENT_ConsiderPigFarm,
             Original_T_ECONOMY_AGENT_ConsiderSlaughterhouse, Original_T_ECONOMY_AGENT_ConsiderWaterworks,
             Original_T_ECONOMY_AGENT_ConsiderBarracks,      Original_T_ECONOMY_AGENT_ConsiderGoldMine,
             Original_T_ECONOMY_AGENT_ConsiderGoldSmelter,   Original_T_ECONOMY_AGENT_ConsiderStorehouse,
             Original_T_ECONOMY_AGENT_ConsiderHospital,      Original_T_ECONOMY_AGENT_ConsiderGemMine,
             Original_T_ECONOMY_AGENT_ConsiderSulfurMine,    Original_T_ECONOMY_AGENT_ConsiderPowderMaker,
             Original_T_ECONOMY_AGENT_ConsiderCharcoalBurner, Original_T_ECONOMY_AGENT_ConsiderSmallTemple,
             Original_T_ECONOMY_AGENT_ConsiderLargeTemple,   Original_T_ECONOMY_AGENT_ConsiderApiary,
             Original_T_ECONOMY_AGENT_ConsiderDrinkBuilding, Original_T_ECONOMY_AGENT_ConsiderCoalMine,
             Original_T_ECONOMY_AGENT_ConsiderIronMine,      Original_T_ECONOMY_AGENT_ConsiderIronSmelter,
             Original_T_ECONOMY_AGENT_ConsiderWoodcutter,    Original_T_ECONOMY_AGENT_ConsiderStonecutter}};
}

Conditions OurConditions() {
    return {{&T_ECONOMY_AGENT_ConsiderSawmill,       &T_ECONOMY_AGENT_ConsiderForester,
             &T_ECONOMY_AGENT_ConsiderToolsmith,     &T_ECONOMY_AGENT_ConsiderWeaponsmith,
             &T_ECONOMY_AGENT_ConsiderRiceFarm,      &T_ECONOMY_AGENT_ConsiderFishery,
             &T_ECONOMY_AGENT_ConsiderFarm,          &T_ECONOMY_AGENT_ConsiderMill,
             &T_ECONOMY_AGENT_ConsiderBakery,        &T_ECONOMY_AGENT_ConsiderPigFarm,
             &T_ECONOMY_AGENT_ConsiderSlaughterhouse, &T_ECONOMY_AGENT_ConsiderWaterworks,
             &T_ECONOMY_AGENT_ConsiderBarracks,      &T_ECONOMY_AGENT_ConsiderGoldMine,
             &T_ECONOMY_AGENT_ConsiderGoldSmelter,   &T_ECONOMY_AGENT_ConsiderStorehouse,
             &T_ECONOMY_AGENT_ConsiderHospital,      &T_ECONOMY_AGENT_ConsiderGemMine,
             &T_ECONOMY_AGENT_ConsiderSulfurMine,    &T_ECONOMY_AGENT_ConsiderPowderMaker,
             &T_ECONOMY_AGENT_ConsiderCharcoalBurner, &T_ECONOMY_AGENT_ConsiderSmallTemple,
             &T_ECONOMY_AGENT_ConsiderLargeTemple,   &T_ECONOMY_AGENT_ConsiderApiary,
             &T_ECONOMY_AGENT_ConsiderDrinkBuilding, &T_ECONOMY_AGENT_ConsiderCoalMine,
             &T_ECONOMY_AGENT_ConsiderIronMine,      &T_ECONOMY_AGENT_ConsiderIronSmelter,
             &T_ECONOMY_AGENT_ConsiderWoodcutter,    &T_ECONOMY_AGENT_ConsiderStonecutter}};
}

struct SavedState {
    CGameData* world = g_aiWorld;
    AiAreaNode* data = g_aiPlayerData;
    std::uint8_t number = g_aiPlayerNumber;
    std::uint16_t sizeX = g_aiMapSizeX, sizeY = g_aiMapSizeY;
    float weaponsmithSlopes[kStages];
    float goldMineSlopes[kStages];
    float stonecutterSlopes[8][kStages];
    float woodcutterSlopes[8][kStages];
    SavedState() {
        std::memcpy(weaponsmithSlopes, g_aiWantedWeaponsmithSlopes.get(), sizeof(weaponsmithSlopes));
        std::memcpy(goldMineSlopes, g_aiWantedGoldMineSlopes.get(), sizeof(goldMineSlopes));
        std::memcpy(stonecutterSlopes, g_aiStonecutterSlopes.get(), sizeof(stonecutterSlopes));
        std::memcpy(woodcutterSlopes, g_aiWoodcutterSlopes.get(), sizeof(woodcutterSlopes));
    }
    ~SavedState() {
        g_aiWorld = world;
        g_aiPlayerData = data;
        g_aiPlayerNumber = number;
        g_aiMapSizeX = sizeX;
        g_aiMapSizeY = sizeY;
        std::memcpy(g_aiWantedWeaponsmithSlopes.get(), weaponsmithSlopes, sizeof(weaponsmithSlopes));
        std::memcpy(g_aiWantedGoldMineSlopes.get(), goldMineSlopes, sizeof(goldMineSlopes));
        std::memcpy(g_aiStonecutterSlopes.get(), stonecutterSlopes, sizeof(stonecutterSlopes));
        std::memcpy(g_aiWoodcutterSlopes.get(), woodcutterSlopes, sizeof(woodcutterSlopes));
    }
};

std::uint16_t SmallCount(test::Rng& rng) {
    if (rng.Chance(1, 3)) {
        return 0;
    }
    return static_cast<std::uint16_t>(rng.Chance(1, 20) ? rng.Next32() : rng.Below(9));
}

// A chain of `length` distinct piles starting at pile ids from `base` (each
// list its own range, as the lists share Pile::next); returns the head.
std::uint16_t BuildChain(test::Context& ctx, test::WorldPair& worlds, std::uint32_t base, int length,
                         bool storehouseKinds) {
    std::uint16_t next = 0;
    const std::uint32_t stride = 1 + ctx.rng().Below(3);
    for (int k = 0; k < length; ++k) {
        const auto pile = static_cast<std::uint16_t>(base + static_cast<std::uint32_t>(k) * stride);
        const auto amount = static_cast<std::uint8_t>(ctx.rng().Below(5));
        const auto art = static_cast<std::uint8_t>(storehouseKinds && ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Below(256));
        worlds.Both([&](CGameData* w) {
            w->piles[pile].next = next;
            w->piles[pile].amount = amount;
            w->piles[pile].art = art;
        });
        next = pile;
    }
    return next;
}

constexpr std::uint16_t kAreas = 4;  // the agent's area is one of 0..3

void SetUpWorld(test::Context& ctx, test::WorldPair& worlds) {
    // Buildings for AI_CountBuildings: players 0..2, the types the
    // conditions count, on the AI's 400 x 400 map.
    constexpr std::uint8_t kTypes[] = {Value(B::Toolsmith), Value(B::Farm), Value(B::PigFarm), Value(B::Storehouse)};
    const std::uint32_t count = ctx.rng().Below(40);
    worlds.Both([&](CGameData* w) { w->building_high_water = count; });
    for (std::uint32_t id = 1; id <= count; ++id) {
        const auto owner = static_cast<std::uint8_t>(ctx.rng().Chance(1, 6) ? 0xff : ctx.rng().Below(3));
        const std::uint8_t art = kTypes[ctx.rng().Below(4)];
        const auto buildup = static_cast<std::uint8_t>(ctx.rng().Chance(1, 4));
        const auto x = static_cast<std::uint16_t>(ctx.rng().Below(kMapSize));
        const auto y = static_cast<std::uint16_t>(ctx.rng().Below(kMapSize));
        const auto tileArea = static_cast<std::uint16_t>(ctx.rng().Below(kAreas));
        worlds.Both([&](CGameData* w) {
            layout::Building& record = w->buildings[id];
            record.owner = owner;
            record.art = art;
            record.buildup = buildup;
            record.door_x = x;
            record.door_y = y;
            w->tiles[x][y].area = tileArea;
        });
    }
    // Pile lists of each area: goods 6, 7, 11 and 18..20, and the area's
    // own list.
    constexpr Good kGoods[] = {Good::GoldOre, Good::Sword, Good::Bow, Good::Spear, Good::IronOre, Good::Iron};
    std::uint32_t base = 1 + ctx.rng().Below(1000);
    for (std::uint16_t area = 0; area < kAreas; ++area) {
        for (Good good : kGoods) {
            const std::uint16_t head = BuildChain(ctx, worlds, base, static_cast<int>(ctx.rng().Below(9)), false);
            worlds.Both([&](CGameData* w) { w->areas[area].piles_by_goods[Value(good)] = head; });
            base += 40;
        }
        const std::uint16_t head = BuildChain(ctx, worlds, base, static_cast<int>(ctx.rng().Below(8)), true);
        worlds.Both([&](CGameData* w) { w->areas[area].pile_list = head; });
        base += 40;
    }
}

void RandomAgent(test::Context& ctx, std::uint8_t* bytes, std::uint16_t area) {
    ctx.rng().Fill(bytes, kAgentBytes);
    auto* agent = reinterpret_cast<Agent*>(bytes);
    agent->race = ctx.rng().Chance(1, 12) ? static_cast<std::int32_t>(ctx.rng().Next32())
                                          : static_cast<std::int32_t>(ctx.rng().Below(4));
    agent->area = area;
    // Counts and stocks: mostly small, often 0.
    for (std::size_t offset = offsetof(Agent, logs); offset < sizeof(Agent); offset += 2) {
        const std::uint16_t value = SmallCount(ctx.rng());
        std::memcpy(bytes + offset, &value, 2);
    }
    if (ctx.rng().Chance(1, 4)) {
        agent->logs = static_cast<std::uint16_t>(ctx.rng().Below(100));
        agent->coal = static_cast<std::uint16_t>(ctx.rng().Below(40));
        agent->iron = static_cast<std::uint16_t>(ctx.rng().Below(12));
    }
    agent->population = static_cast<std::uint16_t>(ctx.rng().Chance(1, 10) ? ctx.rng().Next32()
                                                                            : ctx.rng().Below(2500));
}

void RandomCutterSlopes(test::Context& ctx, float (*table)[kStages]) {
    // Slopes like the real ones (wanted increase / stage width), sometimes
    // a value whose product lands on a rounding edge, sometimes any bits.
    for (std::size_t row = 0; row < 8; ++row) {
        for (std::size_t s = 0; s < kStages; ++s) {
            switch (ctx.rng().Below(8)) {
            case 0: {
                const std::uint32_t bits = ctx.rng().Next32();
                std::memcpy(&table[row][s], &bits, 4);
                break;
            }
            case 1: table[row][s] = static_cast<float>(1 + ctx.rng().Below(20)) / static_cast<float>(1 + ctx.rng().Below(500)); break;
            case 2: table[row][s] = 1.0f / 3.0f; break;
            default: table[row][s] = static_cast<float>(ctx.rng().Below(1000)) / 997.0f; break;
            }
        }
    }
}

void RandomSlopes(test::Context& ctx) {
    RandomCutterSlopes(ctx, g_aiStonecutterSlopes.get());
    RandomCutterSlopes(ctx, g_aiWoodcutterSlopes.get());
    float* slopes[2] = {g_aiWantedWeaponsmithSlopes.get(), g_aiWantedGoldMineSlopes.get()};
    for (float* table : slopes) {
        for (std::size_t s = 0; s < kStages; ++s) {
            if (ctx.rng().Chance(1, 10)) {
                const std::uint32_t bits = ctx.rng().Next32();
                std::memcpy(&table[s], &bits, 4);
            } else {
                table[s] = static_cast<float>(ctx.rng().Below(1000)) / 997.0f;
            }
        }
    }
}

void CompareConditions(test::Context& ctx, const Conditions& candidate, int cases) {
    const Conditions original = OriginalConditions();
    SavedState saved;
    g_aiMapSizeX = static_cast<std::uint16_t>(kMapSize);
    g_aiMapSizeY = static_cast<std::uint16_t>(kMapSize);
    test::WorldPair worlds(ctx, sizeof(CGameData));
    std::vector<std::uint8_t> agentA(kAgentBytes), agentB(kAgentBytes), dataA(kDataBytes), dataB(kDataBytes);
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        const auto op = static_cast<std::size_t>(ctx.rng().Below(kConditions));
        const auto area = static_cast<std::uint16_t>(ctx.rng().Below(kAreas));
        if (i % 16 == 0) {
            SetUpWorld(ctx, worlds);
        }
        RandomAgent(ctx, agentA.data(), area);
        if (op >= 28) {  // woodcutter, stonecutter: race * 5 + stage indexes a table (not range-checked)
            auto* agent = reinterpret_cast<Agent*>(agentA.data());
            if (static_cast<std::uint32_t>(agent->race) > 7) {
                agent->race = static_cast<std::int32_t>(ctx.rng().Below(8));
            }
        }
        agentB = agentA;
        ctx.rng().Fill(dataA.data(), dataA.size());
        auto* data = reinterpret_cast<AiAreaNode*>(dataA.data());
        if (ctx.rng().Chance(1, 2)) {
            data->value.best[kOrderedCandidates + Value(B::Toolsmith)].score = 0;
        }
        if (ctx.rng().Chance(1, 4)) {
            data->value.site_trees[kFishSiteTree].size = 0;
        }
        data->value.building_counts[Value(B::Storehouse)] = static_cast<std::uint16_t>(ctx.rng().Below(3));
        dataB = dataA;
        g_aiPlayerNumber = static_cast<std::uint8_t>(ctx.rng().Below(3));
        RandomSlopes(ctx);

        g_aiWorld = worlds.original();
        g_aiPlayerData = reinterpret_cast<AiAreaNode*>(dataA.data());
        original.fn[op](reinterpret_cast<Agent*>(agentA.data()), nullptr);
        g_aiWorld = worlds.ours();
        g_aiPlayerData = reinterpret_cast<AiAreaNode*>(dataB.data());
        candidate.fn[op](reinterpret_cast<Agent*>(agentB.data()), nullptr);

        bool same = S3RE_EXPECT_MEM_EQ(agentA.data(), agentB.data(), agentA.size());
        same &= S3RE_EXPECT_MEM_EQ(dataA.data(), dataB.data(), dataA.size());
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, condition %u", i, static_cast<unsigned>(op));
        }
    }
}

void __fastcall WrongForester(Agent* agent, void* /*edx*/) {
    // Wrong: ignores the wood in stock.
    const std::uint16_t boards = agent->boards, logs = agent->logs;
    agent->boards = 0;
    agent->logs = 0;
    T_ECONOMY_AGENT_ConsiderForester(agent, nullptr);
    agent->boards = boards;
    agent->logs = logs;
}

void __fastcall WrongWeaponsmith(Agent* agent, void* edx) {
    // Wrong: the stages in forward order.
    float* slopes = g_aiWantedWeaponsmithSlopes.get();
    std::swap(slopes[0], slopes[3]);
    std::swap(slopes[1], slopes[2]);
    T_ECONOMY_AGENT_ConsiderWeaponsmith(agent, edx);
    std::swap(slopes[0], slopes[3]);
    std::swap(slopes[1], slopes[2]);
}

void __fastcall WrongStorehouse(Agent* agent, void* /*edx*/) {
    // Wrong: the second storehouse already at 4 piles.
    const std::uint16_t storehouses = g_aiPlayerData.get()->value.building_counts[Value(B::Storehouse)];
    const std::uint16_t finished = FinishedInArea(*agent, B::Storehouse);
    if (storehouses > finished || finished == 0 ||
        ((agent->gold_smelters != 0 || agent->gem_mines != 0 || agent->weaponsmiths != 0) && storehouses == 0)) {
        T_ECONOMY_AGENT_ConsiderStorehouse(agent, nullptr);
        return;
    }
    const CGameData* world = g_aiWorld;
    std::uint16_t piles = 0;
    for (std::uint16_t pile = world->areas[agent->area].pile_list; pile != 0; pile = world->piles[pile].next) {
        piles += KindOf(world->piles[pile]) == PileKind::Storehouse ? 1 : 0;
    }
    if (piles <= 4) {
        Request(B::Storehouse, 40000);
    }
}

void __fastcall WrongDrink(Agent* agent, void* /*edx*/) {
    // Wrong: the Egyptian breweries need only 6 farms at the top.
    if (static_cast<Race>(agent->race) == Race::Egyptian && CrowdOf(agent->population) == Crowd::Huge &&
        agent->breweries < 4 && agent->farms == 6) {
        Request(B::Brewery, 15000);
        return;
    }
    T_ECONOMY_AGENT_ConsiderDrinkBuilding(agent, nullptr);
}

void __fastcall WrongCoalMine(Agent* agent, void* /*edx*/) {
    // Wrong: the distilleries don't burn coal.
    const std::uint16_t distilleries = agent->distilleries;
    agent->distilleries = 0;
    T_ECONOMY_AGENT_ConsiderCoalMine(agent, nullptr);
    agent->distilleries = distilleries;
}

void __fastcall WrongWoodcutter(Agent* agent, void* /*edx*/) {
    // Wrong: the Romans' surplus lowering per cutter too.
    const std::int32_t race = agent->race;
    if (race == Value(Race::Roman)) {
        agent->race = Value(Race::Asian);
        const std::int32_t stage = PopulationStage(agent->population);
        float (*slopes)[kStages] = g_aiWoodcutterSlopes.get();
        const float cutter = slopes[3 - 2][3 - stage], stock = slopes[7 - 2][3 - stage];
        slopes[3 - 2][3 - stage] = slopes[3][3 - stage];
        slopes[7 - 2][3 - stage] = slopes[7][3 - stage];
        T_ECONOMY_AGENT_ConsiderWoodcutter(agent, nullptr);  // (the table row of race 2 differs too)
        slopes[3 - 2][3 - stage] = cutter;
        slopes[7 - 2][3 - stage] = stock;
        agent->race = race;
        return;
    }
    T_ECONOMY_AGENT_ConsiderWoodcutter(agent, nullptr);
}

void __fastcall WrongStonecutter(Agent* agent, void* /*edx*/) {
    // Wrong: divides by the wanted stock's low word (as the woodcutter).
    if (agent->stonecutters == 0) {
        Request(B::Stonecutter, 65000);
        return;
    }
    const CutterCurves curves{g_aiStonecutterSlopes.get(), g_aiWantedGoldMines.get(), &g_aiWantedStoneStock.get()[0][0],
                              Race::Egyptian, true};
    ConsiderCutters(*agent, B::Stonecutter, curves, agent->stonecutters, agent->stones);
}

void __fastcall WrongIronSmelter(Agent* agent, void* /*edx*/) {
    // Wrong: one smelter per smith.
    const std::uint16_t toolsmiths = agent->toolsmiths;
    agent->toolsmiths = static_cast<std::uint16_t>(toolsmiths + agent->weaponsmiths + 1);
    T_ECONOMY_AGENT_ConsiderIronSmelter(agent, nullptr);
    agent->toolsmiths = toolsmiths;
}

}  // namespace

S3RE_TEST(AiEconomyConditions_MatchOriginal) {
    CompareConditions(ctx, OurConditions(), 40000);
}

S3RE_TEST(AiEconomyConditions_ComparisonDetectsWrongImplementation) {
    const auto probe = [&](std::size_t index, ConditionFn wrong) {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        Conditions conditions = OurConditions();
        conditions.fn[index] = wrong;
        CompareConditions(quiet, conditions, 20000);
        S3RE_EXPECT(quiet.failures() > 0);
    };
    probe(1, &WrongForester);
    probe(3, &WrongWeaponsmith);
    probe(15, &WrongStorehouse);
    probe(24, &WrongDrink);
    probe(21, &T_ECONOMY_AGENT_ConsiderLargeTemple);  // swapped small and large temple
    probe(25, &WrongCoalMine);
    probe(27, &WrongIronSmelter);
    probe(28, &WrongWoodcutter);
    probe(29, &WrongStonecutter);
}
#endif  // S3RE_WITH_TESTS

// ---------------------------------------------------------------------------
// 0x568890: the residences
// ---------------------------------------------------------------------------

void __fastcall T_ECONOMY_AGENT_ConsiderResidences(Agent* agent, void* edx);

S3RE_HOOK(0x00568890, T_ECONOMY_AGENT_ConsiderResidences, decltype(&T_ECONOMY_AGENT_ConsiderResidences), Original_T_ECONOMY_AGENT_ConsiderResidences,
          T_ECONOMY_AGENT_ConsiderResidences);

namespace {

constexpr std::uintptr_t kCountSitesOfType = 0x0059db30;  // AI::CountSitesOfType (fastcall)
constexpr std::uintptr_t kDebugLog = 0x00428720;          // DebugLog (cdecl)
constexpr std::size_t kTextBytes = 256;                   // the original's stack buffer (0x100 bytes)

constexpr B kResidences[] = {B::SmallResidence, B::MediumResidence, B::LargeResidence};

// AI::CountSitesOfType(&g_aiPlayerNumber, &type, &agent.area) != 0 (AX).
bool HasSiteOfType(Agent& agent, B type) {
    const std::uint8_t typeByte = Value(type);
    return static_cast<std::uint16_t>(S3RE_CALL(kCountSitesOfType, AI_CountSitesOfType)(
               &g_aiPlayerNumber.get(), &typeByte, &agent.area)) != 0;
}

// The carriers wanted for the population (0x5688f4..0x568990): the stage's
// start value plus (population - stage start) times the stage's slope.
// x87 code done in double: fild of the difference, fmul of the float slope
// (as stored in the agent), fiadd of the start value, _ftol; the low word
// is kept.
std::uint16_t WantedCarriers(Agent& agent) {
    const std::uint16_t population = agent.population;
    const std::uint16_t stage = PopulationStage(population);
    agent.stage = stage;
    // (copied as bits: the original moves the float through an integer register)
    std::memcpy(&agent.residence_slope, &g_aiResidenceSlopes.get()[kStages - 1 - stage], sizeof(float));
    const std::int32_t above = population - g_aiPopulationStages[stage];
    const double product = static_cast<double>(above) * static_cast<double>(agent.residence_slope);
    return static_cast<std::uint16_t>(Ftol(product + static_cast<double>(g_aiWantedCarriers[stage])));
}

// The size by the population stage and a draw 0..99 (0x568a69..0x568b7f);
// stages 0..2 log their number.
B ResidenceFor(std::uint16_t population, std::uint32_t draw) {
    if (population < g_aiPopulationStages[1]) {
        GameDebugLog(texts::kAiResidentialStage1);
        return B::MediumResidence;
    }
    if (population < g_aiPopulationStages[2]) {
        GameDebugLog(texts::kAiResidentialStage2);
        return draw < 15 ? B::SmallResidence : B::MediumResidence;
    }
    if (population < g_aiPopulationStages[3]) {
        GameDebugLog(texts::kAiResidentialStage3);
        return draw < 10 ? B::SmallResidence : draw < 60 ? B::MediumResidence : B::LargeResidence;
    }
    return draw < 5 ? B::SmallResidence : draw < 15 ? B::MediumResidence : B::LargeResidence;
}

}  // namespace

// Purpose: Asks for a residence (for more carriers) when the area has fewer
// carriers than its population wants, or the player has surplus carriers;
// the size is drawn at random, larger ones as the population grows.
void __fastcall T_ECONOMY_AGENT_ConsiderResidences(Agent* agent, void* /*edx*/) {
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
    const std::uint32_t draw =
        static_cast<std::uint32_t>(g_aiWorld->Random() & 0xffff) % 100;
    char text[kTextBytes];
    msvc6::Sprintf(text, texts::kAiResidentialRandom.c_str(), draw);
    S3RE_CALL(kDebugLog, Hooked_DebugLog)(text);
    const B type = ResidenceFor(agent->population, draw);
    Request(type, static_cast<std::uint16_t>(agent->last_priority));
}

#if S3RE_WITH_TESTS
// Tests: the agent (its population around the stage limits), random
// residence slopes (also rounding edges and any bits), construction sites
// of the residences and other types in the agent's area or others, the
// players' surplus carriers, and the world's random state. Compared: the
// agent, the player data, the random state and the DebugLog calls.

namespace {

struct SavedResidenceState {
    CGameData* world = g_aiWorld;
    AiAreaNode* data = g_aiPlayerData;
    std::uint8_t number = g_aiPlayerNumber;
    std::uint16_t sizeX = g_aiMapSizeX, sizeY = g_aiMapSizeY;
    float slopes[kStages];
    SavedResidenceState() { std::memcpy(slopes, g_aiResidenceSlopes.get(), sizeof(slopes)); }
    ~SavedResidenceState() {
        g_aiWorld = world;
        g_aiPlayerData = data;
        g_aiPlayerNumber = number;
        g_aiMapSizeX = sizeX;
        g_aiMapSizeY = sizeY;
        std::memcpy(g_aiResidenceSlopes.get(), slopes, sizeof(slopes));
    }
};

void SetUpResidenceSites(test::Context& ctx, test::WorldPair& worlds) {
    constexpr std::uint8_t kTypes[] = {Value(B::SmallResidence), Value(B::MediumResidence), Value(B::LargeResidence),
                                       Value(B::Farm), Value(B::Woodcutter)};
    const std::uint32_t count = ctx.rng().Chance(1, 3) ? 0 : ctx.rng().Below(12);
    worlds.Both([&](CGameData* w) { w->building_high_water = count; });
    for (std::uint32_t id = 1; id <= count; ++id) {
        const auto owner = static_cast<std::uint8_t>(ctx.rng().Chance(1, 6) ? 0xff : ctx.rng().Below(3));
        const std::uint8_t art = kTypes[ctx.rng().Below(5)];
        const auto buildup = static_cast<std::uint8_t>(ctx.rng().Chance(1, 3) ? 0 : 1 + ctx.rng().Below(200));
        const auto x = static_cast<std::uint16_t>(ctx.rng().Below(kMapSize));
        const auto y = static_cast<std::uint16_t>(ctx.rng().Below(kMapSize));
        const auto tileArea = static_cast<std::uint16_t>(ctx.rng().Below(kAreas));
        worlds.Both([&](CGameData* w) {
            layout::Building& record = w->buildings[id];
            record.owner = owner;
            record.art = art;
            record.buildup = buildup;
            record.door_x = x;
            record.door_y = y;
            w->tiles[x][y].area = tileArea;
        });
    }
    for (std::uint32_t p = 0; p < 3; ++p) {
        const std::uint32_t surplus = ctx.rng().Chance(1, 2)   ? 0
                                      : ctx.rng().Chance(1, 4) ? ctx.rng().Next32()
                                                               : 1 + ctx.rng().Below(30);
        worlds.Both([&](CGameData* w) { w->players[p].surplus_carriers = surplus; });
    }
}

void RandomResidenceSlopes(test::Context& ctx) {
    float* slopes = g_aiResidenceSlopes.get();
    constexpr float kReal[kStages] = {0.2f, 0.375f, 0.5f, 0.5f};
    for (std::size_t s = 0; s < kStages; ++s) {
        switch (ctx.rng().Below(6)) {
        case 0: {
            const std::uint32_t bits = ctx.rng().Next32();
            std::memcpy(&slopes[s], &bits, 4);
            break;
        }
        case 1: slopes[s] = 1.0f / 3.0f; break;
        case 2:
            slopes[s] = static_cast<float>(1 + ctx.rng().Below(20)) / static_cast<float>(1 + ctx.rng().Below(500));
            break;
        default: slopes[s] = kReal[s]; break;
        }
    }
}

std::uint16_t RandomPopulation(test::Rng& rng) {
    constexpr std::uint16_t kEdges[] = {0, 39, 40, 41, 99, 100, 101, 499, 500, 501, 1999, 2000, 2001};
    switch (rng.Below(4)) {
    case 0: return kEdges[rng.Below(sizeof(kEdges) / sizeof(kEdges[0]))];
    case 1: return static_cast<std::uint16_t>(rng.Next32());
    default: return static_cast<std::uint16_t>(rng.Below(2500));
    }
}

void CompareResidences(test::Context& ctx, ConditionFn candidate, int cases) {
    SavedResidenceState saved;
    g_aiMapSizeX = static_cast<std::uint16_t>(kMapSize);
    g_aiMapSizeY = static_cast<std::uint16_t>(kMapSize);
    test::WorldPair worlds(ctx, sizeof(CGameData));
    std::vector<std::uint8_t> agentA(kAgentBytes), agentB(kAgentBytes), dataA(kDataBytes), dataB(kDataBytes);
    DebugLogRecorder logs;
    int drawn = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        if (i % 8 == 0) {
            SetUpResidenceSites(ctx, worlds);
        }
        const auto area = static_cast<std::uint16_t>(ctx.rng().Below(kAreas));
        RandomAgent(ctx, agentA.data(), area);
        auto* agent = reinterpret_cast<Agent*>(agentA.data());
        agent->population = RandomPopulation(ctx.rng());
        agent->carriers =
            static_cast<std::uint16_t>(ctx.rng().Chance(1, 10) ? ctx.rng().Next32() : ctx.rng().Below(600));
        agentB = agentA;
        ctx.rng().Fill(dataA.data(), dataA.size());
        dataB = dataA;
        g_aiPlayerNumber = static_cast<std::uint8_t>(ctx.rng().Below(3));
        RandomResidenceSlopes(ctx);
        const auto seed = static_cast<std::uint16_t>(ctx.rng().Next32());
        worlds.Both([&](CGameData* w) { w->random_state[0] = seed; });

        g_aiWorld = worlds.original();
        g_aiPlayerData = reinterpret_cast<AiAreaNode*>(dataA.data());
        Original_T_ECONOMY_AGENT_ConsiderResidences(reinterpret_cast<Agent*>(agentA.data()), nullptr);
        const std::vector<DebugLogCall> logsA = logs.Take();
        g_aiWorld = worlds.ours();
        g_aiPlayerData = reinterpret_cast<AiAreaNode*>(dataB.data());
        candidate(reinterpret_cast<Agent*>(agentB.data()), nullptr);
        const std::vector<DebugLogCall> logsB = logs.Take();

        bool same = S3RE_EXPECT_MEM_EQ(agentA.data(), agentB.data(), agentA.size());
        same &= S3RE_EXPECT_MEM_EQ(dataA.data(), dataB.data(), dataA.size());
        same &= worlds.SameField(ctx, [&](CGameData* w) -> auto& { return w->random_state; });
        same &= S3RE_EXPECT(logsA == logsB);
        drawn += worlds.original()->random_state[0] != seed ? 1 : 0;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, population %u", i, static_cast<unsigned>(agent->population));
        }
    }
    if (cases >= 1000 && !S3RE_EXPECT(drawn >= cases / 10)) {
        ctx.Fail(__FILE__, __LINE__, "  only %d cases drew a random number", drawn);
    }
}

void __fastcall WrongResidences(Agent* agent, void* /*edx*/) {
    // Wrong: stage 2 never picks a large residence (it draws as stage 1).
    const std::uint16_t population = agent->population;
    if (population >= g_aiPopulationStages[2] && population < g_aiPopulationStages[3]) {
        agent->population = static_cast<std::uint16_t>(g_aiPopulationStages[2] - 1);
        T_ECONOMY_AGENT_ConsiderResidences(agent, nullptr);
        agent->population = population;
        return;
    }
    T_ECONOMY_AGENT_ConsiderResidences(agent, nullptr);
}

}  // namespace

S3RE_TEST(AiConsiderResidences_MatchOriginal) {
    CompareResidences(ctx, &T_ECONOMY_AGENT_ConsiderResidences, 6000);
}

S3RE_TEST(AiConsiderResidences_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    CompareResidences(quiet, &WrongResidences, 6000);
    S3RE_EXPECT(quiet.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
