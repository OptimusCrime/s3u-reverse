// DirectX::CGameDrawer's constructor and shutdown, and
// CDirectDrawDevice::IsEqual (DirectX\Gamebase.cpp). Layout:
// framework::CGameDrawer (framework_layout.h).
//
// CDirectDrawDevice::IsEqual (0x005b69c0): (other) ret 4: the 16-byte
//   GUIDs at +0 are equal (repe cmpsd; EAX 1 / 0).
// CGameDrawer::CGameDrawer (0x005b6c80): (directDraw) ret 4:
//   CDirectDraw's constructor (0x5bead0) with the argument; +0xc = 0; the
//   surface list +0x10 and the palette list +0x28 (WCValSList constructors
//   0x5b7d40 / 0x5b7e00 (0, 0), then the WCPtrSList vtables 0x65cae8 /
//   0x65cad8); the device vector +0x40 and the display-mode vector +0x5c
//   (WCVectorBase constructors 0x5b7ec0 / 0x5b7f40 (10, 5), then the
//   WCValOrderedVector vtables 0x65cac4 / 0x65cab0); +0x78 = 0, byte +0x7c
//   = 0, vtable 0x65ca7c; the three containers' +4 (their Watcom exception
//   flags) = 0x7f; g_drawer = this. EAX = this. (The original's unwind
//   actions destroy the members built so far; none of the member
//   constructors can throw: Watcom's vectors take a null block.)
// CGameDrawer::Shutdown (0x005b6f00): vtable slot 8: slot 2 (Destroy); then
//   every palette: the first link taken off (WCIsvSListBase::get(0)
//   0x60b500), destroyed (the list's slot 1) and, if the link held a
//   palette, the palette deleted (slot 0 with 1), while the list is not
//   empty; clearAndDestroy (0x60b560); the device vector resized to 0
//   (WCValOrderedVector::resize 0x5b8080) and its entries = 0. EAX:
//   resize's.

#include "watcom/isv_slist.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SLink;
struct IsvSList;
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* /*edx*/, std::int32_t index);  // ../watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void* /*edx*/);   // ../watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WCValOrderedVector_CDirectDrawDevice_Resize(s3re::game::framework::DeviceVector* self, void* /*edx*/,
                                                                     std::uint32_t n);  // framework/directx_devices.cpp

namespace {

using framework::CGameDrawer;

constexpr std::uintptr_t kListGet = 0x0060b500;               // WCIsvSListBase::get(index) ret 4
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;   // WCIsvSListBase::clearAndDestroy() ret
constexpr std::uintptr_t kDeviceVectorResize = 0x005b8080;    // WCValOrderedVector<CDirectDrawDevice>::resize(n) ret 4

constexpr std::uint32_t kAllExceptions = 0x7f;   // the Watcom containers' exception flags (+4)
constexpr std::uint32_t kListSlotDestroyLink = 1;
constexpr std::uint32_t kSlotDestroy = 2;        // CGameDrawer::Disconnect (and free the modes)

// A WCPtrSList link: next, then the element.
using Link = watcom::SLink;

// CGameDrawer is abstract (slots 10 and 11 are the game's and the menus'
// drawers'); this class only lets the hooked constructor, which nothing of
// ours calls, build one.
struct BareGameDrawer : CGameDrawer {
    explicit BareGameDrawer(const framework::CDirectDraw* other) : CGameDrawer(other) {
        S3RE_ORIGINAL_VTABLE(this, kCGameDrawer);
    }
    std::uint32_t SetConfiguredDisplayMode() override { return 0; }
    std::uint32_t CreateSurfaces(std::uint32_t /*keepGraphics*/) override { return 0; }
};
static_assert(sizeof(BareGameDrawer) == sizeof(CGameDrawer));

}  // namespace

std::uint32_t __fastcall DirectX_CDirectDrawDevice_IsEqual(const framework::DirectDrawDevice* self, void* edx, const framework::DirectDrawDevice* other);
void* __fastcall DirectX_CGameDrawer_Construct(s3re::game::framework::CGameDrawer* self, void* edx, const s3re::game::framework::CDirectDraw* directDraw);
std::uint32_t __fastcall DirectX_CGameDrawer_Shutdown(framework::CGameDrawer* self, void* edx);

using IsEqualFn = decltype(&DirectX_CDirectDrawDevice_IsEqual);
using ConstructFn = decltype(&DirectX_CGameDrawer_Construct);
using ShutdownFn = decltype(&DirectX_CGameDrawer_Shutdown);

S3RE_HOOK(0x005b69c0, DirectX_CDirectDrawDevice_IsEqual, IsEqualFn, Original_DirectX_CDirectDrawDevice_IsEqual,
          DirectX_CDirectDrawDevice_IsEqual);
S3RE_HOOK(0x005b6c80, DirectX_CGameDrawer_Construct, ConstructFn, Original_DirectX_CGameDrawer_Construct,
          DirectX_CGameDrawer_Construct);
S3RE_HOOK(0x005b6f00, DirectX_CGameDrawer_Shutdown, ShutdownFn, Original_DirectX_CGameDrawer_Shutdown,
          DirectX_CGameDrawer_Shutdown);

// Purpose: whether two DirectDraw devices are the same (by their GUID).
std::uint32_t __fastcall DirectX_CDirectDrawDevice_IsEqual(const framework::DirectDrawDevice* self, void* /*edx*/, const framework::DirectDrawDevice* other) {
    return std::memcmp(self, other, sizeof(framework::Guid)) == 0 ? 1 : 0;
}

// Purpose: constructor of the framework drawer: its surface and palette
// lists, the device and display-mode lists, and registration as g_drawer.
void* __fastcall DirectX_CGameDrawer_Construct(s3re::game::framework::CGameDrawer* self, void* /*edx*/, const s3re::game::framework::CDirectDraw* directDraw) {
    ::new (self) BareGameDrawer(directDraw);
    return self;
}

framework::CGameDrawer::CGameDrawer(const CDirectDraw* other) : CDirectDraw(other), window(nullptr) {
    ::new (devices.get()) DeviceVector();
    ::new (modes.get()) ModeVector();
    primary = nullptr;
    surfacesMade = 0;
    S3RE_ORIGINAL_VTABLE(this, kCGameDrawer);
    surfaces.exceptions = kAllExceptions;
    palettes.exceptions = kAllExceptions;
    devices->exceptions = kAllExceptions;
    g_drawer = this;
}

// Purpose: shuts the framework drawer down: disconnects from DirectDraw
// and deletes its palettes and the device list.
std::uint32_t __fastcall DirectX_CGameDrawer_Shutdown(framework::CGameDrawer* self, void* /*edx*/) {
    return self->CGameDrawer::Shutdown();
}

std::uint32_t framework::CGameDrawer::Shutdown() {
    Disconnect();
    watcom::WCPtrSList<framework::CPalette>* const list = &palettes;
    while (list->last != nullptr) {
        auto* const link = list->Get(0);
        if (link == nullptr) {
            continue;
        }
        void* const palette = link->element;
        list->DestroyLink(link);
        if (palette != nullptr) {
            framework::DestructorOf(palette).DeletingDestructor(1);
        }
    }
    list->ClearAndDestroy();
    const std::uint32_t result =
        S3RE_CALL(kDeviceVectorResize, WCValOrderedVector_CDirectDrawDevice_Resize)(devices.get(), nullptr, 0);
    devices->length = 0;
    return result;
}

}  // namespace s3re::game
