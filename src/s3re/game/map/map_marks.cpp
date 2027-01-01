// Bulk writes along lines of the map: the diagonals of a symmetric random map, and the clearing of the sight (one eighth of
// the rows per call).

#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Tile;

constexpr std::uint32_t kSliceRows = 8;

std::uint32_t MapSize(CGameData* world) { return world->map_size; }

// Tile (x + dx, size - 1 - x - dy) next to the anti-diagonal.
Tile& AntiDiagonal(CGameData* world, std::uint32_t x, std::uint32_t dx, std::uint32_t dy) {
    return TileAtOffset(world, TileOffset(x + dx, MapSize(world) - 1 - x - dy));
}

void WriteDiagonals(CGameData* world, std::uint32_t flags, std::uint8_t value) {
    if ((flags & 1) != 0) {
        for (std::uint32_t i = 0; i < MapSize(world); ++i) {
            // Original: 0x6744b + i * 0x4818.
            TileAtOffset(world, TileOffset(i, i)).object = value;
        }
    }
    if ((flags & 2) != 0) {
        for (std::uint32_t i = 0; i < MapSize(world); ++i) {
            AntiDiagonal(world, i, 0, 0).object = value;
        }
        for (std::uint32_t i = 0; i < MapSize(world) - 1; ++i) {
            AntiDiagonal(world, i, 0, 1).object = value;
            AntiDiagonal(world, i, 1, 0).object = value;
        }
    }
}

}  // namespace

// 0x518d10: Map setup: marks the tiles along the map's diagonals (only the low byte of `flags` counts): bit 0 the diagonal
// (i, i), bit 1 the anti-diagonal and both lines next to it.
void CGameData::SetDiagonalTileByteB(std::uint32_t flags) { WriteDiagonals(this, flags & 0xff, 0xff); }

// 0x518dc0: Map setup: clears the diagonal marks set by SetDiagonalTileByteB.
void CGameData::ClearDiagonalTileByteB(std::uint32_t flags) { WriteDiagonals(this, flags & 0xff, 0); }

// 0x518ec0: Clears one field (probably a resource or effect value) in every eighth row of the map. The landscape update
// does one slice per step so the work is spread over time.
void CGameData::ClearSightSlice(std::uint32_t first) {
    if (first >= MapSize(this)) {
        return;
    }
    std::uint32_t x = 0;
    std::uint32_t row = TileOffset(0, first);
    for (std::uint32_t y = first; y < MapSize(this); y += kSliceRows) {
        std::uint32_t tile = row;
        for (x = 0; x < MapSize(this); ++x) {
            TileAtOffset(this, tile).sight = 0;
            tile += kTileRowBytes;
        }
        row += kSliceRows * kTileBytes;
    }
}

S3RE_METHOD(0x00518d10, CGameData::SetDiagonalTileByteB);
S3RE_METHOD(0x00518dc0, CGameData::ClearDiagonalTileByteB);
S3RE_METHOD(0x00518ec0, CGameData::ClearSightSlice);

}  // namespace s3re::game
