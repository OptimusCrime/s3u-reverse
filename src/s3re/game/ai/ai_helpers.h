#pragma once

// What ai_helpers.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint16_t AI_AreaGoodsAmount(std::uint8_t goods, std::uint16_t area);
std::uint16_t AI_BuildingArea(std::uint16_t building);
bool AI_IsOnMap(int v);
void AI_ClampToMap(int* x, int* y);
int AI_FreeTileArea(int x, int y);
void AI_SetCurrentPlayer(ai::ComputerPlayer* player);
bool AI_WordListInsert(int value, std::uint16_t* list, int count);
bool AI_WordListRemove(int value, std::uint16_t* list, int count);
void AI_RecordBestCandidate(int index, int score, int a, int b);
std::uint16_t AI_CountBuildings(int player, int type, int area);

}  // namespace s3re::game
