#pragma once

// The DirectDraw types the drawing code works with, declared here instead of
// taken from the SDK's ddraw.h: the drawing code stays free of windows.h.
// Names after DirectDraw's.

#include "system/handles.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework { struct CGameDrawer; }

namespace s3re::game::ddraw {

// The structures have DirectDraw's own layout in 32 and 64 bits (not packed;
// framework/windows_layouts.cpp compares them with the SDK's).

// DDCOLORKEY
struct ColorKey {
    std::uint32_t low;
    std::uint32_t high;
};

// DDPIXELFORMAT
struct PixelFormat {
    std::uint32_t size;        // +0x00
    std::uint32_t flags;       // +0x04
    std::uint32_t four_cc;     // +0x08
    std::uint32_t bit_count;   // +0x0c
    std::uint32_t red_mask;    // +0x10
    std::uint32_t green_mask;  // +0x14
    std::uint32_t blue_mask;   // +0x18
    std::uint32_t alpha_mask;  // +0x1c
};

// DDSURFACEDESC
struct SurfaceDesc {
    std::uint32_t size;               // +0x00
    std::uint32_t flags;              // +0x04
    std::uint32_t height;             // +0x08
    std::uint32_t width;              // +0x0c
    std::int32_t pitch;               // +0x10 bytes per row
    std::uint32_t back_buffer_count;  // +0x14
    std::uint32_t refresh_rate;       // +0x18 (or the mipmap count)
    std::uint32_t alpha_bit_depth;    // +0x1c
    std::uint32_t reserved;           // +0x20
    void* surface;                    // +0x24 the pixels (after Lock)
    ColorKey dest_overlay;            // +0x28
    ColorKey dest_blt;                // +0x30
    ColorKey src_overlay;             // +0x38
    ColorKey src_blt;                 // +0x40
    PixelFormat pixel_format;         // +0x48
    std::uint32_t caps;               // +0x68
};

// A constant, or the surface to take the values from.
union ValueOrSurface {
    std::uint32_t value;
    void* surface;
};

constexpr std::uint32_t kBltColorFill = 0x400;  // DDBLT_COLORFILL

// DDBLTFX
struct BltFx {
    std::uint32_t size;                      // +0x00
    std::uint32_t ddfx;                      // +0x04
    std::uint32_t rop;                       // +0x08
    std::uint32_t dd_rop;                    // +0x0c
    std::uint32_t rotation_angle;            // +0x10
    std::uint32_t z_buffer[5];               // +0x14 operation, range, base and depth
    ValueOrSurface z_dest;                   // +0x28
    std::uint32_t z_src_depth;               // +0x2c
    ValueOrSurface z_src;                    // +0x30
    std::uint32_t alpha[4];                  // +0x34 edge blending, reserved, the destination's depth
    ValueOrSurface alpha_dest;               // +0x44
    std::uint32_t alpha_src_depth;           // +0x48
    ValueOrSurface alpha_src;                // +0x4c
    union {                                  // +0x50
        std::uint32_t fill_colour;
        void* pattern;                       // a surface
    };
    ColorKey dest_key;                       // +0x54
    ColorKey src_key;                        // +0x5c
};

// DDOVERLAYFX
struct OverlayFx {
    std::uint32_t size;             // +0x00
    std::uint32_t alpha[4];         // +0x04 edge blending, reserved, the destination's depth
    ValueOrSurface alpha_dest;      // +0x14
    std::uint32_t alpha_src_depth;  // +0x18
    ValueOrSurface alpha_src;       // +0x1c
    ColorKey dest_key;              // +0x20
    ColorKey src_key;               // +0x28
    std::uint32_t ddfx;             // +0x30
    std::uint32_t flags;            // +0x34
};
static_assert(sizeof(void*) != 4 || offsetof(BltFx, alpha) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(BltFx, fill_colour) == 0x50);
static_assert(sizeof(void*) != 4 || sizeof(BltFx) == 0x64);
static_assert(sizeof(void*) != 4 || offsetof(OverlayFx, src_key) == 0x28);
static_assert(sizeof(void*) != 4 || sizeof(OverlayFx) == 0x38);
static_assert(sizeof(PixelFormat) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(SurfaceDesc, surface) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(SurfaceDesc, pixel_format) == 0x48);
static_assert(sizeof(void*) != 4 || sizeof(SurfaceDesc) == 0x6c);

using s3re::DeviceContext;

constexpr std::int32_t kOk = 0;                                                   // DD_OK
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);  // DDERR_WASSTILLDRAWING
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);      // DDERR_SURFACELOST

// IDirectDrawSurface: the methods in the order of its vtable. The return
// values are HRESULTs.
struct Surface {
    virtual std::int32_t QueryInterface(const void* id, void** object) = 0;
    virtual std::uint32_t AddRef() = 0;
    virtual std::uint32_t Release() = 0;
    virtual std::int32_t AddAttachedSurface(Surface* surface) = 0;
    virtual std::int32_t AddOverlayDirtyRect(const void* rect) = 0;
    virtual std::int32_t Blt(const void* to, Surface* from, const void* rect, std::uint32_t flags, void* fx) = 0;
    virtual std::int32_t BltBatch(void* batch, std::uint32_t count, std::uint32_t flags) = 0;
    virtual std::int32_t BltFast(std::uint32_t x, std::uint32_t y, Surface* from, const void* rect,
                                 std::uint32_t flags) = 0;
    virtual std::int32_t DeleteAttachedSurface(std::uint32_t flags, Surface* surface) = 0;
    virtual std::int32_t EnumAttachedSurfaces(void* context, void* callback) = 0;
    virtual std::int32_t EnumOverlayZOrders(std::uint32_t flags, void* context, void* callback) = 0;
    virtual std::int32_t Flip(Surface* target, std::uint32_t flags) = 0;
    virtual std::int32_t GetAttachedSurface(const std::uint32_t* caps, Surface** surface) = 0;
    virtual std::int32_t GetBltStatus(std::uint32_t flags) = 0;
    virtual std::int32_t GetCaps(std::uint32_t* caps) = 0;
    virtual std::int32_t GetClipper(void** clipper) = 0;
    virtual std::int32_t GetColorKey(std::uint32_t flags, ColorKey* key) = 0;
    virtual std::int32_t GetDC(DeviceContext* dc) = 0;
    virtual std::int32_t GetFlipStatus(std::uint32_t flags) = 0;
    virtual std::int32_t GetOverlayPosition(std::int32_t* x, std::int32_t* y) = 0;
    virtual std::int32_t GetPalette(void** palette) = 0;
    virtual std::int32_t GetPixelFormat(PixelFormat* format) = 0;
    virtual std::int32_t GetSurfaceDesc(SurfaceDesc* desc) = 0;
    virtual std::int32_t Initialize(void* directDraw, SurfaceDesc* desc) = 0;
    virtual std::int32_t IsLost() = 0;
    virtual std::int32_t Lock(const void* rect, SurfaceDesc* desc, std::uint32_t flags, void* event) = 0;
    virtual std::int32_t ReleaseDC(void* dc) = 0;
    virtual std::int32_t Restore() = 0;
    virtual std::int32_t SetClipper(void* clipper) = 0;
    virtual std::int32_t SetColorKey(std::uint32_t flags, const ColorKey* key) = 0;
    virtual std::int32_t SetOverlayPosition(std::int32_t x, std::int32_t y) = 0;
    virtual std::int32_t SetPalette(void* palette) = 0;
    virtual std::int32_t Unlock(void* pixels) = 0;
    virtual std::int32_t UpdateOverlay(const void* from, Surface* target, const void* to, std::uint32_t flags,
                                       void* fx) = 0;
    virtual std::int32_t UpdateOverlayDisplay(std::uint32_t flags) = 0;
    virtual std::int32_t UpdateOverlayZOrder(std::uint32_t flags, Surface* reference) = 0;
};

// IDirectDrawPalette: the methods in the order of its vtable.
struct Palette {
    virtual std::int32_t QueryInterface(const void* id, void** object) = 0;
    virtual std::uint32_t AddRef() = 0;
    virtual std::uint32_t Release() = 0;
    virtual std::int32_t GetCaps(std::uint32_t* caps) = 0;
    virtual std::int32_t GetEntries(std::uint32_t flags, std::uint32_t base, std::uint32_t count,
                                    void* entries) = 0;
    virtual std::int32_t Initialize(void* directDraw, std::uint32_t flags, void* colours) = 0;
    virtual std::int32_t SetEntries(std::uint32_t flags, std::uint32_t start, std::uint32_t count,
                                    void* entries) = 0;
};

// IDirectDraw2: the methods in the order of its vtable.
struct DirectDraw {
    virtual std::int32_t QueryInterface(const void* id, void** object) = 0;
    virtual std::uint32_t AddRef() = 0;
    virtual std::uint32_t Release() = 0;
    virtual std::int32_t Compact() = 0;
    virtual std::int32_t CreateClipper(std::uint32_t flags, void** clipper, void* outer) = 0;
    virtual std::int32_t CreatePalette(std::uint32_t flags, void* entries, void** palette, void* outer) = 0;
    virtual std::int32_t CreateSurface(SurfaceDesc* desc, Surface** surface, void* outer) = 0;
    virtual std::int32_t DuplicateSurface(Surface* surface, Surface** copy) = 0;
    virtual std::int32_t EnumDisplayModes(std::uint32_t flags, SurfaceDesc* desc, framework::CGameDrawer* context,
                                          std::uint32_t(* callback)(const void* desc, void* drawer)) = 0;
    virtual std::int32_t EnumSurfaces(std::uint32_t flags, SurfaceDesc* desc, void* context,
                                      void* callback) = 0;
    virtual std::int32_t FlipToGDISurface() = 0;
    virtual std::int32_t GetCaps(void* driver, void* emulation) = 0;
    virtual std::int32_t GetDisplayMode(SurfaceDesc* desc) = 0;
    virtual std::int32_t GetFourCCCodes(std::uint32_t* count, std::uint32_t* codes) = 0;
    virtual std::int32_t GetGDISurface(Surface** surface) = 0;
    virtual std::int32_t GetMonitorFrequency(std::uint32_t* frequency) = 0;
    virtual std::int32_t GetScanLine(std::uint32_t* line) = 0;
    virtual std::int32_t GetVerticalBlankStatus(std::int32_t* inBlank) = 0;
    virtual std::int32_t Initialize(const void* device) = 0;
    virtual std::int32_t RestoreDisplayMode() = 0;
    virtual std::int32_t SetCooperativeLevel(void* window, std::uint32_t flags) = 0;
    virtual std::int32_t SetDisplayMode(std::uint32_t width, std::uint32_t height, std::uint32_t bits,
                                        std::uint32_t refreshRate, std::uint32_t flags) = 0;
    virtual std::int32_t WaitForVerticalBlank(std::uint32_t flags, void* event) = 0;
    virtual std::int32_t GetAvailableVidMem(std::uint32_t* caps, std::uint32_t* total,
                                            std::uint32_t* free) = 0;
};

}  // namespace s3re::game::ddraw
