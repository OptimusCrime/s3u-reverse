#pragma once

// What ui_dialog_setters.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CDropdown_GetSelection(CDropdown* self);
std::uint32_t CListBox_ScrollTo(ui::CListBox* self, std::uint32_t line);

}  // namespace s3re::game
