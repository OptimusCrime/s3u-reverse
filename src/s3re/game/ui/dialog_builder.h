#pragma once

// What the dialog constructors share: the dialog base with its background image, rectangles in the menus' units of 4
// pixels, edit controls.

#include "game/graphics/gfx_lookup.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstdint>

namespace s3re::game::ui::build {

// A picture of the menus' graphics file.
inline gfx::GfxDword GuiImage(gfx::CGraphicsData* graphics, std::uint32_t id) { return gfx::GuiImage(graphics, id); }

}  // namespace s3re::game::ui::build
