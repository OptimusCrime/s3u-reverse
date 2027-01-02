// Terrain changes made by settler jobs: the shade after a tile's height changes, and the making of a field (grain, rice or
// vines; terrain 0x16). A field needs grass all around; neighbours that are another kind of grass (0x12, 0x13, 0x18, or the
// worn path 0x1c) become plain grass on the way. Another terrain stops it at once, and the neighbours changed before stay
// changed.

#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace s3re::game {

namespace {

using layout::Tile;

constexpr std::uint32_t kStepX = kTileRowBytes;
constexpr std::uint32_t kStepY = kTileBytes;

}  // namespace

// 0x519670: Recomputes how light the tile and its six neighbours are drawn after the tile's height changed (e.g. while
// diggers level a building site).
void CGameData::UpdateShadeAround(std::uint32_t x, std::uint32_t y) {
    struct Step {
        std::int32_t dx, dy;
    };
    static constexpr Step kOrder[] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}};
    std::uint32_t shade = 0;
    for (const Step& step : kOrder) {
        const std::uint32_t tx = x + static_cast<std::uint32_t>(step.dx);
        const std::uint32_t ty = y + static_cast<std::uint32_t>(step.dy);
        shade = TileShade(tx, ty);
        TileAtOffset(this, TileOffset(tx, ty)).shade = static_cast<std::uint8_t>(shade);
    }
}

namespace {

bool IsGrassVariant(std::uint8_t terrain) {
    return terrain == kTerrainGrass18 || terrain == kTerrainGrass19 || terrain == kTerrainGrass24 ||
           terrain == kTerrainWornPath;
}

}  // namespace

// 0x51ba00: A farmer, rice farmer or winegrower turns a grass tile whose surroundings are all grass into a field
// (terrain 0x16), making the grass variants around it plain grass.
void CGameData::MakeFieldTile(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t tile = TileOffset(x, y);
    Tile& centre = TileAtOffset(this, tile);
    if (centre.terrain != kTerrainGrass && !IsGrassVariant(centre.terrain)) {
        return;
    }
    static constexpr std::uint32_t kNeighbours[] = {kStepX,      0u - kStepX,     kStepY,
                                                    0u - kStepY, kStepX + kStepY, 0u - kStepX - kStepY};
    std::uint32_t accepted = 0;
    for (std::uint32_t k = 1; k <= std::size(kNeighbours); ++k) {
        Tile& neighbour = TileAtOffset(this, tile + kNeighbours[k - 1]);
        const std::uint8_t terrain = neighbour.terrain;
        if (terrain == kTerrainGrass || terrain == kTerrainField) {
            accepted = k;
        }
        if (IsGrassVariant(terrain)) {
            neighbour.terrain = kTerrainGrass;
            neighbour.draw_flags |= layout::kTileDrawRedraw;
            accepted = k;
        } else if (accepted != k) {
            return;
        }
    }
    centre.terrain = kTerrainField;
    centre.draw_flags |= layout::kTileDrawRedraw;
}

S3RE_METHOD(0x00519670, CGameData::UpdateShadeAround);
S3RE_METHOD(0x0051ba00, CGameData::MakeFieldTile);

}  // namespace s3re::game
