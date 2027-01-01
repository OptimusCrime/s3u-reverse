#pragma once

// The steps the dialog constructors share, on typed dialogs and controls:
// the most derived constructor's vbtables and element, the dialog base with
// its background image, rectangles in the menus' units of 4 pixels, edit
// controls, and the vtables stored once the members are built.

#include "game/graphics/gfx_lookup.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstdint>

namespace s3re::game {
// framework/framework_small.cpp
PixelRect ScaledBy4(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
// ui/ui_text_control_constructors.cpp
}  // namespace s3re::game

namespace s3re::game::ui::build {

// A picture of the menus' graphics file.
inline gfx::GfxDword GuiImage(gfx::CGraphicsData* graphics, std::uint32_t id) { return gfx::GuiImage(graphics, id); }

}  // namespace s3re::game::ui::build
