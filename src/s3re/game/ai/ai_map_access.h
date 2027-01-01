#pragma once

// The computer player's shared lookups on the map and the world
// (ai/ai_helpers.cpp, ai/ai_map_queries.cpp).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/layout.h"

#include <cstdint>

namespace s3re::game::ai {

// What kind of building site a building type needs.
enum class GroundKind : std::uint8_t {
    Ordinary = 1,
    Storehouse = 2,
    Military = 3,
    Mine = 4,
    Field = 5,
};

}  // namespace s3re::game::ai

namespace s3re::game {

layout::Building* AI_GetBuilding(std::uint32_t id, std::uint32_t* error);
std::uint16_t AI_AreaAlongRow(std::uint16_t x, std::uint16_t y);
ai::GroundKind AI_SiteKindOf(std::uint16_t type);
ai::SitePlace AI_CellCentre(std::uint32_t cellX, std::uint32_t cellY);
std::uint16_t AI_CellCentreOwner(std::uint32_t cellX, std::uint32_t cellY);

}  // namespace s3re::game

namespace s3re::game::ai {

// The building with that id; null for a free record. *error = 1: the id is above the highest one used.
inline layout::Building* BuildingOf(std::uint32_t id, std::uint32_t* error) { return AI_GetBuilding(id, error); }

}  // namespace s3re::game::ai
