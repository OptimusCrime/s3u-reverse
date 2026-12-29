#pragma once

// Our replacements that other replacements call.
//
// When an original function calls another original function that we have
// already replaced, our version of the caller calls our version of the
// callee directly (in the game the call would land in it anyway, through the
// hook). Declarations only; each is defined, documented and tested in the
// file named next to it.

#include "game/world.h"

#include <cstdint>

namespace s3re::game {

struct CLogicThread;  // logic_thread_layout.h

// area_piles.cpp

// area_split.cpp

// building_goods.cpp

// game_end.cpp (the counting helpers of CLogicThread::CheckGameEnd)
void CLogicThread_CountMilitaryBuildings(CLogicThread* self, std::int32_t* out);

// victory_conditions.cpp

// objectives.cpp

// flood_fills.cpp

// id_allocators.cpp

// map_generation.cpp

// map_marks.cpp

// map_regions.cpp

// map_directions.cpp
std::uint32_t NeighbourX(std::uint32_t x, std::uint32_t direction);
std::uint32_t NeighbourY(std::uint32_t y, std::uint32_t direction);

// map.cpp
std::uint32_t CGameData_IsOnMap(CGameData* world, std::uint32_t x,
                                std::uint32_t y);

// map_areas.cpp

// map_neighbourhood.cpp

// players.cpp

// map_terrain.cpp

// random.cpp
std::uint16_t CGameData_Random(CGameData* world);

// logic_helpers.cpp

// settler_records.cpp
std::uint32_t CGameData_CreateSettler(CGameData* world, std::uint32_t x, std::uint32_t y,
                                      std::uint32_t type, std::uint32_t player);

// settler_queries.cpp

// settler_walk.cpp

// settlers.cpp

// ui_state.cpp
std::uint32_t CGameData_ClampCamera(CGameData* world);
std::uint32_t CGameData_CenterCameraOnTile(CGameData* world, std::uint32_t x,
                                           std::uint32_t y);

// world_search.cpp
void CGameData_NextSearchGeneration(CGameData* world);
std::uint32_t TileDistance(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1,
                           std::uint32_t y1);

// world_tables.cpp
void CGameData_AddTimer(CGameData* world, std::uint32_t a0,
                                                         std::uint32_t a1, std::uint32_t a2, std::uint32_t a3,
                                                         std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                                         std::uint32_t a7, std::uint32_t a8, std::uint32_t a9);

// win32_errors.cpp (the framework's assert; never returns)
void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);

}  // namespace s3re::game
