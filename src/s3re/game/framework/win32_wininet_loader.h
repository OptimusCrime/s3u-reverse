#pragma once

// What win32_wininet_loader.cpp offers the other files.

#include "game/framework/win32_internet_layout.h"

namespace s3re::game {

framework::CWininetLoader* Win32_CWininetLoader_Construct(framework::CWininetLoader* self);

}  // namespace s3re::game
