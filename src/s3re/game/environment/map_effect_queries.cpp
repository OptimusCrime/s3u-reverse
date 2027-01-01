// Where a map effect is at a given tick, and which effects the view shows.

#include "game/environment/map_effect_queries.h"
#include "game/logic/logic_thread_members.h"
#include "game/call.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <initializer_list>

namespace s3re::game {

using layout::MapEffect;
using layout::MapEffectTable;

namespace {

constexpr std::int16_t kForever = -1;        // duration of an effect that doesn't expire
constexpr std::int32_t kVisibleMargin = 30;  // pixels around the view an effect may stick out

// A sum that wraps in 32 bits.
std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

}  // namespace

// 0x5442c0: Creates the empty map effect table when a world is built.
MapEffectTable* MapEffects_Construct(MapEffectTable* self) {
    for (MapEffect& record : self->records) {
        record.DefaultConstruct();
    }
    self->slots_used = 0;
    self->blocks_x = 0;
    self->blocks_y = 0;
    self->expire_cursor = 0;
    self->block_count_16 = 0;
    self->width = 0;
    self->height = 0;
    std::memset(self->cell_heads, 0, sizeof(self->cell_heads));
    return self;
}

// 0x5441c0: Which tile a moving map effect (probably a flying stone or a spell) is over at a given tick, e.g. to check
// whether it is in view or under fog.
std::int32_t layout::MapEffect::TileAt(std::uint32_t tick, std::int32_t* x, std::int32_t* y) {
    // The outputs may alias the record: start and duration are read again after the store to *x.
    const std::uint32_t start = start_tick;
    const std::int32_t duration = this->duration;
    const std::uint32_t left = start + static_cast<std::uint32_t>(duration) - tick;
    *x = static_cast<std::int32_t>((tick - start) * end_tile_x + start_tile_x * left) / duration;
    const std::uint32_t done = tick - start_tick;
    const std::uint32_t partY = start_tile_y * left;
    const auto tileY = static_cast<std::int32_t>(done * end_tile_y + partY) / this->duration;
    *y = tileY;
    return tileY;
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
    std::int32_t x = 0, y = 0;
    PositionAt(tick, &x, &y);
    return Plus(x, kVisibleMargin) >= left && Plus(y, kVisibleMargin) >= top && Plus(x, -kVisibleMargin) < right &&
           Plus(y, -kVisibleMargin) < bottom;
}

S3RE_FUNCTION(0x005442c0, MapEffects_Construct);
S3RE_METHOD(0x005441c0, layout::MapEffect::TileAt);
S3RE_METHOD(0x00544030, layout::MapEffect::IsVisibleIn);

// What the drawing needs of an effect at `tick`: its position in pixels, its tile, the frame (with a graphic: first_frame +
// (tick - start) % anim_period * frame_count / anim_period) and its brightness (the record's own if non-zero, else the
// argument). A duration of -1 is set to 0 on the way: the record changes.

namespace {

constexpr std::uint32_t kNoGraphic = 0xffffffffu;

using DrawRecord = DrawExtraSprite;  // game/graphics/draw_data_layout.h

}  // namespace

// 0x544100: Describes a visible map effect for the draw thread (where to draw which frame of its graphic, how bright).
DrawRecord* MapEffect_MakeDrawRecord(MapEffect* self, DrawRecord* out, std::int32_t tick, std::uint32_t brightness) {
    std::int32_t pixelX = 0, pixelY = 0, tileX = 0, tileY = 0;
    self->PositionAt(tick, &pixelX, &pixelY);
    self->TileAt(static_cast<std::uint32_t>(tick), &tileX, &tileY);
    const std::uint32_t graphic = self->graphic;
    std::int32_t frame = 0;
    if (graphic != kNoGraphic) {
        const auto period = static_cast<std::int32_t>(static_cast<std::int16_t>(self->anim_period));
        const auto elapsed = static_cast<std::int32_t>(static_cast<std::uint32_t>(tick) - self->start_tick);
        const auto scaled =
            static_cast<std::int32_t>(static_cast<std::uint32_t>(elapsed % period) *
                                      static_cast<std::uint32_t>(static_cast<std::int16_t>(self->frame_count)));
        frame = static_cast<std::int32_t>(static_cast<std::uint32_t>(scaled / period) +
                                          static_cast<std::uint32_t>(static_cast<std::int16_t>(self->first_frame)));
    }
    if (self->duration == kForever) {
        self->duration = 0;
    }
    const std::uint32_t shade = self->brightness != 0 ? self->brightness : brightness;
    DrawRecord record;
    const DrawRecord* built =
        DrawExtraSprite_Construct_args(&record, static_cast<std::uint32_t>(pixelX), static_cast<std::uint32_t>(pixelY),
                                       static_cast<std::uint32_t>(tileX), static_cast<std::uint32_t>(tileY), graphic,
                                       static_cast<std::uint32_t>(frame), self->colour, shade, self->sound);
    *out = *built;
    return out;
}

S3RE_FUNCTION(0x00544100, MapEffect_MakeDrawRecord);

// The effects to draw: those in the cells under the view (one cell more to the left and above) that are visible at `tick`, at
// most `max`. The brightness comes from the fog level of the effect's tile (times 36; 0xff off the map).
namespace {

constexpr std::uint32_t kOffMapBrightness = 0xff;
constexpr std::uint32_t kBrightnessPerFogLevel = 36;
constexpr std::uint8_t kFogLevelMask = 0x07;

std::int32_t CellOf(MapEffectTable* table, std::int32_t x, std::int32_t y) { return table->CellOfPosition(x, y); }

}  // namespace

std::int32_t MapEffects_CollectVisible(MapEffectTable* self, CGameData* world, std::int32_t tick, std::int32_t left,
                                       std::int32_t top, std::int32_t right, std::int32_t bottom, DrawRecord* out,
                                       std::int32_t max);
S3RE_FUNCTION(0x00544390, MapEffects_CollectVisible);

// 0x544390: Collects the draw records of the map effects (flying stones, spell effects...) in and near the visible part
// of the map for the draw thread.
std::int32_t MapEffects_CollectVisible(MapEffectTable* self, CGameData* world, std::int32_t tick, std::int32_t left,
                                       std::int32_t top, std::int32_t right, std::int32_t bottom, DrawRecord* out,
                                       std::int32_t max) {
    left = left > 0 ? left : 0;
    top = top > 0 ? top : 0;
    std::int32_t count = 0;
    if (right >= self->width) {
        right = self->width;
    }
    if (bottom >= self->height) {
        bottom = self->height;
    }
    std::int32_t rowFirst = CellOf(self, left, top) - self->blocks_x - 1;
    std::int32_t rowLast = CellOf(self, right - 1, top) + 1 - self->blocks_x;
    const std::int32_t last = CellOf(self, left, bottom - 1) + self->blocks_x;
    for (; rowFirst <= last; rowFirst += self->blocks_x, rowLast += self->blocks_x) {
        for (std::int32_t cell = rowFirst; cell <= rowLast; ++cell) {
            if (cell < 0 || cell >= self->blocks_y * self->blocks_x + 1) {
                continue;
            }
            for (std::uint32_t slot = self->cell_heads[cell]; slot != 0;) {
                MapEffect& effect = self->records[slot];
                if (effect.IsVisibleIn(tick, left, top, right, bottom) && count < max) {
                    std::int32_t tileX = 0, tileY = 0;
                    effect.TileAt(tick, &tileX, &tileY);
                    const std::int32_t size = world->map_size;
                    std::uint32_t brightness = kOffMapBrightness;
                    if (tileX >= 0 && tileX < size && tileY >= 0 && tileY < size) {
                        brightness = (world->tiles[tileX][tileY].draw_flags & kFogLevelMask) * kBrightnessPerFogLevel;
                    }
                    DrawRecord record;
                    const DrawRecord* made = MapEffect_MakeDrawRecord(&effect, &record, tick, brightness);
                    out[count] = *made;
                    ++count;
                }
                slot = effect.next;
            }
        }
    }
    return count;
}

}  // namespace s3re::game
