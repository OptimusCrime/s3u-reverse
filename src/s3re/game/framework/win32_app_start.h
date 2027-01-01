#pragma once

// What win32_app_start.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint64_t Win32_CApplication_ChecksumCode(framework::CApplication* self);
std::uint32_t Win32_CThread_ThreadProcedure(void* parameter);

}  // namespace s3re::game
