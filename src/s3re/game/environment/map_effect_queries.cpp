// Where a map effect is at a given tick, and which effects the view shows.

#include "game/call.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "registration.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

using layout::MapEffect;

namespace {

constexpr std::int16_t kForever = -1;  // duration of an effect that doesn't expire
constexpr std::uint32_t kNoGraphic = 0xffffffffu;
constexpr std::int32_t kVisibleMargin = 30;  // pixels around the view an effect may stick out

// A sum that wraps in 32 bits.
std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

}  // namespace

// 0x5442c0: Empties the map effect table when a world is built.
void layout::MapEffectTable::Init() {
    for (MapEffect& record : records) {
        record.DefaultConstruct();
    }
    slots_used = 0;
    blocks_x = 0;
    blocks_y = 0;
    expire_cursor = 0;
    block_count_16 = 0;
    width = 0;
    height = 0;
    std::memset(cell_heads, 0, sizeof(cell_heads));
}

// 0x5441c0: Which tile a moving map effect (probably a flying stone or a spell) is over at a given tick, e.g. to check
// whether it is in view or under fog.
layout::Point layout::MapEffect::TileAt(std::uint32_t tick) {
    const std::uint32_t done = tick - start_tick;
    const std::uint32_t left = static_cast<std::uint32_t>(duration) - done;
    return {static_cast<std::int32_t>(done * end_tile_x + start_tile_x * left) / duration,
            static_cast<std::int32_t>(done * end_tile_y + start_tile_y * left) / duration};
}

// 0x544030: Whether a map effect exists at a tick and is (nearly) inside the visible part of the map, so the draw data
// must include it.
bool layout::MapEffect::IsVisibleIn(std::int32_t tick, std::int32_t left, std::int32_t top, std::int32_t right,
                                    std::int32_t bottom) {
    const auto start = static_cast<std::int32_t>(start_tick);
    if (tick < start) {
        return false;
    }
    if (duration != kForever && tick >= Plus(start, duration)) {
        return false;
    }
    const auto [x, y] = PositionAt(tick);
    return Plus(x, kVisibleMargin) >= left && Plus(y, kVisibleMargin) >= top && Plus(x, -kVisibleMargin) < right &&
           Plus(y, -kVisibleMargin) < bottom;
}

S3RE_METHOD(0x005442c0, layout::MapEffectTable::Init);
S3RE_METHOD(0x005441c0, layout::MapEffect::TileAt);
S3RE_METHOD(0x00544030, layout::MapEffect::IsVisibleIn);

// 0x544100: What the drawing needs of an effect at `tick`: its position in pixels, its tile, the frame and the light (the
// record's own if non-zero, else the one of its tile). A duration of -1 is set to 0 on the way: the record changes.
DrawExtraSprite layout::MapEffect::DrawRecordAt(std::int32_t tick, std::uint32_t light) {
    const Point pixel = PositionAt(tick);
    const Point tile = TileAt(static_cast<std::uint32_t>(tick));
    std::int32_t frame = 0;
    if (graphic != kNoGraphic) {
        const std::int32_t elapsed = tick - static_cast<std::int32_t>(start_tick);
        frame = elapsed % anim_period * frame_count / anim_period + first_frame;
    }
    if (duration == kForever) {
        duration = 0;
    }
    return {.x = pixel.x,
            .y = pixel.y,
            .column = tile.x,
            .row = tile.y,
            .animation = graphic,
            .frame = frame,
            .colour = colour,
            .param = static_cast<std::int32_t>(brightness != 0 ? brightness : light),
            .sound = sound};
}

S3RE_METHOD(0x00544100, layout::MapEffect::DrawRecordAt);

namespace {

constexpr std::uint32_t kOffMapLight = 0xff;
constexpr std::uint32_t kLightPerFogLevel = 36;
constexpr std::uint8_t kFogLevelMask = 0x07;

}  // namespace

S3RE_METHOD(0x00544390, layout::MapEffectTable::CollectVisible);

// 0x544390: The effects to draw: those in the cells under the view (one cell more to the left and above) that are visible at
// `tick`, at most `max`. The light comes from the fog level of the effect's tile (times 36; 0xff off the map).
std::int32_t layout::MapEffectTable::CollectVisible(const CGameData* world, std::int32_t tick, std::int32_t left,
                                                    std::int32_t top, std::int32_t right, std::int32_t bottom,
                                                    DrawExtraSprite* out, std::int32_t max) {
    left = std::max(left, 0);
    top = std::max(top, 0);
    right = std::min(right, width);
    bottom = std::min(bottom, height);
    std::int32_t count = 0;
    std::int32_t rowFirst = CellOfPosition(left, top) - blocks_x - 1;
    std::int32_t rowLast = CellOfPosition(right - 1, top) + 1 - blocks_x;
    const std::int32_t last = CellOfPosition(left, bottom - 1) + blocks_x;
    for (; rowFirst <= last; rowFirst += blocks_x, rowLast += blocks_x) {
        for (std::int32_t cell = rowFirst; cell <= rowLast; ++cell) {
            if (cell < 0 || cell >= blocks_y * blocks_x + 1) {
                continue;
            }
            for (std::uint32_t slot = cell_heads[cell]; slot != 0;) {
                MapEffect& effect = records[slot];
                if (effect.IsVisibleIn(tick, left, top, right, bottom) && count < max) {
                    const auto [tileX, tileY] = effect.TileAt(static_cast<std::uint32_t>(tick));
                    const std::int32_t size = world->map_size;
                    std::uint32_t light = kOffMapLight;
                    if (tileX >= 0 && tileX < size && tileY >= 0 && tileY < size) {
                        light = (world->tiles[tileX][tileY].draw_flags & kFogLevelMask) * kLightPerFogLevel;
                    }
                    out[count] = effect.DrawRecordAt(tick, light);
                    ++count;
                }
                slot = effect.next;
            }
        }
    }
    return count;
}

}  // namespace s3re::game
