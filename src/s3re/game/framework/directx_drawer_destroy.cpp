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
#include "watcom/slist_test_stubs.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "msvc6/virtual_class.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvSList;
std::uint32_t __fastcall VectorDestructor_5b7c10(VectorBase* self, void*);         // ../watcom/bare_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5b7ac0(VectorBase* self, void*);  // ../watcom/element_vectors.cpp
std::uint32_t __fastcall SListDestructor_5b7a30(IsvSList* self, void*);         // ../watcom/slist_destructors.cpp
std::uint32_t __fastcall SListDestructor_5b79c0(IsvSList* self, void*);         // ../watcom/slist_destructors.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
s3re::game::framework::DirectDrawDevice* __fastcall ScalarDeletingDestructor_5b8540(s3re::game::framework::DirectDrawDevice* self, void*,
                                                          std::uint32_t flags);  // ../msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void* /*edx*/);  // framework/framework_small.cpp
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

void DestroyModes(framework::ModeVector& modes) {
    modes.vtable = vtables::kWCBareVectorBase_CDisplayMode;
    if (modes.data != 0) {
        msvc6::GameOperatorDelete(modes.Elements());
    }
    modes.vtable = vtables::kWCExcept;
}

void DestroyDevices(framework::DeviceVector& devices) {
    devices.vtable = vtables::kWCBareVectorBase_CDirectDrawDevice;
    if (devices.data != 0) {
        for (std::int32_t i = 0; i < devices.filled; ++i) {
            S3RE_CALL(kDeviceDeletingDestroy, msvc6::ScalarDeletingDestructor_5b8540)(&devices[i], nullptr, 0);
        }
        msvc6::GameOperatorDelete(devices.Elements());
    }
    devices.vtable = vtables::kWCExcept;
}

void ShutdownIfConnected(CGameDrawer* drawer) {
    __try {
        if (drawer->directDraw != nullptr) {
            S3RE_CALL(kShutdown, DirectX_CGameDrawer_Shutdown)(drawer, nullptr);
        }
    } __finally {
        if (AbnormalTermination()) {  // the original's unwind actions of the vectors
            S3RE_CALL(kModeVectorDestroy, watcom::VectorDestructor_5b7c10)(
                reinterpret_cast<s3re::watcom::VectorBase*>(&drawer->modes), nullptr);
            S3RE_CALL(kDeviceVectorDestroy, watcom::ElementVectorDestructor_5b7ac0)(
                reinterpret_cast<s3re::watcom::VectorBase*>(&drawer->devices), nullptr);
        }
    }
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
    DestroyModes(modes);
    DestroyDevices(devices);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a drawer with random contents (interface set or not, blocks or
// none, 0..4 devices, links or none); the lists' and CDirectDraw's
// destructors run (its Release counted), their callees, the vectors'
// destructors of the unwinding and Shutdown are
// recording stubs (EAX from the script), the vector blocks from the game's operator new (freed by
// both). Shutdown throws (a CDirectDrawException from ThrowIfDDFailed) in
// some cases: the members and the base must be destroyed all the same. Compared: the stub calls,
// the drawer's bytes (block pointers by presence), g_drawer and EAX.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kThrowIfDDFailed = 0x00405d10;

std::uint32_t g_directDrawReleases = 0;

std::uint32_t __stdcall CountedRelease(void*) {
    ++g_directDrawReleases;
    return 0;
}

struct DestroyOutcome {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::uint8_t bytes[sizeof(CGameDrawer)] = {};
    std::uint32_t drawerGlobal = 0;
    std::uint32_t releases = 0;
};

bool RunDestroyGuarded(DestroyFn fn, framework::CGameDrawer* drawer, std::uint32_t* eax) {
    __try {
        fn(test::AnyPointer(drawer), nullptr);
        *eax = 0;  // (a destructor returns nothing)
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

DestroyOutcome RunDestroy(DestroyFn fn, const std::uint8_t* start, std::uint64_t seed, bool modesBlock,
                          bool devicesBlock, bool shutdownThrows) {
    DestroyOutcome out;
    msvc6::ObjectBytes<CGameDrawer> drawer;
    std::memcpy(drawer.get(), start, sizeof(drawer));
    drawer->modes.SetElements(modesBlock ? static_cast<ddraw::SurfaceDesc*>(msvc6::GameOperatorNew(0x40)) : nullptr);
    drawer->devices.SetElements(
                devicesBlock ? static_cast<framework::DirectDrawDevice*>(msvc6::GameOperatorNew(kDeviceBytes * 4)) : nullptr);
    static const void* directDrawVtable[] = {nullptr, nullptr, reinterpret_cast<const void*>(&CountedRelease)};
    static const void* directDrawObject = directDrawVtable;
    if (drawer->directDraw != nullptr) {
        drawer->directDraw = reinterpret_cast<ddraw::DirectDraw*>(&directDrawObject);
    }
    g_directDrawReleases = 0;
    void* const modesData = drawer->modes.Elements();
    void* const devicesData = drawer->devices.Elements();
    void* const savedDrawer = g_drawer;
    g_drawer = reinterpret_cast<void*>(0x0d7a3d00);
    test::Rng rng(seed);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(drawer.get()));
        auto value = [&](CGameData*, std::uint32_t, const std::uint32_t*) { return rng.Next32(); };
        stubs.Install<0, kShutdown>([&](CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
            if (shutdownThrows) {
                S3RE_CALL(kThrowIfDDFailed, DirectX_ThrowIfDDFailed)(static_cast<std::int32_t>(0x88760002), "shutdown");
            }
            return rng.Next32();
        });
        stubs.Install<1, kDeviceDeletingDestroy>(value);
        stubs.Install<0, kListClearAndDestroy>(value);
        stubs.Install<0, kIsvListDestroy>([&](CGameData* world, std::uint32_t self, const std::uint32_t*) {
            watcom::LeaveDestroyedListBase(world, self);
            return rng.Next32();
        });
        stubs.Install<0, kModeVectorDestroy>(value);
        stubs.Install<0, kDeviceVectorDestroy>(value);
        out.threw = RunDestroyGuarded(fn, drawer.get(), &out.eax);
        out.calls = stubs.Take();
    }
    for (test::StubCall& call : out.calls) {  // the entries relative to their block (a new one per run)
        if (call.callee == kDeviceDeletingDestroy) {
            call.self = call.self + reinterpret_cast<std::uint32_t>(drawer.get()) - reinterpret_cast<std::uint32_t>(devicesData);
        }
    }
    if (out.threw) {  // the vectors' unwind destructors are stubs: free the blocks here
        if (modesData != nullptr) {
            msvc6::GameOperatorDelete(modesData);
        }
        if (devicesData != nullptr) {
            msvc6::GameOperatorDelete(devicesData);
        }
    }
    drawer->modes.data = reinterpret_cast<void*>(drawer->modes.data == nullptr ? 0 : 1);
    drawer->devices.data = reinterpret_cast<void*>(drawer->devices.data == nullptr ? 0 : 1);
    std::memcpy(out.bytes, drawer.get(), sizeof(drawer));
    out.drawerGlobal = reinterpret_cast<std::uint32_t>(g_drawer.get());
    out.releases = g_directDrawReleases;
    g_drawer = savedDrawer;
    return out;
}

void CompareDestroy(test::Context& ctx, DestroyFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        std::uint8_t start[sizeof(CGameDrawer)];
        ctx.rng().Fill(start, sizeof(start));
        auto* view = reinterpret_cast<CGameDrawer*>(start);
        if (ctx.rng().Chance(1, 3)) {
            view->directDraw = nullptr;
        }
        view->devices.filled = static_cast<std::int32_t>(ctx.rng().Below(5)) - (ctx.rng().Chance(1, 8) ? 3 : 0);
        if (ctx.rng().Chance(1, 3)) {
            view->palettes.last = nullptr;
        }
        if (ctx.rng().Chance(1, 3)) {
            view->surfaces.last = nullptr;
        }
        const bool modesBlock = ctx.rng().Chance(2, 3);
        const bool devicesBlock = ctx.rng().Chance(2, 3);
        const bool shutdownThrows = view->directDraw != nullptr && ctx.rng().Chance(1, 5);
        const std::uint64_t seed = ctx.rng().Next64();
        const DestroyOutcome a =
            RunDestroy(Original_DirectX_CGameDrawer_Destroy, start, seed, modesBlock, devicesBlock,
                       shutdownThrows);
        const DestroyOutcome b = RunDestroy(candidate, start, seed, modesBlock, devicesBlock, shutdownThrows);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT_MEM_EQ(a.bytes, b.bytes, sizeof(a.bytes));
        same &= S3RE_EXPECT_EQ(a.drawerGlobal, b.drawerGlobal);
        same &= S3RE_EXPECT_EQ(a.releases, b.releases);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (throws %d)", i, shutdownThrows);
            return;
        }
    }
}

// Wrong: the drawer stays registered.
std::uint32_t __fastcall WrongDestroy(void* self, void* edx) {
    void* const registered = g_drawer;
    DirectX_CGameDrawer_Destroy(static_cast<CGameDrawer*>(self), edx);
    g_drawer = registered;
    return 0;
}

}  // namespace

S3RE_TEST(DirectX_CGameDrawer_Destroy_MatchesOriginal) {
    CompareDestroy(ctx, test::AnyFunction(&DirectX_CGameDrawer_Destroy), 1000);
}
S3RE_TEST(DirectX_CGameDrawer_Destroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDestroy(probe, test::AnyFunction(&WrongDestroy), 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
