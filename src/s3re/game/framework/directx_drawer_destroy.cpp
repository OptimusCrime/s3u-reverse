// DirectX::CGameDrawer::~CGameDrawer (0x005b6d70, DirectX\Gamebase.cpp;
// layout framework::CGameDrawer in framework_layout.h). thiscall (); called
// by the scalar deleting destructor 0x5b6d50 (EAX not used there).
//
//   vtable = 0x65ca7c; if the DirectDraw interface (+0x04) is set,
//   CGameDrawer::Shutdown 0x5b6f00 (directly, not through the vtable);
//   g_drawer = 0. Then the members, inlined in reverse order:
//   - the display modes (+0x5c): vtable WCBareVectorBase<CDisplayMode>; if
//     it has a block (+0x08): the containers' empty check (0x59f200, a bare
//     ret; ours leaves the call out) and operator delete of the block;
//     vtable WCExcept.
//   - the devices (+0x40): the same with WCBareVectorBase<CDirectDrawDevice>,
//     and before the delete every entry 0 .. +0x10 - 1 (0x30 bytes each)
//     destroyed by its scalar deleting destructor 0x5b8540 with 0.
//   - the palette list (+0x28): vtable WCValListBase<CPalette*>; with links
//     (+0x08) clearAndDestroy 0x60b560; vtable WCIsvSListBase<CPalette*>,
//     WCIsvListBase's destructor 0x60b5a0.
//   - the surface list (+0x10): vtable WCValListBase<CSurface*>; with links
//     clearAndDestroy; WCIsvSListBase<CSurface*>'s destructor 0x5b7fe0.
//   - CDirectDraw's destructor 0x5beb30. EAX = its.
//   If Shutdown throws, the original's unwind actions destroy the members
//   with their own destructors (0x5b7c10, 0x5b7ac0, 0x5b7a30, 0x5b79c0) and
//   the CDirectDraw base; in ours the compiler does that for the lists and
//   the base, a __finally for the two vectors. The member steps themselves have unwind
//   actions in the original too (for throws from the element destructors);
//   ours has none for them (those destructors don't throw).

#include "watcom/isv_slist.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvSList;
std::uint32_t __fastcall VectorDestructor_5b7c10(VectorBase* self, void*);         // ../watcom/vectors_framework.cpp
std::uint32_t __fastcall ElementVectorDestructor_5b7ac0(VectorBase* self, void*);  // ../watcom/vectors_framework.cpp
std::uint32_t __fastcall SListDestructor_5b7a30(IsvSList* self, void*);         // ../watcom/slist_destructors.cpp
std::uint32_t __fastcall SListDestructor_5b79c0(IsvSList* self, void*);         // ../watcom/slist_destructors.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
s3re::game::framework::DirectDrawDevice* __fastcall ScalarDeletingDestructor_5b8540(s3re::game::framework::DirectDrawDevice* self, void*,
                                                          std::uint32_t flags);  // ../msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void* /*edx*/);  // framework/framework_small.cpp
std::uint32_t __fastcall DirectX_CGameDrawer_Shutdown(framework::CGameDrawer* self, void* edx);  // directx_drawer_lifetime.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

using framework::CGameDrawer;

constexpr std::uintptr_t kShutdown = 0x005b6f00;              // DirectX::CGameDrawer::Shutdown()
constexpr std::uintptr_t kDeviceDeletingDestroy = 0x005b8540; // CDirectDrawDevice scalar deleting destructor(flags)
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;   // WCIsvSListBase::clearAndDestroy()
constexpr std::uintptr_t kIsvListDestroy = 0x0060b5a0;        // WCIsvListBase::~WCIsvListBase()

// The vectors' own destructors (the original's unwind actions).
constexpr std::uintptr_t kModeVectorDestroy = 0x005b7c10;
constexpr std::uintptr_t kDeviceVectorDestroy = 0x005b7ac0;

constexpr std::size_t kDeviceBytes = 0x30;

void ShutdownIfConnected(CGameDrawer* drawer) {
    S3RE_TRY {
        if (drawer->directDraw != nullptr) {
            S3RE_CALL(kShutdown, DirectX_CGameDrawer_Shutdown)(drawer, nullptr);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // the original's unwind actions of the vectors
            S3RE_CALL(kModeVectorDestroy, watcom::VectorDestructor_5b7c10)(
                drawer->modes->Plain(), nullptr);
            S3RE_CALL(kDeviceVectorDestroy, watcom::ElementVectorDestructor_5b7ac0)(
                drawer->devices->Plain(), nullptr);
        }
    } S3RE_END;
}

}  // namespace

void __fastcall DirectX_CGameDrawer_Destroy(framework::CGameDrawer* self, void* edx);
using DestroyFn = decltype(&DirectX_CGameDrawer_Destroy);

S3RE_HOOK(0x005b6d70, DirectX_CGameDrawer_Destroy, decltype(&DirectX_CGameDrawer_Destroy), Original_DirectX_CGameDrawer_Destroy,
          DirectX_CGameDrawer_Destroy);

// Purpose: destructor of the framework drawer: shuts DirectDraw down if it
// is still connected, unregisters the drawer and frees its surface and
// palette lists and its device and display-mode lists.
void __fastcall DirectX_CGameDrawer_Destroy(framework::CGameDrawer* self, void* /*edx*/) {
    self->CGameDrawer::~CGameDrawer();
}

framework::CGameDrawer::~CGameDrawer() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCGameDrawer);
    ShutdownIfConnected(this);
    g_drawer = nullptr;
    watcom::DestroyInPlace(modes.get());
    watcom::DestroyInPlace(devices.get());
}

}  // namespace s3re::game
