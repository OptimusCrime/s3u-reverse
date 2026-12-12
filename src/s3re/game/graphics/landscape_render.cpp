// The landscape renderer (Volker\landscape.cpp): draws the terrain of the
// visible map cells as textured, shaded triangles into the landscape
// surface (CLandscapeSurface, fields in game/framework/framework_layout.h).
//
// CLandscapeSurface::RenderTerrain (0x0054cbd0; was Render_sub_54cbd0):
//   (DrawDataView* data) thiscall, ret 4; called by the frame drawer
//   0x4b26c0 on drawer +0x5f6cc. EAX not used.
//   - Locks the surface (CSurface::Lock 0x5bf050: no rect, DDLOCK flags
//     0x20) and sets the scroll position (+0x68 = grid_x + scroll_add_x,
//     +0x6c = grid_y + scroll_add_y). The surface wraps vertically at
//     height - 40: grid_y is taken into that range (once + (height - 40)
//     when negative, then - (height - 40) while at least that, unsigned).
//   - What to redraw: everything when the view didn't move; when it moved
//     horizontally by less than the screen width - 64, only the newly
//     visible columns; vertically by less than the screen height + 14
//     (up) or width + 14 (down; the width, a quirk kept), only the newly
//     visible rows (by the triangles' screen rows); larger moves: all.
//     Triangles of cells with bit 7 of +0x05 (changed) are drawn when in
//     the view at all.
//   - Rows r = 0 .. visible_rows - 11 of cell rows 2.., each with
//     2 * visible_columns - 18 (- 19 in display mode 2) triangles 8 pixels
//     apart, alternating a lower triangle (cells [c][r], [c][r+1],
//     [c+1][r+1]) and an upper one ([c][r], [c+1][r], [c+1][r+1]); the
//     first column c is 3 + r / 2, every second row starts half a triangle
//     later. The base screen row is +0x64 + 9 r, a vertex sits `lift`
//     pixels higher (8 more for the lower row of cells).
//   - A triangle's texture: one terrain -> its texture (table94 by terrain,
//     a tile of it chosen by the map position for types 1, 2 and 5); two
//     terrains -> the transition texture of the pair (single, doubled);
//     three -> some neighbouring terrains are merged first (0x60..0x63,
//     0x10/0x30, 0x19..0x1b), then as two (when the three still differ,
//     the pair of the previous triangle that had one: kept from the
//     original's locals). Transition textures have a second set +0x301
//     for odd positions, and the piece by which vertices share a terrain.
//   - Rasterizing: 8.8 fixed point edges from the apex (the lower
//     triangle's top, the upper one's bottom; rows up or down, wrapping at
//     height - 40), texture coordinates u, v (0..0xf00, 4 times that for
//     type 5) and the shade (light * shading * 4) per edge, interpolated
//     per row; the pixel is shades[texel * 128 + shade / 256] (the
//     surface's +0xa4). A triangle with two vertices at the same height
//     makes DebugLog("Division durch 0 bei %u %u") and then divides by 0
//     as the original (the exception propagates).
//   - Unlocks (IDirectDrawSurface::Unlock with the locked pointer through
//     CSurface::CheckResult 0x5bf2e0, again on DDERR_SURFACELOST), also when
//     an exception leaves the drawing (the original: catch (...) { unlock;
//     throw; }; ours: __finally).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_draw.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/texts.h"
#include "hooks.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

using framework::CLandscapeSurface;

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

constexpr std::uintptr_t kSurfaceLock = 0x005bf050;
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;
constexpr std::size_t kUnlockSlot = 0x80 / 4;  // IDirectDrawSurface::Unlock
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);
constexpr std::uint32_t kLockFlags = 0x20;

using UnlockFn = std::int32_t(__stdcall*)(void* surface, void* rect);

constexpr std::int32_t kHiddenBand = 40;   // rows at the bottom of the surface never shown (it wraps above)
constexpr std::int32_t kRowHeight = 9;     // screen rows between two cell rows
constexpr std::int32_t kTriangleStep = 8;  // pixels between two triangles of a row
constexpr std::int32_t kLowerRowDrop = 8;  // the lower cell row of a triangle sits this much lower
constexpr std::uint8_t kChangedBit = 0x80;
constexpr std::uint8_t kLightMask = 0x3f;
constexpr std::int32_t kTexMax = 0xf00;    // texture coordinate 15 in 8.8
constexpr std::uint8_t kTypeLarge = 1;
constexpr std::uint8_t kTypeSmall = 2;
constexpr std::uint8_t kTypeAnimated = 5;
constexpr std::size_t kOddSetOffset = 0x301;  // the second set of a transition texture

#pragma pack(push, 1)
struct LockDesc {              // DDSURFACEDESC
    std::uint32_t size;        // +0x00
    std::uint8_t unk04[0x10 - 0x04];
    std::int32_t pitch;        // +0x10
    std::uint8_t unk14[0x24 - 0x14];
    std::uint8_t* pixels;      // +0x24
    std::uint8_t unk28[0x6c - 0x28];
};
static_assert(sizeof(LockDesc) == 0x6c);
#pragma pack(pop)

// --- textures ---------------------------------------------------------------

struct TerrainTexture {
    std::uint8_t terrain;
    std::uint8_t index;  // into table94
};

// One terrain: its texture (others: 17).
constexpr TerrainTexture kTerrainTextures[] = {
    {0x70, 0xb0}, {0x30, 0x1f}, {0x10, 0x00}, {0x16, 0x02}, {0x11, 0x17}, {0x21, 0x16}, {0x20, 0x15},
    {0x00, 0x11}, {0x01, 0x10}, {0x02, 0x0f}, {0x03, 0x0e}, {0x04, 0x0d}, {0x05, 0x0c}, {0x06, 0x0b},
    {0x07, 0x0a}, {0x14, 0x14}, {0x41, 0x13}, {0x40, 0x12}, {0x15, 0x09}, {0x51, 0x08}, {0x50, 0x07},
    {0x80, 0x18}, {0x23, 0x1a}, {0x81, 0x19}, {0x90, 0x04}, {0x17, 0x06}, {0x91, 0x05}, {0xa0, 0x24},
    {0x18, 0x01}, {0x19, 0x20}, {0x1a, 0x21}, {0x1b, 0x22}, {0x1c, 0x23},
};
constexpr std::uint8_t kDefaultTerrainTexture = 0x11;

struct PairTexture {
    std::uint8_t single;      // the terrain at one vertex
    std::uint8_t doubled;     // the terrain at the other two
    std::uint8_t index;       // into table94
    bool after_merge;         // also looked up after merging three terrains
};

// Two terrains: the transition texture (others: 84).
constexpr PairTexture kPairTextures[] = {
    {0x00, 0x30, 0x25, false}, {0x00, 0x01, 0x56, false},
    {0x30, 0x00, 0x27, false}, {0x30, 0x10, 0x72, false}, {0x30, 0x60, 0x46, true}, {0x30, 0x61, 0x4a, true},
    {0x30, 0x62, 0x4e, true}, {0x30, 0x63, 0x52, true},
    {0x10, 0x30, 0x70, false}, {0x10, 0x16, 0xaa, false}, {0x10, 0x11, 0x76, false}, {0x10, 0x14, 0x82, false},
    {0x10, 0x15, 0xcb, false}, {0x10, 0x60, 0x36, true}, {0x10, 0x61, 0x3a, true}, {0x10, 0x62, 0x3e, true},
    {0x10, 0x63, 0x42, true}, {0x10, 0x70, 0x9a, false}, {0x10, 0x17, 0x8e, false}, {0x10, 0xa0, 0xc7, false},
    {0x10, 0x18, 0xc3, false}, {0x10, 0x1c, 0xbf, false}, {0x10, 0x19, 0xb3, true}, {0x10, 0x1a, 0xb7, true},
    {0x10, 0x1b, 0xbb, true},
    {0x16, 0x10, 0xa8, false},
    {0x11, 0x10, 0x74, false}, {0x11, 0x21, 0x7a, false},
    {0x21, 0x11, 0x78, false}, {0x21, 0x20, 0x7c, false},
    {0x20, 0x21, 0x7e, false}, {0x20, 0x23, 0x9e, false},
    {0x14, 0x10, 0x80, false}, {0x14, 0x41, 0x86, false},
    {0x41, 0x14, 0x84, false}, {0x41, 0x40, 0x8a, false},
    {0x40, 0x41, 0x88, false},
    {0x15, 0x10, 0xc9, false}, {0x15, 0x51, 0xcf, false},
    {0x51, 0x15, 0xcd, false}, {0x51, 0x50, 0xd3, false},
    {0x50, 0x51, 0xd1, false},
    {0x01, 0x02, 0x5a, false},
    {0x02, 0x01, 0x58, false}, {0x02, 0x03, 0x5e, false},
    {0x03, 0x02, 0x5c, false}, {0x03, 0x04, 0x62, false},
    {0x04, 0x03, 0x60, false}, {0x04, 0x05, 0x66, false},
    {0x05, 0x04, 0x64, false}, {0x05, 0x06, 0x6a, false},
    {0x06, 0x05, 0x68, false}, {0x06, 0x07, 0x6e, false},
    {0x07, 0x06, 0x6c, false},
    {0x12, 0x10, 0x29, false}, {0x13, 0x10, 0x2b, false}, {0x22, 0x20, 0x2d, false},
    {0x60, 0x10, 0x34, true}, {0x60, 0x30, 0x44, true},
    {0x61, 0x10, 0x38, true}, {0x61, 0x30, 0x48, true},
    {0x62, 0x10, 0x3c, true}, {0x62, 0x30, 0x4c, true},
    {0x63, 0x10, 0x40, true}, {0x63, 0x30, 0x50, true},
    {0x23, 0x20, 0x9c, false}, {0x23, 0x81, 0xa2, false},
    {0x81, 0x23, 0xa0, false}, {0x81, 0x80, 0xa4, false},
    {0x80, 0x81, 0xa6, false},
    {0x70, 0x10, 0x98, false},
    {0x17, 0x10, 0x8c, false}, {0x17, 0x91, 0x92, false},
    {0x91, 0x17, 0x90, false}, {0x91, 0x90, 0x96, false},
    {0x90, 0x91, 0x94, false},
    {0xa0, 0x10, 0xc5, false}, {0x18, 0x10, 0xc1, false}, {0x1c, 0x10, 0xbd, false},
    {0x19, 0x10, 0xb1, true}, {0x1a, 0x10, 0xb5, true}, {0x1b, 0x10, 0xb9, true},
};
constexpr std::uint8_t kDefaultPairTexture = 0x54;

// Neighbouring terrains merged when a triangle has three (in this order).
constexpr std::uint8_t kMergedPairs[][2] = {
    {0x60, 0x61}, {0x60, 0x62}, {0x60, 0x63}, {0x61, 0x62}, {0x61, 0x63}, {0x62, 0x63},
    {0x10, 0x30}, {0x19, 0x1a}, {0x19, 0x1b}, {0x1a, 0x1b},
};

std::uint8_t* TextureStart(const CLandscapeSurface* self, std::uint32_t index) {
    return static_cast<std::uint8_t* const*>(self->table94)[index];
}

// The three vertices' terrains: a and c are the two of one cell row's
// side, b the apex's partner (the original's order).
struct Terrains {
    std::uint32_t a, b, c;
};

// One merge of kMergedPairs: `q` becomes `p` where a vertex pair shows both.
void MergeTerrains(Terrains& t, std::uint32_t p, std::uint32_t q) {
    if (t.b == p) {
        if (t.a == q) {
            t.a = p;
        }
        if (t.c == q) {
            t.c = p;
        }
    } else if (t.b == q) {
        if (t.a == p) {
            t.b = p;
            if (t.c == q) {
                t.c = p;
            }
        } else if (t.c == p) {
            t.b = p;
        }
    }
    if (t.a == p) {
        if (t.c == q) {
            t.c = p;
        }
    } else if (t.a == q && t.c == p) {
        t.a = p;
    }
}

// Kept across triangles like the original's locals (read when three
// merged terrains still differ).
struct PairChoice {
    std::uint32_t doubled = 0;  // [ebp-0x78]
    std::uint32_t single = 0;   // [ebp-0x64]
};

void ChoosePair(const Terrains& t, PairChoice& pair) {
    if (t.a == t.c) {
        pair.doubled = t.a;
        pair.single = t.b;
    }
    if (t.b == t.a) {
        pair.doubled = t.b;
        pair.single = t.c;
    }
    if (t.b == t.c) {
        pair.doubled = t.b;
        pair.single = t.a;
    }
}

std::uint8_t* PairTextureStart(const CLandscapeSurface* self, const PairChoice& pair, bool merged) {
    for (const PairTexture& entry : kPairTextures) {
        if (entry.single == pair.single && entry.doubled == pair.doubled && (entry.after_merge || !merged)) {
            return TextureStart(self, entry.index);
        }
    }
    return TextureStart(self, kDefaultPairTexture);
}

struct Texture {
    const std::uint8_t* texels;
    std::uint8_t type;
};

// The texture of one triangle (`upper`: the triangle above the cell row's
// line; column/row: its first cell).
Texture ChooseTexture(const CLandscapeSurface* self, const DrawDataView* data, Terrains t, PairChoice& pair,
                      bool upper, std::int32_t column, std::int32_t row) {
    const std::uint32_t mapColumn = static_cast<std::uint32_t>(data->origin_column + column);
    const std::uint32_t mapRow = static_cast<std::uint32_t>(data->origin_row + row);
    if (t.b == t.a && t.b == t.c) {
        std::uint32_t index = kDefaultTerrainTexture;
        for (const TerrainTexture& entry : kTerrainTextures) {
            if (entry.terrain == t.b) {
                index = entry.index;
                break;
            }
        }
        const std::uint8_t* start = TextureStart(self, index);
        const std::uint8_t type = *start;
        if (type == kTypeLarge) {
            start += ((mapColumn & 7) + (mapRow & 7) * 8) * 0x100;
        } else if (type == kTypeSmall) {
            start += ((mapColumn & 1) + (mapRow & 1) * 2) * 0x100;
        } else if (type == kTypeAnimated) {
            start += ((mapColumn & 3) + (mapRow & 3) * 4) * 0x400;
        }
        return {start + 1, type};
    }
    bool merged = false;
    if (t.b != t.a && t.b != t.c && t.a != t.c) {
        for (const auto& merge : kMergedPairs) {
            MergeTerrains(t, merge[0], merge[1]);
        }
        merged = true;
    }
    ChoosePair(t, pair);
    std::uint8_t* start = PairTextureStart(self, pair, merged);
    if ((((mapRow >> 1) + mapColumn) & 1) != 0) {
        start += kOddSetOffset;
    }
    const std::uint8_t type = *start;
    const std::uint8_t* texels = start + 1;
    if (t.a == t.c && !upper) {
        texels = start + 0x101;
    }
    if (t.b == t.a && upper) {
        texels += 0x200;
    }
    if (t.b == t.c) {
        texels += upper ? 0x100 : 0x200;
    }
    return {texels, type};
}

// --- rasterizing --------------------------------------------------------------

// Edge and interpolation state of one triangle (8.8 fixed point).
struct Raster {
    std::int32_t leftX, leftXStep, rightX, rightXStep;
    std::int32_t leftU, leftUStep, rightU, rightUStep;
    std::int32_t leftV, leftVStep, rightV, rightVStep;
    std::int32_t leftShade, leftShadeStep, rightShade, rightShadeStep;
    // After the first `firstLines` rows one edge bends (mode 2: the left,
    // mode 3: the right; mode 1: none) to these steps for `restLines` more.
    std::int32_t mode, firstLines, restLines;
    std::int32_t bendXStep, bendUStep, bendVStep, bendShadeStep;
    std::int32_t apexY;
    std::int32_t rowStep;    // -pitch / 2 (upward) or pitch / 2 (downward), in pixels
    std::int32_t direction;  // -1 or 1
};

struct Frame {
    CLandscapeSurface* self;
    const DrawDataView* data;
    std::uint8_t* pixels;
    std::int32_t pitch;
    std::uint32_t wrappedGridY;
};

std::int32_t Shade(const DrawCell& cell) {
    return (cell.direction & kLightMask) * cell.shading;
}

void LogZero(std::int32_t divisor, std::int32_t triangle, std::int32_t row) {
    if (divisor == 0) {
        GameDebugLog(texts::kLandscapeDivisionByZero, triangle, row);
    }
}

// The upper triangle: apex S = [c+1][r+1] (8 lower), P = [c][r], R = [c+1][r].
void SetUpUpper(Raster& r, const Frame& f, const DrawCell& p, const DrawCell& rr, const DrawCell& s, std::int32_t yP,
                std::int32_t yR, std::int32_t yS, std::int32_t triangle, std::int32_t row) {
    r.apexY = yS;
    std::int32_t leftLines = yS - yP;
    LogZero(leftLines, triangle, row);
    const std::int32_t rightLines = yS - yR;
    LogZero(rightLines, triangle, row);
    r.rowStep = -(f.pitch / 2);
    r.leftXStep = -0x800 / leftLines;
    r.direction = -1;
    r.rightUStep = 0;
    r.rightXStep = 0x800 / rightLines;
    r.leftU = r.leftV = r.rightU = r.rightV = kTexMax;
    r.leftUStep = -kTexMax / leftLines;
    r.rightVStep = -kTexMax / rightLines;
    const std::int32_t shadeS = Shade(s);
    r.leftShade = shadeS * 4;
    const std::int32_t shadeP = Shade(p);
    r.leftShadeStep = (shadeP * 4 - shadeS * 4) / leftLines;
    const std::int32_t shadeR = Shade(rr);
    r.rightShadeStep = (shadeR * 4 - shadeS * 4) / rightLines;
    r.leftVStep = r.leftUStep;
    if (yP == yR) {
        r.mode = 1;
        r.firstLines = leftLines;
        r.restLines = 0;
    } else if (yR < yP) {
        const std::int32_t lines = yP - yR + 1;
        r.mode = 2;
        r.bendXStep = 0x1000 / lines;
        r.firstLines = leftLines;
        r.bendUStep = kTexMax / lines;
        r.bendShadeStep = ((shadeR - shadeP) * 4) / lines;
        r.restLines = yP - yR;
        r.bendVStep = 0;
    } else {
        const std::int32_t lines = yR - yP + 1;
        r.mode = 3;
        r.bendXStep = -0x1000 / lines;
        r.firstLines = rightLines;
        r.bendUStep = -kTexMax / lines;
        r.bendShadeStep = ((shadeP - shadeR) * 4) / lines;
        r.restLines = yR - yP;
        r.bendVStep = 0;
    }
}

// The lower triangle: apex P = [c][r], Q = [c][r+1], S = [c+1][r+1] (both 8 lower).
void SetUpLower(Raster& r, const Frame& f, const DrawCell& p, const DrawCell& q, const DrawCell& s, std::int32_t yP,
                std::int32_t yQ, std::int32_t yS, std::int32_t triangle, std::int32_t row) {
    r.apexY = yP;
    const std::int32_t leftLines = yQ - yP;
    LogZero(leftLines, triangle, row);
    const std::int32_t rightLines = yS - yP;
    LogZero(rightLines, triangle, row);
    r.firstLines = rightLines;
    r.rowStep = f.pitch / 2;
    r.leftXStep = -0x800 / leftLines;
    r.direction = 1;
    r.rightXStep = 0x800 / rightLines;
    r.leftU = r.leftV = r.rightU = r.rightV = 0;
    r.leftUStep = 0;
    r.leftVStep = kTexMax / leftLines;
    r.rightUStep = kTexMax / rightLines;
    const std::int32_t shadeP = Shade(p);
    r.leftShade = shadeP * 4;
    const std::int32_t shadeQ = Shade(q);
    r.leftShadeStep = (shadeQ * 4 - shadeP * 4) / leftLines;
    const std::int32_t shadeS = Shade(s);
    r.rightShadeStep = (shadeS * 4 - shadeP * 4) / rightLines;
    r.rightVStep = r.rightUStep;
    if (yQ == yS) {
        r.mode = 1;
        r.firstLines = leftLines;
        r.restLines = 0;
    } else if (yQ < yS) {
        const std::int32_t lines = yS - yQ + 1;
        r.mode = 2;
        r.bendXStep = 0x1000 / lines;
        r.firstLines = leftLines;
        r.bendUStep = kTexMax / lines;
        r.bendShadeStep = ((shadeS - shadeQ) * 4) / lines;
        r.restLines = yS - yQ;
        r.bendVStep = 0;
    } else {
        r.restLines = yQ - yS;
        const std::int32_t lines = r.restLines + 1;
        r.mode = 3;
        r.bendXStep = -0x1000 / lines;
        r.bendUStep = -kTexMax / lines;
        r.bendShadeStep = ((shadeQ - shadeS) * 4) / lines;
        r.bendVStep = 0;
    }
}

// Moves a destination row that left the wrapped surface back into it.
void WrapRow(const Frame& f, const Raster& r, std::int32_t& surfaceRow, std::uint8_t*& line) {
    const std::int32_t rows = f.self->height - kHiddenBand;
    if (surfaceRow == rows || surfaceRow == -1) {
        surfaceRow -= rows * r.direction;
        line -= rows * r.rowStep * 2;
    }
}

void FillTriangle(const Frame& f, Raster& r, const Texture& texture, std::int32_t x) {
    const std::int32_t rows = f.self->height - kHiddenBand;
    std::uint32_t apexRow = f.wrappedGridY + static_cast<std::uint32_t>(r.apexY);
    if (apexRow >= static_cast<std::uint32_t>(rows)) {
        apexRow += static_cast<std::uint32_t>(kHiddenBand - f.self->height);
    }
    r.leftX = x * 256 + 0x80;
    if (texture.type == kTypeAnimated) {  // four times the texture coordinates
        r.leftV <<= 2;
        r.rightV <<= 2;
        r.leftVStep <<= 2;
        r.rightVStep <<= 2;
        r.bendVStep <<= 2;
    }
    std::int32_t lines = r.restLines + r.firstLines;
    const std::int32_t lineBytes = r.rowStep * 2;
    std::uint8_t* line =
        f.pixels + (static_cast<std::uint32_t>(f.pitch / 2) * apexRow + static_cast<std::uint32_t>(f.data->grid_x)) * 2 +
        lineBytes;
    std::int32_t surfaceRow = static_cast<std::int32_t>(apexRow) + r.direction;
    r.rightShade = r.leftShade;
    r.rightX = r.leftX;
    WrapRow(f, r, surfaceRow, line);
    const auto* const shades = static_cast<const std::uint16_t*>(f.self->tableA4);
    while (lines > 0) {
        r.rightX += r.rightXStep;
        r.leftX += r.leftXStep;
        r.leftU += r.leftUStep;
        r.leftV += r.leftVStep;
        r.rightU += r.rightUStep;
        r.rightV += r.rightVStep;
        r.leftShade += r.leftShadeStep;
        r.rightShade += r.rightShadeStep;
        std::int32_t count = (r.rightX >> 8) - (r.leftX >> 8);
        if (count > 0) {
            const std::int32_t uStep = (r.rightU - r.leftU) / count;
            const std::int32_t vStep = (r.rightV - r.leftV) / count;
            const std::int32_t shadeStep = (r.rightShade - r.leftShade) / count;
            std::int32_t u = r.leftU;
            std::int32_t v = r.leftV;
            std::int32_t shade = r.leftShade;
            auto* out = reinterpret_cast<std::uint16_t*>(line + (r.leftX >> 8) * 2);
            for (; count > 0; --count) {
                const std::uint8_t texel = texture.texels[u / 256 + (v / 256) * 16];
                *out++ = shades[texel * 128 + shade / 256];
                u += uStep;
                v += vStep;
                shade += shadeStep;
            }
        }
        line += lineBytes;
        surfaceRow += r.direction;
        WrapRow(f, r, surfaceRow, line);
        if (--r.firstLines == 0) {
            if (r.mode == 2) {
                r.leftUStep = r.bendUStep;
                r.leftXStep = r.bendXStep;
                r.leftShadeStep = r.bendShadeStep;
                r.leftVStep = r.bendVStep;
            } else if (r.mode == 3) {
                r.rightXStep = r.bendXStep;
                r.rightUStep = r.bendUStep;
                r.rightVStep = r.bendVStep;
                r.rightShadeStep = r.bendShadeStep;
            }
        }
        --lines;
    }
}

// --- which triangles to draw -------------------------------------------------

struct DirtyArea {
    bool columns;       // the columns from left to right (all rows from top to bottom)
    std::int32_t left, right, top, bottom;
    bool rowsAbove;     // triangles whose top (lowest y) lies in [rowsFrom, rowsTo]
    bool rowsBelow;     // triangles whose bottom lies in [rowsTo, rowsFrom]
    std::int32_t rowsFrom, rowsTo;
};

DirtyArea FindDirtyArea(const CLandscapeSurface* self, const DrawDataView* data) {
    DirtyArea area{};
    const std::int32_t screenWidth = static_cast<std::int32_t>(g_screenWidth.get());
    const std::int32_t screenHeight = static_cast<std::int32_t>(g_screenHeight.get());
    const std::int32_t allLeft = self->origin_x - 7;
    const std::int32_t allRight = self->origin_x + 23 + screenWidth;
    const std::int32_t rowOffset = self->origin_y - data->grid_y;
    area.top = data->view_y + rowOffset;
    area.bottom = screenHeight + area.top;
    area.left = allLeft;
    area.right = allRight;
    if (data->view_x == data->drawn_view_x) {
        area.columns = false;
    } else {
        if (data->drawn_view_x < data->view_x) {
            if (data->view_x - data->drawn_view_x < screenWidth - 64) {
                const std::int32_t shift = self->origin_x - data->grid_x;
                area.right = shift + data->view_x + 7 + screenWidth;
                area.left = data->drawn_view_x + shift + 8 + screenWidth;
            }
        } else if (data->drawn_view_x - data->view_x < screenWidth - 64) {
            const std::int32_t shift = self->origin_x - data->grid_x;
            area.right = shift - 8 + data->drawn_view_x;
            area.left = shift - 7 + data->view_x;
        }
        area.columns = true;
    }
    if (data->view_y != data->drawn_view_y) {
        if (data->drawn_view_y < data->view_y) {
            if (data->view_y - data->drawn_view_y < screenHeight + 14) {
                area.rowsBelow = true;
                area.rowsTo = data->drawn_view_y + rowOffset + 1 + screenHeight;
                area.rowsFrom = area.bottom;
                return area;
            }
        } else if (data->drawn_view_y - data->view_y < screenWidth + 14) {  // the width (as the original)
            area.rowsAbove = true;
            area.rowsTo = data->drawn_view_y - 1 + rowOffset;
            area.rowsFrom = area.top;
            return area;
        }
        area.columns = true;
        area.left = allLeft;
        area.right = allRight;
    }
    return area;
}

bool IsDirty(const DirtyArea& area, bool changed, std::int32_t x, std::int32_t minY, std::int32_t maxY) {
    const bool inView = area.left <= x && x <= area.right && area.top <= maxY && minY <= area.bottom;
    return (area.columns && inView) || (area.rowsAbove && area.rowsFrom <= maxY && maxY <= area.rowsTo) ||
           (area.rowsBelow && area.rowsTo <= minY && minY <= area.rowsFrom) || (changed && inView);
}

void DrawRows(const Frame& f) {
    const CLandscapeSurface* const self = f.self;
    const DrawDataView* const data = f.data;
    const DirtyArea area = FindDirtyArea(self, data);
    std::int32_t triangles = data->visible_columns * 2 - 18;
    if (g_displayMode == 2) {
        --triangles;
    }
    const std::int32_t rows = data->visible_rows - 10;
    std::int32_t baseY = self->origin_y;
    std::int32_t firstColumn = 0;
    std::int32_t row = 2;
    bool oddRow = false;
    PairChoice pair;
    Raster r{};
    for (std::int32_t rowIndex = 0; rowIndex < rows; ++rowIndex) {
        std::int32_t column = firstColumn + 3;
        std::int32_t x = self->origin_x - kTriangleStep;
        bool upper = oddRow;
        for (std::int32_t t = 0; t < triangles; ++t) {
            x += kTriangleStep;
            const DrawCell& p = data->cells[column][row];
            const DrawCell& right = data->cells[column + 1][row];
            const DrawCell& below = data->cells[column][row + 1];
            const DrawCell& diagonal = data->cells[column + 1][row + 1];
            std::int32_t y0, y1, y2;  // apex, then the other two (the original's order)
            bool changed;
            if (upper) {
                y1 = baseY - p.lift;
                y0 = baseY - diagonal.lift + kLowerRowDrop;
                y2 = baseY - right.lift;
                changed = (p.direction & kChangedBit) || (diagonal.direction & kChangedBit) ||
                          (right.direction & kChangedBit);
            } else {
                y0 = baseY - p.lift;
                y1 = baseY - below.lift + kLowerRowDrop;
                y2 = baseY - diagonal.lift + kLowerRowDrop;
                changed = (p.direction & kChangedBit) || (diagonal.direction & kChangedBit) ||
                          (below.direction & kChangedBit);
            }
            std::int32_t minY = y1 < y0 ? y1 : y0;
            std::int32_t maxY = y1 < y0 ? y0 : y1;
            if (y2 < minY) {
                minY = y2;
            }
            if (maxY < y2) {
                maxY = y2;
            }
            if (IsDirty(area, changed, x, minY, maxY)) {
                Terrains terrains;
                if (upper) {
                    SetUpUpper(r, f, p, right, diagonal, y1, y2, y0, t, rowIndex);
                    terrains = {p.terrain, diagonal.terrain, right.terrain};
                } else {
                    SetUpLower(r, f, p, below, diagonal, y0, y1, y2, t, rowIndex);
                    terrains = {below.terrain, p.terrain, diagonal.terrain};
                }
                const Texture texture = ChooseTexture(self, data, terrains, pair, upper, column, row);
                FillTriangle(f, r, texture, x);
            }
            if (upper) {
                ++column;
            }
            upper = !upper;
        }
        baseY += kRowHeight;
        ++row;
        if (oddRow) {
            ++firstColumn;
        }
        oddRow = !oddRow;
    }
}

void Unlock(CLandscapeSurface* self, void* pixels) {
    void* const surface = self->surface.simple.surface;
    const auto unlock = reinterpret_cast<UnlockFn>((*static_cast<void***>(surface))[kUnlockSlot]);
    if (S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(self, nullptr, unlock(surface, pixels),
                                                       texts::kDDUnlock.c_str()) == kSurfaceLost) {
        S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(self, nullptr, unlock(surface, pixels),
                                                      texts::kDDUnlock.c_str());
    }
}

void DrawRowsUnlockingOnException(const Frame& f) {
    __try {
        DrawRows(f);
    } __finally {
        if (AbnormalTermination()) {
            Unlock(f.self, f.pixels);
        }
    }
}

}  // namespace

void __fastcall CLandscapeSurface_RenderTerrain(CLandscapeSurface* self, void* edx, const DrawDataView* data);
using RenderTerrainFn = decltype(&CLandscapeSurface_RenderTerrain);

S3RE_HOOK(0x0054cbd0, CLandscapeSurface_RenderTerrain, RenderTerrainFn, Original_CLandscapeSurface_RenderTerrain,
          CLandscapeSurface_RenderTerrain);

// Purpose: draws the map's terrain (textured, lit triangles between the
// cell heights) into the landscape surface: the parts that scrolled into
// view and the cells that changed.
void __fastcall CLandscapeSurface_RenderTerrain(CLandscapeSurface* self, void* /*edx*/, const DrawDataView* data) {
    LockDesc desc;
    desc.size = sizeof(LockDesc);
    S3RE_CALL(kSurfaceLock, DirectX_CSurface_Lock)(self, nullptr, nullptr, &desc, kLockFlags);
    Frame f{self, data, desc.pixels, desc.pitch, 0};
    const auto rows = static_cast<std::uint32_t>(self->height - kHiddenBand);
    std::uint32_t gridY = static_cast<std::uint32_t>(data->grid_y);
    if (data->grid_y < 0) {
        gridY = gridY - kHiddenBand + static_cast<std::uint32_t>(self->height);
    }
    while (gridY >= rows) {
        gridY += static_cast<std::uint32_t>(kHiddenBand - self->height);
    }
    f.wrappedGridY = gridY;
    self->scroll_x = data->scroll_add_x + data->grid_x;
    self->scroll_y = data->scroll_add_y + data->grid_y;
    DrawRowsUnlockingOnException(f);
    Unlock(self, desc.pixels);
}

}  // namespace s3re::game
