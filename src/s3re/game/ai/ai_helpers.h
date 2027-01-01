#pragma once

// What ai_helpers.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void BLACK_BOARD_AGENT_Init(ai::BlackBoardAgent* self, std::uint32_t value);
std::uint16_t AI_AreaGoodsAmount(std::uint8_t goods, std::uint16_t area);
std::uint16_t AI_BuildingArea(std::uint16_t building);
bool AI_IsOnMap(std::int32_t v);
void AI_ClampToMap(std::int32_t* x, std::int32_t* y);
std::uint32_t AI_FreeTileArea(std::int32_t x, std::int32_t y);
void AI_ResetAgentData(ai::AiAgentData* self);
void AI_SetCurrentPlayer(ai::ComputerPlayer* player);
std::uint32_t AI_WordListInsert(std::uint32_t value, std::uint16_t* list, std::uint32_t count);
std::uint32_t AI_WordListRemove(std::uint32_t value, std::uint16_t* list, std::uint32_t count);
void AI_RecordBestCandidate(std::uint32_t index, std::uint32_t score, std::uint32_t a, std::uint32_t b);
std::uint16_t AI_CountBuildings(std::uint32_t player, std::uint32_t type, std::uint32_t area);

}  // namespace s3re::game
