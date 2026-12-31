#pragma once

// One DirectDraw driver of the machine.

#include <cstddef>
#include <cstdint>

#include "msvc6/string.h"

namespace s3re::game::framework {

// DirectX::CDirectDrawDevice (0x30 bytes): one DirectDraw device found by
// CGameDrawer::EnumDevicesCallback (constructor 0x5b6790).
struct DirectDrawDevice {
    std::uint32_t guid[4] = {};  // +0x00 the driver GUID (GUID_NULL: the primary display driver)
    msvc6::String description;   // +0x10
    msvc6::String name;          // +0x20

    DirectDrawDevice() = default;
    DirectDrawDevice(const void* guid, const char* description, const char* name);  // null: GUID_NULL, empty texts

    bool operator==(const DirectDrawDevice& other) const;  // the same GUID

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(offsetof(DirectDrawDevice, description) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(DirectDrawDevice, name) == 0x20);

}  // namespace s3re::game::framework

#include "game/framework/directdraw_device_methods.h"
