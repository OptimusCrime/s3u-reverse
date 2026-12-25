#pragma once

// The DirectInput wrappers: the keyboard and mouse devices and their exception.

#include <cstddef>
#include <cstdint>

#include "game/framework/direct_input.h"
#include "game/framework/framework_layout.h"

namespace s3re::game::framework {

// DirectX::CDirectInputException (0x20 bytes, vtable 0x65cc4c: 0 scalar
// deleting destructor, 1 GetDescription; virtual base Win32::CRunTimeError
// via the vbtable 0x65cc54).
struct CDirectInputException : CRunTimeError {
    CDirectInputException(std::int32_t result, const char* where);         // 0x5b9160
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5b95c0

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name ("CDirectInputDevice::DIAcquire", ...)
};
static_assert(sizeof(void*) != 4 || sizeof(CDirectInputException) == 0x20);

// DirectX::CDirectPlayException (vtable 0x65ce28, vbtable 0x65ce30) and
// DirectX::CDirectDrawException (vtable 0x65cd6c, vbtable 0x65cd74): the
// same class compiled twice more (directx_input.cpp).
struct CDirectPlayException : CRunTimeError {
    CDirectPlayException(std::int32_t result, const char* where);          // 0x5bfdb0
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5c0110

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name
};
static_assert(sizeof(void*) != 4 || sizeof(CDirectPlayException) == 0x20);
struct CDirectDrawException : CRunTimeError {
    CDirectDrawException(std::int32_t result, const char* where);          // 0x5be180
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5be4e0

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name
};
static_assert(sizeof(void*) != 4 || sizeof(CDirectDrawException) == 0x20);

// DirectX::CDirectInputErrorHandler: a base without fields; its CheckResult
// (0x5b9bb0) turns a failed DirectInput call into a CDirectInputException.
struct CDirectInputErrorHandler : CObject {
    CDirectInputErrorHandler();  // (inlined in the original)
    ~CDirectInputErrorHandler() noexcept(false) override = default;  // slot 0: 0x5b9e20 (~CObject)
};
static_assert(sizeof(void*) != 4 || sizeof(CDirectInputErrorHandler) == 4);

// DirectX::CDirectInputDevice (0x20 bytes): an error handler and, at +4, a
// CWin32Waitable (whose handle part at +8 is the device's event handle), the
// IDirectInput while Create runs and the IDirectInputDevice (DirectInput 3,
// direct_input.h).
struct CDirectInputDevice : CDirectInputErrorHandler, CWin32Waitable {
    S3RE_GAME_HEAP_OPERATORS
    CDirectInputDevice();                            // 0x5b9d80
    ~CDirectInputDevice() noexcept(false) override;  // 0x5b9e40; slot 0: 0x5b9e00 (the handle part's: 0x5ba2e0)

    DirectInput* directInput;        // +0x18 (only during Create)
    DirectInputDevice* device;       // +0x1c

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDirectInputDevice* Construct();
    std::uint32_t Create(const s3re::game::framework::Guid* guid);
    std::int32_t DIAcquire();
    std::int32_t DIGetDeviceData(std::uint32_t size, s3re::game::framework::DirectInputEvent* data, std::uint32_t* count, std::uint32_t flags);
    std::int32_t DISetCooperativeLevel(s3re::WindowHandle window, std::uint32_t flags);
    std::int32_t DISetEventNotification(void* event);
    std::int32_t DISetProperty(s3re::game::framework::PropertyId property, const s3re::game::framework::DirectInputPropertyHeader* header);
    std::int32_t DIUnacquire();
    void Destroy();
    std::uint32_t Release();
    std::int32_t DISetDataFormat(const s3re::game::framework::DirectInputDataFormat* format);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDirectInputDevice, handle) == 0x0c);  // (the CWin32Waitable part is at +0x04)
static_assert(sizeof(void*) != 4 || offsetof(CDirectInputDevice, directInput) == 0x18);
static_assert(sizeof(void*) != 4 || sizeof(CDirectInputDevice) == 0x20);

// DirectX::CDIMouse (0x24 bytes): the mouse device and the event DirectInput
// signals when buffered data arrives.
struct CDIMouse : CDirectInputDevice {
    CDIMouse();                            // 0x5ba0d0
    ~CDIMouse() noexcept(false) override;  // 0x5ba1c0; slot 0: 0x5ba1a0 (the handle part's: 0x5ba2f0)

    CEvent* event;            // +0x20 Win32::CEvent (0x14 bytes; its CWin32Handle at +4)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CDIMouse* Construct();
    void Destroy();
    std::uint32_t HasBufferedData();
    std::uint32_t Initialize();
    std::uint32_t ReadBufferedData(s3re::game::framework::DirectInputEvent* data, std::uint32_t count, std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CDIMouse, event) == 0x20);
static_assert(sizeof(void*) != 4 || sizeof(CDIMouse) == 0x24);

}  // namespace s3re::game::framework

#include "game/framework/direct_input_device_methods.h"
#include "game/framework/direct_input_mouse_methods.h"
