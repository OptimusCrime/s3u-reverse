#pragma once

// The DirectInput wrappers: the keyboard and mouse devices and their exception.

#include <cstddef>
#include <cstdint>

#include "game/framework/framework_layout.h"

namespace s3re::game::framework {

#pragma pack(push, 1)

// DirectX::CDirectInputException (0x20 bytes, vtable 0x65cc4c: 0 scalar
// deleting destructor, 1 GetDescription; virtual base Win32::CRunTimeError
// via the vbtable 0x65cc54).
struct CDirectInputException {
    CException base;      // +0x00
    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name ("CDirectInputDevice::DIAcquire", ...)
};
static_assert(offsetof(CDirectInputException, result) == 0x18);
static_assert(sizeof(CDirectInputException) == 0x20);

// DirectX::CDirectInputDevice (0x20 bytes): a CObject with a CWaitable at
// +4 (whose handle part at +8 is the device's event handle), the
// IDirectInput while Create runs and the IDirectInputDevice.
struct CDirectInputDevice {
    std::uint32_t vtable;  // +0x00
    CWaitable waitable;    // +0x04 (its CWin32Handle at +0x08)
    void* directInput;     // +0x18 IDirectInput (only during Create)
    void* device;          // +0x1c IDirectInputDevice
};
static_assert(offsetof(CDirectInputDevice, waitable) == 0x04);
static_assert(offsetof(CDirectInputDevice, directInput) == 0x18);
static_assert(sizeof(CDirectInputDevice) == 0x20);

// DirectX::CDIMouse (0x24 bytes): the mouse device and the event DirectInput
// signals when buffered data arrives.
struct CDIMouse {
    CDirectInputDevice base;  // +0x00
    std::uint8_t* event;      // +0x20 Win32::CEvent (0x14 bytes; its CWin32Handle at +4)
};
static_assert(offsetof(CDIMouse, event) == 0x20);

#pragma pack(pop)

}  // namespace s3re::game::framework
