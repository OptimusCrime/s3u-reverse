#pragma once

// One DirectDraw driver of the machine.

#include <cstddef>
#include <cstdint>

#include "msvc6/string.h"

namespace s3re::game::framework {

#pragma pack(push, 1)

// DirectX::CDirectDrawDevice (0x30 bytes): one DirectDraw device found by
// CGameDrawer::EnumDevicesCallback (constructor 0x5b6790).
struct DirectDrawDevice {
    std::uint32_t guid[4];  // +0x00 the driver GUID (GUID_NULL: the primary display driver)
    msvc6::String description;     // +0x10
    msvc6::String name;            // +0x20

    // <generated methods: python tools/class_methods.py gen>
    void* Assign(const s3re::game::framework::DirectDrawDevice* x);
    void* CopyConstruct(const s3re::game::framework::DirectDrawDevice* x);
    std::uint32_t DefaultConstruct();
    std::uint32_t Destroy();
    std::uint32_t IsEqual(const void* other) const;
    // </generated methods>
};
static_assert(offsetof(DirectDrawDevice, description) == 0x10);
static_assert(offsetof(DirectDrawDevice, name) == 0x20);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/directdraw_device_methods.h"
