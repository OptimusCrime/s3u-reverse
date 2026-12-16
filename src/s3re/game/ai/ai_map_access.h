#pragma once

// The computer player's shared lookups on the map and the world
// (ai/ai_helpers.cpp, ai/ai_map_queries.cpp).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/layout.h"

#include <cstdint>
#include <type_traits>

namespace s3re::game {
layout::Building* __fastcall AI_GetBuilding(std::uint32_t id, std::uint32_t* error);
std::uint32_t __fastcall AI_AreaAlongRow(std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall AI_SiteKindOf(std::uint32_t type);
std::uint32_t __stdcall AI_CellCentreOwner(std::uint32_t bx, std::uint32_t by);
std::uint32_t __stdcall AI_TileCentre_554880(std::uint32_t x, std::uint32_t y, std::uint16_t* outX,
                                             std::uint16_t* outY);
}  // namespace s3re::game

namespace s3re::game::ai {

// The low word or byte of a number: many of the shared functions take their
// arguments by pointer and read only that part, while the caller keeps the
// number in a wider local (as the original's stack slots are).
template <class T>
const std::uint16_t* LowWord(const T* value) {
    static_assert(std::is_void_v<T> || std::is_integral_v<T>);
    return reinterpret_cast<const std::uint16_t*>(value);
}
template <class T>
const std::uint8_t* LowByte(const T* value) {
    static_assert(std::is_void_v<T> || std::is_integral_v<T>);
    return reinterpret_cast<const std::uint8_t*>(value);
}

// The building with that id; null for a free record. *error = 1: the id is
// above the highest one used.
inline layout::Building* BuildingOf(std::uint32_t id, std::uint32_t* error) {
    return S3RE_CALL(0x0058e170, AI_GetBuilding)(id, error);
}

// The economy area at (x, y); on a tile without one it looks a few tiles
// further in +x (0xffff: off the map). Only the low word is the area (some
// callers pass the whole value on).
inline std::uint32_t AreaAlongRow(std::uint32_t x, std::uint32_t y) {
    return S3RE_CALL(0x005996c0, AI_AreaAlongRow)(x, y);
}

// The kind of site a building of that type needs.
inline std::uint8_t SiteKindOf(std::uint32_t type) {
    return static_cast<std::uint8_t>(S3RE_CALL(0x0058ed70, AI_SiteKindOf)(type));
}

// The owner of the tile in the middle of a cell of the land evaluation's grid.
// The original calls this and CellCentre on the evaluation, which neither uses.
inline std::uint16_t CellCentreOwner(AiLandEvaluation* land, std::uint32_t cellX, std::uint32_t cellY) {
    using Fn = std::uint32_t(__fastcall*)(AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);
    return static_cast<std::uint16_t>(S3RE_CALL_AS(0x00554850, AI_CellCentreOwner, Fn)(land, nullptr, cellX, cellY));
}

// The tile in the middle of a cell.
inline void CellCentre(AiLandEvaluation* land, std::uint32_t cellX, std::uint32_t cellY, std::uint16_t* x,
                       std::uint16_t* y) {
    using Fn = std::uint32_t(__fastcall*)(AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y,
                                          std::uint16_t* outX, std::uint16_t* outY);
    S3RE_CALL_AS(0x00554880, AI_TileCentre_554880, Fn)(land, nullptr, cellX, cellY, x, y);
}

}  // namespace s3re::game::ai
