#pragma once

// The DirectInput interfaces the game uses for the mouse (dinput.h of the
// DirectX SDK), in the version S3.EXE uses: DirectX 3
// (CDirectInputDevice::Create 0x5b9ec0 calls DirectInputCreateA with 0x300 at
// 0x5b9f19). The version decides the structs' sizes: an event has 20 bytes
// in DirectX 8 instead of the 16 that CDIMouse::HasBufferedData /
// ReadBufferedData pass (push 10h, 0x5ba26a). The methods are in the order
// of the interfaces' vtables; the return values are HRESULTs. Methods the
// game doesn't call have no parameters here.

#include "game/framework/direct_play.h"
#include "game/framework/guid.h"
#include "game/framework/win32_api_idioms.h"
#include "system/handles.h"

#include <cstdint>

namespace s3re::game::framework {

constexpr std::uint32_t kDirectInputVersion = 0x0300;

// DIDEVICEOBJECTDATA: something moved or was pressed.
struct DirectInputEvent {
    std::uint32_t offset;  // which axis or button (its place in the data format)
    std::uint32_t value;
    std::uint32_t time;
    std::uint32_t sequence;
};
static_assert(sizeof(DirectInputEvent) == 16, "CDIMouse passes 16 (0x5ba26a)");

// DIPROPHEADER: what every property starts with.
struct DirectInputPropertyHeader {
    std::uint32_t bytes;
    std::uint32_t header_bytes;
    std::uint32_t object;
    std::uint32_t object_kind;
};
static_assert(sizeof(DirectInputPropertyHeader) == 0x10, "the header size in CreateMouse's property (0x404f18)");

// DIPROPDWORD: a property that is a number.
struct DirectInputNumber {
    DirectInputPropertyHeader header;
    std::uint32_t value;
};
static_assert(sizeof(DirectInputNumber) == 0x14, "CreateMouse's property (0x404f18)");

// DIOBJECTDATAFORMAT and DIDATAFORMAT: which axes and buttons the device
// reports, and where.
struct DirectInputObjectFormat {
    const Guid* id;
    std::uint32_t offset;
    std::uint32_t type;
    std::uint32_t flags;
};
struct DirectInputDataFormat {
    std::uint32_t bytes;
    std::uint32_t object_bytes;
    std::uint32_t flags;
    std::uint32_t data_bytes;
    std::uint32_t object_count;
    DirectInputObjectFormat* objects;
};
static_assert(sizeof(void*) != 4 || sizeof(DirectInputDataFormat) == 0x18, "c_dfDIMouse's dwSize (0x62ef60)");

constexpr std::uint32_t kPropertyOfWholeDevice = 0;  // DIPH_DEVICE
constexpr std::uint32_t kShareDevice = 2;            // DISCL_NONEXCLUSIVE
constexpr std::uint32_t kOnlyInForeground = 4;       // DISCL_FOREGROUND
constexpr std::uint32_t kPeekEvents = 1;             // DIGDD_PEEK

// Which property: a GUID, by its address (REFGUID).
using PropertyId = const Guid&;

// DIPROP_BUFFERSIZE: the properties' "GUIDs" are small numbers in place of an address.
__forceinline PropertyId BufferSizeProperty() { return *NumberInPlaceOf<const Guid>(1); }

// IDirectInputDeviceA.
struct DirectInputDevice : IUnknownVirtuals {
    virtual std::int32_t __stdcall GetCapabilities() = 0;                                                       // +0x0c
    virtual std::int32_t __stdcall EnumObjects() = 0;                                                           // +0x10
    virtual std::int32_t __stdcall GetProperty() = 0;                                                           // +0x14
    virtual std::int32_t __stdcall SetProperty(PropertyId property, const DirectInputPropertyHeader* value) = 0;  // +0x18
    virtual std::int32_t __stdcall Acquire() = 0;                                                               // +0x1c
    virtual std::int32_t __stdcall Unacquire() = 0;                                                             // +0x20
    virtual std::int32_t __stdcall GetDeviceState() = 0;                                                        // +0x24
    virtual std::int32_t __stdcall GetDeviceData(std::uint32_t eventBytes, DirectInputEvent* events, std::uint32_t* count,
                                                 std::uint32_t flags) = 0;                                      // +0x28
    virtual std::int32_t __stdcall SetDataFormat(const DirectInputDataFormat* format) = 0;                      // +0x2c
    virtual std::int32_t __stdcall SetEventNotification(void* event) = 0;                                       // +0x30
    virtual std::int32_t __stdcall SetCooperativeLevel(SystemWindow* window, std::uint32_t flags) = 0;          // +0x34
};

// IDirectInputA.
struct DirectInput : IUnknownVirtuals {
    virtual std::int32_t __stdcall CreateDevice(const Guid& device, DirectInputDevice** result, void* outer) = 0;  // +0x0c
};

// DirectInputCreateA, found in dinput.dll at run time.
using DirectInputCreateFn = std::int32_t(__stdcall*)(void* program, std::uint32_t version, DirectInput** result, void* outer);

}  // namespace s3re::game::framework
