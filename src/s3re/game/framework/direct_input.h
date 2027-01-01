#pragma once

// The DirectInput interfaces the game uses for the mouse (dinput.h of the DirectX SDK), version 3: an event has 16
// bytes, not 20 as since DirectX 8. Our own system layer answers them (host/, src/portable/). The methods are in the
// order of the original's interfaces; the return values are HRESULTs. Methods the game doesn't call have no parameters
// here.

#include "game/class_types.h"
#include "game/framework/component.h"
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
static_assert(sizeof(DirectInputEvent) == 16);

// DIPROPHEADER: what every property starts with.
struct DirectInputPropertyHeader {
    std::uint32_t bytes;
    std::uint32_t header_bytes;
    std::uint32_t object;
    std::uint32_t object_kind;
};
static_assert(sizeof(DirectInputPropertyHeader) == 0x10);

// DIPROPDWORD: a property that is a number.
struct DirectInputNumber {
    DirectInputPropertyHeader header;
    std::uint32_t value;
};
static_assert(sizeof(DirectInputNumber) == 0x14);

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
    virtual std::int32_t GetCapabilities() = 0;
    virtual std::int32_t EnumObjects() = 0;
    virtual std::int32_t GetProperty() = 0;
    virtual std::int32_t SetProperty(PropertyId property, const DirectInputPropertyHeader* value) = 0;
    virtual std::int32_t Acquire() = 0;
    virtual std::int32_t Unacquire() = 0;
    virtual std::int32_t GetDeviceState() = 0;
    virtual std::int32_t GetDeviceData(std::uint32_t eventBytes, DirectInputEvent* events, std::uint32_t* count,
                                       std::uint32_t flags) = 0;
    virtual std::int32_t SetDataFormat(const DirectInputDataFormat* format) = 0;
    virtual std::int32_t SetEventNotification(void* event) = 0;
    virtual std::int32_t SetCooperativeLevel(SystemWindow* window, std::uint32_t flags) = 0;
};

// IDirectInputA.
struct DirectInput : IUnknownVirtuals {
    virtual std::int32_t CreateDevice(const Guid& device, DirectInputDevice** result, void* outer) = 0;
};

// DirectInputCreateA, found in dinput.dll at run time.
using DirectInputCreateFn = std::int32_t (*)(void* program, std::uint32_t version, DirectInput** result, void* outer);

}  // namespace s3re::game::framework
