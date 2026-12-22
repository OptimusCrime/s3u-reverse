#pragma once

// The DirectInput wrappers: the keyboard and mouse devices and their exception.

#include <cstddef>
#include <cstdint>

#include "game/framework/direct_input.h"
#include "game/framework/framework_layout.h"

namespace s3re::game::framework {

#pragma pack(push, 1)

// DirectX::CDirectInputException (0x20 bytes, vtable 0x65cc4c: 0 scalar
// deleting destructor, 1 GetDescription; virtual base Win32::CRunTimeError
// via the vbtable 0x65cc54).
struct CDirectInputException : CRunTimeError {
    CDirectInputException(std::int32_t result, const char* where);         // 0x5b9160
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5b95c0

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name ("CDirectInputDevice::DIAcquire", ...)
};
static_assert(sizeof(CDirectInputException) == 0x20);

// DirectX::CDirectPlayException (vtable 0x65ce28, vbtable 0x65ce30) and
// DirectX::CDirectDrawException (vtable 0x65cd6c, vbtable 0x65cd74): the
// same class compiled twice more (directx_input.cpp).
struct CDirectPlayException : CRunTimeError {
    CDirectPlayException(std::int32_t result, const char* where);          // 0x5bfdb0
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5c0110

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name
};
static_assert(sizeof(CDirectPlayException) == 0x20);
struct CDirectDrawException : CRunTimeError {
    CDirectDrawException(std::int32_t result, const char* where);          // 0x5be180
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5be4e0

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name
};
static_assert(sizeof(CDirectDrawException) == 0x20);

// DirectX::CDirectInputDevice (0x20 bytes): a CObject with a CWaitable at
// +4 (whose handle part at +8 is the device's event handle), the
// IDirectInput while Create runs and the IDirectInputDevice (DirectInput 3,
// direct_input.h).
struct CDirectInputDevice : CObject {
    CWaitable waitable;                // +0x04 (its CWin32Handle at +0x08)
    IDirectInputA* directInput;        // +0x18 (only during Create)
    IDirectInputDeviceA* device;       // +0x1c

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDirectInputDevice* Construct();
    std::uint32_t Create(const GUID* guid);
    std::int32_t DIAcquire();
    std::int32_t DIGetDeviceData(DWORD size, DIDEVICEOBJECTDATA* data, DWORD* count, DWORD flags);
    std::int32_t DISetCooperativeLevel(HWND window, DWORD flags);
    std::int32_t DISetEventNotification(HANDLE event);
    std::int32_t DISetProperty(REFGUID property, const DIPROPHEADER* header);
    std::int32_t DIUnacquire();
    void Destroy();
    std::uint32_t Release();
    std::int32_t DISetDataFormat(const DIDATAFORMAT* format);
    // </generated methods>
};
static_assert(offsetof(CDirectInputDevice, waitable) == 0x04);
static_assert(offsetof(CDirectInputDevice, directInput) == 0x18);
static_assert(sizeof(CDirectInputDevice) == 0x20);

// DirectX::CDIMouse (0x24 bytes): the mouse device and the event DirectInput
// signals when buffered data arrives.
struct CDIMouse : CDirectInputDevice {
    CEvent* event;            // +0x20 Win32::CEvent (0x14 bytes; its CWin32Handle at +4)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDIMouse* Construct();
    void Destroy();
    std::uint32_t HasBufferedData();
    std::uint32_t Initialize();
    std::uint32_t ReadBufferedData(DIDEVICEOBJECTDATA* data, DWORD count, DWORD flags);
    // </generated methods>
};
static_assert(offsetof(CDIMouse, event) == 0x20);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/direct_input_device_methods.h"
#include "game/framework/direct_input_mouse_methods.h"
