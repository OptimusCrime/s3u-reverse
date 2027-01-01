#pragma once

// What ai_commands.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void AI_SendSetAreaCondition(const void* player, const void* area, const void* kind, const void* value);
void AI_SendSetWorkArea(const void* building, const void* player, const void* xPtr, const void* yPtr);
void AI_SendDestroyBuilding(const void* building, const void* player);
void AI_SendChangeGarrison(std::uint32_t op, std::uint32_t building, std::uint32_t third);
void AI_SendPlaceBuilding(const void* x, const void* y, const void* type, const void* player);
void AI_SendClearGoodsSetting(const void* good, const void* player, const void* area);
void AI_SendSetBuildingWorking(const void* player, const void* building, const void* working);
void AI_SendToolSetting10(const void* player, const void* area, const void* value);
void AI_SendChangeTransportOrder(const void* player, const void* area, const void* good, const void* op);
void AI_SendPromoteSoldiers(const void* player, const void* kind);
void AI_SendRaiseGoodsPriority(const void* good, const void* player, const void* area);
void AI_SendChangeToolSettings(const void* player, const void* area, const void* kind, const void* value);

}  // namespace s3re::game
