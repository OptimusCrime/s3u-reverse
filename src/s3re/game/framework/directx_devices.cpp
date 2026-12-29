// The DirectDraw device and display-mode lists of DirectX::CGameDrawer
// (DirectX\Gamebase.cpp): DirectX::CDirectDrawDevice's members, the two
// WCValOrderedVector resizes and the enumeration callbacks that fill the
// lists. Layouts: framework::CGameDrawer / ValOrderedVector
// (framework_layout.h); the device record below.
//
// CDirectDrawDevice::CDirectDrawDevice (0x005b6740): GUID_NULL (0x65c0b8)
//   at +0, empty strings at +0x10 and +0x20. EAX = this.
// CDirectDrawDevice::Assign (0x005b69e0, operator=): (const& x) ret 4: the
//   GUID copied, then description and name assigned (assign(x, 0, npos)
//   inlined twice). EAX = this.
// ~CDirectDrawDevice (0x005b7670): the name (+0x20), then the description
//   (+0x10) destroyed (split, erase, free; inlined). EAX: the last free's
//   (callers ignore it: only the deleting destructor 0x5b8540 calls it).
// CDirectDrawDevice::CDirectDrawDevice_copy (0x005b8560): (const& x) ret 4:
//   the GUID, then both strings copy-constructed. EAX = this.
// WCValOrderedVector<CDirectDrawDevice>::resize (0x005b8080): (n) ret 4:
//   keep = min(+0x10, n) (signed); n == 0: no new block; else operator
//   new(n * 0x30) (null: the empty exception hook 0x59f200, EAX 0); the
//   first `keep` elements copy-constructed into it;
// then all +0x10 old elements destroyed (both strings: the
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

#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/directx_drawer.h"
#include "system/compiler.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here.
void NoOp();  // ai/ai_constant_slots.cpp

namespace {

using framework::DirectDrawDevice;
using framework::CGameDrawer;
using framework::DeviceVector;
using framework::ModeVector;
using msvc6::String;

constexpr std::uint32_t kEnumOk = 1;        // DDENUMRET_OK

}  // namespace

std::uint32_t DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description,
                                                      const char* name, void* drawer);
std::uint32_t DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer);

S3RE_FUNCTION(0x005b7430, DirectX_CGameDrawer_EnumDevicesCallback);

// Purpose: DirectDrawEnumerate's callback: adds one DirectDraw driver (GUID,
// description, name) to the drawer's device list.
std::uint32_t DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description,
                                                      const char* name, void* drawer) {
    static_cast<CGameDrawer*>(drawer)->devices.Append(DirectDrawDevice(guid, description, name));
    return kEnumOk;
}

S3RE_FUNCTION(0x005b7810, DirectX_CGameDrawer_EnumModesCallback);

// Purpose: EnumDisplayModes' callback: adds one display mode (a surface
// description) to the drawer's mode list.
std::uint32_t DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer) {
    ddraw::SurfaceDesc mode;
    DirectX_CDisplayMode_Construct(&mode, desc);
    static_cast<CGameDrawer*>(drawer)->modes.Append(mode);
    return kEnumOk;
}

}  // namespace s3re::game
