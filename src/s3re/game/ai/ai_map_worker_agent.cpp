// The agent that turns the building types the computer player has taken for building into build orders at concrete sites
// (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "The map worker agent"). What differs per type (site tree, checks,
// value) is the table kRules.

#include "game/ai/ai_request_execute.h"
#include "game/ai/ai_site_notes.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_small_helpers.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/world.h"
#include "msvc6/range_errors.h"
#include "registration.h"
#include "system/program.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint8_t kRunsPerWork = 14;
constexpr std::uint16_t kNoPlace = 0xffff;
constexpr std::uint32_t kRootNote = kNoNote;
constexpr const BlackBoardAgent* kNoRequester = nullptr;
// The residences without a site list of their own use the farm's tree.
constexpr std::size_t kResidenceSiteTreeType = Value(BuildingType::Farm);

enum class Check : std::uint8_t {
    None,
    NoOrderInArea,   // AI::HasSiteNoteInArea(type, area) must say 0
    NoOrderNear,     // AI::HasSiteNoteNear(type, x, y, distance) must say 0
    NoBuildingNear,  // AI::HasBuildingNear(type, x, y, distance, player) must say 0
    NoTypeInCells,   // CEvaLand::HasBuildingTypeNear(x, y, type, distance) must say 0
};

struct SiteCheck {
    Check kind;
    std::uint8_t type;      // the building type asked about
    std::uint8_t distance;  // tiles (cells for NoTypeInCells)
};

enum class Kind : std::uint8_t {
    None,          // nothing (15, 49 and unknown types)
    FromTree,      // a site from the type's site tree (step 2 above)
    AtPosition,    // the large tower and castle: at (*x, *y)
    AtMilitary,    // the small residence: at the next garrisoned military building
    FromFarmTree,  // the medium and large residence
};

struct BuildOrderRule {
    Kind kind;
    std::uint8_t note_type;     // the type ordered (6 orders 7)
    std::uint8_t allowed_type;  // the type asked about before the basic economy (55 asks about 45)
    std::uint8_t tree;          // AiArea::site_trees index (FromTree)
    SiteCheck checks[2];
    std::uint8_t value;  // the note's value
};

constexpr SiteCheck kNoCheck{Check::None, 0, 0};
constexpr SiteCheck InArea(std::uint8_t type) { return {Check::NoOrderInArea, type, 0}; }
constexpr SiteCheck NoteNear(std::uint8_t type, std::uint8_t distance) { return {Check::NoOrderNear, type, distance}; }
constexpr SiteCheck BuildingNear(std::uint8_t type, std::uint8_t distance) {
    return {Check::NoBuildingNear, type, distance};
}
constexpr SiteCheck TypeInCells(std::uint8_t type, std::uint8_t cells) { return {Check::NoTypeInCells, type, cells}; }

constexpr BuildOrderRule Tree(std::uint8_t type, std::uint8_t tree, SiteCheck first, SiteCheck second,
                              std::uint8_t value) {
    return {Kind::FromTree, type, type, tree, {first, second}, value};
}
constexpr BuildOrderRule kNothing{Kind::None, 0, 0, 0, {kNoCheck, kNoCheck}, 0};

// Per building type 0..55 (the switch at 0x57ced5; the case addresses in
// the comments). Site tree indexes: 0 trees (woodcutter), 1 stones, 2 iron,
// 3 coal, 4 gold, 5 sulfur, 6 gems, 7 fish, 8 water, ...; the expand agent
// (ai_expand_empire_agent.cpp) reads the same trees.
constexpr BuildOrderRule kRules[] = {
    kNothing,                                              //  0
    Tree(1, 23, InArea(1), kNoCheck, 16),                  //  1 storehouse
    Tree(2, 0, NoteNear(2, 32), kNoCheck, 16),             //  2 woodcutter
    Tree(3, 1, NoteNear(3, 32), BuildingNear(3, 16), 16),  //  3 stonecutter
    Tree(4, 13, InArea(4), kNoCheck, 40),                  //  4 sawmill
    Tree(5, 14, TypeInCells(5, 3), InArea(5), 32),         //  5 forester
    // 6 lookout tower: the coal mine's case (0x57d365; the refill gets type 6)
    {Kind::FromTree, 7, 7, 3, {InArea(7), BuildingNear(7, 8)}, 6},
    Tree(7, 3, InArea(7), BuildingNear(7, 8), 6),  //  7 coal mine
    Tree(8, 4, InArea(8), BuildingNear(8, 8), 6),  //  8 gold mine
    Tree(9, 2, InArea(9), BuildingNear(9, 8), 6),  //  9 iron mine
    Tree(10, 12, InArea(10), kNoCheck, 32),        // 10 gold smelter
    Tree(11, 9, InArea(11), kNoCheck, 32),         // 11 iron smelter
    Tree(12, 10, InArea(12), kNoCheck, 32),        // 12 toolsmith
    Tree(13, 11, InArea(13), kNoCheck, 48),        // 13 weaponsmith
    Tree(14, 24, InArea(14), kNoCheck, 32),        // 14 vineyard
    kNothing,                                      // 15 small tower
    // 16 large tower
    {Kind::AtPosition, 16, 16, 0, {InArea(16), kNoCheck}, 24},
    Tree(17, 16, InArea(17), BuildingNear(30, 24), 32),  // 17 mill (near waterworks, sic)
    // 18 castle
    {Kind::AtPosition, 18, 18, 0, {BuildingNear(18, 60), InArea(18)}, 48},
    Tree(19, 22, InArea(19), kNoCheck, 32),              // 19 barracks
    Tree(20, 17, InArea(20), BuildingNear(20, 24), 32),  // 20 bakery
    Tree(21, 19, InArea(21), BuildingNear(21, 12), 32),  // 21 slaughterhouse
    Tree(22, 31, InArea(22), BuildingNear(22, 24), 32),  // 22 distillery
    Tree(23, 18, InArea(23), BuildingNear(23, 24), 32),  // 23 pig farm
    Tree(24, 15, InArea(24), kNoCheck, 32),              // 24 farm
    Tree(25, 7, InArea(25), BuildingNear(25, 24), 32),   // 25 fishery
    // 26..28 small, medium, large residence
    {Kind::AtMilitary, 26, 26, 0, {InArea(26), kNoCheck}, 16},
    {Kind::FromFarmTree, 27, 27, 0, {InArea(27), kNoCheck}, 18},
    {Kind::FromFarmTree, 28, 28, 0, {InArea(28), kNoCheck}, 24},
    Tree(29, 5, InArea(29), BuildingNear(29, 8), 6),    // 29 sulfur mine
    Tree(30, 8, InArea(30), BuildingNear(30, 12), 48),  // 30 waterworks
    Tree(31, 35, InArea(31), kNoCheck, 48),             // 31 catapult workshop
    Tree(32, 25, InArea(32), kNoCheck, 48),             // 32 shipyard
    Tree(33, 26, InArea(33), kNoCheck, 48),             // 33 harbour
    // 34 marketplace
    {Kind::FromTree, 34, 34, 27, {InArea(34), kNoCheck}, 48},
    Tree(35, 28, InArea(35), kNoCheck, 24),           // 35 hospital
    Tree(36, 29, InArea(36), kNoCheck, 32),           // 36 rice farm
    Tree(37, 6, InArea(37), BuildingNear(37, 8), 6),  // 37 gem mine
    Tree(38, 31, InArea(38), kNoCheck, 32),           // 38 brewery
    Tree(39, 30, InArea(39), kNoCheck, 32),           // 39 charcoal burner
    Tree(40, 32, InArea(40), kNoCheck, 32),           // 40 powder maker
    Tree(41, 34, InArea(41), kNoCheck, 48),           // 41 pyramid
    Tree(42, 33, InArea(42), kNoCheck, 32),           // 42 sphinx
    Tree(43, 34, InArea(43), kNoCheck, 48),           // 43 large temple
    Tree(44, 33, InArea(44), kNoCheck, 32),           // 44 small temple
    Tree(45, 34, InArea(45), kNoCheck, 32),           // 45 large pagoda
    Tree(46, 33, InArea(46), kNoCheck, 32),           // 46 small pagoda
    Tree(47, 35, InArea(47), kNoCheck, 32),           // 47 ballista workshop
    Tree(48, 35, InArea(48), kNoCheck, 32),           // 48 cannon workshop
    kNothing,                                         // 49 donkey farm
    Tree(50, 35, InArea(50), kNoCheck, 32),           // 50 large gong
    Tree(51, 37, InArea(51), kNoCheck, 32),           // 51 apiary
    Tree(52, 31, InArea(52), kNoCheck, 32),           // 52 meadery
    Tree(53, 38, InArea(53), kNoCheck, 32),           // 53 laboratory
    Tree(54, 33, InArea(54), kNoCheck, 32),           // 54 Amazon small temple
    // 55 Amazon large temple (asks about the large pagoda, sic)
    {Kind::FromTree, 55, 45, 34, {InArea(55), kNoCheck}, 32},
};
constexpr std::size_t kRuleCount = sizeof(kRules) / sizeof(kRules[0]);
static_assert(kRuleCount == 56);

AiArea& CurrentArea() { return *g_aiPlayerData; }

// 0x57cf0d..0x57cf3d (and every case like it): the tree's best site, taken
// out of it.
SitePlace TakeLastSite(SiteTree& tree) {
    const auto last = std::prev(tree.end());
    const SitePlace site = last->second;
    tree.erase(last);
    return site;
}

// Two words of the original read as one: the player number and the byte after it.
std::uint32_t PlayerWord(const ComputerPlayer* player) {
    return static_cast<std::uint32_t>(player->player_number | player->unk273 << 8);
}

void RefillSiteList(std::uint32_t type) {
    const ComputerPlayer* player = g_aiPlayer;
    g_aiLandEvaluation->RefillAreaSiteList(PlayerWord(player), player->area & 0xffff, type);
}

// True when the check lets the order through.
bool Passes(const SiteCheck& check, SitePlace site) {
    switch (check.kind) {
    case Check::None: return true;
    case Check::NoOrderInArea: {
        const std::uint16_t type = check.type;
        const auto area = static_cast<std::uint16_t>(g_aiPlayer.get()->area);
        return AI_HasSiteNoteInArea(&type, &area) == 0;
    }
    case Check::NoOrderNear: {
        return AI_HasSiteNoteNear(check.type, site.x, site.y, check.distance) == 0;
    }
    case Check::NoBuildingNear: {
        return AI_HasBuildingNear(check.type, site.x, site.y, check.distance, g_aiPlayerNumber) == 0;
    }
    case Check::NoTypeInCells: {
        return g_aiLandEvaluation->HasBuildingTypeNear(site.x, site.y, check.type, check.distance) == 0;
    }
    }
    return true;
}

bool PassesAll(const BuildOrderRule& rule, SitePlace site) {
    for (const SiteCheck& check : rule.checks) {
        if (!Passes(check, site)) {
            return false;
        }
    }
    return true;
}

void OutputDebugText(const GameText& text) { TellDebugger(text.c_str()); }

// 0x580075..0x580092 (and the copies before it): the note, added as a root
// note.
void OrderAt(const BuildOrderRule& rule, SitePlace site) {
    g_aiPlayer.get()->AddNote(std::make_unique<DoBuildHouseNote>(rule.note_type, site.x, site.y, rule.value), kRootNote,
                              kNoRequester);
}

// The types whose site comes from their site tree (step 2 of the header).
void OrderFromTree(const BuildOrderRule& rule, std::uint32_t type) {
    SiteTree& tree = CurrentArea().site_trees[rule.tree];
    if (tree.empty()) {
        RefillSiteList(type);
        return;
    }
    const SitePlace site = TakeLastSite(tree);
    if (!PassesAll(rule, site)) {
        return;
    }
    OrderAt(rule, site);
}

bool IsAllowed(const BuildOrderRule& rule) {
    return AI_IsAllowedBeforeBasicEconomy(rule.allowed_type, g_aiPlayer.get()->area) != 0;
}

// 0x57da85 / 0x57db41: the large tower and the castle, at the taken
// candidate's place.
void OrderAtPosition(const BuildOrderRule& rule, const std::uint16_t* x, const std::uint16_t* y) {
    const bool castle = rule.note_type == Value(BuildingType::Castle);
    OutputDebugText(castle ? texts::kBuildCastleQ : texts::kBuildLargeTowerQ);
    if (!IsAllowed(rule)) {
        return;
    }
    // The castle's first check is inverted: it needs an own castle near (sic).
    if (castle && Passes(rule.checks[0], SitePlace{*x, *y})) {
        return;
    }
    if (!Passes(rule.checks[castle ? 1 : 0], SitePlace{*x, *y})) {
        return;
    }
    OutputDebugText(castle ? texts::kBuildCastleGo : texts::kBuildLargeTowerGo);
    OrderAt(rule, SitePlace{*x, *y});
}

// 0x57e38f: the small residence goes to the next garrisoned military
// building.
void OrderAtMilitary(const BuildOrderRule& rule, MapWorkerAgent* self) {
    if (!PassesAll(rule, SitePlace{0, 0})) {
        return;
    }
    const std::uint16_t id = AI_NextGarrisonedMilitaryBuilding(self->residence_cursor, g_aiPlayerNumber);
    self->residence_cursor = id;
    const layout::Building* building = AI_BuildingIfUsed_58e1c0(id);
    if (building == nullptr) {
        return;
    }
    OrderAt(rule, SitePlace{building->x, building->y});
}

// 0x57e44b / 0x57e521: the medium and large residence take a site of the
// tree the farm's type points at; nothing when it is empty.
void OrderFromFarmTree(const BuildOrderRule& rule) {
    if (!PassesAll(rule, SitePlace{0, 0})) {
        return;
    }
    SiteTree& tree = CurrentArea().site_trees[kSiteTreeOfType[kResidenceSiteTreeType]];
    if (tree.empty()) {
        return;
    }
    OrderAt(rule, TakeLastSite(tree));
}

}  // namespace

// ---------------------------------------------------------------- the land evaluation's buildings near a cell
// order) passes a tile position, not a cell position.

namespace {
constexpr std::uint32_t kSidesPerRing = 4;
// The step per side.
constexpr std::int32_t kSideStepX[kSidesPerRing] = {-1, 0, 1, 0};
constexpr std::int32_t kSideStepY[kSidesPerRing] = {0, 1, 0, -1};

bool CellHasType(AiLandEvaluation* land, std::int16_t cellX, std::int16_t cellY, std::uint32_t type) {
    if (cellX < 0 || cellX >= static_cast<std::int32_t>(land->width) || cellY < 0 ||
        cellY >= static_cast<std::int32_t>(land->height)) {
        return false;
    }
    AiGridCell* cell = land->GridCell(cellX, cellY);
    std::uint32_t* bits = cell->building_types[g_aiPlayerNumber].words;
    if (type >= kBuildingTypeCount) {
        msvc6::ThrowBitsetPosition();
    }
    return (bits[type >> 5] & (1u << (type & 31))) != 0;
}
}  // namespace

S3RE_METHOD(0x00558f00, ai::AiLandEvaluation::HasBuildingTypeNear);

// 0x558f00: Whether the computer player has a building of a type in the land-grid cells around a cell (rings 1..radius;
// the map worker asks it before ordering a forester). Quirks kept: every ring starts at (x + 1, y - 1), so the rings
// beyond the first are squares shifted towards -x / +y rather than rings around (x, y); and its caller passes a tile
// position, not a cell position.
std::uint32_t ai::AiLandEvaluation::HasBuildingTypeNear(std::uint32_t x, std::uint32_t y, std::uint32_t type,
                                                        std::uint32_t radius) {
    const std::int32_t rings = static_cast<std::int32_t>(radius & 0xffff);
    if (rings < 1) {
        return 0;
    }
    const std::uint32_t buildingType = type & 0xffff;
    // The ring counter is compared as a signed word.
    for (std::uint32_t ring = 1;; ++ring) {
        const std::int32_t sideLength = 2 * static_cast<std::int16_t>(ring);
        std::uint32_t cellX = x + 1;  // (every ring starts here, see above)
        std::uint32_t cellY = y - 1;
        for (std::uint32_t side = 0; side < kSidesPerRing; ++side) {
            for (std::int32_t step = 0; step < sideLength; step = static_cast<std::int16_t>(step + 1)) {
                if (CellHasType(this, static_cast<std::int16_t>(cellX), static_cast<std::int16_t>(cellY),
                                buildingType)) {
                    return 1;
                }
                cellX += static_cast<std::uint32_t>(kSideStepX[side]);
                cellY += static_cast<std::uint32_t>(kSideStepY[side]);
            }
        }
        if (static_cast<std::int16_t>(ring + 1) > rings) {
            return 0;
        }
    }
}

void T_MAP_WORKER_AGENT_MakeBuildOrders(MapWorkerAgent* self, std::uint32_t type, const std::uint16_t* x,
                                        const std::uint16_t* y);

S3RE_METHOD(0x0057cde0, MapWorkerAgent::Run);
S3RE_FUNCTION(0x0057ce90, T_MAP_WORKER_AGENT_MakeBuildOrders);

// 0x57cde0: Every 14th run the map worker turns each building type the computer player has taken for building into a
// build order, and clears the taken candidate.
void MapWorkerAgent::Run() {
    ++run_count;
    if (run_count < kRunsPerWork) {
        return;
    }
    run_count = 0;
    AiArea* data = g_aiPlayerData;
    for (std::uint32_t type = 0; type < kBuildingTypeCount; ++type) {
        const AiCandidate& taken = data->best[kOrderedCandidates + type];
        if (taken.score == 0) {
            continue;
        }
        const std::uint16_t x = taken.a;
        const std::uint16_t y = taken.b;
        T_MAP_WORKER_AGENT_MakeBuildOrders(this, type, &x, &y);
        // (g_aiPlayerData is read again for each store)
        g_aiPlayerData->best[kOrderedCandidates + type].score = 0;
        g_aiPlayerData->best[kOrderedCandidates + type].a = kNoPlace;
        g_aiPlayerData->best[kOrderedCandidates + type].b = kNoPlace;
        data = g_aiPlayerData;
    }
}

// 0x57ce90: The map worker's build order for one building type: takes the best remaining site the land evaluation
// listed for the type in the current economy area (asking for the list to be refilled when it is empty), checks that no
// order or building of the kind is already near, and posts a build order for it. Types of their own: the large tower
// and the castle are built at (x, y), the castle only where another own castle is within 60 (sic); the small residence
// goes to the next garrisoned military building; the medium and large residences take a farm's site.
void T_MAP_WORKER_AGENT_MakeBuildOrders(MapWorkerAgent* self, std::uint32_t type, const std::uint16_t* x,
                                        const std::uint16_t* y) {
    const std::uint32_t index = type & 0xffff;  // the jump table covers 1..55
    if (index == 0 || index >= kRuleCount) {
        return;
    }
    const BuildOrderRule& rule = kRules[index];
    switch (rule.kind) {
    case Kind::None: return;
    case Kind::AtPosition: OrderAtPosition(rule, x, y); return;
    default: break;
    }
    if (!IsAllowed(rule)) {
        return;
    }
    switch (rule.kind) {
    case Kind::FromTree: OrderFromTree(rule, type); break;
    case Kind::AtMilitary: OrderAtMilitary(rule, self); break;
    case Kind::FromFarmTree: OrderFromFarmTree(rule); break;
    default: break;
    }
}

}  // namespace s3re::game
