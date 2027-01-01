// The minimap (g_minimapWidth x g_minimapWidth 16-bit pixels), recomputed one interleaved 1/64 per step by UpdateEnvironment;
// neighbouring slices are spread over the map.
//
// A pixel covers a rectangle of tiles. Its brightness comes from the fog level of the first tile. Depending on the minimap's
// options it then shows a settler in the rectangle (own, allied, enemy; thieves of other teams pass for the tile's owner), a
// border, a building, or else the owner's colour or the terrain's.

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Settler;
using layout::Tile;
using U = std::uint32_t;

Tile& TileAt(CGameData* world, U offset) { return TileAtOffset(world, offset); }

std::int32_t Team(CGameData* world, U player) { return (world->players + player)->team; }

struct Rgb {
    U a, b, c;  // the channels in the order of the scales at 0x7dfbac.. reversed (see Pack)
};

const U* PlayerColour(U owner) {
    const U index = g_playerColourIndex[owner];
    return &g_playerColours[index].c0;
}

// The packed pixel of a red, green and blue value.
U Pack(U esi, U edi, U ebx) {
    const auto* shifts = g_pixelFormat->shift;
    const auto* scales = g_pixelFormat->scale;
    return (((scales[0] * ebx) >> 8) << (shifts[0] & 31)) + (((scales[1] * edi) >> 8) << (shifts[1] & 31)) +
           (((scales[2] * esi) >> 8) << (shifts[2] & 31));
}

}  // namespace

// 0x4fb720: The colour of one minimap pixel: territory or terrain colour of the land it covers, darkened by the fog of
// war, with settlers, borders and buildings marked depending on the minimap options.
U CGameData::MinimapPixel(std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1) {
    U esi = 0;
    U edi = 0;
    U ebx = 0;
    const U origin = TileOffset(static_cast<U>(x0), static_cast<U>(y0));
    const Tile& t = TileAt(this, origin);
    const U level = t.draw_flags & 7u;
    const std::int32_t mode = g_minimapMode;
    const U local = static_cast<U>(local_player);
    // Visits the rectangle's tiles (rows y0..y1 outside, x0..x1 inside).
    auto scan = [&](auto visit) {
        if (y0 > y1) {
            return;
        }
        U row = origin;
        for (std::int32_t j = y1 - y0 + 1; j != 0; --j) {
            if (x0 <= x1) {
                U tile = row;
                for (std::int32_t i = x1 - x0 + 1; i != 0; --i) {
                    visit(TileAt(this, tile));
                    tile += kTileRowBytes;
                }
            }
            row += kTileBytes;
        }
    };
    auto teamColour = [&](U player, U own, U friendly) {
        if (player == local) {
            esi = edi = ebx = own;
        } else if (Team(this, player) == Team(this, local)) {
            edi = friendly;
            esi = 0;
            ebx = friendly;
        } else {
            edi = 0;
            esi = own;
            ebx = 0;
        }
    };

    if (mode == 0) {
        const U bright = static_cast<U>(static_cast<std::int32_t>(level << 8) / 7);
        if (bright == 0) {
            return Pack(esi, edi, ebx);
        }
        bool none = true;
        const std::int32_t settlers = g_minimapShowSettlers;
        if (settlers != 0 && level >= 3 && y0 <= y1) {
            scan([&](const Tile& tile) {
                if (none && tile.settler != 0) {
                    if (settlers == 2 || g_settlerTypeClass[Value(this->settlers[tile.settler].art)] != 0) {
                        esi = edi = ebx = 0;
                        none = false;
                    }
                }
            });
            if (!none) {
                return Pack(esi, edi, ebx);
            }
        }
        if (level >= 3 && g_minimapShowBuildings != 0 && (t.flags & 8) != 0) {
            const U* c = PlayerColour(t.owner);
            esi = ((c[0] >> 1) * bright) >> 8;
            edi = ((c[1] >> 1) * bright) >> 8;
            ebx = ((c[2] >> 1) * bright) >> 8;
        } else if (t.owner != 0xff) {
            const U* c = PlayerColour(t.owner);
            esi = (c[0] * bright) >> 8;
            edi = (c[1] * bright) >> 8;
            ebx = (c[2] * bright) >> 8;
        } else {
            esi = edi = ebx = (bright * 0x6e) >> 8;
        }
        return Pack(esi, edi, ebx);
    }

    const U bright = static_cast<U>(static_cast<std::int32_t>(((t.shade + 100u) * level) << 8) / 0x9b5);
    if (bright == 0) {
        return Pack(esi, edi, ebx);
    }
    bool none = true;
    const std::int32_t settlers = g_minimapShowSettlers;
    if (settlers != 0 && level >= 3) {
        if (y0 <= y1) {
            scan([&](const Tile& tile) {
                if (!none || tile.settler == 0) {
                    return;
                }
                const Settler& s = this->settlers[tile.settler];
                const bool hidden = s.art == SettlerType::Thief && (s.flags & 0x10) == 0;
                if (settlers != 2) {
                    if (g_settlerTypeClass[Value(s.art)] == 0) {
                        return;
                    }
                    if (hidden && Team(this, s.owner) != Team(this, local)) {
                        return;
                    }
                }
                U owner = s.owner;
                if (hidden && Team(this, local) != Team(this, owner)) {
                    owner = tile.owner == 0xff ? local : tile.owner;
                }
                teamColour(owner, 0xff, 0xdc);
                none = false;
            });
            if (!none) {
                return Pack(esi, edi, ebx);
            }
        }
    }
    if (y0 <= y1) {
        scan([&](const Tile& tile) {
            const std::uint8_t flags = tile.draw_flags;
            if ((flags & 7) >= 3 && none && (flags & 0x40) != 0) {
                teamColour(tile.owner, 0xa0, 0x8c);
                none = false;
            }
        });
        if (!none) {
            return Pack(esi, edi, ebx);
        }
    }
    if (g_minimapShowBuildings != 0 && (t.flags & 8) != 0) {
        return Pack(0, 0, 0);
    }
    U r = 0x32;
    U g = 0xc8;
    U b = 0x32;
    const std::uint8_t terrain = t.terrain;
    if (terrain < 0x10) {  // noqa-style: terrain values
        if ((t.flags & 0x80) != 0) {
            r = g = b = 0x82;
        } else {
            r = 0;
            g = 0;
            b = 0xff;
        }
    } else if (mode != 1) {
        if (terrain >= 0x30 && terrain <= 0x4f) {  // noqa-style: terrain values
            r = 0xff;
            g = 0xff;
            b = 0;
        } else if (terrain >= 0x90 && terrain <= 0x9f) {  // noqa-style: terrain values
            r = 0xa0;
            g = 0x50;
            b = 0;
        } else if (terrain >= 0x20 && terrain <= 0x2f) {  // noqa-style: terrain values
            r = g = b = 0x8c;
        } else if (terrain >= 0x80 && terrain <= 0x8f) {  // noqa-style: terrain values
            r = g = b = 0xc8;
        } else if (terrain >= 0x50 && terrain <= 0x5f) {  // noqa-style: terrain values
            r = 0x28;
            g = 0x78;
            b = 0xfa;
        }
    }
    esi = (bright * r) >> 8;
    edi = (bright * g) >> 8;
    ebx = (bright * b) >> 8;
    return Pack(esi, edi, ebx);
}

// 0x4fb520: Redraws one sixty-fourth of the minimap (spread evenly over it) from the current map state.
void CGameData::UpdateMinimapSlice(U slice) {
    auto width = [] { return static_cast<U>(g_minimapWidth); };
    const U scale = static_cast<U>(static_cast<std::int32_t>(map_size << 8) / static_cast<std::int32_t>(width()));
    g_minimapSliceDirty[slice] = 1;
    const U order = ((slice >> 1) & 8) + 2 * ((slice & 2) + 2 * ((slice & 4) + 8 * (slice & 1))) + ((slice >> 5) & 1) +
                    ((slice >> 2) & 2);
    U w = width();
    for (U r = (order >> 3) & 7, ry = r * scale; r < w; r += 8, ry += scale * 8) {
        for (U c = order & 7, cx = c * scale; c < w; c += 8, cx += scale * 8) {
            const U value = this->MinimapPixel(static_cast<std::int32_t>(cx >> 8), static_cast<std::int32_t>(ry >> 8),
                                               static_cast<std::int32_t>((cx + scale - 0x100) >> 8),
                                               static_cast<std::int32_t>((ry + scale - 0x100) >> 8));
            minimap[width() * r + c] = static_cast<std::uint16_t>(value);
            w = width();
        }
    }
}

S3RE_METHOD(0x004fb720, CGameData::MinimapPixel);
S3RE_METHOD(0x004fb520, CGameData::UpdateMinimapSlice);

// Recomputes the whole minimap at once (after loading, and when a minimap option changes).

namespace {

constexpr U kMinimapReady = 1;

std::int32_t Shift8(U value) { return static_cast<std::int32_t>(value) >> 8; }

}  // namespace

// 0x4fb650: Draws the whole minimap from the map, e.g. after loading a game or when the minimap mode changes.
U CGameData::BuildMinimap() {
    const auto rows = static_cast<std::int32_t>(g_minimapWidth);
    const U scale = static_cast<U>(static_cast<std::int32_t>(map_size << 8) / rows);
    if (rows <= 0) {
        minimap_ready = kMinimapReady;
        return scale;
    }
    std::int32_t r = 0;
    for (U ry = 0; r < static_cast<std::int32_t>(g_minimapWidth); ++r, ry += scale) {
        const std::int32_t top = Shift8(ry);
        const std::int32_t bottom = Shift8(ry + scale - 0x100);
        U cx = 0;
        for (std::int32_t c = 0; c < static_cast<std::int32_t>(g_minimapWidth); ++c, cx += scale) {
            const U value = MinimapPixel(Shift8(cx), top, Shift8(cx + scale - 0x100), bottom);
            minimap[static_cast<U>(g_minimapWidth) * static_cast<U>(r) + static_cast<U>(c)] =
                static_cast<std::uint16_t>(value);
        }
    }
    minimap_ready = kMinimapReady;
    return static_cast<U>(r);
}

S3RE_METHOD(0x004fb650, CGameData::BuildMinimap);

}  // namespace s3re::game
