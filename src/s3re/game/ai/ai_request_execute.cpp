// Carrying out a computer player's building request (computer players
// session 55; re/computer_players.md "Requests"): the Execute chain of
// the request agents (vtable slot 10, reached through
// BLACK_BOARD_NOTE::ExecuteAtHandler 0x582510) from T_DO_BUILD_HOUSE over
// HOUSE_REQUEST to HOUSE_GROUND_REQUEST, which places the building, and the
// rule which buildings may be placed before the basic economy stands
// (Rainer\compGlobs.cpp, Rainer\CompDoBuildHouseReq.cpp, CompHouseReq.cpp
// and the unnamed file between them).
//
//   0x005721a0 AI::IsAllowedBeforeBasicEconomy(type) fastcall (CX; EDX is
//              passed on unchanged to CheckBasicEconomy, which ignores it):
//              1 when g_aiPlayerData->value.basic_economy is set or
//              AI::CheckBasicEconomy 0x5720c0 (player g_aiPlayerNumber as a
//              word, the data) says so; else only the first woodcutter or
//              stonecutter (building_counts[type] == 0; for races 0..3,
//              the race word of Player::race; another race: 0), a first
//              sawmill / forester, or a small tower while there are fewer
//              than 4. Other types: 0 (jump tables 0x572320 / 0x572334,
//              0x572344, 0x572354; every race takes the same branch).
//   0x00576430 HOUSE_GROUND_REQUEST_NOTE::PlaceBuilding() thiscall on the
//              note: the tile at the spiral's position (+0x2c / +0x2e) must
//              still be g_aiPlayerNumber's (AI::TileOwner, AX compared);
//              for a military site (AI::SiteKindOf == 3) no small tower of
//              the player within 16 (AI::NoSmallTowerNear); and
//              IsAllowedBeforeBasicEconomy(type, AreaAlongRow(x, y)); then
//              AI::OrderPlaceBuilding(&x, &y, &type byte, &player), AX of
//              that (1). AX = 0 otherwise. The callers use AX only (the
//              upper half: whatever the failing callee left; not
//              reproduced).
//   0x00576610 HOUSE_GROUND_REQUEST_AGENT::Execute(note), slot 10, ret 4:
//              PlaceBuilding(note).
//   0x005789b0 HOUSE_REQUEST_AGENT::Execute(note), slot 10, ret 4: the
//              note's child of type 1 (BLACK_BOARD_NOTE::FindChildOfType
//              0x5824d0); none: AX = 0 (EAX 0). Else EAX = 100 if its
//              handler's Execute (ExecuteAtHandler 0x582510) gives a
//              non-zero AX, else 0.
//   0x005656e0 T_DO_BUILD_HOUSE_AGENT::Execute(note), slot 10, ret 4: the
//              child of type 2; none: OutputDebugStringA "Kein ChildNote
//              gefunden!" (no child note found) and AX = 0 (the upper half
//              is the API's EAX; the caller 0x5655c0 tests AX). Else
//              ExecuteAtHandler(child)'s EAX.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "system/program.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using B = BuildingType;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_CheckBasicEconomy(const std::uint16_t* player, void*, ai::AiAreaNode* data);  // ai/ai_site_queries.cpp
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player);  // ai/ai_building_orders.cpp
std::uint32_t __fastcall AI_OrderPlaceBuilding(const void* x, const void* y, const void* type, const void* player);  // ai/ai_building_orders.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kCheckBasicEconomy = 0x005720c0;  // AI::CheckBasicEconomy (ECX ptr, stack data)
constexpr std::uintptr_t kTileOwner = 0x00599570;          // AI::TileOwner (fastcall, pointers)
constexpr std::uintptr_t kNoSmallTowerNear = 0x0058ede0;   // AI::NoSmallTowerNear (fastcall)
constexpr std::uintptr_t kIsAllowed = 0x005721a0;          // AI::IsAllowedBeforeBasicEconomy
constexpr std::uintptr_t kOrderPlaceBuilding = 0x0058e200; // AI::OrderPlaceBuilding (fastcall)
constexpr std::uintptr_t kPlaceBuilding = 0x00576430;      // HOUSE_GROUND_REQUEST_NOTE::PlaceBuilding
constexpr std::uintptr_t kFindChildOfType = 0x005824d0;    // BLACK_BOARD_NOTE::FindChildOfType (thiscall)
constexpr std::uintptr_t kExecuteAtHandler = 0x00582510;   // BLACK_BOARD_NOTE::ExecuteAtHandler (thiscall)

constexpr std::uint8_t kMilitarySite = 3;      // AI::SiteKindOf
constexpr std::uint16_t kMaxEarlySmallTowers = 4;
constexpr std::uint32_t kPlaced = 100;          // HOUSE_REQUEST_AGENT::Execute's result

}  // namespace

using ExecuteFn = std::uint32_t(__fastcall*)(void* self, void* edx, BlackBoardNote* note);

std::uint32_t __fastcall AI_IsAllowedBeforeBasicEconomy(std::uint32_t type, std::uint32_t edx);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_PlaceBuilding(HouseGroundRequestNote* self, void* edx);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_Execute(ai::HouseGroundRequestAgent* self, void* edx, BlackBoardNote* note);
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_Execute(ai::HouseRequestAgent* self, void* edx, BlackBoardNote* note);
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_Execute(ai::DoBuildHouseAgent* self, void* edx, BlackBoardNote* note);

using IsAllowedFn = decltype(&AI_IsAllowedBeforeBasicEconomy);
S3RE_HOOK(0x005721a0, AI_IsAllowedBeforeBasicEconomy, IsAllowedFn, Original_AI_IsAllowedBeforeBasicEconomy,
          AI_IsAllowedBeforeBasicEconomy);
using PlaceFn = decltype(&HOUSE_GROUND_REQUEST_NOTE_PlaceBuilding);
S3RE_HOOK(0x00576430, HOUSE_GROUND_REQUEST_NOTE_PlaceBuilding, PlaceFn, Original_HOUSE_GROUND_REQUEST_NOTE_PlaceBuilding,
          HOUSE_GROUND_REQUEST_NOTE_PlaceBuilding);
S3RE_HOOK(0x00576610, HOUSE_GROUND_REQUEST_AGENT_Execute, decltype(&HOUSE_GROUND_REQUEST_AGENT_Execute), Original_HOUSE_GROUND_REQUEST_AGENT_Execute,
          HOUSE_GROUND_REQUEST_AGENT_Execute);
S3RE_HOOK(0x005789b0, HOUSE_REQUEST_AGENT_Execute, decltype(&HOUSE_REQUEST_AGENT_Execute), Original_HOUSE_REQUEST_AGENT_Execute,
          HOUSE_REQUEST_AGENT_Execute);
S3RE_HOOK(0x005656e0, T_DO_BUILD_HOUSE_AGENT_Execute, decltype(&T_DO_BUILD_HOUSE_AGENT_Execute), Original_T_DO_BUILD_HOUSE_AGENT_Execute,
          T_DO_BUILD_HOUSE_AGENT_Execute);

// Purpose: Whether a computer player may already place a building of this
// type: anything once its basic economy stands; before that only its first
// woodcutter, stonecutter, sawmill and forester and up to four small
// towers.
std::uint32_t __fastcall AI_IsAllowedBeforeBasicEconomy(std::uint32_t type, std::uint32_t /*edx*/) {
    AiAreaNode* data = g_aiPlayerData;
    if (data->value.basic_economy != 0) {
        return 1;
    }
    const std::uint32_t player = g_aiPlayerNumber;  // a word (dword) copy, passed by address
    if (S3RE_CALL(kCheckBasicEconomy, AI_CheckBasicEconomy)(ai::LowWord(player), nullptr, data) != 0) {
        return 1;
    }
    const CGameData* world = g_aiWorld;
    const auto race = static_cast<std::uint16_t>(world->players[g_aiPlayerNumber].race);
    const auto& counts = data->value.building_counts;
    switch (static_cast<std::uint16_t>(type)) {
    case Value(B::Woodcutter):
    case Value(B::Stonecutter):
        // (a race above 3 falls out of the per-race jump table; all four races take the same test)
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

// Purpose: Places the building a computer player has found ground for, if
// the place is still its own, a military site has no small tower of its own
// near, and the type is allowed yet; 1 if the order went out.
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_PlaceBuilding(HouseGroundRequestNote* self, void* /*edx*/) {
    const std::uint32_t x = static_cast<std::uint16_t>(self->spiral.x);
    const std::uint32_t y = static_cast<std::uint16_t>(self->spiral.y);
    using OwnerFn = std::uint32_t(__fastcall*)(const std::uint32_t* x, const std::uint32_t* y);
    if (static_cast<std::uint16_t>(S3RE_CALL(kTileOwner, AI_TileOwner)(ai::LowWord(x), ai::LowWord(y))) != g_aiPlayerNumber) {
        return 0;
    }
    const std::uint16_t type = self->building_type;
    if (ai::SiteKindOf(type) == kMilitarySite) {
        if (S3RE_CALL(kNoSmallTowerNear, AI_NoSmallTowerNear)(x, y, g_aiPlayerNumber) == 0) {
            return 0;
        }
    }
    const std::uint32_t area = ai::AreaAlongRow(x, y);
    if (S3RE_CALL(kIsAllowed, AI_IsAllowedBeforeBasicEconomy)(type, area) == 0) {
        return 0;
    }
    const auto typeByte = static_cast<std::uint8_t>(type);
    return S3RE_CALL(kOrderPlaceBuilding, AI_OrderPlaceBuilding)(&x, &y, &typeByte, &g_aiPlayerNumber.get());
}

std::uint32_t HouseGroundRequestAgent::Execute(BlackBoardNote* note) {
    return static_cast<HouseGroundRequestNote *>(note)->PlaceBuilding();
}

// Purpose: The ground request agent's part of carrying out a request:
// place the building.
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_AGENT_Execute(ai::HouseGroundRequestAgent* self, void* /*edx*/, BlackBoardNote* note) {
    return self->HouseGroundRequestAgent::Execute(note);
}

namespace {

BlackBoardNote* ChildOfType(BlackBoardNote* note, std::uint32_t type) {
    using Fn = BlackBoardNote*(__fastcall*)(BlackBoardNote* note, void* edx, std::uint32_t type);
    return note->FindChildOfType(type);
}

std::uint32_t ExecuteAtHandler(BlackBoardNote* note) {
    return note->ExecuteAtHandler();
}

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

// Purpose: The house request agent's part: passes the request on to its
// ground request; 100 if the building was placed.
std::uint32_t __fastcall HOUSE_REQUEST_AGENT_Execute(ai::HouseRequestAgent* self, void* /*edx*/, BlackBoardNote* note) {
    return self->HouseRequestAgent::Execute(note);
}

std::uint32_t DoBuildHouseAgent::Execute(BlackBoardNote* note) {
    BlackBoardNote* child = ChildOfType(note, kHouseRequestType);
    if (child == nullptr) {
        TellDebugger(texts::kAiNoChildNote.c_str());
        return 0;  // AX (the upper half is the API's EAX; the caller tests AX)
    }
    return ExecuteAtHandler(child);
}

// Purpose: The build agent's part: passes the request on to its house
// request (logs "no child note found" if there is none).
std::uint32_t __fastcall T_DO_BUILD_HOUSE_AGENT_Execute(ai::DoBuildHouseAgent* self, void* /*edx*/, BlackBoardNote* note) {
    return self->DoBuildHouseAgent::Execute(note);
}

}  // namespace s3re::game
