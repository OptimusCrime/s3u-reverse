// Setting up the landscape surface (CLandscapeSurface, Volker\landscape.cpp;
// fields in game/framework/framework_layout.h): the off-screen surface the
// terrain is rendered into, its texture texels and its colour shades.
//
// CLandscapeSurface::Create (0x0054bec0): (width, height, context, left,
//   top, right, bottom) thiscall, ret 0x1c; called three times by
//   CDrawer::InitSurfaces 0x42e430. EAX = 0x200 (left from the last loop;
//   not used by the callers).
//   - Stores the arguments (+0x50 width, +0x54 height, +0x70 context, +0x74
//     the rect, +0x58/+0x5c its size), +0x60 = 8, +0x64 = 31.
//   - COffscreenSurface::Create(width, height) 0x5bfaf0 (result ignored),
//     then fills it with colour 0 (DDBlt 0x5bf0c0 with DDBLT_COLORFILL; the
//     DDBLTFX on the stack has only dwSize = 100 and dwFillColor = 0 set).
//   - IDirectDrawSurface::GetSurfaceDesc of +0x08 (a zeroed DDSURFACEDESC,
//     dwSize 0x6c) through CSurface::CheckResult 0x5bf2e0 ("CSurface::
//     DDGetSurfaceDesc"), once more when that returns DDERR_SURFACELOST.
//     The red, green and blue masks go to g_pixelMasks (0x7dfbc0, 0x7dfbbc,
//     0x7dfbb8) and the PackColour format g_pixelFormat: shifts 0, 5 and 11
//     (red mask 0xf800) or 10 (otherwise), scales 31, 63 / 31, 31.
//   - g_playerColours (0x7ace90..0x7acf7c): the 20 default player colours.
//   - The colour slots (+0xa0, 256 words) are cleared, then each landscape
//     texture 0..216 (CGraphicsData::LandscapeTexturePointer 0x5face0,
//     GfxDword::TextureRleData 0x5fc580 and TextureExtraByte(0) 0x5fc570,
//     the type) is converted: table94[i] = the cursor in the texel buffer
//     +0x9c; the type byte, then the texels as colour slots
//     (Landscape::FindOrAddColour 0x54c940 of the RLE data's words, read
//     from word 1 on) in 16-wide blocks (see the Convert* helpers); other
//     types only get their type byte.
//   - The shade table +0xa4: per colour slot 128 pixels from black (shade
//     0) over the colour (64) to about twice its brightness (127), computed
//     per channel for RGB565 (masks 0xf800 / 0x7e0) and RGB555 (0x7c00 /
//     0x3e0); for any other red / green mask every shade is the colour.
//     Channels whose mask doesn't match keep the value of the previous
//     colour slot (the first slot: leftovers of the texture conversion,
//     kept as the original's).
//
// CLandscapeSurface::SetBlitFunction (0x0054c930): (fn) thiscall, ret 4:
//   +0x84 = fn (the blit function of BlitVisibleArea 0x54c9d0). EAX = fn.

#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::CLandscapeSurface;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Landscape_FindOrAddColour(framework::CLandscapeSurface* self, void*, std::uint32_t colour);  // graphics/landscape_colours.cpp
std::uint32_t __fastcall CGraphicsData_LandscapeTexturePointer(void* self, void*, std::uint32_t out, std::uint32_t id);  // graphics/gfx_images.cpp
std::uint32_t __fastcall GfxDword_TextureRleData(void* self, void*);  // graphics/gfx_images.cpp
std::uint32_t __fastcall GfxDword_TextureExtraByte(void* self, void*, std::uint32_t index);  // graphics/gfx_images.cpp
std::uint32_t __fastcall DirectX_CSurface_DDBlt(void* self, void*, const tagRECT* dst, void* src, const tagRECT* srcRect, std::uint32_t flags, void* fx);  // graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

constexpr std::uintptr_t kOffscreenCreate = 0x005bfaf0;
constexpr std::uintptr_t kDDBlt = 0x005bf0c0;
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;
constexpr std::uintptr_t kLandscapeTexturePointer = 0x005face0;
constexpr std::uintptr_t kTextureRleData = 0x005fc580;
constexpr std::uintptr_t kTextureExtraByte = 0x005fc570;
constexpr std::uintptr_t kFindOrAddColour = 0x0054c940;

using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using GetSurfaceDescFn = std::int32_t(__stdcall*)(void* surface, void* desc);

constexpr std::size_t kGetSurfaceDescSlot = 0x58 / 4;  // IDirectDrawSurface::GetSurfaceDesc
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);  // DDERR_SURFACELOST
constexpr std::uint32_t kBltColourFill = 0x400;                                // DDBLT_COLORFILL

constexpr std::int32_t kOriginX = 8;
constexpr std::int32_t kOriginY = 31;

constexpr std::uint32_t kTextures = 217;
constexpr std::uint32_t kColourSlots = 256;
constexpr std::int32_t kShades = 128;

// Texture types (the first extra byte of a landscape texture).
constexpr std::uint8_t kTextureLarge = 1;       // 128 x 128 texels
constexpr std::uint8_t kTextureSmall = 2;       // 32 x 32
constexpr std::uint8_t kTextureBorderA = 3;     // three 16-row transition triangles
constexpr std::uint8_t kTextureBorderB = 4;
constexpr std::uint8_t kTextureAnimated = 5;    // 64 x 256

constexpr std::uint32_t kRedMask565 = 0xf800;
constexpr std::uint32_t kRedMask555 = 0x7c00;
constexpr std::uint32_t kGreenMask565 = 0x7e0;
constexpr std::uint32_t kGreenMask555 = 0x3e0;
constexpr std::uint32_t kBlueMask = 0x1f;

#pragma pack(push, 1)
struct DDBltFx {               // DDBLTFX as far as Create sets it
    std::uint32_t size;        // +0x00
    std::uint8_t unk04[0x50 - 0x04];
    std::uint32_t fill_colour; // +0x50
    std::uint8_t unk54[0x64 - 0x54];
};
static_assert(sizeof(DDBltFx) == 0x64);
struct SurfaceDesc {           // DDSURFACEDESC
    std::uint32_t size;        // +0x00
    std::uint8_t unk04[0x58 - 0x04];
    std::uint32_t red_mask;    // +0x58 ddpfPixelFormat.dwRBitMask
    std::uint32_t green_mask;  // +0x5c
    std::uint32_t blue_mask;   // +0x60
    std::uint8_t unk64[0x6c - 0x64];
};
static_assert(sizeof(SurfaceDesc) == 0x6c);
#pragma pack(pop)

// The 20 default player colours (red, green, blue).
constexpr ColourChannels kDefaultPlayerColours[20] = {
    {255, 30, 0},   {30, 150, 255},  {255, 255, 0},   {52, 191, 91},   {255, 150, 0},
    {0, 255, 255},  {255, 0, 255},   {50, 50, 50},    {255, 255, 255}, {12, 30, 255},
    {220, 85, 30},  {150, 150, 150}, {186, 19, 234},  {0, 120, 0},     {255, 200, 200},
    {147, 251, 177}, {170, 20, 60},  {220, 150, 240}, {255, 220, 159}, {150, 200, 250},
};

// Values the original keeps in stack slots across the texture conversion
// and the shade table: the border conversion's source columns and the
// second source row, which the shade table starts from as red, green and
// blue when a mask doesn't match (see the file comment).
struct Leftovers {
    std::int32_t column_a = 0;  // [esp+0x28]
    std::int32_t column_b = 0;  // [esp+0x2c]
    std::int32_t row_b = 0;     // [esp+0x34]
};

struct TextureWriter {
    CLandscapeSurface* self;
    const std::uint16_t* rle;  // the texture's RLE data (word 0 skipped)
    std::uint8_t* out;

    void Put(std::uint32_t index) {
        *out++ = static_cast<std::uint8_t>(S3RE_CALL(kFindOrAddColour, Landscape_FindOrAddColour)(self, nullptr, rle[index + 1]));
    }
};

// Type 1: 128 x 128 texels (rows of 129 words) as 8 x 8 blocks of 16 x 16,
// each row shifted left by half its number (the grid's slant).
void ConvertLarge(TextureWriter& w) {
    for (std::int32_t blockY = 0, base = 0; blockY < 128; blockY += 16, base += 16 * 129) {
        for (std::int32_t blockX = 0; blockX < 128; blockX += 16) {
            std::int32_t rowBase = base;
            for (std::int32_t row = blockY + 1; row <= blockY + 16; ++row, rowBase += 129) {
                std::int32_t x = blockX - (row >> 1);
                for (int i = 0; i < 16; ++i, ++x) {
                    w.Put((static_cast<std::uint32_t>(x) & 0x7f) + rowBase);
                }
            }
        }
    }
}

// Type 2: 32 x 32 texels (rows of 33 words) as 2 x 2 blocks of 16 x 16;
// the blocks of a row go from x 0 to x -16.
void ConvertSmall(TextureWriter& w) {
    for (std::int32_t blockY = 0, base = 0; blockY < 32; blockY += 16, base += 16 * 33) {
        for (std::int32_t blockX = 0; blockX > -32; blockX -= 16) {
            std::int32_t rowBase = base;
            for (std::int32_t row = blockY + 1; row <= blockY + 16; ++row, rowBase += 33) {
                std::int32_t x = blockX - (row >> 1);
                for (int i = 0; i < 16; ++i, ++x) {
                    w.Put((static_cast<std::uint32_t>(x) & 0x1f) + rowBase);
                }
            }
        }
    }
}

// Type 5: 64 x 256 texels (rows of 65 words) as 4 x 4 blocks of 16 wide
// and 64 high, each row shifted left by an eighth of its number.
void ConvertAnimated(TextureWriter& w) {
    for (std::int32_t blockY = 0, base = 0; blockY < 256; blockY += 64, base += 64 * 65) {
        for (std::int32_t blockX = 0; blockX < 64; blockX += 16) {
            std::int32_t rowBase = base;
            for (std::int32_t row = blockY + 1; row <= blockY + 64; ++row, rowBase += 65) {
                std::int32_t x = blockX - (row >> 3);
                for (int i = 0; i < 16; ++i, ++x) {
                    w.Put((static_cast<std::uint32_t>(x) & 0x3f) + rowBase);
                }
            }
        }
    }
}

// Types 3 and 4 (rows of 33 words): three 16 x 16 pieces, each row made of
// `split` texels from (row_a, column_a) and the rest from (row_b,
// column_b + split); after every second row the split grows by 2 and both
// columns move left by one.
void ConvertBorder(TextureWriter& w, Leftovers& left) {
    std::int32_t rowA = 0;
    for (int piece = 0; piece < 3; ++piece) {
        if (piece == 0) {
            left.column_a = 8;
            rowA = 0;
            left.column_b = 8;
            left.row_b = 0;
        } else if (piece == 1) {
            left.column_a = 16;
            rowA = 16;
            left.column_b = 16;
            left.row_b = 16;
        } else {
            left.column_a = 24;
            rowA = 0;
            left.column_b = 0;
            left.row_b = 16;
        }
        std::int32_t split = 0;
        bool evenRow = true;
        std::int32_t sourceA = rowA * 33;
        std::int32_t sourceB = left.row_b * 33;
        for (int row = 0; row < 16; ++row) {
            std::int32_t fromA = 0;
            if (split > 0) {
                fromA = split;
                for (std::int32_t i = 0; i < split; ++i) {
                    w.Put(left.column_a + sourceA + i);
                }
            }
            if (split < 16) {
                for (std::int32_t i = 0; i < 16 - fromA; ++i) {
                    w.Put(sourceB + fromA + left.column_b + i);
                }
            }
            if (evenRow) {
                --left.column_a;
                --left.column_b;
                split += 2;
            }
            sourceA += 33;
            sourceB += 33;
            evenRow = !evenRow;
        }
    }
}

// The 217 landscape textures into the texel buffer (+0x9c), with their
// starts in table94.
void ConvertTextures(CLandscapeSurface* self, Leftovers& left) {
    auto* const starts = static_cast<std::uint8_t**>(self->table94);
    TextureWriter w{self, nullptr, static_cast<std::uint8_t*>(self->table9c)};
    for (std::uint32_t id = 0; id < kTextures; ++id) {
        starts[id] = w.out;
        std::uint32_t slot = 0;
        // (the original constructs its GfxDword local with 0 first, 0x5fc540)
        std::uint32_t texture = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
            S3RE_CALL(kLandscapeTexturePointer, CGraphicsData_LandscapeTexturePointer)(self->graphics, nullptr,
                                                                reinterpret_cast<std::uint32_t>(&slot), id)));
        w.rle = reinterpret_cast<const std::uint16_t*>(
            static_cast<std::uintptr_t>(S3RE_CALL(kTextureRleData, GfxDword_TextureRleData)(&texture, nullptr)));
        const auto type = static_cast<std::uint8_t>(S3RE_CALL(kTextureExtraByte, GfxDword_TextureExtraByte)(&texture, nullptr, 0));
        *w.out++ = type;
        switch (type) {
        case kTextureLarge:
            ConvertLarge(w);
            break;
        case kTextureSmall:
            ConvertSmall(w);
            break;
        case kTextureAnimated:
            ConvertAnimated(w);
            break;
        case kTextureBorderA:
        case kTextureBorderB:
            ConvertBorder(w, left);
            break;
        default:
            break;
        }
    }
}

// The pixel format's masks into the globals the drawing code uses.
void StorePixelFormat(const SurfaceDesc& desc) {
    g_pixelMasks->red = desc.red_mask;
    g_pixelMasks->green = desc.green_mask;
    g_pixelMasks->blue = desc.blue_mask;
    g_pixelFormat->scale[2] = 31;
    if (desc.red_mask == kRedMask565) {
        g_pixelFormat->scale[1] = 63;
        g_pixelFormat->scale[0] = 31;
        g_pixelFormat->shift[2] = 11;
    } else {
        g_pixelFormat->scale[1] = 31;
        g_pixelFormat->scale[0] = 31;
        g_pixelFormat->shift[2] = 10;
    }
    g_pixelFormat->shift[1] = 5;
    g_pixelFormat->shift[0] = 0;
}

// Per colour slot 128 shades (the table +0xa4).
void BuildShades(CLandscapeSurface* self, const SurfaceDesc& desc, const Leftovers& left) {
    const auto* const colours = static_cast<const std::uint16_t*>(self->colours);
    auto* const shades = static_cast<std::uint16_t*>(self->tableA4);
    const std::uint32_t redMask = desc.red_mask;
    const std::uint32_t greenMask = desc.green_mask;
    // Channels: kept from the previous slot when the mask doesn't match.
    std::int32_t red = left.column_b;
    std::int32_t green = left.column_a;
    std::int32_t blue = left.row_b;
    std::size_t out = 0;
    for (std::uint32_t slot = 0; slot < kColourSlots; ++slot) {
        const std::uint16_t colour = colours[slot];
        if (redMask == kRedMask565) {
            red = colour >> 11;
        } else if (redMask == kRedMask555) {
            red = (colour >> 10) & 0x1f;
        }
        if (greenMask == kGreenMask565) {
            green = (colour >> 5) & 0x3f;
        } else if (greenMask == kGreenMask555) {
            green = (colour >> 5) & 0x1f;
        }
        if (desc.blue_mask == kBlueMask) {
            blue = colour & 0x1f;
        }
        // Each channel at half, full and about double brightness.
        const std::int32_t redHalf = red / 2;
        std::int32_t redBright = red * 256 / 130;
        if (redBright > 31) {
            redBright = 31;
        }
        const std::int32_t greenHalf = green / 2;
        std::int32_t greenBright = green * 256 / 160;
        if (greenMask == kGreenMask565) {
            if (greenBright > 63) {
                greenBright = 63;
            }
        } else if (greenMask == kGreenMask555 && greenBright > 31) {
            greenBright = 31;
        }
        const std::int32_t blueHalf = blue * 256 / 384;
        std::int32_t blueBright = blue * 256 / 160;
        if (blueBright > 31) {
            blueBright = 31;
        }
        std::uint32_t pixel = colour;
        for (std::int32_t k = 0, s = kShades; s > -kShades; ++k, s -= 2) {
            // Weights (of 64) of the full, half and bright channel values.
            std::int32_t full;
            std::int32_t half;
            std::int32_t bright;
            if (s > 64) {  // black to half
                full = 0;
                half = 2 * k;
                bright = 0;
            } else if (s > 0) {  // half to full
                full = 2 * k - 64;
                half = s;
                bright = 0;
            } else {  // full to bright
                full = kShades - k;
                half = 0;
                bright = k - 64;
            }
            const bool rgb565 = redMask == kRedMask565 && greenMask == kGreenMask565;
            const bool rgb555 = redMask == kRedMask555 && greenMask == kGreenMask555;
            if (rgb565 || rgb555) {
                const std::int32_t r = (bright * redBright + half * redHalf + full * red) / 64;
                const std::int32_t g = (bright * greenBright + half * greenHalf + full * green) / 64;
                const std::int32_t b = (bright * blueBright + half * blueHalf + full * blue) / 64;
                const std::uint32_t redPart = static_cast<std::uint32_t>(r) << (rgb565 ? 6 : 5);
                pixel = ((redPart + static_cast<std::uint32_t>(g)) << 5) + static_cast<std::uint32_t>(b);
            }
            shades[out++] = static_cast<std::uint16_t>(pixel);
        }
    }
}

}  // namespace

std::uint32_t __fastcall CLandscapeSurface_Create(CLandscapeSurface* self, void* edx, std::int32_t width,
                                                  std::int32_t height, std::uint32_t context, std::int32_t left,
                                                  std::int32_t top, std::int32_t right, std::int32_t bottom);
std::uint32_t __fastcall CLandscapeSurface_SetBlitFunction(CLandscapeSurface* self, void* edx, std::uint32_t fn);
using CreateFn = decltype(&CLandscapeSurface_Create);
using SetBlitFunctionFn = decltype(&CLandscapeSurface_SetBlitFunction);

S3RE_HOOK(0x0054bec0, CLandscapeSurface_Create, CreateFn, Original_CLandscapeSurface_Create,
          CLandscapeSurface_Create);
S3RE_HOOK(0x0054c930, CLandscapeSurface_SetBlitFunction, SetBlitFunctionFn,
          Original_CLandscapeSurface_SetBlitFunction, CLandscapeSurface_SetBlitFunction);

// Purpose: creates the off-screen surface the map's terrain is drawn into
// and prepares what the terrain renderer needs: the pixel format, the
// textures as palette indices and the palette's shades (lighting).
std::uint32_t __fastcall CLandscapeSurface_Create(CLandscapeSurface* self, void* /*edx*/, std::int32_t width,
                                                  std::int32_t height, std::uint32_t context, std::int32_t left,
                                                  std::int32_t top, std::int32_t right, std::int32_t bottom) {
    self->view_height = bottom - top;
    self->height = height;
    self->view_width = right - left;
    self->blit_context = context;
    self->rect[0] = left;
    self->width = width;
    self->origin_x = kOriginX;
    self->rect[1] = top;
    self->origin_y = kOriginY;
    self->rect[2] = right;
    self->rect[3] = bottom;
    S3RE_CALL(kOffscreenCreate, DirectX_COffscreenSurface_Create)(self, nullptr, static_cast<std::uint32_t>(width),
                                               static_cast<std::uint32_t>(height));
    DDBltFx fx;  // only these two fields are set, as in the original
    fx.size = sizeof(DDBltFx);
    fx.fill_colour = 0;
    S3RE_CALL(kDDBlt, DirectX_CSurface_DDBlt)(self, nullptr, nullptr, nullptr, nullptr, kBltColourFill, &fx);

    SurfaceDesc desc;
    std::memset(&desc, 0, sizeof(desc));
    desc.size = sizeof(SurfaceDesc);
    void* const surface = self->surface.simple.surface;
    const auto getDesc = reinterpret_cast<GetSurfaceDescFn>((*static_cast<void***>(surface))[kGetSurfaceDescSlot]);
    if (static_cast<std::int32_t>(S3RE_CALL_AS(kCheckResult, DirectX_CSurface_CheckResult, Arg2Fn)(
            self, nullptr, static_cast<std::uint32_t>(getDesc(surface, &desc)),
            texts::kDDGetSurfaceDesc.address())) == kSurfaceLost) {
        S3RE_CALL_AS(kCheckResult, DirectX_CSurface_CheckResult, Arg2Fn)(self, nullptr, static_cast<std::uint32_t>(getDesc(surface, &desc)),
                                               texts::kDDGetSurfaceDesc.address());
    }
    StorePixelFormat(desc);
    for (std::size_t i = 0; i < 20; ++i) {
        g_playerColours[i] = kDefaultPlayerColours[i];
    }

    std::memset(self->colours, 0, kColourSlots * sizeof(std::uint16_t));
    Leftovers leftovers;
    ConvertTextures(self, leftovers);
    BuildShades(self, desc, leftovers);
    return kColourSlots * sizeof(std::uint16_t);  // EAX: the shade loop's last byte offset, as the original
}

// Purpose: sets the function that copies the landscape surface to the
// screen (chosen by the drawer for the display's pixel format).
std::uint32_t __fastcall CLandscapeSurface_SetBlitFunction(CLandscapeSurface* self, void* /*edx*/, std::uint32_t fn) {
    self->blit = reinterpret_cast<void*>(static_cast<std::uintptr_t>(fn));
    return fn;
}

}  // namespace s3re::game
