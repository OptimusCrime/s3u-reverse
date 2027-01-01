#pragma once

// What ui_dialog_init.cpp offers the other files.

#include "game/class_types.h"

namespace s3re::game {

void* Dialog_Init(ui::CScreenElement*, framework::CSurface* surface, gfx::CGraphicsData* graphicsData);

}  // namespace s3re::game
