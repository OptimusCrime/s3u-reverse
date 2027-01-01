// CGameData::GenerateRandomMap: the random map generator, for map files with a random-map chunk; maps from files are built
// by the map loader instead. The phases, in order:
//
// 1. Start: SeedRandom(seed), map size and symmetry.
// 2. ResetTiles.
// 3. SeedCoarseHeights: every 64th tile gets a random height: within 64 tiles of the border < 120, within 128 tiles < 250,
//    further in 50..249.
// 4. RefineHeights: diamond-square style midpoint subdivision with steps 32, 16, ..., 1.
// 5. LowerHeights: height - 30, at least 0.
// 6. LogBorderErrors: logs every border tile with a height (none expected).
// 7. Mountains, only without symmetry: RaiseRidges (mapSize^2/16 random starts walk uphill marking ridge tiles 0x70 and
//    0xf0), MarkRidgeHeights; then SmoothRidgeSlopes. With symmetry: SmoothSlopes.
// 8. ClassifyTerrain: by height: 0 water (0), < 140 grass (0x10), < 190 class 0x20, else 0x80; ridge tiles 0x70 keep theirs.
// 9. Objects and scratch bytes (Tile::shade) cleared.
// 10. CarveStreams (4*mapSize^2 probes): streams 0x60..0x63 running downhill; then RemoveStrayStreamTiles.
// 11. ShapeTerrain: a fixed sequence of terrain passes (borders, beaches, mountain, desert, swamp... growth) and the diagonal
//     marks for symmetric maps.
// 12. PlaceObjects: trees, stones, decoration, then the mineral resources.
// 13. ScatterFish: water tiles get a random amount 0..15 with probability (65535-40000)/65536.
// 14. Symmetry: bit 1 mirrors the map through its centre (point symmetry), bit 0 across the diagonal x = y.
// 15. FinishTiles: terrain classes 0x00, 0x50, 0x70, 0x80 are blocked.
// 16. LogBorderErrors again, then BuildRegionsAndAreas.

#include "game/world/random.h"
#include "game/debug_log.h"
#include "game/enums/objects.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <vector>

namespace s3re::game {

namespace {

// Tile::shade is the scratch byte of the stream carving.
using layout::Tile;

constexpr std::uint8_t kRidge = 0x70;
constexpr std::uint8_t kRidgeLow = 0xf0;               // ridge tile that ends up lower (MarkRidgeHeights)
constexpr std::uint8_t kStream = kTerrainClassStream;  // .. + 3: after one, two and three streams joined it

// The six directions of the hex grid, 1..6 (index 0 unused): (1,0), (1,1), (0,1), (-1,0), (-1,-1), (0,-1).
constexpr std::int32_t kDx[7] = {0, 1, 1, 0, -1, -1, 0};
constexpr std::int32_t kDy[7] = {0, 0, 1, 1, 0, -1, -1};

std::int32_t MapSize(CGameData* world) { return static_cast<std::int32_t>(world->map_size); }

// The symmetry argument of GenerateRandomMap.
std::uint32_t Symmetry(CGameData* world) { return static_cast<std::uint32_t>(world->random_map_symmetry); }

// Tile (x, y), wrapping (some passes read and write tiles just outside the map).
Tile& TileAt(CGameData* world, std::int32_t x, std::int32_t y) {
    return TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)));
}

std::uint8_t& Height(CGameData* world, std::int32_t x, std::int32_t y) { return TileAt(world, x, y).height; }
std::uint8_t& Scratch(CGameData* world, std::int32_t x, std::int32_t y) { return TileAt(world, x, y).shade; }
std::uint8_t& Terrain(CGameData* world, std::int32_t x, std::int32_t y) { return TileAt(world, x, y).terrain; }
std::uint8_t& Object(CGameData* world, std::int32_t x, std::int32_t y) { return TileAt(world, x, y).object; }

// lo + ((Random & 0xffff) * span) / 65536, signed 32-bit, truncated toward
// zero; the caller stores the low byte.
std::int32_t RandomBetween(CGameData* world, std::int32_t lo, std::int32_t span) {
    const auto product = static_cast<std::int32_t>(world->Random() * static_cast<std::uint32_t>(span));
    return lo + product / 65536;
}

// For every row y of [first, last) (outer) and column x of [first, last)
// (inner); `last` is re-evaluated after every tile.
template <typename Last, typename Visit>
void ForEachTile(std::int32_t first, Last last, Visit visit) {
    for (std::int32_t y = first; y < last(); ++y) {
        for (std::int32_t x = first; x < last(); ++x) {
            visit(x, y);
        }
    }
}

// --- 1, 2: start ---------------------------------------------------------

void ResetTiles(CGameData* world) {
    ForEachTile(
        0, [&] { return MapSize(world); },
        [&](std::int32_t x, std::int32_t y) {
            Tile& tile = TileAt(world, x, y);
            tile.height = 0;
            tile.terrain = 0;
            tile.shade = 0x1f;
            tile.draw_flags = 0;
            tile.flags = 0;
            tile.settler = 0;
            tile.object_number = 0;
            tile.search_mark = 0;
            tile.walk_region = 0;
            tile.area = 0;
            tile.wide_region = 0;
            tile.owner = 0xff;
            tile.seen_object = 0;
            tile.object = 0;
            tile.resources = 0;
            tile.traffic = 0;
        });
}

// --- 3..6: heights ---------------------------------------------------------

void SeedCoarseHeights(CGameData* world) {
    for (std::int32_t y = 64; y < MapSize(world); y += 64) {
        for (std::int32_t x = 64; x < MapSize(world); x += 64) {
            const std::int32_t size = MapSize(world);
            const auto within = [&](std::int32_t margin) {
                return x < margin || x > size - margin || y < margin || y > size - margin;
            };
            std::int32_t height;
            if (within(0x41)) {
                height = RandomBetween(world, 0, 120);
            } else if (within(0x81)) {
                height = RandomBetween(world, 0, 250);
            } else {
                height = RandomBetween(world, 50, 200);
            }
            Height(world, x, y) = static_cast<std::uint8_t>(height);
        }
    }
}

// One subdivision step of `step`: for every square (x0, y0)..(x2, y2) of
// side 2*step (x2, y2 clamped to mapSize-1 when they hit mapSize), three new
// points get a random height around the mean of the square's corner (x0, y0)
// and one other corner, within +-step*110/64 clamped to 0..255:
//   0: (xm, y0) from (x2, y0); 1: (x0, ym) from (x0, y2); 2: (xm, ym) from
//   (x2, y2).
// Points on the map border get 0 (the 0 range): point 0 when y0 == 0, or for
// steps <= 16 when x0 == 0 or x2 is the last column; point 1 symmetrically;
// point 2 for steps <= 16 when any of its square's sides is on the border.
void RefineStep(CGameData* world, std::int32_t step) {
    for (std::int32_t y0 = 0; y0 < MapSize(world); y0 += 2 * step) {
        for (std::int32_t x0 = 0; x0 < MapSize(world); x0 += 2 * step) {
            const std::int32_t x2 = x0 + 2 * step;
            const std::int32_t y2 = y0 + 2 * step;
            const std::int32_t xm = x2 - step;
            const std::int32_t ym = y2 - step;
            const std::int32_t size = MapSize(world);
            const std::int32_t x2c = x2 == size ? size - 1 : x2;
            const std::int32_t y2c = y2 == size ? size - 1 : y2;
            for (int point = 0; point < 3; ++point) {
                std::int32_t corner;
                std::int32_t tx;
                std::int32_t ty;
                bool zero;
                const bool small = step <= 16;
                if (point == 0) {
                    corner = Height(world, x2c, y0);
                    tx = xm;
                    ty = y0;
                    zero = ((x0 == 0 || x2c == MapSize(world) - 1) && small) || y0 == 0;
                } else if (point == 1) {
                    corner = Height(world, x0, y2c);
                    tx = x0;
                    ty = ym;
                    zero = ((y0 == 0 || y2c == MapSize(world) - 1) && small) || x0 == 0;
                } else {
                    corner = Height(world, x2c, y2c);
                    tx = xm;
                    ty = ym;
                    zero = small && (x0 == 0 || x2c == MapSize(world) - 1 || y0 == 0 || y2c == MapSize(world) - 1);
                }
                std::int32_t lo = 0;
                std::int32_t hi = 0;
                if (!zero) {
                    const std::int32_t mean = (Height(world, x0, y0) + corner) >> 1;
                    const auto spread = static_cast<std::int32_t>(static_cast<std::uint32_t>(step) * 110 >> 6);
                    lo = mean - spread;
                    hi = mean + spread;
                    if (lo < 0) {
                        lo = 0;
                    }
                    if (hi > 0xff) {
                        hi = 0xff;
                    }
                }
                Height(world, tx, ty) = static_cast<std::uint8_t>(RandomBetween(world, lo, hi - lo));
            }
        }
    }
}

void RefineHeights(CGameData* world) {
    for (std::int32_t step = 32; step >= 1; step >>= 1) {
        RefineStep(world, step);
    }
}

void LowerHeights(CGameData* world) {
    ForEachTile(
        0, [&] { return MapSize(world); },
        [&](std::int32_t x, std::int32_t y) {
            std::uint8_t& height = Height(world, x, y);
            height = height < 31 ? 0 : static_cast<std::uint8_t>(height - 30);
        });
}

// The map border must be at height 0; violations are only logged.
void LogBorderErrors(CGameData* world) {
    for (std::int32_t i = 0; i < MapSize(world); ++i) {
        const std::uint8_t top = Height(world, i, 0);
        if (top != 0) {
            DebugLog(texts::kErrorTop, i, 0, static_cast<std::uint32_t>(top));
        }
        const std::int32_t bottomSize = MapSize(world);
        const std::uint8_t bottom = Height(world, i, bottomSize - 1);
        if (bottom != 0) {
            DebugLog(texts::kErrorBottom, i, bottomSize - 1, static_cast<std::uint32_t>(bottom));
        }
        const std::uint8_t left = Height(world, 0, i);
        if (left != 0) {
            DebugLog(texts::kErrorLeft, 0, i, static_cast<std::uint32_t>(left));
        }
        const std::int32_t rightSize = MapSize(world);
        const std::uint8_t right = Height(world, rightSize - 1, i);
        if (right != 0) {
            DebugLog(texts::kErrorRight, rightSize - 1, i, static_cast<std::uint32_t>(right));
        }
    }
}

// --- 7: mountain ridges ------------------------------------------------------

// A ridge walker: starts at a peak and climbs along the slope, marking the
// tiles it passes as ridge (0x70) or as "lower ridge" (0xf0). `state` is the
// direction it currently follows (1..4); a step either ends the iteration or
// continues at once with the next state's step ("chain").
struct RidgeWalker {
    CGameData* world;
    std::int32_t x;
    std::int32_t y;
    int state;
    bool stopped;

    std::int32_t H(std::int32_t dx, std::int32_t dy) const { return Height(world, x + dx, y + dy); }
    std::uint8_t& T(std::int32_t dx, std::int32_t dy) const { return Terrain(world, x + dx, y + dy); }
    bool Room(std::int32_t dx, std::int32_t dy) const {
        return world->HasAtMostTwoRidgeNeighbours(static_cast<std::uint32_t>(x + dx),
                                                  static_cast<std::uint32_t>(y + dy));
    }

    enum class Next { kEnd, kChain };

    Next Stop() {
        stopped = true;
        return Next::kEnd;
    }

    // The shared middle of states 2 and 3: `a` = fall from here to the
    // neighbour, `b` = fall from the neighbour on; a steep enough first fall
    // marks the neighbour low (state `lowState`, `lowNext`), a steeper second
    // fall marks it as ridge and moves (`move`, state `ridgeState`,
    // `ridgeNext`). Returns kEnd with stopped set when neither applies.
    template <typename Move>
    Next Fork(std::int32_t a, std::int32_t b, std::uint8_t& mark, int lowState, Next lowNext, int ridgeState,
              Next ridgeNext, Move move) {
        if (b <= a) {
            if (a > 5) {
                mark = kRidgeLow;
                state = lowState;
                return lowNext;
            }
            if (b < a) {
                return Stop();
            }
        }
        if (b > 5) {
            mark = kRidge;
            move();
            state = ridgeState;
            return ridgeNext;
        }
        return Stop();
    }

    // First walk: towards -x / +y.
    Next StepFirst() {
        switch (state) {
        case 4:
            if (H(-1, -1) - H(-1, 0) > 5 && Room(-1, -1)) {
                T(-1, -1) = kRidge;
                --x;
                --y;
                state = 3;
                return Next::kChain;
            }
            return Stop();
        case 3: {
            if (!Room(-1, 0)) {
                return Stop();
            }
            const std::int32_t side = H(-1, 0);
            return Fork(H(0, 0) - side, side - H(0, 1), T(-1, 0), 4, Next::kEnd, 2, Next::kChain, [&] { --x; });
        }
        case 2: {
            if (!Room(0, 1)) {
                return Stop();
            }
            const std::int32_t side = H(0, 1);
            return Fork(H(0, 0) - side, side - H(1, 1), T(0, 1), 3, Next::kEnd, 1, Next::kChain, [&] { ++y; });
        }
        case 1:
            if (H(0, 0) - H(1, 1) <= 5 || !Room(1, 1)) {
                return Stop();
            }
            T(1, 1) = kRidgeLow;
            state = 2;
            return Next::kEnd;
        default: return Next::kEnd;
        }
    }

    // Second walk: towards +x / -y.
    Next StepSecond() {
        switch (state) {
        case 4:
            if (H(0, 0) - H(0, 1) <= 5 || !Room(0, 1)) {
                return Stop();
            }
            T(0, 1) = kRidgeLow;
            state = 3;
            return Next::kChain;
        case 3: {
            if (!Room(1, 1)) {
                return Stop();
            }
            const std::int32_t side = H(1, 1);
            // Marks (x+1, y) but moves diagonally to (x+1, y+1).
            return Fork(H(0, 0) - side, side - H(0, 1), T(1, 1), 2, Next::kChain, 4, Next::kEnd, [&] { ++x, ++y; });
        }
        case 2: {
            if (!Room(1, 0)) {
                return Stop();
            }
            const std::int32_t side = H(1, 0);
            return Fork(H(0, 0) - side, side - H(1, 1), T(1, 0), 1, Next::kChain, 3, Next::kEnd, [&] { ++x; });
        }
        case 1:
            if (H(0, -1) - H(1, 0) <= 5 || !Room(0, -1)) {
                return Stop();
            }
            T(0, -1) = kRidge;
            --y;
            state = 2;
            return Next::kEnd;
        default: return Next::kEnd;
        }
    }
};

void WalkRidge(CGameData* world, std::int32_t x0, std::int32_t y0) {
    for (int walk = 0; walk < 2; ++walk) {
        RidgeWalker walker{world, x0, y0, 3, false};
        do {
            while ((walk == 0 ? walker.StepFirst() : walker.StepSecond()) == RidgeWalker::Next::kChain) {
            }
            const std::uint8_t height = Height(world, walker.x, walker.y);
            if (height < 30 || height > 100) {
                break;
            }
        } while (!walker.stopped);
    }
}

std::int32_t RidgeStarts(CGameData* world) { return MapSize(world) * MapSize(world) / 16; }

// mapSize^2/16 random tiles; a tile at height 31..99 that is more than 10
// above its neighbour (x, y+1) and has no ridge near it becomes a peak: it
// and (x, y+1) are marked and two walks start from it.
void RaiseRidges(CGameData* world) {
    for (std::int32_t start = 0; start < RidgeStarts(world); ++start) {
        const std::int32_t x =
            static_cast<std::int32_t>(world->Random() * static_cast<std::uint32_t>(MapSize(world)) - 2) / 65536 + 1;
        const std::int32_t y =
            static_cast<std::int32_t>(world->Random() * static_cast<std::uint32_t>(MapSize(world) - 3)) / 65536 + 1;
        const std::uint8_t height = Height(world, x, y);
        if (height - 10 <= Height(world, x, y + 1) || height <= 30 || height >= 100 ||
            !world->IsClearOfRidgesNearby(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y))) {
            continue;
        }
        Terrain(world, x, y) = kRidge;
        Terrain(world, x, y + 1) = kRidgeLow;
        WalkRidge(world, x, y);
    }
}

// Ridge tiles are raised by 8, low ridge tiles become ridge tiles 8 lower
// (x, y in [1, mapSize-1)).
void MarkRidgeHeights(CGameData* world) {
    ForEachTile(
        1, [&] { return MapSize(world) - 1; },
        [&](std::int32_t x, std::int32_t y) {
            std::uint8_t& terrain = Terrain(world, x, y);
            std::uint8_t& height = Height(world, x, y);
            if (terrain == kRidge) {
                height = static_cast<std::uint8_t>(height + 8);
            }
            if (terrain == kRidgeLow) {
                terrain = kRidge;
                height = static_cast<std::uint8_t>(height - 8);
            }
        });
}

bool IsRidge(CGameData* world, std::int32_t x, std::int32_t y) { return Terrain(world, x, y) == kRidge; }

// Repeats until nothing changes: limits the rise from (x, y) to (x, y+1) and
// to (x+1, y+1) to 5, and lets (x, y) drop to at most 7 (23 where the four
// tiles around the pair are ridge) above them. `base` is the height of
// (x, y) before the step.
void SmoothRidgeSlopes(CGameData* world) {
    bool changed;
    do {
        changed = false;
        ForEachTile(
            1, [&] { return MapSize(world) - 1; },
            [&](std::int32_t x, std::int32_t y) {
                const std::int32_t base = Height(world, x, y);
                const auto limit = [&](std::int32_t nx, std::int32_t ny, bool ridge) {
                    std::uint8_t& height = Height(world, nx, ny);
                    if (height > base + 5) {
                        height = static_cast<std::uint8_t>(base + 5);
                        changed = true;
                    }
                    const std::int32_t fall = ridge ? 0x17 : 7;
                    if (height < base - fall) {
                        Height(world, x, y) = static_cast<std::uint8_t>(height + fall);
                        changed = true;
                    }
                };
                limit(x, y + 1,
                      IsRidge(world, x, y) && IsRidge(world, x, y + 1) && IsRidge(world, x - 1, y) &&
                          IsRidge(world, x + 1, y + 1));
                limit(x + 1, y + 1,
                      IsRidge(world, x, y) && IsRidge(world, x + 1, y + 1) && IsRidge(world, x, y + 1) &&
                          IsRidge(world, x + 1, y));
            });
    } while (changed);
}

// Symmetric maps: repeats until nothing changes: (x, y+1), (x+1, y+1) and (x+1, y) may rise at most 5 above (x, y); a
// neighbour more than 5 below lifts (x, y) to 5 above it, except (x+1, y), which lifts itself by 5 (as in the original).
void SmoothSlopes(CGameData* world) {
    bool changed;
    do {
        changed = false;
        ForEachTile(
            1, [&] { return MapSize(world) - 1; },
            [&](std::int32_t x, std::int32_t y) {
                const std::int32_t base = Height(world, x, y);
                const auto limit = [&](std::int32_t nx, std::int32_t ny, std::uint8_t& lifted) {
                    std::uint8_t& height = Height(world, nx, ny);
                    if (height > base + 5) {
                        height = static_cast<std::uint8_t>(base + 5);
                        changed = true;
                    }
                    if (height < base - 5) {
                        lifted = static_cast<std::uint8_t>(height + 5);
                        changed = true;
                    }
                };
                limit(x, y + 1, Height(world, x, y));
                limit(x + 1, y + 1, Height(world, x, y));
                limit(x + 1, y, Height(world, x + 1, y));
            });
    } while (changed);
}

// --- 8: terrain from heights ------------------------------------------------

// x, y in [1, mapSize-1).
void ClassifyTerrain(CGameData* world) {
    ForEachTile(
        1, [&] { return MapSize(world) - 1; },
        [&](std::int32_t x, std::int32_t y) {
            std::uint8_t& terrain = Terrain(world, x, y);
            if (terrain == kRidge) {
                return;
            }
            const std::uint8_t height = Height(world, x, y);
            if (height == 0) {
                terrain = kTerrainClassWater;
            } else if (height < 140) {
                terrain = kTerrainGrass;
            } else {
                terrain = height < 190 ? kTerrainClassMountain : kTerrainClassSnow;
            }
        });
}

void ClearObjectsAndScratch(CGameData* world) {
    ForEachTile(0, [&] { return MapSize(world); }, [&](std::int32_t x, std::int32_t y) { Object(world, x, y) = 0; });
    ForEachTile(0, [&] { return MapSize(world); }, [&](std::int32_t x, std::int32_t y) { Scratch(world, x, y) = 0; });
}

// --- 10: streams -------------------------------------------------------------

bool StreamCanEnter(CGameData* world, std::int32_t x, std::int32_t y) {
    return Terrain(world, x, y) == kTerrainGrass &&
           world->IsUnshadedAround(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
}

std::int32_t NextHexDirection(std::int32_t direction) { return direction + 1 > 6 ? direction - 5 : direction + 1; }

// Counts the tiles of the 9x9 square around (x, y) for which `test` holds.
template <typename Test>
std::int32_t CountAround(std::int32_t x, std::int32_t y, Test test) {
    std::int32_t count = 0;
    for (std::int32_t ax = x - 4; ax <= x + 4; ++ax) {
        for (std::int32_t ay = y - 4; ay <= y + 4; ++ay) {
            if (test(ax, ay)) {
                ++count;
            }
        }
    }
    return count;
}

// The scratch byte holds, on a finished stream, the direction towards its source plus 1 (2..7), kSourceMark at a source and
// source + 6 where a stream joins another; while a stream is being traced it holds kTraced.
constexpr std::uint8_t kTraced = 1;
constexpr std::uint8_t kSourceMark = 14;

std::int32_t Opposite(std::int32_t direction) { return direction > 3 ? direction - 3 : direction + 3; }

// The direction of a stream's first step: to the highest neighbour it can enter; 0: none.
std::int32_t FirstDirection(CGameData* world, std::int32_t x, std::int32_t y) {
    std::int32_t best = 0;
    for (std::int32_t d = 1; d <= 6; ++d) {
        const std::int32_t nx = x + kDx[d];
        const std::int32_t ny = y + kDy[d];
        if (StreamCanEnter(world, nx, ny) &&
            (best == 0 || Height(world, x + kDx[best], y + kDy[best]) < Height(world, nx, ny))) {
            best = d;
        }
    }
    return best;
}

// Traces a stream from (x, y), marking its tiles; returns its length. Each step scores the three directions ahead (the last
// one, its left and right neighbours; the same direction at most three times in a row) by the slope around the candidate
// and takes the best positive score.
std::int32_t TraceStream(CGameData* world, std::int32_t x, std::int32_t y, std::int32_t direction) {
    std::int32_t length = 1;
    std::int32_t lastDirection = 0;
    std::int32_t run = 0;
    std::int32_t bonus = 2;
    for (;;) {
        x += kDx[direction];
        y += kDy[direction];
        std::int32_t d = direction == 1 ? 6 : direction - 1;
        std::int32_t next = 0;
        std::int32_t top = 0;
        for (int candidate = 0; candidate < 3; ++candidate) {
            const std::int32_t nx = x + kDx[d];
            const std::int32_t ny = y + kDy[d];
            std::int32_t score = 0;
            if ((run < 3 || d != lastDirection) && StreamCanEnter(world, nx, ny)) {
                const std::int32_t here = Height(world, nx, ny);
                if (Height(world, x, y) - here <= 1) {
                    for (std::int32_t e = 1; e <= 6; ++e) {
                        score += Height(world, nx + kDx[e], ny + kDy[e]) - here + bonus;
                    }
                }
            }
            if (score > top) {
                top = score;
                next = d;
            }
            d = NextHexDirection(d);
        }
        ++length;
        Scratch(world, x, y) = kTraced;
        if (next == 0) {
            return length;
        }
        bonus = std::min(Height(world, x + kDx[next], y + kDy[next]) - Height(world, x, y) + 1, 2);
        run = lastDirection == next ? run + 1 : 1;
        lastDirection = next;
        direction = next;
    }
}

// Walks the traced tiles again from the start: the stream becomes stream terrain with its directions, or, when too short
// (`keep` false), is erased but for its start's mark.
void FinishStream(CGameData* world, std::int32_t x, std::int32_t y, bool joining, bool keep) {
    std::int32_t from = 0;
    for (;;) {
        std::uint8_t& scratch = Scratch(world, x, y);
        if (keep) {
            Terrain(world, x, y) = kStream;
            if (from != 0) {
                scratch = static_cast<std::uint8_t>(Opposite(from) + 1);
            } else if (!joining) {
                scratch = kSourceMark;
            } else {
                scratch = static_cast<std::uint8_t>(scratch + 6);
            }
        } else if (from != 0) {
            scratch = 0;
        }
        std::int32_t next = 0;
        for (std::int32_t e = 1; e <= 6; ++e) {
            if (Scratch(world, x + kDx[e], y + kDy[e]) == kTraced) {
                next = e;
            }
        }
        if (next == 0) {
            return;
        }
        x += kDx[next];
        y += kDy[next];
        from = next;
    }
}

// Follows a stream that another one joined back to its source: it gets wider (kStream .. + 3).
void WidenStream(CGameData* world, std::int32_t x, std::int32_t y) {
    for (;;) {
        std::uint8_t& terrain = Terrain(world, x, y);
        if (terrain >= kStream && terrain < kStream + 3) {
            ++terrain;
        }
        const std::int32_t scratch = Scratch(world, x, y);
        if (scratch < 2 || scratch > kSourceMark) {
            Object(world, x, y) = 1;
        }
        if (scratch < 2 || scratch >= kSourceMark) {
            return;
        }
        const std::int32_t back = scratch - 1 > 6 ? scratch - 7 : scratch - 1;
        x += kDx[back];
        y += kDy[back];
    }
}

// One stream from (x, y): a stream is joined there, or the tile is water with enough water around it. A joining stream needs
// 7 tiles, a new one 16.
void CarveStream(CGameData* world, std::int32_t x, std::int32_t y) {
    const bool joining = Scratch(world, x, y) >= 2;
    if (Terrain(world, x, y) != 0 && !joining) {
        return;
    }
    constexpr std::int32_t kWaterNeeded = 25;
    const auto isWater = [&](std::int32_t ax, std::int32_t ay) { return Terrain(world, ax, ay) < kTerrainGrass; };
    if (!joining && CountAround(x, y, isWater) <= kWaterNeeded) {
        return;
    }

    // (The joined tile's own mark must not keep the stream away from it.)
    const std::uint8_t saved = Scratch(world, x, y);
    if (joining) {
        Scratch(world, x, y) = 0;
    }
    const std::int32_t first = FirstDirection(world, x, y);
    Scratch(world, x, y) = saved;
    if (first == 0) {
        return;
    }
    if (CountAround(x, y, [&](std::int32_t ax, std::int32_t ay) { return Scratch(world, ax, ay) >= 8; }) != 0) {
        return;
    }
    if (!joining) {
        Scratch(world, x, y) = kTraced;
    }

    const std::int32_t minimumLength = joining ? 7 : 16;
    const bool longEnough = TraceStream(world, x, y, first) >= minimumLength;
    FinishStream(world, x, y, joining, longEnough);
    if (joining && longEnough) {
        WidenStream(world, x, y);
    }
}

// 4*mapSize^2 probes at positions p = 0, 151, 302, ... (mod mapSize^2),
// tile (p % mapSize, p / mapSize); probes 8 tiles or more from the border
// start a stream with probability 2000/65536.
void CarveStreams(CGameData* world) {
    std::int32_t position = 0;
    for (std::int32_t probe = 0; probe < MapSize(world) * MapSize(world) * 4; ++probe) {
        const std::int32_t size = MapSize(world);
        const std::int32_t area = size * size;
        const std::int32_t y = position / size;
        const std::int32_t x = position - size * y;
        position += 0x97;
        if (position >= area) {
            position -= area;
        }
        if (x < 8 || x > size - 8 || y < 8 || y > size - 8 || world->Random() >= 2000) {
            continue;
        }
        CarveStream(world, x, y);
    }
}

// A stream tile next to anything but stream, grass (0x10), 0x30 or water
// (0) on the map (offset table entries 1..6) turns back into grass.
void RemoveStrayStreamTiles(CGameData* world) {
    ForEachTile(
        0, [&] { return MapSize(world); },
        [&](std::int32_t x, std::int32_t y) {
            std::uint8_t& terrain = Terrain(world, x, y);
            if ((terrain & 0xf0) != kStream) {
                return;
            }
            bool foreign = false;
            for (std::uint32_t entry = 1; entry <= 6; ++entry) {
                const std::int32_t nx = x + world->offsets[entry].dx;
                const std::int32_t ny = y + world->offsets[entry].dy;
                if (!world->IsOnMap(static_cast<std::uint32_t>(nx), static_cast<std::uint32_t>(ny))) {
                    continue;
                }
                const std::uint8_t other = Terrain(world, nx, ny);
                const bool stream = other >= kStream && other <= kStream + 3;
                if (!stream && other != kTerrainGrass && other != kTerrainShore && other != kTerrainClassWater) {
                    foreign = true;
                }
            }
            if (foreign) {
                terrain = kTerrainGrass;
            }
        });
}

// --- 11, 12: fixed terrain passes and objects --------------------------------

// Values only used while the passes run.
constexpr std::uint32_t kShoreMark = 0xff;
constexpr std::uint32_t kOuterShoreMark = 0xfe;

// Two rings at the edge of a landscape, where it borders on `neighbour`: its outermost tiles, then those next to them.
void AddEdge(CGameData* world, std::uint32_t landscape, std::uint32_t neighbour, std::uint32_t outer,
             std::uint32_t inner) {
    world->ReplaceTerrainNextTo(landscape, neighbour, outer);
    world->ReplaceTerrainNextTo(landscape, outer, inner);
}

struct Sowing {
    std::uint32_t density;
    int steps;  // the seeds grow by this many tiles
};

// A landscape on the grass: seeds away from the grass's edge, grown evenly and then at random.
void GrowLandscape(CGameData* world, std::uint32_t landscape, std::initializer_list<Sowing> sowings) {
    world->MarkTerrainEdge(kTerrainGrass);
    for (const Sowing& sowing : sowings) {
        world->ScatterTerrainNear(kTerrainGrass, landscape, sowing.density);
        for (int i = 0; i < sowing.steps; ++i) {
            world->ExpandTerrain(landscape, kTerrainGrass);
        }
    }
    world->ReplacePlaceholderTerrain(kTerrainGrass);
    for (const std::uint32_t percent : {80u, 60u, 40u, 20u}) {
        world->GrowTerrain(landscape, kTerrainGrass, percent);
    }
}

// Shores, the edges of the mountains and the water's depths, then deserts, swamps, mud and a second kind of grass.
void ShapeTerrain(CGameData* world) {
    constexpr std::uint32_t kWater = kTerrainClassWater;
    constexpr std::uint32_t kMountainFoot = 0x11;
    constexpr std::uint32_t kMountainEdge = 0x21;
    constexpr std::uint32_t kMountainVariant = 0x22;
    constexpr std::uint32_t kDeepestWater = 7;

    world->ReplaceTerrainNextTo(kWater, kTerrainGrass, kShoreMark);
    world->ReplaceTerrainNextTo(kTerrainGrass, kShoreMark, kOuterShoreMark);
    world->ReplaceTerrainType(kShoreMark, kTerrainShore);
    world->ReplaceTerrainType(kOuterShoreMark, kTerrainShore);
    AddEdge(world, kTerrainClassMountain, kTerrainGrass, kMountainFoot, kMountainEdge);
    AddEdge(world, kTerrainClassSnow, kTerrainClassMountain, kTerrainSnowyMountain, kTerrainSnowEdge);
    // The water gets deeper by a step a ring: 0 at the shore, 1.. further out.
    world->ReplaceTerrainNextTo(kWater, kTerrainShore, kShoreMark);
    world->ReplaceTerrainNextTo(kWater, kShoreMark, 1);
    for (std::uint32_t depth = 1; depth <= 5; ++depth) {
        world->ReplaceTerrainNextTo(kWater, depth, depth + 1);
    }
    world->ReplaceTerrainType(kWater, kDeepestWater);
    world->ReplaceTerrainType(kShoreMark, kWater);

    GrowLandscape(world, kTerrainClassDesert, {{2, 5}, {1, 6}});
    AddEdge(world, kTerrainClassDesert, kTerrainGrass, kTerrainDesertGrass, kTerrainDesertEdge);
    GrowLandscape(world, kTerrainClassSwamp, {{1, 2}, {1, 2}, {1, 1}});
    AddEdge(world, kTerrainClassSwamp, kTerrainGrass, kTerrainSwampyGrass, kTerrainSwampEdge);
    GrowLandscape(world, kTerrainClassMud, {{1, 3}, {1, 3}});
    AddEdge(world, kTerrainClassMud, kTerrainGrass, kTerrainMuddyGrass, kTerrainMudEdge);
    GrowLandscape(world, kTerrainGrass24, {{3, 2}, {2, 2}, {1, 3}});

    const std::uint32_t symmetry = Symmetry(world);
    if (symmetry != 0) {
        world->MarkDiagonals(symmetry);
    }
    world->ScatterTerrainNear(kTerrainGrass, kTerrainGrass18, 2);
    world->ScatterTerrainNear(kTerrainGrass, kTerrainGrass19, 2);
    world->ScatterTerrainNear(kTerrainClassMountain, kMountainVariant, 2);
}

struct ObjectRule {
    std::uint8_t required;
    std::uint8_t object;
    std::uint8_t density;
    std::uint8_t blockMode;
    std::uint8_t extra;
};

// ScatterObjects calls, in order (required terrain, object, density, block mode, extra).
constexpr ObjectRule kObjectsBeforeGroups[] = {
    {kTerrainGrass, kObjectFirstBigStone, 1, 2, 1},
    {kTerrainGrass, kObjectFirstBigStone + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBigStone + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBigStone + 3, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBigStone + 4, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBigStone + 5, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBigStone + 6, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBigStone + 7, 1, 0, 0},
    {kTerrainGrass, kObjectFirstMediumStone, 1, 0, 0},
    {kTerrainGrass, kObjectFirstMediumStone + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstMediumStone + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstMediumStone + 3, 1, 0, 0},
    {kTerrainGrass, 0x0d, 1, 2, 0},
    {kTerrainGrass, 0x0e, 1, 2, 0},
    {kTerrainGrass, 0x0f, 1, 2, 0},
    {kTerrainGrass, 0x10, 1, 2, 0},
    {kTerrainGrass, 0x11, 1, 2, 0},
    {kTerrainGrass, 0x12, 1, 2, 0},
    {kTerrainGrass, 0x13, 1, 2, 0},
    {kTerrainGrass, 0x14, 1, 2, 0},
    {kTerrainShore, kObjectFirstWreck, 5, 2, 0},
    {kTerrainShore, kObjectFirstWreck + 1, 5, 2, 0},
    {kTerrainShore, kObjectFirstWreck + 2, 5, 0, 0},
    {kTerrainShore, kObjectFirstWreck + 3, 5, 2, 0},
    {kTerrainShore, kObjectFirstWreck + 4, 5, 2, 0},
    {kTerrainGrass, kObjectGrave, 1, 2, 1},
    {kTerrainGrass, kObjectFirstSmallStone, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 3, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 4, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 5, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 6, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallStone + 7, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallPlant, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallPlant + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallPlant + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstToadstool, 1, 0, 0},
    {kTerrainGrass, kObjectFirstToadstool + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstToadstool + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstTreeStump, 1, 0, 0},
    {kTerrainGrass, kObjectFirstTreeStump + 1, 1, 0, 0},
    {kTerrainClassDesert, kObjectFirstDeadTree, 3, 1, 2},
    {kTerrainClassDesert, kObjectFirstDeadTree + 1, 3, 1, 2},
    {kTerrainClassDesert, kObjectFirstCactus, 6, 1, 1},
    {kTerrainClassDesert, kObjectFirstCactus + 1, 6, 1, 1},
    {kTerrainClassDesert, kObjectFirstCactus + 2, 6, 1, 1},
    {kTerrainClassDesert, kObjectFirstCactus + 3, 6, 0, 0},
    {kTerrainClassDesert, kObjectSkeleton, 3, 0, 0},
    {kTerrainGrass, kObjectFirstFlower, 1, 0, 0},
    {kTerrainGrass, kObjectFirstFlower + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstFlower + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallBush, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallBush + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallBush + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstSmallBush + 3, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBush, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBush + 1, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBush + 2, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBush + 3, 1, 0, 0},
    {kTerrainGrass, kObjectFirstBush + 4, 1, 0, 0},
    {kTerrainClassSwamp, kObjectFirstReed, 150, 0, 0},
    {kTerrainClassSwamp, kObjectFirstReed + 1, 150, 0, 0},
    {kTerrainClassSwamp, kObjectFirstReed + 2, 150, 0, 0},
    {kTerrainClassSwamp, kObjectFirstReed + 3, 150, 0, 0},
    {kTerrainClassSwamp, kObjectFirstReed + 4, 150, 0, 0},
    {kTerrainClassSwamp, kObjectFirstReed + 5, 150, 0, 0},
};

struct GroupRule {
    std::uint8_t required;
    std::uint8_t low;
    std::uint8_t high;
    std::uint8_t density;
    std::uint8_t blockMode;
    std::uint8_t extra;
};

// ScatterObjectGroups calls (required terrain: the tile and its six neighbours, objects low..high, ...): forests of each tree
// kind (Tile::object 0x44..0x51, the kind 0x4e/0x4f in deserts) and stone fields.
constexpr GroupRule kGroups[] = {
    {kTerrainGrass, kObjectFirstTree, kObjectFirstTree + 1, 11, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 2, kObjectFirstTree + 3, 11, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 4, kObjectFirstTree + 5, 11, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 6, kObjectFirstTree + 7, 11, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 8, kObjectFirstTree + 9, 11, 1, 2},
    {kTerrainClassDesert, kObjectFirstTree + 10, kObjectFirstTree + 11, 11, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 12, kObjectFirstTree + 13, 11, 1, 2},
    {kTerrainGrass, kObjectFirstStone, kObjectLastStone, 55, 2, 1},
};

constexpr ObjectRule kObjectsAfterGroups[] = {
    {kTerrainGrass, kObjectFirstTree, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 1, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 2, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 3, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 4, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 5, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 6, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 7, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 8, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 9, 1, 1, 2},
    {kTerrainClassDesert, kObjectFirstTree + 10, 1, 1, 2},
    {kTerrainClassDesert, kObjectFirstTree + 11, 1, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 12, 9, 1, 2},
    {kTerrainGrass, kObjectFirstTree + 13, 9, 1, 2},
    {kTerrainGrass, kObjectFirstStone, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 1, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 2, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 3, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 4, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 5, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 6, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 7, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 8, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 9, 1, 2, 1},
    {kTerrainGrass, kObjectFirstStone + 10, 1, 2, 1},
    {kTerrainGrass, kObjectLastStone, 1, 2, 1},
    {kTerrainGrass, kObjectStoneUsedUp, 1, 0, 0},
};

// ScatterResources calls (resource kind, density).
constexpr std::uint16_t kResources[][2] = {
    {kResourceSulfur, 30}, {kResourceGems, 20}, {kResourceGold, 60}, {kResourceIron, 100}, {kResourceCoal, 300}};

void PlaceObjects(CGameData* world) {
    for (const ObjectRule& rule : kObjectsBeforeGroups) {
        world->ScatterObjects(rule.required, rule.object, rule.density, rule.blockMode, rule.extra);
    }
    for (const GroupRule& rule : kGroups) {
        world->ScatterObjectGroups(rule.required, rule.low, rule.high, rule.density, rule.blockMode, rule.extra);
    }
    for (const ObjectRule& rule : kObjectsAfterGroups) {
        world->ScatterObjects(rule.required, rule.object, rule.density, rule.blockMode, rule.extra);
    }
    for (const auto& resource : kResources) {
        world->ScatterResources(resource[0], resource[1]);
    }
}

// --- 13..16: finishing -------------------------------------------------------

// Water tiles (terrain class 0) of [0, mapSize-1)^2: with probability
// (Random > 40000) a random amount 0..15 (probably fish).
void ScatterFish(CGameData* world) {
    ForEachTile(
        0, [&] { return MapSize(world) - 1; },
        [&](std::int32_t x, std::int32_t y) {
            if ((Terrain(world, x, y) & 0xf0) != 0 || world->Random() <= 40000) {
                return;
            }
            TileAt(world, x, y).resources = static_cast<std::uint8_t>(world->Random() & 0xf);
        });
}

// The fields a symmetric copy carries.
void CopyTileFields(Tile& to, const Tile& from) {
    to.height = from.height;
    to.terrain = from.terrain;
    to.object = from.object;
    to.flags = from.flags;
    to.resources = from.resources;
}

// Bit 1: tile (j, i) is copied to (n-1-i, n-1-j) for i in [0, n-1), j in
// [0, n-1-i) (in that order, in place). Bit 0: (j, i) to (i, j) for i in
// [1, n), j in [0, i).
void ApplySymmetry(CGameData* world) {
    if ((static_cast<std::uint8_t>(Symmetry(world)) & 2) != 0) {
        for (std::int32_t i = 0; i < MapSize(world) - 1; ++i) {
            for (std::int32_t j = 0; j < MapSize(world) - i - 1; ++j) {
                const std::int32_t size = MapSize(world);
                CopyTileFields(TileAt(world, size - 1 - i, size - 1 - j), TileAt(world, j, i));
            }
        }
    }
    if ((static_cast<std::uint8_t>(Symmetry(world)) & 1) != 0) {
        for (std::int32_t i = 1; i < MapSize(world); ++i) {
            for (std::int32_t j = 0; j < i; ++j) {
                CopyTileFields(TileAt(world, i, j), TileAt(world, j, i));
            }
        }
    }
}

void FinishTiles(CGameData* world) {
    ForEachTile(
        0, [&] { return MapSize(world); },
        [&](std::int32_t x, std::int32_t y) {
            Tile& tile = TileAt(world, x, y);
            tile.seen_object = tile.object;
            const std::uint8_t kind = tile.terrain & 0xf0;
            if (kind == kTerrainClassWater || kind == kTerrainClassSwamp || kind == kRidge ||
                kind == kTerrainClassSnow) {
                tile.flags |= layout::kTileBlocked;
            }
        });
}

}  // namespace

// 0x5166d0: Generates a random map ("random world" in the game setup): heights, mountains, water, rivers, landscapes,
// trees, stones and resources, optionally mirrored for fair multiplayer starts, then the regions and areas.
void CGameData::GenerateRandomMap(std::uint32_t seed, std::int32_t mapSize, std::uint32_t symmetry) {
    DebugLog(texts::kCreatingWorld);
    CGameData_SeedRandom(this, seed);
    random_map_symmetry = static_cast<std::int32_t>(symmetry);
    map_size = static_cast<std::uint32_t>(mapSize);
    camera_drawn_x = 0;
    camera_drawn_y = 0;
    if (mapSize > 0) {
        ResetTiles(this);
    }

    SeedCoarseHeights(this);
    RefineHeights(this);
    LowerHeights(this);
    LogBorderErrors(this);

    if (Symmetry(this) == 0) {
        RaiseRidges(this);
        MarkRidgeHeights(this);
    }
    if (Symmetry(this) == 0) {
        SmoothRidgeSlopes(this);
    } else {
        SmoothSlopes(this);
    }
    ClassifyTerrain(this);
    ClearObjectsAndScratch(this);

    CarveStreams(this);
    RemoveStrayStreamTiles(this);

    ShapeTerrain(this);
    PlaceObjects(this);
    ScatterFish(this);
    const std::uint32_t symmetryAfter = Symmetry(this);
    if (symmetryAfter != 0) {
        ClearDiagonalMarks(symmetryAfter);
    }
    ApplySymmetry(this);
    FinishTiles(this);
    LogBorderErrors(this);
    BuildRegionsAndAreas();
}

S3RE_METHOD(0x005166d0, CGameData::GenerateRandomMap);

}  // namespace s3re::game
