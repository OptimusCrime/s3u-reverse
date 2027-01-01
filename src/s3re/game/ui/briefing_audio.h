#pragma once

// What briefing_audio.cpp offers the other files.

#include "game/class_types.h"

#include <string>

namespace s3re::game {

void Menus_PlayBriefingAudio(const std::string* file);
void Menus_StopBriefingAudio(menus::CDrawThread*);

}  // namespace s3re::game
