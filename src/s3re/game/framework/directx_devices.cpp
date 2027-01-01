// DirectDraw's answers when the drawer asks for the machine's devices and display modes (the original's
// DirectX\Gamebase.cpp).

#include "game/framework/directx_devices.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "registration.h"
#include "game/call.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CGameDrawer;
using framework::DeviceVector;
using framework::DirectDrawDevice;
using framework::ModeVector;

constexpr std::uint32_t kEnumOk = 1;  // DDENUMRET_OK

}  // namespace

std::uint32_t DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description, const char* name,
                                                      void* drawer);
std::uint32_t DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer);

S3RE_FUNCTION(0x005b7430, DirectX_CGameDrawer_EnumDevicesCallback);

// DirectDrawEnumerate's callback: adds one DirectDraw driver (GUID, description, name) to the drawer's device list.
std::uint32_t DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description, const char* name,
                                                      void* drawer) {
    static_cast<CGameDrawer*>(drawer)->devices.Append(DirectDrawDevice(guid, description, name));
    return kEnumOk;
}

S3RE_FUNCTION(0x005b7810, DirectX_CGameDrawer_EnumModesCallback);

// EnumDisplayModes' callback: adds one display mode (a surface description) to the drawer's mode list.
std::uint32_t DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer) {
    ddraw::SurfaceDesc mode;
    std::memcpy(&mode, desc, sizeof(mode));
    static_cast<CGameDrawer*>(drawer)->modes.Append(mode);
    return kEnumOk;
}

}  // namespace s3re::game
