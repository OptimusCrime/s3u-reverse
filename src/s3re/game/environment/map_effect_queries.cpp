// The map effect table's constructor and two queries on a record (see
// map_effects.cpp; Volker\LogicInit.cpp).
//
// MapEffects::MapEffects (0x005442c0): () thiscall on the table
//   (world+0x14d2bc8), called by CGameData::CGameData: the 5000 records
//   get MapEffect::MapEffect (0x543830, through its address), then
//   slots_used .. height (+0x668a0..+0x668b8) and the 10000 cell heads are
//   0. EAX = this. ret.
// MapEffect::TileAt (0x005441c0): (tick, int* x, int* y) thiscall on a
//   record, ret 0xc: the tile the effect is over at `tick`, interpolated
//   from (start_tile_x, start_tile_y) at start_tick to (end_tile_x,
//   end_tile_y) after `duration` (signed word): *x = ((tick - start) *
//   end_x + (start + duration - tick) * start_x) / duration, the same for
//   y (32-bit products, signed division; start and duration are read again
//   after the store to *x, as in the original). EAX = the y quotient
//   (callers don't use it). Called by MakeDrawRecord 0x544100 and
//   CollectVisible 0x544390.
// MapEffect::IsVisibleIn (0x00544030): (tick, left, top, right, bottom)
//   thiscall, ret 0x14 -> AL: false before start_tick or (unless duration
//   is -1, "forever") from start_tick + duration on (signed); otherwise its
//   position at `tick` (MapEffect::PositionAt 0x544210) must lie within the
//   rectangle grown by 30 pixels: x + 30 >= left, y + 30 >= top, x - 30 <
//   right, y - 30 < bottom (signed). Only AL is the result (the original
//   leaves other bytes of EAX; its caller CollectVisible tests AL).

#include "game/call.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <initializer_list>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
DrawExtraSprite* __fastcall DrawExtraSprite_Construct_args(DrawExtraSprite* self, void*, std::uint32_t a1, std::uint32_t a2,
                                                     std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                                     std::uint32_t a7, std::uint32_t a8, std::uint32_t a9);  // logic/logic_thread_members.cpp
// environment/map_effects.cpp
// environment/map_effects.cpp

using layout::MapEffect;
using layout::MapEffectTable;

namespace {

constexpr std::int16_t kForever = -1;           // duration of an effect that doesn't expire
constexpr std::int32_t kVisibleMargin = 30;     // pixels around the view an effect may stick out

// 32-bit wrapping sum, as the original's add/lea.
std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

}  // namespace

// Purpose: Creates the empty map effect table when a world is built.
MapEffectTable* __fastcall MapEffects_Construct(MapEffectTable* self, void*) {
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

// Purpose: Which tile a moving map effect (probably a flying stone or a
// spell) is over at a given tick, e.g. to check whether it is in view or
// under fog.
std::int32_t __fastcall MapEffect_TileAt(MapEffect* self, void*, std::uint32_t tick, std::int32_t* x,
                                         std::int32_t* y) {
    // The ticks left (start + duration - tick) are computed once; start and
    // duration are read again after the store to *x (which may alias them),
    // as in the original. 32-bit products, signed divisions.
    const std::uint32_t start = self->start_tick;
    const std::int32_t duration = self->duration;
    const std::uint32_t left = start + static_cast<std::uint32_t>(duration) - tick;
    *x = static_cast<std::int32_t>((tick - start) * self->end_tile_x + self->start_tile_x * left) / duration;
    const std::uint32_t done = tick - self->start_tick;
    const std::uint32_t partY = self->start_tile_y * left;
    const auto tileY = static_cast<std::int32_t>(done * self->end_tile_y + partY) / self->duration;
    *y = tileY;
    return tileY;
}

// Purpose: Whether a map effect exists at a tick and is (nearly) inside the
// visible part of the map, so the draw data must include it.
bool __fastcall MapEffect_IsVisibleIn(MapEffect* self, void*, std::int32_t tick, std::int32_t left, std::int32_t top,
                                      std::int32_t right, std::int32_t bottom) {
    const auto start = static_cast<std::int32_t>(self->start_tick);
    if (tick < start) {
        return false;
    }
    if (self->duration != kForever && tick >= Plus(start, self->duration)) {
        return false;
    }
    std::int32_t x = 0, y = 0;
    self->PositionAt(tick, &x, &y);
    return Plus(x, kVisibleMargin) >= left && Plus(y, kVisibleMargin) >= top && Plus(x, -kVisibleMargin) < right &&
           Plus(y, -kVisibleMargin) < bottom;
}

using TableFn = decltype(&MapEffects_Construct);
S3RE_HOOK(0x005442c0, MapEffects_Construct, TableFn, Original_MapEffects_Construct, MapEffects_Construct);
using TileAtFn = decltype(&MapEffect_TileAt);
S3RE_HOOK(0x005441c0, MapEffect_TileAt, TileAtFn, Original_MapEffect_TileAt, MapEffect_TileAt);
using VisibleFn = decltype(&MapEffect_IsVisibleIn);
S3RE_HOOK(0x00544030, MapEffect_IsVisibleIn, VisibleFn, Original_MapEffect_IsVisibleIn, MapEffect_IsVisibleIn);

// MapEffect::MakeDrawRecord (0x00544100): (DrawExtraSprite* out, tick, brightness) thiscall on a record,
//   ret 0xc; called by MapEffects::CollectVisible for every visible effect. The pixel position at `tick`
//   (PositionAt), the tile (TileAt), the frame (with a graphic: first_frame + (tick - start) %
//   anim_period * frame_count / anim_period, signed; without one (-1) 0) and the brightness (the record's
//   own if non-zero, else the argument) go into a DrawExtraSprite (pixel x, pixel y, tile x, tile y, graphic,
//   frame, byte +0x38, brightness, dword +0x34), built on the stack by its constructor 0x5437e0 and copied
//   to *out. A duration of -1 is set to 0 on the way (the original writes the record). EAX = out.

namespace {

constexpr std::uintptr_t kDrawRecordConstruct = 0x005437e0;  // DrawExtraSprite::DrawExtraSprite (a1..a9)
constexpr std::uint32_t kNoGraphic = 0xffffffffu;

using DrawRecord = DrawExtraSprite;  // game/graphics/draw_data_layout.h

}  // namespace

// Purpose: Describes a visible map effect for the draw thread (where to draw
// which frame of its graphic, how bright).
DrawRecord* __fastcall MapEffect_MakeDrawRecord(MapEffect* self, void*, DrawRecord* out, std::int32_t tick,
                                                std::uint32_t brightness) {
    std::int32_t pixelX = 0, pixelY = 0, tileX = 0, tileY = 0;
    self->PositionAt(tick, &pixelX, &pixelY);
    self->TileAt(static_cast<std::uint32_t>(tick), &tileX, &tileY);
    const std::uint32_t graphic = self->graphic;
    std::int32_t frame = 0;
    if (graphic != kNoGraphic) {
        const auto period = static_cast<std::int32_t>(static_cast<std::int16_t>(self->anim_period));
        const auto elapsed = static_cast<std::int32_t>(static_cast<std::uint32_t>(tick) - self->start_tick);
        const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(elapsed % period) *
                                                      static_cast<std::uint32_t>(static_cast<std::int16_t>(self->frame_count)));
        frame = static_cast<std::int32_t>(static_cast<std::uint32_t>(scaled / period) +
                                          static_cast<std::uint32_t>(static_cast<std::int16_t>(self->first_frame)));
    }
    if (self->duration == kForever) {
        self->duration = 0;
    }
    const std::uint32_t shade = self->brightness != 0 ? self->brightness : brightness;
    DrawRecord record;
    const DrawRecord* built = S3RE_CALL(kDrawRecordConstruct, DrawExtraSprite_Construct_args)(
        &record, nullptr, static_cast<std::uint32_t>(pixelX), static_cast<std::uint32_t>(pixelY),
        static_cast<std::uint32_t>(tileX), static_cast<std::uint32_t>(tileY), graphic, static_cast<std::uint32_t>(frame),
        self->colour, shade, self->sound);
    *out = *built;
    return out;
}

using MakeDrawRecordFn = decltype(&MapEffect_MakeDrawRecord);
S3RE_HOOK(0x00544100, MapEffect_MakeDrawRecord, MakeDrawRecordFn, Original_MapEffect_MakeDrawRecord,
          MapEffect_MakeDrawRecord);

// MapEffects::CollectVisible (0x00544390): (CGameData* world, tick, left,
//   top, right, bottom, DrawRecord* out, max) thiscall on the table, ret
//   0x20, EAX = the number of records written. Called by
//   CLogicThread::PrepareDrawData. left and top below 1 become 0 (`x > 0 ?
//   x : 0`), right and bottom are clamped to the table's width and height
//   (signed). The cells (CellOfPosition 0x545eb0) from the one up-left of
//   (left, top) to the one right of (right - 1, top), row by row (rows of
//   blocks_x cells, read again per row) down to the one below
//   (left, bottom - 1); cells outside 0..blocks_x * blocks_y (both read
//   per cell) are skipped. For each effect of a cell's list (next +0x48)
//   that IsVisibleIn(tick, view) while fewer than `max` are written (signed):
//   its tile at `tick` (TileAt), the brightness from that tile's fog level
//   (draw_flags & 7, times 36; 0xff off the map, world map size signed)
//   and its MakeDrawRecord into a stack temporary, copied to out[count].
namespace {

constexpr std::uintptr_t kMakeDrawRecord = 0x00544100;
constexpr std::uint32_t kOffMapBrightness = 0xff;
constexpr std::uint32_t kBrightnessPerFogLevel = 36;
constexpr std::uint8_t kFogLevelMask = 0x07;

std::int32_t CellOf(MapEffectTable* table, std::int32_t x, std::int32_t y) {
    return table->CellOfPosition(x, y);
}

}  // namespace

std::int32_t __fastcall MapEffects_CollectVisible(MapEffectTable* self, void* edx, CGameData* world, std::int32_t tick,
                                                  std::int32_t left, std::int32_t top, std::int32_t right,
                                                  std::int32_t bottom, DrawRecord* out, std::int32_t max);
using CollectVisibleFn = decltype(&MapEffects_CollectVisible);
S3RE_HOOK(0x00544390, MapEffects_CollectVisible, CollectVisibleFn, Original_MapEffects_CollectVisible,
          MapEffects_CollectVisible);

// Purpose: Collects the draw records of the map effects (flying stones,
// spell effects...) in and near the visible part of the map for the draw
// thread.
std::int32_t __fastcall MapEffects_CollectVisible(MapEffectTable* self, void*, CGameData* world, std::int32_t tick,
                                                  std::int32_t left, std::int32_t top, std::int32_t right,
                                                  std::int32_t bottom, DrawRecord* out, std::int32_t max) {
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
                if (effect.IsVisibleIn(tick, left, top, right, bottom) &&
                    count < max) {
                    std::int32_t tileX = 0, tileY = 0;
                    effect.TileAt(tick, &tileX, &tileY);
                    const std::int32_t size = world->map_size;
                    std::uint32_t brightness = kOffMapBrightness;
                    if (tileX >= 0 && tileX < size && tileY >= 0 && tileY < size) {
                        brightness = (world->tiles[tileX][tileY].draw_flags & kFogLevelMask) * kBrightnessPerFogLevel;
                    }
                    DrawRecord record;
                    const DrawRecord* made = S3RE_CALL(kMakeDrawRecord, MapEffect_MakeDrawRecord)(
                        &effect, nullptr, &record, tick, brightness);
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
