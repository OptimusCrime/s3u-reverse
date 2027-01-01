// Carrying out a computer player's building request (re/computer_players.md "Requests"): from the build order over the
// house request to the ground request, which places the building, and the rule which buildings may be placed before the
// basic economy stands.

#include "game/ai/ai_building_orders.h"
#include "game/ai/ai_request_execute.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_small_helpers.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using B = BuildingType;

namespace {

constexpr std::uint8_t kMilitarySite = 3;  // AI::SiteKindOf
constexpr std::uint16_t kMaxEarlySmallTowers = 4;
constexpr std::uint32_t kPlaced = 100;  // HOUSE_REQUEST_AGENT::Execute's result

}  // namespace

std::uint32_t AI_IsAllowedBeforeBasicEconomy(std::uint32_t type, std::uint32_t edx);

S3RE_FUNCTION(0x005721a0, AI_IsAllowedBeforeBasicEconomy);
S3RE_METHOD(0x00576430, ai::HouseGroundRequestNote::PlaceBuilding);

// 0x5721a0: Whether a computer player may already place a building of this type: anything once its basic economy
// stands; before that only its first woodcutter, stonecutter, sawmill and forester and up to four small towers.
std::uint32_t AI_IsAllowedBeforeBasicEconomy(std::uint32_t type, std::uint32_t /*edx*/) {
    AiArea* data = g_aiPlayerData;
    if (data->basic_economy != 0) {
        return 1;
    }
    const std::uint32_t player = g_aiPlayerNumber;  // a word (dword) copy, passed by address
    if (AI_CheckBasicEconomy(ai::LowWord(player), data) != 0) {
        return 1;
    }
    const CGameData* world = g_aiWorld;
    const auto race = static_cast<std::uint16_t>(world->players[g_aiPlayerNumber].race);
    const auto& counts = data->building_counts;
    switch (static_cast<std::uint16_t>(type)) {
    case Value(B::Woodcutter):
    case Value(B::Stonecutter):
        // (all four races take the same test)
        if (race > Value(Race::Amazon)) {
            return 0;
        }
        return counts[static_cast<std::uint16_t>(type)] < 1 ? 1 : 0;
    case Value(B::Sawmill):
    case Value(B::Forester): return counts[static_cast<std::uint16_t>(type)] < 1 ? 1 : 0;
    case Value(B::SmallTower): return counts[Value(B::SmallTower)] < kMaxEarlySmallTowers ? 1 : 0;
    default: return 0;
    }
}

// 0x576430: Places the building a computer player has found ground for, if the place is still its own, a military site
// has no small tower of its own near, and the type is allowed yet; 1 if the order went out.
std::uint32_t ai::HouseGroundRequestNote::PlaceBuilding() {
    const std::uint32_t x = static_cast<std::uint16_t>(spiral.x);
    const std::uint32_t y = static_cast<std::uint16_t>(spiral.y);
    if (static_cast<std::uint16_t>(AI_TileOwner(ai::LowWord(x), ai::LowWord(y))) != g_aiPlayerNumber) {
        return 0;
    }
    const std::uint16_t type = building_type;
    if (ai::SiteKindOf(type) == kMilitarySite) {
        if (AI_NoSmallTowerNear(x, y, g_aiPlayerNumber) == 0) {
            return 0;
        }
    }
    const std::uint32_t area = ai::AreaAlongRow(x, y);
    if (AI_IsAllowedBeforeBasicEconomy(type, area) == 0) {
        return 0;
    }
    const auto typeByte = static_cast<std::uint8_t>(type);
    return AI_OrderPlaceBuilding(&x, &y, &typeByte, &g_aiPlayerNumber.get());
}

std::uint32_t HouseGroundRequestAgent::Execute(BlackBoardNote* note) {
    return static_cast<HouseGroundRequestNote*>(note)->PlaceBuilding();
}

namespace {

BlackBoardNote* ChildOfType(BlackBoardNote* note, std::uint32_t type) { return note->FindChildOfType(type); }

std::uint32_t ExecuteAtHandler(BlackBoardNote* note) { return note->ExecuteAtHandler(); }

constexpr std::uint32_t kGroundRequestNote = 1;  // the child types the agents pass the request on to
constexpr std::uint32_t kHouseRequestType = 2;

}  // namespace

std::uint32_t HouseRequestAgent::Execute(BlackBoardNote* note) {
    BlackBoardNote* child = ChildOfType(note, kGroundRequestNote);
    if (child == nullptr) {
        return 0;
    }
    return static_cast<std::uint16_t>(ExecuteAtHandler(child)) != 0 ? kPlaced : 0;
}

std::uint32_t DoBuildHouseAgent::Execute(BlackBoardNote* note) {
    BlackBoardNote* child = ChildOfType(note, kHouseRequestType);
    if (child == nullptr) {
        TellDebugger(texts::kAiNoChildNote.c_str());
        return 0;
    }
    return ExecuteAtHandler(child);
}

}  // namespace s3re::game
