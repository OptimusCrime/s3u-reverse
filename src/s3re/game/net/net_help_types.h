#pragma once

// What net_help_types.cpp offers the other files.

#include "game/class_types.h"
#include "game/net/net_help_layout.h"

#include <cstdint>
#include <string>

namespace s3re::game {

std::uint32_t CExecuteType_Destroy(net::OwnedBlock* self);
std::uint32_t CLMPlayerdata_ClanPack(framework::CLMGeneric* self);
std::uint32_t CLMPlayerdata_IsFlagSet(framework::CLMGeneric* self);
std::string CLMPlayerdata_Text(framework::CLMGeneric* self);
std::uint32_t CLMPlayerdata_Value4(framework::CLMGeneric* self);
std::uint32_t CLMPlayerdata_Value5(framework::CLMGeneric* self);

}  // namespace s3re::game
