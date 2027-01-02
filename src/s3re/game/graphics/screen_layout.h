#pragma once

// What screen_layout.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

bool Render_IsNearView(int x, int y);
void Render_SetScreenLayout(int mode);

}  // namespace s3re::game
