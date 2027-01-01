// The minimap (g_minimapWidth x g_minimapWidth 16-bit pixels), recomputed one interleaved 1/64 per step by UpdateEnvironment;
// neighbouring slices are spread over the map.
//
// A pixel covers a rectangle of tiles. Its brightness comes from the fog level of the first tile. Depending on the minimap's
// options it then shows a settler in the rectangle (own, allied, enemy; thieves of other teams pass for the tile's owner), a
// border, a building, or else the owner's colour or the terrain's.

#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using layout::Settler;
using layout::Tile;

constexpr std::uint8_t kNoOwner = 0xff;

// Tile::draw_flags: how well the local player knows the tile (0 not at all .. 7), and the territory border.
constexpr std::uint8_t kSightLevel = 0x07;
constexpr std::uint8_t kBorder = 0x40;
constexpr std::uint32_t kInSight = 3;  // settlers, borders and the owners' buildings show from this level on

constexpr std::uint8_t kGreyWaterFlag = 0x80;   // Tile::flags of water that is drawn grey (what it means is not known)
constexpr std::uint8_t kThiefUncovered = 0x10;  // Settler::flags: a spell shows everybody who he is
constexpr std::int32_t kMinimapTerritory = 0;   // g_minimapMode: the owners' colours
constexpr std::int32_t kMinimapPlainTerrain = 1;  // the terrain, all land in one colour
constexpr std::int32_t kMinimapAllSettlers = 2;   // g_minimapShowSettlers: 1 = only soldiers and the like
constexpr std::uint32_t kUnitScale = 0x100;       // 8 fraction bits: brightness, tiles per pixel

struct Rgb {
    std::uint32_t red, green, blue;
};
constexpr Rgb kBlack{0, 0, 0};

Rgb Grey(std::uint32_t value) { return {value, value, value}; }

Rgb Scaled(const Rgb& colour, std::uint32_t brightness) {
    return {(colour.red * brightness) >> 8, (colour.green * brightness) >> 8, (colour.blue * brightness) >> 8};
}

Rgb PlayerColour(std::uint32_t player) {
    const ColourChannels& colour = g_playerColours[g_playerColourIndex[player]];
    return {colour.c0, colour.c1, colour.c2};
}

// The colour as a pixel of the screen.
std::uint16_t Pack(const Rgb& colour) {
    const PixelFormat& format = g_pixelFormat;
    auto channel = [&](std::uint32_t value, int index) {
        return ((format.scale[index] * value) >> 8) << (format.shift[index] & 31);
    };
    return static_cast<std::uint16_t>(channel(colour.blue, 0) + channel(colour.green, 1) + channel(colour.red, 2));
}

bool SameTeam(const CGameData* world, std::uint32_t a, std::uint32_t b) {
    return world->players[a].team == world->players[b].team;
}

// The mark of a settler or border: white or grey for the local player, cyan for his allies, red for his enemies.
Rgb MarkColour(const CGameData* world, std::uint32_t player, std::uint32_t own, std::uint32_t allied) {
    const auto local = static_cast<std::uint32_t>(world->local_player);
    if (player == local) {
        return Grey(own);
    }
    return SameTeam(world, player, local) ? Rgb{0, allied, allied} : Rgb{own, 0, 0};
}

Rgb TerrainColour(const Tile& tile, bool plain) {
    constexpr Rgb kLand{0x32, 0xc8, 0x32};
    const std::uint8_t terrainClass = tile.terrain & kTerrainClassMask;
    if (terrainClass == kTerrainClassWater) {
        return (tile.flags & kGreyWaterFlag) != 0 ? Grey(0x82) : Rgb{0, 0, 0xff};
    }
    if (plain) {
        return kLand;
    }
    switch (terrainClass) {
    case kTerrainClassShore:
    case kTerrainClassDesert: return {0xff, 0xff, 0};
    case kTerrainClassMud: return {0xa0, 0x50, 0};
    case kTerrainClassMountain: return Grey(0x8c);
    case kTerrainClassSnow: return Grey(0xc8);
    case kTerrainClassSwamp: return {0x28, 0x78, 0xfa};
    default: return kLand;
    }
}

// The tiles that a pixel covers.
struct TileRect {
    std::int32_t x0, y0, x1, y1;
};

// The pixel's column and row in tiles, and the tiles per pixel, all with 8 fraction bits.
TileRect RectOfPixel(std::uint32_t x, std::uint32_t y, std::uint32_t scale) {
    auto tile = [](std::uint32_t value) { return static_cast<std::int32_t>(value) >> 8; };
    return {tile(x), tile(y), tile(x + scale - kUnitScale), tile(y + scale - kUnitScale)};
}

std::uint32_t TilesPerPixel(const CGameData* world) {
    return world->map_size * kUnitScale / static_cast<std::uint32_t>(g_minimapWidth);
}

// The first tile of the rectangle, row by row, for which `test` holds; null if there is none.
template <typename Test>
const Tile* FindTile(CGameData* world, const TileRect& rect, Test test) {
    for (std::int32_t y = rect.y0; y <= rect.y1; ++y) {
        for (std::int32_t x = rect.x0; x <= rect.x1; ++x) {
            const Tile& tile =
                TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)));
            if (test(tile)) {
                return &tile;
            }
        }
    }
    return nullptr;
}

bool IsMasked(const Settler& settler) {
    return settler.art == SettlerType::Thief && (settler.flags & kThiefUncovered) == 0;
}

// Whether the tile holds a settler that the options want to see; for terrain colours without the other teams' thieves.
bool ShowsSettler(const CGameData* world, const Tile& tile, bool withForeignThieves) {
    if (tile.settler == 0) {
        return false;
    }
    if (g_minimapShowSettlers == kMinimapAllSettlers) {
        return true;
    }
    const Settler& settler = world->settlers[tile.settler];
    return g_settlerTypeClass[Value(settler.art)] != 0 &&
           (withForeignThieves || !IsMasked(settler) ||
            SameTeam(world, settler.owner, static_cast<std::uint32_t>(world->local_player)));
}

// The pixel in the owners' colours: settlers and never seen land are black.
Rgb TerritoryPixel(CGameData* world, const TileRect& rect, const Tile& tile) {
    constexpr std::uint32_t kNobodysGrey = 0x6e;
    const std::uint32_t level = tile.draw_flags & kSightLevel;
    const std::uint32_t brightness = level * kUnitScale / kSightLevel;
    if (level >= kInSight && g_minimapShowSettlers != 0 &&
        FindTile(world, rect, [&](const Tile& other) { return ShowsSettler(world, other, true); }) != nullptr) {
        return kBlack;
    }
    if (level >= kInSight && g_minimapShowBuildings != 0 && (tile.flags & layout::kTileBuildingFootprint) != 0) {
        const Rgb colour = PlayerColour(tile.owner);
        return Scaled({colour.red >> 1, colour.green >> 1, colour.blue >> 1}, brightness);
    }
    return Scaled(tile.owner != kNoOwner ? PlayerColour(tile.owner) : Grey(kNobodysGrey), brightness);
}

// The pixel in the colours of the terrain.
Rgb TerrainPixel(CGameData* world, const TileRect& rect, const Tile& tile) {
    constexpr std::uint32_t kShadeBase = 100;
    constexpr std::uint32_t kBrightest = 0x9b5;
    const std::uint32_t level = tile.draw_flags & kSightLevel;
    const std::uint32_t brightness = (tile.shade + kShadeBase) * level * kUnitScale / kBrightest;
    if (brightness == 0) {
        return kBlack;
    }
    if (level >= kInSight && g_minimapShowSettlers != 0) {
        const Tile* const found =
            FindTile(world, rect, [&](const Tile& other) { return ShowsSettler(world, other, false); });
        if (found != nullptr) {
            const auto local = static_cast<std::uint32_t>(world->local_player);
            const Settler& settler = world->settlers[found->settler];
            std::uint32_t player = settler.owner;
            if (IsMasked(settler) && !SameTeam(world, local, player)) {
                player = found->owner == kNoOwner ? local : found->owner;
            }
            return MarkColour(world, player, 0xff, 0xdc);
        }
    }
    const Tile* const border = FindTile(world, rect, [](const Tile& other) {
        return (other.draw_flags & kSightLevel) >= kInSight && (other.draw_flags & kBorder) != 0;
    });
    if (border != nullptr) {
        return MarkColour(world, border->owner, 0xa0, 0x8c);
    }
    if (g_minimapShowBuildings != 0 && (tile.flags & layout::kTileBuildingFootprint) != 0) {
        return kBlack;
    }
    return Scaled(TerrainColour(tile, g_minimapMode == kMinimapPlainTerrain), brightness);
}

// 0x4fb720: One pixel of the minimap.
std::uint16_t MinimapPixel(CGameData* world, const TileRect& rect) {
    const Tile& tile =
        TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(rect.x0), static_cast<std::uint32_t>(rect.y0)));
    return Pack(g_minimapMode == kMinimapTerritory ? TerritoryPixel(world, rect, tile)
                                                   : TerrainPixel(world, rect, tile));
}

}  // namespace

// 0x4fb520: Redraws one sixty-fourth of the minimap (spread evenly over it) from the current map state: one pixel of every
// 8 x 8, in an order that jumps about.
void CGameData::UpdateMinimapSlice(std::uint32_t slice) {
    const auto width = static_cast<std::uint32_t>(g_minimapWidth);
    const std::uint32_t scale = TilesPerPixel(this);
    g_minimapSliceDirty[slice] = 1;
    const std::uint32_t order = ((slice >> 1) & 8) + 2 * ((slice & 2) + 2 * ((slice & 4) + 8 * (slice & 1))) +
                                ((slice >> 5) & 1) + ((slice >> 2) & 2);
    for (std::uint32_t row = (order >> 3) & 7; row < width; row += 8) {
        for (std::uint32_t column = order & 7; column < width; column += 8) {
            minimap[width * row + column] = MinimapPixel(this, RectOfPixel(column * scale, row * scale, scale));
        }
    }
}

// 0x4fb650: Redraws the whole minimap, after loading and when one of its options changes.
void CGameData::BuildMinimap() {
    const auto width = static_cast<std::uint32_t>(g_minimapWidth);
    const std::uint32_t scale = TilesPerPixel(this);
    for (std::uint32_t row = 0; row < width; ++row) {
        for (std::uint32_t column = 0; column < width; ++column) {
            minimap[width * row + column] = MinimapPixel(this, RectOfPixel(column * scale, row * scale, scale));
        }
    }
    minimap_ready = 1;
}

S3RE_METHOD(0x004fb720, MinimapPixel);
S3RE_METHOD(0x004fb520, CGameData::UpdateMinimapSlice);
S3RE_METHOD(0x004fb650, CGameData::BuildMinimap);

}  // namespace s3re::game
