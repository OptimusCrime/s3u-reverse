// A computer player's economy areas in the CEvaLand (Rainer\Cevaland.cpp,
// Rainer\compGlobs.cpp; re/computer_players.md "The area site lists" and
// "The AI event ring"): adding an area record, the mine food conditions
// sent with it, and the world's AI event ring.
//
//   0x00554980 CEvaLand::ProcessPendingEvents() thiscall: drains the ring
//              world+0x2f990 (types 1..8, see AiEvent and the handlers
//              below); returns 1 right after a computer player's new site
//              (event 2), else 0 once the ring is empty. Event 3's place is
//              kept for the following 6 in two stack slots that are
//              uninitialized until a 3 comes (ours 0; CrushBuilding always
//              queues 3 then 6). The x of event 7's ReevaluateAroundTile
//              has the world pointer's high word in the original (the
//              callee uses the low word; ours 0).
//   (Event 1 goes to AI::OnBuildingFinished 0x573890, ai_building_finished.cpp.)
//
//   0x00555260 CEvaLand::AddArea(area, player) thiscall, ret 8: builds a
//              record on the stack (39 site trees constructed with pointers
//              to two uninitialized stack bytes as comparator / allocator;
//              area = the argument's low word; basic_economy,
//              short_of_wood, short_of_stone, steps_since_expansion, sites 0;
//              force_production 1; share_stage 0xff; every type's best[] and
//              taken best[57 + type], countdown, count and blocked flag 0;
//              the countdowns of the residences (26..28) from
//              g_aiCandidateDefaults; the padding and site_tree_of_type
//              left uninitialized), fills its site lists
//              (FillAreaSiteLists 0x556630) and appends a copy to
//              lists[player & 0xffff] (AreaList::insert 0x5594f0 before the
//              head). Then, on the new node (the list's last):
//              CountNodeBuildingsByType 0x572420 (&player, &area);
//              CheckBasicEconomy 0x5720c0 and without the basic economy the
//              countdowns of coal mine 400, iron mine and iron smelter 500;
//              sites = CountSitesInArea 0x59dbb0 (player's low byte, area);
//              COMP_FoodForMinesOptimum 0x572a30 (&player, &area); and
//              site_tree_of_type[type] = &site_trees[kSiteTreeOfType[type]]
//              for every type but 0 and the military ones (15, 16, 18),
//              whose pointers keep the stack record's uninitialized values.
//              So the copy constructor's verbatim pointers (they point into
//              the stack record) are replaced here at once; std::list never
//              moves its nodes, so they stay valid. Last the stack record is
//              destroyed (its trees from the last to the first, as ~Area
//              0x556080 does). EAX: left over.
//   0x00572a30 COMP_FoodForMinesOptimum(const u16* player, const u16* area)
//              fastcall: logs "COMP_FoodForMinesOptimum player: %u,
//              ecosector %u" (sprintf 0x61f27e, OutputDebugStringA); finds
//              the area's record in g_aiLandEvaluation's lists[*player] (none:
//              logs "... EcoSector gehört nicht dem Spieler" and returns);
//              reads the area's meat, fish, bread and rice
//              (AI_AreaGoodsAmount 0x59dc10) and, per mine type the record
//              counts (coal: bread, iron: meat, gold: fish, sulfur: rice,
//              gems: fish), sends SetAreaCondition commands (0x58ea30;
//              value 0 = off, 16 = on) for the food conditions: with the
//              food in stock the mine's own condition goes off, without it
//              on (and a log line "Brot / Fleisch / Fisch vorhanden" or
//              "KEIN ..."). Details at FoodForMines. EAX: left over.
//   0x005724e0 COMP_FoodForMines(const u16* player, const u16* area)
//              fastcall (CComputerPlayer::Step 0x550f80, every 841 steps):
//              finds the area's record like the above (none: logs "...
//              EcoSector gehört nicht dem Spieler"); reads the area's coal
//              (halved), iron ore and gold ore (AreaGoodsAmount), logs
//              "entry". With force_production set and no coal or no iron ore
//              (ForceProduction, logged): the gold mines' and gem mines'
//              food conditions all go off. Otherwise each mine type the
//              record counts (coal, iron, gold) gets 100 - its ore's share
//              of the three in percent, normalized to a sum of 100; all
//              three within 25 of each other: COMP_FoodForMinesOptimum;
//              else each counted mine's three food conditions get its
//              percentage * 16 / 100 (logged per mine). Integer division
//              as the original's idiv; a sum of 0 ends it. EAX: left over.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game::ai {
// Types of the declarations below.
struct AiAreaNode;
}  // namespace s3re::game::ai

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Bitset_Xran(const void*, void*);  // msvc6/exceptions.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SendSetAreaCondition(const void* player, const void* area, const void* kind, const void* value);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area);  // ai/ai_map_queries.cpp
ai::AiAreaNode** __fastcall AI_AreaList_insert(ai::AiList* self, void*, ai::AiAreaNode** out, ai::AiAreaNode* where, const ai::AiArea* value);  // ai/ai_area_records.cpp
void __fastcall AI_CountNodeBuildingsByType(const std::uint16_t* player, const std::uint16_t* area);  // ai/ai_site_queries.cpp
std::uint32_t __fastcall AI_CheckBasicEconomy(const std::uint16_t* player, void*, ai::AiAreaNode* data);  // ai/ai_site_queries.cpp
void __fastcall AI_CEvaLand_Area_Destruct(ai::AiArea* self, void*);  // ai/ai_area_records.cpp
s3re::game::layout::Building* __fastcall AI_BuildingIfUsed_58e1c0(std::uint32_t id);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp
void __fastcall AI_SendSetWorkArea(const void* building, const void* player, const void* xPtr, const void* yPtr);  // ai/ai_commands.cpp
void __fastcall AI_SendDestroyBuilding(const void* building, const void* player);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area);  // ai/ai_force_production.cpp
std::uint32_t __fastcall AI_AreaPopulation(const std::uint16_t* area);  // ai/ai_economy_snapshot.cpp
void __fastcall AI_OnBuildingFinished(std::uint32_t id);  // ai/ai_building_finished.cpp
std::uint32_t __fastcall AI_FindWoodcutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindStonecutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp

namespace {

using B = BuildingType;

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kAreaDestruct = 0x00556080;        // CEvaLand::Area::~Area
constexpr std::uintptr_t kAreaListInsert = 0x005594f0;      // AI::AreaList::insert
constexpr std::uintptr_t kCountNodeBuildings = 0x00572420;  // AI::CountNodeBuildingsByType (fastcall)
constexpr std::uintptr_t kCheckBasicEconomy = 0x005720c0;   // AI::CheckBasicEconomy (fastcall)
constexpr std::uintptr_t kCountSitesInArea = 0x0059dbb0;    // AI::CountSitesInArea (fastcall)
constexpr std::uintptr_t kFoodForMines = 0x00572a30;        // COMP_FoodForMinesOptimum (fastcall)
constexpr std::uintptr_t kAreaGoodsAmount = 0x0059dc10;     // AI::AreaGoodsAmount (fastcall)
constexpr std::uintptr_t kSetAreaCondition = 0x0058ea30;    // AI::SendSetAreaCondition (fastcall)

constexpr std::uint8_t kResidenceTypes[] = {Value(B::SmallResidence), Value(B::MediumResidence),
                                            Value(B::LargeResidence)};
// Without the basic economy the mines and the iron smelter wait.
constexpr std::uint16_t kCoalMineCountdown = 400;
constexpr std::uint16_t kIronCountdown = 500;
constexpr std::size_t kTextBytes = 0x100;  // the original's sprintf buffer (0x120 bytes of locals)

// SetAreaCondition values and the food conditions' kinds (the area's
// condition_enabled index; meanings from the mine types below).
constexpr std::uint8_t kConditionOff = 0;
constexpr std::uint8_t kConditionOn = 16;

template <typename... Args>
void LogDebugString(const GameText& format, Args... args) {
    char text[kTextBytes];
    using Fn = int(__cdecl*)(char* buffer, const char* format, ...);
    msvc6::Sprintf(text, format.c_str(), args...);
    TellDebugger(text);
}

void LogDebugString(const GameText& text) {
    TellDebugger(text.c_str());
}

void SetAreaCondition(std::uint8_t player, const std::uint16_t* area, std::uint8_t kind, std::uint8_t value) {
    S3RE_CALL(kSetAreaCondition, AI_SendSetAreaCondition)(&player, area, &kind, &value);
}

std::uint32_t GoodsInArea(Good goods, const std::uint16_t* area) {
    const auto kind = static_cast<std::uint8_t>(Value(goods));
    return S3RE_CALL(kAreaGoodsAmount, AI_AreaGoodsAmount)(&kind, area);
}

AiAreaNode* FindAreaNode(const AiLandEvaluation* land, std::uint16_t player, std::uint16_t area) {
    auto* const head = land->lists[player].head;
    for (AiAreaNode* node = head->next; node != head; node = node->next) {
        if (node->value.area == area) {
            return node;
        }
    }
    return nullptr;
}

// One mine's food: three conditions (kinds a, b, c) with their values when
// the food is in stock and when it isn't; the log line in between or before.
struct MineFood {
    std::uint8_t kind[3];
    std::uint8_t with[3];     // values with the food in stock
    std::uint8_t without[3];  // without it
};

}  // namespace

void __fastcall COMP_FoodForMinesOptimum(const std::uint16_t* player, const std::uint16_t* area);
void __fastcall AI_CEvaLand_AddArea(AiLandEvaluation* self, void* edx, std::uint32_t area, std::uint32_t player);
void __fastcall COMP_FoodForMines(const std::uint16_t* player, const std::uint16_t* area);

using MineFoodFn = decltype(&COMP_FoodForMines);
S3RE_HOOK(0x005724e0, COMP_FoodForMines, MineFoodFn, Original_COMP_FoodForMines, COMP_FoodForMines);
using FoodForMinesFn = decltype(&COMP_FoodForMinesOptimum);
S3RE_HOOK(0x00572a30, COMP_FoodForMinesOptimum, FoodForMinesFn, Original_COMP_FoodForMinesOptimum,
          COMP_FoodForMinesOptimum);
using AddAreaFn = decltype(&AI_CEvaLand_AddArea);
S3RE_HOOK(0x00555260, AI_CEvaLand_AddArea, AddAreaFn, Original_AI_CEvaLand_AddArea, AI_CEvaLand_AddArea);

// Purpose: Tells a computer player's economy area which mine food to
// produce: the food a mine eats that isn't in stock gets its production
// conditions switched on (probably "make bread / meat / fish for the
// mines"), food in stock lets them go off.
void __fastcall COMP_FoodForMinesOptimum(const std::uint16_t* player, const std::uint16_t* area) {
    LogDebugString(texts::kFoodForMinesHeader, static_cast<std::uint32_t>(*player), static_cast<std::uint32_t>(*area));
    const auto* land = g_aiLandEvaluation.get();
    const AiAreaNode* node = FindAreaNode(land, *player, *area);
    if (node == nullptr) {
        LogDebugString(texts::kFoodForMinesNotOwned);
        return;
    }
    const std::uint32_t meat = GoodsInArea(Good::Meat, area);
    const std::uint32_t fish = GoodsInArea(Good::Fish, area);
    const std::uint32_t bread = GoodsInArea(Good::Bread, area);
    const std::uint32_t rice = GoodsInArea(Good::Rice, area);
    const std::uint16_t* counts = node->value.building_counts;
    const auto owner = static_cast<std::uint8_t>(*player);
    const auto set = [&](std::uint8_t kind, std::uint8_t value) { SetAreaCondition(owner, area, kind, value); };

    // 0x572b1f: coal mines eat bread.
    if (counts[Value(B::CoalMine)] != 0) {
        if (bread != 0) {
            set(36, kConditionOff);
            set(30, kConditionOn);
            LogDebugString(texts::kFoodForMinesBread);
            set(40, kConditionOff);
        } else {
            LogDebugString(texts::kFoodForMinesNoBread);
            set(36, kConditionOn);
            set(30, kConditionOn);
            set(40, kConditionOn);
        }
    }
    // 0x572c3e: iron mines eat meat.
    if (counts[Value(B::IronMine)] != 0) {
        LogDebugString(meat != 0 ? texts::kFoodForMinesMeat : texts::kFoodForMinesNoMeat);
        set(35, kConditionOn);
        set(31, meat != 0 ? kConditionOff : kConditionOn);
        set(41, meat != 0 ? kConditionOff : kConditionOn);
    }
    // 0x572d37: gold mines eat fish.
    if (counts[Value(B::GoldMine)] != 0) {
        LogDebugString(fish != 0 ? texts::kFoodForMinesFish : texts::kFoodForMinesNoFish);
        set(37, fish != 0 ? kConditionOff : kConditionOn);
        set(32, fish != 0 ? kConditionOff : kConditionOn);
        set(39, kConditionOn);
    }
    // 0x572e34: sulfur mines eat rice.
    if (counts[Value(B::SulfurMine)] != 0) {
        set(34, rice != 0 ? kConditionOff : kConditionOn);
    }
    // 0x572e8b: gem mines eat fish.
    if (counts[Value(B::GemMine)] != 0) {
        set(38, fish != 0 ? kConditionOff : kConditionOn);
        set(33, fish != 0 ? kConditionOff : kConditionOn);
        set(42, kConditionOn);
    }
}

namespace {

// COMP_FoodForMines: the three food conditions of each mine type (the kinds
// COMP_FoodForMinesOptimum sets).
using FoodKinds = std::array<std::uint8_t, 3>;
constexpr FoodKinds kCoalFood = {36, 30, 40};
constexpr FoodKinds kIronFood = {35, 31, 41};
constexpr FoodKinds kGoldFood = {37, 32, 39};
constexpr FoodKinds kGemFood = {38, 33, 42};
constexpr std::int32_t kPercent = 100;
constexpr std::int32_t kOptimumSpread = 25;    // all shares within this of each other: the optimum
constexpr std::int32_t kConditionScale = 16;   // a share of 100 % = condition value 16 (kConditionOn)

// 0x5726e7..0x572750: 100 minus the ore's share of the stock, for a mine
// type the area has (else 0). The original's idiv; total is not 0.
std::int32_t ShareFor(std::uint16_t count, std::uint32_t ore, std::uint32_t total) {
    if (count == 0) {
        return 0;
    }
    return kPercent - static_cast<std::int32_t>(ore * kPercent) / static_cast<std::int32_t>(total);
}

bool Within(std::int32_t a, std::int32_t b) {
    return a <= b + kOptimumSpread && a >= b - kOptimumSpread;
}

}  // namespace

// Purpose: Shares a computer player's mine food between its coal, iron and
// gold mines by how short each ore is (probably so that the mine whose ore
// is scarcest gets most food); when the shares are about even it falls
// back to the plain food settings (COMP_FoodForMinesOptimum).
void __fastcall COMP_FoodForMines(const std::uint16_t* player, const std::uint16_t* area) {
    const auto* land = g_aiLandEvaluation.get();
    const AiAreaNode* node = FindAreaNode(land, *player, *area);
    if (node == nullptr) {
        LogDebugString(texts::kMineFoodNotOwned);
        return;
    }
    const std::uint16_t* counts = node->value.building_counts;
    const std::uint16_t coalMines = counts[Value(B::CoalMine)];
    const std::uint16_t ironMines = counts[Value(B::IronMine)];
    const std::uint16_t goldMines = counts[Value(B::GoldMine)];
    const std::uint16_t gemMines = counts[Value(B::GemMine)];
    // 0x57256b: coal counts half (a mine needs less of it, probably).
    const std::uint32_t coal = GoodsInArea(Good::Coal, area) >> 1;
    const std::uint32_t ironOre = GoodsInArea(Good::IronOre, area);
    const std::uint32_t goldOre = GoodsInArea(Good::GoldOre, area);
    LogDebugString(texts::kMineFoodEntry);
    const auto owner = static_cast<std::uint8_t>(*player);
    const auto setAll = [&](const FoodKinds& kinds, std::uint8_t value) {
        for (std::uint8_t kind : kinds) {
            SetAreaCondition(owner, area, kind, value);
        }
    };

    // 0x5725a7: forced production without coal or iron ore: the gold and gem
    // mines' food off.
    if (node->value.force_production != 0 && (coal == 0 || ironOre == 0)) {
        LogDebugString(texts::kMineFoodForceProduction);
        if (goldMines != 0) {
            setAll(kGoldFood, kConditionOff);
        }
        if (gemMines != 0) {
            setAll(kGemFood, kConditionOff);
        }
        return;
    }
    const std::uint32_t total = goldOre + ironOre + coal;
    if (total == 0) {
        return;
    }
    const std::int32_t coalShare = ShareFor(coalMines, coal, total);
    const std::int32_t ironShare = ShareFor(ironMines, ironOre, total);
    const std::int32_t goldShare = ShareFor(goldMines, goldOre, total);
    const std::int32_t sum = goldShare + ironShare + coalShare;
    if (sum == 0) {
        return;
    }
    // 0x572761: normalized to a sum of about 100.
    const std::int32_t coalPercent = coalShare * kPercent / sum;
    const std::int32_t ironPercent = ironShare * kPercent / sum;
    const std::int32_t goldPercent = goldShare * kPercent / sum;
    if (Within(coalPercent, ironPercent) && Within(coalPercent, goldPercent) && Within(ironPercent, goldPercent)) {
        S3RE_CALL(kFoodForMines, COMP_FoodForMinesOptimum)(player, area);
        return;
    }
    LogDebugString(texts::kMineFoodHeader, static_cast<std::uint32_t>(*player), static_cast<std::uint32_t>(*area));
    // 0x5727fb: per mine type, in this order.
    const struct {
        std::uint16_t mines;
        std::int32_t percent;
        const FoodKinds& kinds;
        const GameText& log;
    } shares[] = {{coalMines, coalPercent, kCoalFood, texts::kMineFoodCoalPercent},
                  {ironMines, ironPercent, kIronFood, texts::kMineFoodIronPercent},
                  {goldMines, goldPercent, kGoldFood, texts::kMineFoodGoldPercent}};
    for (const auto& share : shares) {
        if (share.mines == 0) {
            continue;
        }
        const std::int32_t value = share.percent * kConditionScale / kPercent;
        setAll(share.kinds, static_cast<std::uint8_t>(value));
        LogDebugString(share.log, value);
    }
}

namespace {

// 0x55570a..0x5557c4: the stack record's fields before FillAreaSiteLists.
void InitRecordFields(AiArea& record, std::uint32_t area) {
    record.area = static_cast<std::uint16_t>(area);
    record.basic_economy = 0;
    record.short_of_wood = 0;
    record.short_of_stone = 0;
    record.force_production = 1;
    record.share_stage = 0xff;
    record.steps_since_expansion = 0;
    record.sites = 0;
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        record.best[type] = AiCandidate{0, 0, 0};
        record.best[kOrderedCandidates + type] = AiCandidate{0, 0, 0};
        record.candidate_values[type] = 0;
        record.type_blocked[type] = 0;
        record.building_counts[type] = 0;
    }
    for (std::uint8_t type : kResidenceTypes) {
        record.candidate_values[type] = g_aiCandidateDefaults[type];
    }
}

// 0x55584d..0x555aa9: the new node's sites, mine food and tree pointers.
void SetUpNewNode(AiArea& value, std::uint32_t* area, std::uint32_t* player) {
    const auto playerByte = static_cast<std::uint8_t>(*player);
    using CountSitesFn = std::uint32_t(__fastcall*)(const std::uint8_t* player, const void* area);
    value.sites = static_cast<std::uint16_t>(S3RE_CALL(kCountSitesInArea, AI_CountSitesInArea)(&playerByte, ai::LowWord(*area)));
    using FoodFn = void(__fastcall*)(const void* player, const void* area);
    S3RE_CALL(kFoodForMines, COMP_FoodForMinesOptimum)(ai::LowWord(*player), ai::LowWord(*area));
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        if (kSiteTreeOfType[type] >= 0) {
            value.site_tree_of_type[type] = &value.site_trees[kSiteTreeOfType[type]];
        }
    }
}

}  // namespace

// Purpose: Starts the land evaluation record of an economy area a computer
// player now owns (at game start for each of its areas, and when an area
// changes owner): its candidate places per building type and its building
// counts; sends the mine food settings.
void __fastcall AI_CEvaLand_AddArea(AiLandEvaluation* self, void* /*edx*/, std::uint32_t area, std::uint32_t player) {
    // The original constructs the trees with pointers to uninitialized stack
    // bytes (the comparator and allocator bytes, copied into the node's
    // trees, never read); ours 0.
    static constexpr std::uint8_t kEmptyObject = 0;
    alignas(void*) ai::AiArea storage;
    auto* record = &storage;
    for (SiteTree& tree : record->site_trees) {
        tree.Construct(&kEmptyObject, &kEmptyObject);
    }
    InitRecordFields(*record, area);
    self->FillAreaSiteLists(record, player);

    AiList& list = self->lists[player & 0xffff];
    AiAreaNode* inserted;
    S3RE_CALL(kAreaListInsert, AI_AreaList_insert)(&list, nullptr, &inserted, list.head, record);
    using CountFn = std::uint32_t(__fastcall*)(const void* player, const void* area);
    S3RE_CALL(kCountNodeBuildings, AI_CountNodeBuildingsByType)(ai::LowWord(player), ai::LowWord(area));

    // The new node is the list's last (re-read from the list).
    AiAreaNode* node = self->lists[player & 0xffff].head->prev;
    if (S3RE_CALL(kCheckBasicEconomy, AI_CheckBasicEconomy)(ai::LowWord(player), nullptr, node) == 0) {
        node->value.candidate_values[Value(B::IronSmelter)] = kIronCountdown;
        node->value.candidate_values[Value(B::CoalMine)] = kCoalMineCountdown;
        node->value.candidate_values[Value(B::IronMine)] = kIronCountdown;
    }
    SetUpNewNode(node->value, &area, &player);
    S3RE_CALL(kAreaDestruct, AI_CEvaLand_Area_Destruct)(record, nullptr);
}

// ---- the AI event ring

namespace {

constexpr std::uintptr_t kBuildingIfUsed = 0x0058e1c0;        // AI::BuildingIfUsed_58e1c0 (fastcall)
constexpr std::uintptr_t kBuildingArea = 0x00599610;          // AI::BuildingArea (fastcall)
constexpr std::uintptr_t kAreaPopulation = 0x0059dcc0;        // AI::AreaPopulation (fastcall)
constexpr std::uintptr_t kOnBuildingFinished = 0x00573890;    // AI::OnBuildingFinished (fastcall)
constexpr std::uintptr_t kBitsetXran = 0x00559550;            // std::bitset::_Xran (thiscall, throws)
constexpr std::uintptr_t kSetWorkArea = 0x0058e220;           // AI::SendSetWorkArea (fastcall)
constexpr std::uintptr_t kDestroyBuilding = 0x0058e5c0;       // AI::SendDestroyBuilding (fastcall)
constexpr std::uintptr_t kEnsureGoodsSupply = 0x00573760;     // AI::EnsureGoodsSupply (fastcall)
// The work-area finders (fastcall: building, u16* x; stack u16* y).
constexpr std::uintptr_t kFindWoodcutterWorkArea = 0x0059a3a0;
constexpr std::uintptr_t kFindFarmWorkArea = 0x0059ac50;

constexpr std::int32_t kComputerControlled = 2;  // Player::active of a computer player
constexpr std::uint32_t kPendingEvents = 1000;   // the ring's size
constexpr std::uint32_t kNoPlayer = 0xff;
constexpr std::int32_t kCellTiles = 8;

// The ring's event types (who queues them: re/computer_players.md).
enum class AiEvent : std::int32_t {
    BuildingFinished = 1,  // BuildingDone: a = building
    SitePlaced = 2,        // CheckBuildingSite: a = building (the new site)
    BuildingGoneAt = 3,    // CrushBuilding: a = x, b = y (the next event's place)
    AreaChanged = 4,       // the area functions: a = area
    OwnerChanged = 5,      // UpdateSoldier (a building conquered): a = building, b = its old owner
    BuildingGone = 6,      // CrushBuilding: a = building type, b = player
    WorkerIdle = 7,        // UpdateSettlers: a = building (G: its worker finds nothing to do)
    Reevaluate = 8,        // UpdateEnvironment: a = x, b = y
};

const layout::Building* BuildingIfUsed(std::uint32_t id) {
    using Fn = const layout::Building*(__fastcall*)(std::uint32_t id);
    return S3RE_CALL(kBuildingIfUsed, AI_BuildingIfUsed_58e1c0)(id);
}

bool IsComputerPlayer(std::uint32_t player) {
    // (not range-checked, as in the original)
    return g_aiWorld.get()->players[player].active == kComputerControlled;
}

AiLandEvaluation* CurrentLand() {
    return g_aiLandEvaluation.get();
}

AiGridCell* GridCellOfTile(AiLandEvaluation* land, std::uint32_t x, std::uint32_t y) {
    using Fn = AiGridCell*(__fastcall*)(AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);
    return land->GridCellOfTile(x, y);
}

// The cell's std::bitset<57> of the player's building types; a type above
// 56 throws std::out_of_range (_Xran 0x559550, called with the bitset).
std::uint32_t& BuildingTypeWord(AiGridCell* cell, std::uint32_t player, std::uint32_t type) {
    std::uint32_t* bits = (&cell->building_types[0])[player].words;  // (player not range-checked)
    if (type >= kBuildingTypeCount) {
        S3RE_CALL(kBitsetXran, msvc6::Bitset_Xran)(bits, nullptr);
    }
    return bits[type / 32];
}

std::uint32_t BuildingAreaOf(const std::uint32_t* building) {
    using Fn = std::uint32_t(__fastcall*)(const void* building);
    return S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(*building));
}

AiAreaNode* FindAreaNode(AiList& list, std::uint16_t area) {
    auto* const head = list.head;
    for (AiAreaNode* node = head->next; node != head; node = node->next) {
        if (node->value.area == area) {
            return node;
        }
    }
    return nullptr;
}

void Reevaluate(std::uint32_t x, std::uint32_t y) {
    CurrentLand()->ReevaluateAroundTile(x, y);
}

using WorkAreaFinder = decltype(&AI_FindWoodcutterWorkArea);

// A finder's work area sent as the building's (the finder's result is not
// looked at: without one the building's own position goes out).
void SetWorkAreaWith(WorkAreaFinder finder, const layout::Building* building, std::uint32_t id, std::uint8_t owner,
                     std::uint16_t x, std::uint16_t y) {
    finder(building, &x, &y);
    const std::uint32_t number = id & 0xffff;
    S3RE_CALL(kSetWorkArea, AI_SendSetWorkArea)(&number, &owner, &x, &y);
}

void DestroyBuilding(std::uint32_t id, std::uint8_t owner) {
    S3RE_CALL(kDestroyBuilding, AI_SendDestroyBuilding)(&id, &owner);
}

void EnsureGoodsSupply(Good goods, std::uint8_t owner, const std::uint32_t* area) {
    const auto kind = static_cast<std::uint8_t>(Value(goods));
    using Fn = std::uint32_t(__fastcall*)(const void* goods, const void* player, const void* area);
    S3RE_CALL(kEnsureGoodsSupply, AI_EnsureGoodsSupply)(&kind, &owner, ai::LowWord(*area));
}

std::uint32_t AreaPopulation(const std::uint32_t* area) {
    using Fn = std::uint32_t(__fastcall*)(const void* area);
    return S3RE_CALL(kAreaPopulation, AI_AreaPopulation)(ai::LowWord(*area));
}

void RemoveArea(AiLandEvaluation* land, std::uint32_t area, std::uint32_t player) {
    land->RemoveArea(area, player);
}

void AddArea(AiLandEvaluation* land, std::uint32_t area, std::uint32_t player) {
    land->AddArea(area, player);
}

void Refill(AiLandEvaluation* land, std::uint32_t player, std::uint32_t area, B type) {
    land->RefillAreaSiteList(player, area, Value(type));
}

// 0x555002..0x5551b6 (event 2, the owner a computer player): the new site's
// type goes into its cell's bitset and its area record's counts; the
// candidates of the types that depend on it are rated again.
void OnSitePlaced(AiLandEvaluation* self, std::uint32_t id, const layout::Building& site) {
    // The player as passed on: the owner in the low word, the event
    // argument's high word left in the register.
    const std::uint32_t owner = site.owner;
    const std::uint32_t player = (id & 0xffff0000u) | owner;
    const std::uint32_t type = Value(site.art);
    AiGridCell* cell = GridCellOfTile(CurrentLand(), site.x, site.y);
    BuildingTypeWord(cell, owner, type) |= 1u << (type % 32);
    const std::uint32_t area = BuildingAreaOf(&id);
    AiList& list = CurrentLand()->lists[owner];
    AiAreaNode* node = FindAreaNode(list, static_cast<std::uint16_t>(area));
    if (node != nullptr) {
        ++(&node->value.building_counts[0])[type];
        ++node->value.sites;
    }
    switch (type) {
    case Value(B::Woodcutter):
        Refill(self, player, area, B::Forester);
        Refill(self, player, area, B::Sawmill);
        break;
    case Value(B::CoalMine):
        Refill(self, player, area, B::Toolsmith);
        Refill(self, player, area, B::Weaponsmith);
        Refill(self, player, area, B::IronSmelter);
        Refill(self, player, area, B::GoldSmelter);
        break;
    case Value(B::IronMine): Refill(self, player, area, B::IronSmelter); break;
    case Value(B::IronSmelter):
        Refill(self, player, area, B::Toolsmith);
        Refill(self, player, area, B::Weaponsmith);
        break;
    case Value(B::SmallTower):
        // Without a record of the area this writes the list head's bytes
        // (a full node block), as the original does.
        (node != nullptr ? node : list.head)->value.steps_since_expansion = 0;
        break;
    case Value(B::Mill): case Value(B::Waterworks): Refill(self, player, area, B::Bakery); break;
    case Value(B::Bakery): Refill(self, player, area, B::Mill); break;
    case Value(B::Farm):
        Refill(self, player, area, B::Mill);
        Refill(self, player, area, B::Bakery);
        break;
    default:
        break;
    }
}

// 0x554a62..0x554c34 (event 4): an area's owner may have changed; the
// records follow the area's current owner.
void OnAreaChanged(AiLandEvaluation* self, std::uint32_t area) {
    std::uint32_t found = kNoPlayer;  // the player with a record of the area
    AiAreaNode* node = nullptr;
    for (std::uint32_t p = 0; p < std::size(self->lists); ++p) {
        node = FindAreaNode(self->lists[p], static_cast<std::uint16_t>(area));
        if (node != nullptr) {
            found = p;
            break;
        }
    }
    const std::uint32_t owner = g_aiWorld.get()->areas[area & 0xffff].player;
    if (owner == kNoPlayer) {
        if (found != kNoPlayer && IsComputerPlayer(found)) {
            RemoveArea(self, area, found);
        }
        return;
    }
    if (found == kNoPlayer) {
        if (IsComputerPlayer(owner) && AreaPopulation(&area) != 0) {
            AddArea(self, area, owner);
        }
        return;
    }
    if (owner == found) {
        if (!IsComputerPlayer(owner)) {
            return;
        }
        if (AreaPopulation(&area) != 0) {
            self->FillAreaSiteLists(&node->value, owner);
            using CountFn = std::uint32_t(__fastcall*)(const void* player, const void* area);
            S3RE_CALL(kCountNodeBuildings, AI_CountNodeBuildingsByType)(ai::LowWord(owner), ai::LowWord(area));
        } else {
            RemoveArea(self, area, owner);
        }
        return;
    }
    if (IsComputerPlayer(found)) {
        RemoveArea(self, area, found);
    }
    if (IsComputerPlayer(owner) && AreaPopulation(&area) != 0) {
        AddArea(self, area, owner);
    }
}

// 0x554c39..0x554d49 (event 5): a conquered building moves from its old
// owner's bitset to its new owner's.
void OnOwnerChanged(std::uint32_t id, std::uint32_t oldOwner) {
    if (BuildingIfUsed(id) == nullptr) {
        GameDebugLog(texts::kAiOwnerChangeBuildingGone);
        return;
    }
    const layout::Building& building = g_aiWorld.get()->buildings[id & 0xffff];
    const std::uint32_t type = Value(building.art);
    const std::uint32_t owner = building.owner;
    AiGridCell* cell = GridCellOfTile(CurrentLand(), building.x, building.y);
    if (IsComputerPlayer(oldOwner)) {
        BuildingTypeWord(cell, oldOwner, type) &= ~(1u << (type % 32));
    }
    if (IsComputerPlayer(owner)) {
        BuildingTypeWord(cell, owner, type) |= 1u << (type % 32);
    }
}

// 0x554d4e..0x554ec5 (event 6 after event 3's place): a building of `type`
// is gone. Its bit is cleared unless another building of the type stands in
// the 8 x 8 block of the place; its area record's count goes down.
void OnBuildingGone(AiLandEvaluation* self, std::uint32_t type, std::uint32_t player, std::uint32_t x,
                    std::uint32_t y) {
    AiGridCell* cell = GridCellOfTile(self, x, y);
    CGameData* world = g_aiWorld;
    const std::uint32_t left = (x & 0xffff) & ~static_cast<std::uint32_t>(kCellTiles - 1);
    const std::uint32_t top = (y & 0xffff) & ~static_cast<std::uint32_t>(kCellTiles - 1);
    bool another = false;
    std::uint32_t tx = 0;
    std::uint32_t ty = 0;
    for (std::int32_t i = 0; i < kCellTiles; ++i) {
        ty = top + i;
        for (std::int32_t j = 0; j < kCellTiles; ++j) {
            tx = left + j;
            const layout::Tile& tile = TileAtOffset(world, TileOffset(tx & 0xffff, ty & 0xffff));
            if (tile.object_number != 0 && (tile.flags & layout::kTileHasBuilding) != 0 &&
                Value(world->buildings[tile.object_number].art) == type) {
                GameDebugLog(texts::kAiSameTypeStillThere);
                another = true;
            }
        }
    }
    if (!another) {
        BuildingTypeWord(cell, player, type) &= ~(1u << (type % 32));
    }
    // The area at the block's last tile (the loops' last position).
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(tx, ty));
    AiAreaNode* node = FindAreaNode(self->lists[player], area);
    if (node == nullptr) {
        return;
    }
    std::uint16_t& count = (&node->value.building_counts[0])[type];  // (not range-checked)
    --count;
    if (another && count == 0) {
        GameDebugLog(texts::kAiDemolitionMixup);
    }
}

// 0x554eca..0x554fcb (event 7): a woodcutter or stonecutter gets a new work
// area, a mine is torn down (G: nothing left to cut or mine).
void OnWorkerIdle(std::uint32_t id) {
    const layout::Building* building = BuildingIfUsed(id);
    if (building == nullptr || !IsComputerPlayer(building->owner)) {
        return;
    }
    const auto owner = static_cast<std::uint8_t>(building->owner);
    const std::uint16_t x = building->x;
    const std::uint16_t y = building->y;
    Reevaluate(x, y);
    switch (building->art) {
    case B::Woodcutter: SetWorkAreaWith(S3RE_CALL(kFindWoodcutterWorkArea, AI_FindWoodcutterWorkArea), building, id, owner, x, y); break;
    // The farm finder for a stonecutter (quirk kept; FindStonecutterWorkArea
    // is 0x59a8d0).
    case B::Stonecutter: SetWorkAreaWith(S3RE_CALL(kFindFarmWorkArea, AI_FindFarmWorkArea), building, id, owner, x, y); break;
    case B::CoalMine: case B::GoldMine: case B::IronMine: case B::SulfurMine:
    case B::GemMine:
        DestroyBuilding(id & 0xffff, owner);
        break;
    default:
        break;
    }
}

}  // namespace

std::uint32_t __fastcall AI_CEvaLand_ProcessPendingEvents(AiLandEvaluation* self, void* edx);

using ProcessPendingEventsFn = decltype(&AI_CEvaLand_ProcessPendingEvents);
S3RE_HOOK(0x00554980, AI_CEvaLand_ProcessPendingEvents, ProcessPendingEventsFn,
          Original_AI_CEvaLand_ProcessPendingEvents, AI_CEvaLand_ProcessPendingEvents);

// Purpose: Brings the computer players' land evaluation up to date with what
// happened in the world since the last step (buildings finished, placed,
// conquered or gone, areas changing owner); stops after a new site of a
// computer player (returns 1) so that only one is handled per step.
std::uint32_t __fastcall AI_CEvaLand_ProcessPendingEvents(AiLandEvaluation* self, void* /*edx*/) {
    layout::Ring1000Indices& ring = g_aiWorld.get()->pending_event_index;
    // Event 3's place for the following event 6 (uninitialized stack slots
    // in the original until a 3 comes; CrushBuilding always queues 3 then 6).
    std::uint32_t goneX = 0;
    std::uint32_t goneY = 0;
    for (std::uint32_t index = ring.read; g_aiWorld.get()->pending_event_index.write != index; index = ring.read) {
        const layout::PendingEvent& entry = g_aiWorld.get()->pending_events[index];
        const std::int32_t type = entry.type;
        const auto a = static_cast<std::uint32_t>(entry.a);
        const auto b = static_cast<std::uint32_t>(entry.b);
        ring.read = index + 1;
        if (index + 1 >= kPendingEvents) {
            ring.read = 0;
        }
        switch (static_cast<AiEvent>(type)) {
        case AiEvent::BuildingFinished:
            S3RE_CALL(kOnBuildingFinished, AI_OnBuildingFinished)(a);
            break;
        case AiEvent::SitePlaced: {
            const auto* site = BuildingIfUsed(a);
            if (site == nullptr) {
                GameDebugLog(texts::kAiSiteBuildingGone);
            } else if (IsComputerPlayer(site->owner)) {
                OnSitePlaced(self, a, *site);
                return 1;
            }
            break;
        }
        case AiEvent::BuildingGoneAt:
            goneX = a;
            goneY = b;
            break;
        case AiEvent::AreaChanged: OnAreaChanged(self, a); break;
        case AiEvent::OwnerChanged: OnOwnerChanged(a, b); break;
        case AiEvent::BuildingGone: OnBuildingGone(self, a, b, goneX, goneY); break;
        case AiEvent::WorkerIdle: OnWorkerIdle(a); break;
        case AiEvent::Reevaluate: Reevaluate(a, b); break;
        default: break;
        }
    }
    return 0;
}

}  // namespace s3re::game
