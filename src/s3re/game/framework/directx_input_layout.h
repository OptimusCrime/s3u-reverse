#pragma once

// The DirectInput wrappers: the keyboard and mouse devices and their exception.

#include <cstddef>
#include <cstdint>
#include <string>

#include "game/framework/direct_input.h"
#include "game/framework/framework_layout.h"

namespace s3re::game::framework {

// DirectX::CDirectInputException: a failed DirectInput call.
struct CDirectInputException : CRunTimeError {
    CDirectInputException(std::int32_t result, const char* where);  // 0x5b9160
    std::string Describe() const override;                          // 0x5b95c0
    std::uint32_t GetCode() const override { return static_cast<std::uint32_t>(result); }

    std::int32_t result;  // the HRESULT
    const char* where;    // the call's name ("CDirectInputDevice::DIAcquire", ...)
};

// DirectX::CDirectDrawException: a failed DirectDraw call.
struct CDirectDrawException : CRunTimeError {
    CDirectDrawException(std::int32_t result, const char* where);  // 0x5be180
    std::string Describe() const override;                         // 0x5be4e0
    std::uint32_t GetCode() const override { return static_cast<std::uint32_t>(result); }

    std::int32_t result;  // the HRESULT
    const char* where;    // the call's name
};

// DirectX::CDirectInputErrorHandler: a base without fields.
struct CDirectInputErrorHandler : CObject {
    CDirectInputErrorHandler();
    ~CDirectInputErrorHandler() noexcept(false) override = default;
};

// DirectX::CDirectInputDevice: what a thread can wait for is the device's event.
struct CDirectInputDevice : CDirectInputErrorHandler, CWin32Waitable {
    CDirectInputDevice();                            // 0x5b9d80
    ~CDirectInputDevice() noexcept(false) override;  // 0x5b9e40

    DirectInput* directInput;  // only during Create
    DirectInputDevice* device;

    void Create(const Guid* guid);
    void DIGetDeviceData(std::uint32_t size, DirectInputEvent* data, std::uint32_t* count, std::uint32_t flags);
    void DISetCooperativeLevel(WindowHandle window, std::uint32_t flags);
    void DISetEventNotification(void* event);
    void DISetProperty(PropertyId property, const DirectInputPropertyHeader* header);
    void Release();
    void DISetDataFormat(const DirectInputDataFormat* format);

    void DIAcquire();
    void DIUnacquire();
};

// DirectX::CDIMouse: the mouse and the event DirectInput signals when buffered data arrives.
struct CDIMouse : CDirectInputDevice {
    CDIMouse();                            // 0x5ba0d0
    ~CDIMouse() noexcept(false) override;  // 0x5ba1c0

    CEvent event;

    bool HasBufferedData();
    void Initialize();
    std::uint32_t ReadBufferedData(DirectInputEvent* data, std::uint32_t count, std::uint32_t flags);
};

}  // namespace s3re::game::framework
