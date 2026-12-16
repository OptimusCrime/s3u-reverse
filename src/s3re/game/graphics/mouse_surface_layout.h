#pragma once

// Dirk::CMouseSurface (0xc4 bytes, vtable 0x6574f8): the software cursor, a
// DirectX::COverlaySurface (a CSurface without fields of its own).

#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

#pragma pack(push, 1)
struct CMouseSurface : framework::CSurface {
    framework::CCriticalSection lock;  // +0x4c the section guarding the cursor
    void* target;                      // +0x64 the surface the overlay is shown on (a virtual CSurface base)
    std::int32_t hotspot_x;            // +0x68
    std::int32_t hotspot_y;            // +0x6c
    std::int32_t x;                    // +0x70 the mouse position (400, 300 at first)
    std::int32_t y;                    // +0x74
    std::int32_t shown;                // +0x78 Show / Hide counter (1 at first; > 0: visible)
    std::int32_t target_rect[4];       // +0x7c the target's CSurface rect (the clip bounds)
    std::uint32_t overlay_fx[14];      // +0x8c a DDOVERLAYFX (dwSize first)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Clear();
    s3re::game::gfx::CMouseSurface* Construct();
    std::uint32_t Create(void* target, std::uint32_t width, std::uint32_t height, std::int32_t hotX, std::int32_t hotY);
    std::uint32_t Destroy();
    std::uint32_t Hide();
    std::uint32_t IsOverlaySupported();
    std::uint32_t SetHotspot(std::int32_t x, std::int32_t y);
    std::uint32_t SetPosition(std::int32_t x, std::int32_t y);
    std::uint32_t Show();
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(CMouseSurface, lock) == 0x4c);
static_assert(offsetof(CMouseSurface, target) == 0x64);
static_assert(offsetof(CMouseSurface, hotspot_x) == 0x68);
static_assert(offsetof(CMouseSurface, x) == 0x70);
static_assert(offsetof(CMouseSurface, shown) == 0x78);
static_assert(offsetof(CMouseSurface, target_rect) == 0x7c);
static_assert(offsetof(CMouseSurface, overlay_fx) == 0x8c);
static_assert(sizeof(CMouseSurface) == 0xc4);

}  // namespace s3re::game::gfx

#include "game/graphics/mouse_surface_methods.h"
