#pragma once

// What ai_agent_factory.cpp offers the other files.

#include "game/ai/ai_layout.h"

#include <cstdint>
#include <memory>

namespace s3re::game {

std::unique_ptr<ai::BlackBoardAgent> AI_CreateAgent(std::uint32_t kind);

}  // namespace s3re::game
