// The DirectDraw device and display-mode lists of DirectX::CGameDrawer
// (DirectX\Gamebase.cpp): DirectX::CDirectDrawDevice's members, the two
// WCValOrderedVector resizes and the enumeration callbacks that fill the
// lists. Layouts: framework::CGameDrawer / ValOrderedVector
// (framework_layout.h); the device record below.
//
// CDirectDrawDevice::CDirectDrawDevice (0x005b6740): GUID_NULL (0x65c0b8)
//   at +0, empty strings at +0x10 and +0x20 (allocator bytes: the high byte
//   of `this`, which the prologue's push ecx put in the byte the compiler
//   reads). EAX = this.
// CDirectDrawDevice::Assign (0x005b69e0, operator=): (const& x) ret 4: the
//   GUID copied, then description and name assigned (assign(x, 0, npos)
//   inlined twice). EAX = this.
// ~CDirectDrawDevice (0x005b7670): the name (+0x20), then the description
//   (+0x10) destroyed (split, erase, free; inlined). EAX: the last free's
//   (callers ignore it: only the deleting destructor 0x5b8540 calls it).
// CDirectDrawDevice::CDirectDrawDevice_copy (0x005b8560): (const& x) ret 4:
//   the GUID, then both strings copy-constructed (allocator bytes: the low
//   byte of &x, read from the argument's stack slot). EAX = this.
// WCValOrderedVector<CDirectDrawDevice>::resize (0x005b8080): (n) ret 4:
//   keep = min(+0x10, n) (signed); n == 0: no new block; else operator
//   new(n * 0x30) (null: the empty exception hook 0x59f200, EAX 0); the
//   first `keep` elements copy-constructed into it (allocator bytes: the low
//   byte of n); then all +0x10 old elements destroyed (both strings: the
//   out-of-line erase, then the free inlined), the old block deleted; +0x10
//   = keep, +8 = the new block, +0xc = n. EAX = 1.
// WCValOrderedVector<CDisplayMode>::resize (0x005b8330): the same for the
//   0x6c-byte DDSURFACEDESC records, copied as dwords (nothing destroyed).
// CGameDrawer::EnumDevicesCallback (0x005b7430): LPDDENUMCALLBACK (guid,
//   description, name, drawer) stdcall: a local CDirectDrawDevice (0x5b6790)
//   appended to the drawer's device vector (+0x40) by Watcom's insert(entries)
//   inlined: a negative index becomes 0; a full vector grows by its growth
//   step (none: the element is dropped) and the count is clamped to the new
//   capacity; at the end the element is copy-constructed, otherwise the last
//   one is copied one place up, the others shifted with Assign and the new
//   one assigned at the index (only reachable with a negative count); +0x14
//   and +0x10 incremented. The local destroyed (name, then description;
//   split, erase, free). EAX = 1 (DDENUMRET_OK).
// CGameDrawer::EnumModesCallback (0x005b7810, a start Ghidra missed; the
//   LPDDENUMMODESCALLBACK CreateOnDevice 0x5b6f60 passes): (desc, drawer)
//   stdcall: a local CDisplayMode(desc) (0x5b6c30) appended to the mode
//   vector (+0x5c) the same way (records copied as dwords). EAX = 1.
//
// The element's allocator bytes in EnumDevicesCallback's copy are the low
// byte of the local's address (the copy constructor reads its argument's
// stack slot): the original's local is at its entry ESP - 0x3c, so ours
// writes that byte (docs/reimplementation_notes.md, case (a)).

#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/directx_drawer.h"

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void NoOp();  // ai/ai_constant_slots.cpp
void* __fastcall CDirectDrawDevice_Construct(s3re::game::framework::DirectDrawDevice* self, void* /*edx*/, const void* guid, const char* description,
                                             const char* name);  // framework/string_members.cpp

namespace {

using framework::DirectDrawDevice;
using framework::CGameDrawer;
using framework::ValOrderedVector;
using msvc6::String;

constexpr std::uint32_t kModeBytes = 0x6c;  // DirectX::CDisplayMode (a DDSURFACEDESC)
constexpr std::uint32_t kEnumOk = 1;        // DDENUMRET_OK
// EnumDevicesCallback's local device sits at its entry ESP - 0x3c.
constexpr std::uintptr_t kLocalDeviceBelowEntry = 0x3c;

constexpr std::uintptr_t kExceptionHook = 0x0059f200;    // NoOp: Watcom's (empty) exception hook
constexpr std::uintptr_t kDeviceGuidConstruct = 0x005b6790;  // CDirectDrawDevice(guid, description, name)
constexpr std::uintptr_t kDeviceCopy = 0x005b8560;
constexpr std::uintptr_t kDeviceAssign = 0x005b69e0;
S3RE_CODE_CONSTANT std::uintptr_t kDeviceResize = S3RE_CODE(0x005b8080, WCValOrderedVector_CDirectDrawDevice_Resize);
constexpr std::uintptr_t kModeConstruct = 0x005b6c30;    // CDisplayMode(desc) ret 4
S3RE_CODE_CONSTANT std::uintptr_t kModeResize = S3RE_CODE(0x005b8330, WCValOrderedVector_CDisplayMode_Resize);

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using CopyFn = void*(__fastcall*)(void* self, void* edx, const void* x);
using ResizeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t n);
using GuidConstructFn = void*(__fastcall*)(void* self, void* edx, const void* guid, const char* description,
                                           const char* name);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

DirectDrawDevice* AsDevice(void* p) { return static_cast<DirectDrawDevice*>(p); }

void CallExceptionHook(ValOrderedVector* vector) { S3RE_CALL_AS(kExceptionHook, NoOp, ThisFn)(vector, nullptr); }

void EmptyString(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::detail::Clear(s);
}

// The inlined destruction of a string member: split, erase(0, npos), free.
void EraseAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The element at `index` of a vector of `size`-byte records.
std::uint8_t* Element(const ValOrderedVector* vector, std::int32_t index, std::uint32_t size) {
    return static_cast<std::uint8_t*>(vector->data) + static_cast<std::uint32_t>(index) * size;
}

// Watcom's WCValOrderedVector::insert at the end (index = the count), as the
// callbacks inline it: `construct(dst, src)` copy-constructs a record,
// `assign(dst, src)` assigns one. Returns false when the vector was full and
// could not grow (the element is dropped).
template <typename Construct, typename Assign>
void Append(ValOrderedVector* vector, std::uintptr_t resize, std::uint32_t size, const void* element,
            Construct construct, Assign assign) {
    std::int32_t index = static_cast<std::int32_t>(vector->entries);
    if (index < 0) {
        CallExceptionHook(vector);
        index = 0;
    }
    if (vector->entries == vector->capacity) {
        CallExceptionHook(vector);
        if (vector->grow == 0) {
            return;
        }
        const std::uint32_t capacity = vector->capacity + vector->grow;
        if (CallAt<ResizeFn>(resize)(vector, nullptr, capacity) == 0) {
            return;
        }
        if (vector->entries > capacity) {
            vector->entries = capacity;
        }
    }
    const std::int32_t entries = static_cast<std::int32_t>(vector->entries);
    if (index == entries) {
        std::uint8_t* const dst = Element(vector, index, size);
        if (dst != nullptr) {
            construct(dst, element);
        }
    } else {
        std::uint8_t* const last = Element(vector, entries, size);
        if (last != nullptr) {
            construct(last, last - size);
        }
        for (std::int32_t j = entries - 2; j >= index; --j) {
            assign(Element(vector, j + 1, size), Element(vector, j, size));
        }
        assign(Element(vector, index, size), element);
    }
    ++vector->entries;
    ++vector->unk10;
}

}  // namespace

using DeviceThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DeviceCopyFn = void*(__fastcall*)(void* self, void* edx, const void* x);
using VectorResizeFn = std::uint32_t(__fastcall*)(s3re::game::framework::ValOrderedVector* self, void* edx, std::uint32_t n);
using EnumDevicesFn = std::uint32_t(__stdcall*)(const void* guid, const char* description, const char* name,
                                                void* drawer);
using EnumModesFn = std::uint32_t(__stdcall*)(const void* desc, void* drawer);

std::uint32_t __fastcall DirectX_CDirectDrawDevice_DefaultConstruct(s3re::game::framework::DirectDrawDevice* self, void* edx);
void* __fastcall DirectX_CDirectDrawDevice_Assign(s3re::game::framework::DirectDrawDevice* self, void* edx, const s3re::game::framework::DirectDrawDevice* x);
std::uint32_t __fastcall DirectX_CDirectDrawDevice_Destroy(s3re::game::framework::DirectDrawDevice* self, void* edx);
void* __fastcall DirectX_CDirectDrawDevice_CopyConstruct(s3re::game::framework::DirectDrawDevice* self, void* edx, const s3re::game::framework::DirectDrawDevice* x);
std::uint32_t __fastcall WCValOrderedVector_CDirectDrawDevice_Resize(s3re::game::framework::ValOrderedVector* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall WCValOrderedVector_CDisplayMode_Resize(s3re::game::framework::ValOrderedVector* self, void* edx, std::uint32_t n);
std::uint32_t __stdcall DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description,
                                                                const char* name, void* drawer);
std::uint32_t __stdcall DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer);

S3RE_HOOK(0x005b6740, DirectX_CDirectDrawDevice_DefaultConstruct, decltype(&DirectX_CDirectDrawDevice_DefaultConstruct),
          Original_DirectX_CDirectDrawDevice_DefaultConstruct, DirectX_CDirectDrawDevice_DefaultConstruct);

// Purpose: default constructor of a DirectDraw device record (the vector's
// empty elements): GUID_NULL and two empty strings.
std::uint32_t __fastcall DirectX_CDirectDrawDevice_DefaultConstruct(s3re::game::framework::DirectDrawDevice* self, void* /*edx*/) {
    DirectDrawDevice* const device = self;
    std::memcpy(device->guid, &g_guidNull.get(), sizeof(device->guid));
    // The allocator bytes are read from the byte the prologue's push ecx
    // filled with the high byte of `this`.
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self) >> 24);
    EmptyString(&device->description, allocator);
    EmptyString(&device->name, allocator);
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

S3RE_HOOK(0x005b69e0, DirectX_CDirectDrawDevice_Assign, decltype(&DirectX_CDirectDrawDevice_Assign), Original_DirectX_CDirectDrawDevice_Assign,
          DirectX_CDirectDrawDevice_Assign);

// Purpose: assignment of a device record (used when the list shifts its
// elements).
void* __fastcall DirectX_CDirectDrawDevice_Assign(s3re::game::framework::DirectDrawDevice* self, void* /*edx*/, const s3re::game::framework::DirectDrawDevice* x) {
    DirectDrawDevice* const device = self;
    const auto* const other = x;
    std::memcpy(device->guid, other->guid, sizeof(device->guid));
    msvc6::String_AssignSubstr(&device->description, nullptr, &other->description, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&device->name, nullptr, &other->name, 0, msvc6::detail::Npos());
    return self;
}

S3RE_HOOK(0x005b7670, DirectX_CDirectDrawDevice_Destroy, decltype(&DirectX_CDirectDrawDevice_Destroy), Original_DirectX_CDirectDrawDevice_Destroy,
          DirectX_CDirectDrawDevice_Destroy);

// Purpose: destructor of a device record (frees its two names).
std::uint32_t __fastcall DirectX_CDirectDrawDevice_Destroy(s3re::game::framework::DirectDrawDevice* self, void* /*edx*/) {
    DirectDrawDevice* const device = self;
    msvc6::detail::Erase(&device->name, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&device->name);
    msvc6::detail::Erase(&device->description, 0, msvc6::detail::Npos());
    return msvc6::detail::TidyFreeReturningEax(&device->description);
}

S3RE_HOOK(0x005b8560, DirectX_CDirectDrawDevice_CopyConstruct, decltype(&DirectX_CDirectDrawDevice_CopyConstruct),
          Original_DirectX_CDirectDrawDevice_CopyConstruct, DirectX_CDirectDrawDevice_CopyConstruct);

// Purpose: copy constructor of a device record (places an element in the
// device list).
void* __fastcall DirectX_CDirectDrawDevice_CopyConstruct(s3re::game::framework::DirectDrawDevice* self, void* /*edx*/, const s3re::game::framework::DirectDrawDevice* x) {
    DirectDrawDevice* const device = self;
    const auto* const other = x;
    std::memcpy(device->guid, other->guid, sizeof(device->guid));
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(x));
    EmptyString(&device->description, allocator);
    msvc6::String_AssignSubstr(&device->description, nullptr, &other->description, 0, 0xFFFFFFFFu);
    EmptyString(&device->name, allocator);
    msvc6::String_AssignSubstr(&device->name, nullptr, &other->name, 0, 0xFFFFFFFFu);
    return self;
}

S3RE_HOOK(0x005b8080, WCValOrderedVector_CDirectDrawDevice_Resize, VectorResizeFn,
          Original_WCValOrderedVector_CDirectDrawDevice_Resize, WCValOrderedVector_CDirectDrawDevice_Resize);

// Purpose: reallocates the device list's block to n elements (keeping the
// first ones).
std::uint32_t __fastcall WCValOrderedVector_CDirectDrawDevice_Resize(ValOrderedVector* vector, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = vector->unk10 < static_cast<std::int32_t>(n) ? vector->unk10
                                                                           : static_cast<std::int32_t>(n);
    DirectDrawDevice* block = nullptr;
    if (n != 0) {
        block = static_cast<DirectDrawDevice*>(msvc6::GameOperatorNew(n * sizeof(DirectDrawDevice)));
        if (block == nullptr) {
            CallExceptionHook(vector);
            return 0;
        }
        const auto allocator = static_cast<std::uint8_t>(n);  // read from n's stack slot
        const auto* const old = static_cast<const DirectDrawDevice*>(vector->data);
        for (std::int32_t i = 0; i < keep; ++i) {
            DirectDrawDevice* const dst = &block[i];
            std::memcpy(dst->guid, old[i].guid, sizeof(dst->guid));
            EmptyString(&dst->description, allocator);
            msvc6::String_AssignSubstr(&dst->description, nullptr, &old[i].description, 0, 0xFFFFFFFFu);
            EmptyString(&dst->name, allocator);
            msvc6::String_AssignSubstr(&dst->name, nullptr, &old[i].name, 0, 0xFFFFFFFFu);
        }
    }
    auto* const old = static_cast<DirectDrawDevice*>(vector->data);
    for (std::int32_t i = 0; i < vector->unk10; ++i) {
        msvc6::String_Erase(&old[i].name, nullptr, 0, msvc6::detail::Npos());
        msvc6::detail::TidyFreeReturningEax(&old[i].name);
        msvc6::String_Erase(&old[i].description, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&old[i].description, nullptr, 1);
    }
    msvc6::GameOperatorDelete(vector->data);
    vector->unk10 = keep;
    vector->data = block;
    vector->capacity = n;
    return 1;
}

S3RE_HOOK(0x005b8330, WCValOrderedVector_CDisplayMode_Resize, VectorResizeFn,
          Original_WCValOrderedVector_CDisplayMode_Resize, WCValOrderedVector_CDisplayMode_Resize);

// Purpose: reallocates the display-mode list's block to n records (keeping
// the first ones).
std::uint32_t __fastcall WCValOrderedVector_CDisplayMode_Resize(ValOrderedVector* vector, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = vector->unk10 < static_cast<std::int32_t>(n) ? vector->unk10
                                                                           : static_cast<std::int32_t>(n);
    std::uint8_t* block = nullptr;
    if (n != 0) {
        block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(n * kModeBytes));
        if (block == nullptr) {
            CallExceptionHook(vector);
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            std::memcpy(block + i * kModeBytes, Element(vector, i, kModeBytes), kModeBytes);
        }
    }
    msvc6::GameOperatorDelete(vector->data);
    vector->capacity = n;
    vector->data = block;
    vector->unk10 = keep;
    return 1;
}

S3RE_HOOK(0x005b7430, DirectX_CGameDrawer_EnumDevicesCallback, EnumDevicesFn,
          Original_DirectX_CGameDrawer_EnumDevicesCallback, DirectX_CGameDrawer_EnumDevicesCallback);

// Purpose: DirectDrawEnumerate's callback: adds one DirectDraw driver (GUID,
// description, name) to the drawer's device list.
std::uint32_t __stdcall DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description,
                                                                const char* name, void* drawer) {
    // The original copies from its local at entry ESP - 0x3c, and the copy
    // constructor takes the allocator bytes from that address.
    const auto entry = reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress());
    const auto allocator = static_cast<std::uint8_t>((entry - kLocalDeviceBelowEntry) & 0xFF);
    DirectDrawDevice device;
    S3RE_CALL_AS(kDeviceGuidConstruct, CDirectDrawDevice_Construct, GuidConstructFn)(&device, nullptr, guid,
                                                                                     description, name);
    Append(
        &static_cast<CGameDrawer*>(drawer)->devices, kDeviceResize, sizeof(DirectDrawDevice), &device,
        [allocator, &device](void* dst, const void* src) {
            S3RE_CALL_AS(kDeviceCopy, DirectX_CDirectDrawDevice_CopyConstruct, CopyFn)(dst, nullptr, src);
            if (src == &device) {
                AsDevice(dst)->description.allocator = allocator;
                AsDevice(dst)->name.allocator = allocator;
            }
        },
        [](void* dst, const void* src) {
            S3RE_CALL_AS(kDeviceAssign, DirectX_CDirectDrawDevice_Assign, CopyFn)(dst, nullptr, src);
        });
    EraseAndFree(&device.name);
    EraseAndFree(&device.description);
    return kEnumOk;
}

S3RE_HOOK(0x005b7810, DirectX_CGameDrawer_EnumModesCallback, EnumModesFn,
          Original_DirectX_CGameDrawer_EnumModesCallback, DirectX_CGameDrawer_EnumModesCallback);

// Purpose: EnumDisplayModes' callback: adds one display mode (a surface
// description) to the drawer's mode list.
std::uint32_t __stdcall DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer) {
    std::uint8_t mode[kModeBytes];
    S3RE_CALL_AS(kModeConstruct, DirectX_CDisplayMode_Construct, CopyFn)(mode, nullptr, desc);
    const auto copy = [](void* dst, const void* src) { std::memcpy(dst, src, kModeBytes); };
    Append(&static_cast<CGameDrawer*>(drawer)->modes, kModeResize, kModeBytes, mode, copy, copy);
    return kEnumOk;
}

}  // namespace s3re::game
