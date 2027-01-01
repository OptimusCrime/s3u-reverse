#pragma once

// What directx_devices.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description, const char* name,
                                                      void* drawer);
std::uint32_t DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer);

}  // namespace s3re::game
