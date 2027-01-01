#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::framework {

// One DirectDraw driver of the machine, as CGameDrawer::EnumDevicesCallback found it (0x5b6790).
struct DirectDrawDevice {
    std::uint32_t guid[4] = {};  // the driver's GUID (all 0: the primary display driver)
    std::string description;
    std::string name;

    DirectDrawDevice() = default;
    DirectDrawDevice(const void* guid, const char* description, const char* name);  // null: GUID_NULL, empty texts

    bool operator==(const DirectDrawDevice& other) const;  // the same GUID
};
static_assert(offsetof(DirectDrawDevice, description) == 0x10);

}  // namespace s3re::game::framework
