#pragma once

// What ui_static_text.cpp offers the other files.

#include "game/class_types.h"

#include <string>

namespace s3re::game {

void CStaticText_SetText(ui::CStaticText* self, std::string text);

}  // namespace s3re::game
