#pragma once

// What main_window_members.cpp offers the other files.

#include "game/class_types.h"
#include "game/framework/main_window_layout.h"

namespace s3re::game {

void CSiedlerMainWindow_SetMouse(CSiedlerMainWindow* self, framework::CDIMouse* mouse);

}  // namespace s3re::game
