#pragma once

// Labels from the game's text table, for the constructors that take a text id
// (CStaticText, CTextButton).

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstdint>
#include <string>

namespace s3re::game {

// ui/screen_element.cpp
gfx::CGraphicsData* Dialog_GraphicsData();

// The game text with this id.
inline std::string TextById(std::uint32_t textId) { return Dialog_GraphicsData()->Text(textId); }

}  // namespace s3re::game
