#pragma once

// What ui_constant_slots.cpp offers the other files.

#include "game/class_types.h"
#include "game/ui/ui_message.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CScreenElement_AcceptsFocus(ui::CScreenElement* self);
std::uint32_t CScreenElement_OnLButtonDown(ui::CScreenElement* self, ui::Message message);
std::uint32_t CScreenElement_OnFocusChanged(ui::CScreenElement* self, std::uint32_t focused);

}  // namespace s3re::game
