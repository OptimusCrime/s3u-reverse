// The DirectInput wrappers (the original's DirectX\Dxbase.cpp and DirectX\dinput.cpp): a device, the mouse with its
// buffered events, and the exceptions of failed DirectInput, DirectDraw and network calls.

#include "game/framework/directx_gamebase.h"
#include "game/strings.h"
#include "game/framework/direct_input.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/network_error.h"
#include "game/framework/game_new.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "msvc6/format.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"
#include "system/program.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

std::int32_t DirectX_CDirectInputErrorHandler_CheckResult(void* /*self*/, std::int32_t hr,
                                                          const char* where);  // framework/directx_input.cpp

namespace {

using framework::CDIMouse;
using framework::CDirectInputDevice;
using framework::CWin32Waitable;

constexpr std::int32_t kNoInterface = static_cast<std::int32_t>(0x80004002);  // E_NOINTERFACE
constexpr std::uint32_t kAllItems = 0xFFFFFFFF;                               // as many events as there are

std::int32_t CheckResult(framework::CDirectInputDevice* self, std::int32_t hr, const char* where) {
    return DirectX_CDirectInputErrorHandler_CheckResult(self, hr, where);
}
}  // namespace

// --- CDirectInputException and CheckResult

S3RE_METHOD(0x005b9160, framework::CDirectInputException::CDirectInputException);

// The exception of a failed DirectInput call: the result code and the call's name for the error report.
framework::CDirectInputException::CDirectInputException(std::int32_t result_, const char* where_)
    : CRunTimeError(texts::kEmpty.c_str()), result(result_), where(where_) {}

namespace {

// The name of an HRESULT, or "unknown error code" and its number.
template <std::size_t N>
std::string NameOfCode(std::int32_t code, const DSErrorName (&table)[N]) {
    for (const DSErrorName& entry : table) {
        if (entry.code == static_cast<std::uint32_t>(code)) {
            return OrEmpty(entry.text);
        }
    }
    return std::string(texts::kDIUnknownErrorCode.c_str()) + msvc6::HexText(code);
}

std::string DescribeResult(const char* head, const std::string& code, const char* where) {
    return head + code + texts::kDIOccuredAt.c_str() + OrEmpty(where);
}

}  // namespace

S3RE_FUNCTION(0x005c0430, framework::NameOf);

std::string framework::NameOf(NetworkError error) {
    return NameOfCode(static_cast<std::int32_t>(error), g_dpErrorNames.get());
}

S3RE_METHOD(0x005b95c0, framework::CDirectInputException::Describe);

// The text of a DirectInput error for the error report: "DirectInput Error <name of the code> occured at <call>".
std::string framework::CDirectInputException::Describe() {
    return DescribeResult(texts::kDirectInputError.c_str(), NameOfCode(result, g_diErrorNames.get()), where);
}

framework::NetworkException::NetworkException(NetworkError error_, const char* where_)
    : CRunTimeError(texts::kEmpty.c_str()), error(error_), where(where_) {}

S3RE_METHOD(0x005c0110, framework::NetworkException::Describe);

// The text of a network error for the error report: "DirectPlay Error <name of the code> occured at <call>".
std::string framework::NetworkException::Describe() {
    return DescribeResult(texts::kDirectPlayError.c_str(), NameOf(error), where);
}

void framework::ThrowNetworkError(NetworkError error, const GameText& where) {
    throw new NetworkException(error, where.c_str());
}

framework::NetworkError framework::TakeError(NetworkException* caught) {
    const NetworkError error = caught->error;
    delete caught;
    return error;
}

framework::CDirectDrawException::CDirectDrawException(std::int32_t result_, const char* where_)
    : CRunTimeError(texts::kEmpty.c_str()), result(result_), where(where_) {}

S3RE_METHOD(0x005be4e0, framework::CDirectDrawException::Describe);

// The text of a DirectDraw error for the error report: "DirectDraw Error <name of the code> occured at <call>".
std::string framework::CDirectDrawException::Describe() {
    return DescribeResult(texts::kDirectDrawError.c_str(), NameOfCode(result, g_ddErrorNames.get()), where);
}

S3RE_FUNCTION(0x005b9bb0, DirectX_CDirectInputErrorHandler_CheckResult);

// Checks the result of a DirectInput call: a failure becomes the game's DirectInput exception; a special success code
// is let through.
std::int32_t DirectX_CDirectInputErrorHandler_CheckResult(void* /*self*/, std::int32_t hr, const char* where) {
    if (hr == 0) {
        return hr;
    }
    if (hr < 0) {
        throw new framework::CDirectInputException(hr, where);
    }
    return hr;
}

// --- CDirectInputDevice

S3RE_METHOD(0x005b9d80, framework::CDirectInputDevice::CDirectInputDevice);

framework::CDirectInputErrorHandler::CDirectInputErrorHandler() = default;

// No device yet; Create makes it.
framework::CDirectInputDevice::CDirectInputDevice()
    : CWin32Waitable(nullptr, 0), directInput(nullptr), device(nullptr) {}

framework::CDirectInputDevice::~CDirectInputDevice() noexcept(false) {
    if (device != nullptr) {
        Release();
    }
}

S3RE_METHOD(0x005b9ec0, framework::CDirectInputDevice::Create);

// Opens DirectInput (dinput.dll, loaded at run time) and creates the device with the given GUID (the mouse).
std::uint32_t framework::CDirectInputDevice::Create(const framework::Guid* guid) {
    CDirectInputDevice* const device = this;
    void* const module = OpenLibrary(texts::kDInputDll.c_str());
    if (module == nullptr) {
        CheckResult(this, kNoInterface, texts::kDICreate1.c_str());
    }
    void* const create = FunctionInLibrary(module, texts::kDirectInputCreateA.c_str());
    if (create == nullptr) {
        CheckResult(this, kNoInterface, texts::kDICreate2.c_str());
    }
    const framework::CApplication* const application = DirectX_GetApplication();
    void* const instance = application->instance;
    const auto directInputCreate = framework::ProcedureAs<framework::DirectInputCreateFn>(create);
    CheckResult(this, directInputCreate(instance, framework::kDirectInputVersion, &device->directInput, nullptr),
                texts::kDICreate3.c_str());
    framework::DirectInputDevice* created;
    CheckResult(this, device->directInput->CreateDevice(*guid, &created, nullptr), texts::kDICreate4.c_str());
    device->device = created;
    const std::uint32_t eax = device->directInput->Release();
    device->directInput = nullptr;
    return eax;
}

S3RE_METHOD(0x005b9f70, framework::CDirectInputDevice::Release);

// Releases the DirectInput device.
std::uint32_t framework::CDirectInputDevice::Release() {
    CDirectInputDevice* const device = this;
    device->device->Release();
    device->device = nullptr;
    device->directInput = nullptr;
    return 0;
}

S3RE_METHOD(0x005b9f90, framework::CDirectInputDevice::DIAcquire);

// Takes the device (the mouse) for the game.
std::int32_t framework::CDirectInputDevice::DIAcquire() {
    return CheckResult(this, device->Acquire(), texts::kDIAcquire.c_str());
}

S3RE_METHOD(0x005b9fb0, framework::CDirectInputDevice::DIUnacquire);

// Gives the device back to Windows.
std::int32_t framework::CDirectInputDevice::DIUnacquire() {
    return CheckResult(this, device->Unacquire(), texts::kDIUnacquire.c_str());
}

S3RE_METHOD(0x005b9fd0, framework::CDirectInputDevice::DIGetDeviceData);

// Reads (or peeks at) the device's buffered input events.
std::int32_t framework::CDirectInputDevice::DIGetDeviceData(std::uint32_t size, framework::DirectInputEvent* data,
                                                            std::uint32_t* count, std::uint32_t flags) {
    return CheckResult(this, device->GetDeviceData(size, data, count, flags), texts::kDIGetDeviceData.c_str());
}

S3RE_METHOD(0x005ba010, framework::CDirectInputDevice::DISetCooperativeLevel);

// Sets how the device is shared with other programs.
std::int32_t framework::CDirectInputDevice::DISetCooperativeLevel(WindowHandle window, std::uint32_t flags) {
    return CheckResult(this, device->SetCooperativeLevel(window, flags), texts::kDISetCooperativeLevel.c_str());
}

S3RE_METHOD(0x005ba040, framework::CDirectInputDevice::DISetDataFormat);

// Sets the format of the device's data (the mouse format).
std::int32_t framework::CDirectInputDevice::DISetDataFormat(const framework::DirectInputDataFormat* format) {
    return CheckResult(this, device->SetDataFormat(format), texts::kDISetDataFormat.c_str());
}

S3RE_METHOD(0x005ba070, framework::CDirectInputDevice::DISetEventNotification);

// Gives the device the event it signals when new input arrives.
std::int32_t framework::CDirectInputDevice::DISetEventNotification(void* event) {
    return CheckResult(this, device->SetEventNotification(event), texts::kDISetEventNotification.c_str());
}

S3RE_METHOD(0x005ba0a0, framework::CDirectInputDevice::DISetProperty);

// Sets a device property (the buffer size).
std::int32_t framework::CDirectInputDevice::DISetProperty(framework::PropertyId property,
                                                          const framework::DirectInputPropertyHeader* header) {
    return CheckResult(this, device->SetProperty(property, header), texts::kDISetProperty.c_str());
}

// --- CDIMouse

S3RE_METHOD(0x005ba0d0, framework::CDIMouse::CDIMouse);

// DirectInput signals the event for new mouse input; who waits for the mouse waits for it.
framework::CDIMouse::CDIMouse() {
    event.Create(nullptr, 0, 0, nullptr);
    Set(event.GetHandle(), 0);
}

S3RE_METHOD(0x005ba1c0, framework::CDIMouse::~CDIMouse);

framework::CDIMouse::~CDIMouse() noexcept(false) = default;

S3RE_METHOD(0x005ba230, framework::CDIMouse::Initialize);

// Creates the system mouse device in the mouse data format and connects it to the event.
std::uint32_t framework::CDIMouse::Initialize() {
    CDIMouse* const mouse = this;
    Create(&g_guidSysMouse.get());
    DISetDataFormat(&g_mouseDataFormat.get());
    return static_cast<std::uint32_t>(DISetEventNotification(mouse->event.GetHandle()));
}

S3RE_METHOD(0x005ba260, framework::CDIMouse::HasBufferedData);

// Whether mouse input is waiting in DirectInput's buffer.
std::uint32_t framework::CDIMouse::HasBufferedData() {
    std::uint32_t count = kAllItems;
    DIGetDeviceData(sizeof(framework::DirectInputEvent), nullptr, &count, framework::kPeekEvents);
    return count != 0 ? 1 : 0;
}

S3RE_METHOD(0x005ba290, framework::CDIMouse::ReadBufferedData);

// Reads up to `count` buffered mouse events; returns how many were read.
std::uint32_t framework::CDIMouse::ReadBufferedData(framework::DirectInputEvent* data, std::uint32_t count,
                                                    std::uint32_t flags) {
    DIGetDeviceData(sizeof(framework::DirectInputEvent), data, &count, flags);
    return count;
}

}  // namespace s3re::game
