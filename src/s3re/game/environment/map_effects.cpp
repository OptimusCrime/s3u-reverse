// Map effect records (our name): 0x4c-byte records of the member object at
// world+0x14d2bc8 (Volker\LogicInit.cpp; 5000 records, then 10000 dwords
// and a few counters). Its constructor (0x5442c0) default-constructs each
// record; UpdateEnvironment and a settler update (0x50e9f0) build records
// with one of 13 small "make" functions (0x543930..0x543f70, each passing
// fixed values such as a type 9 and a graphics id 0xd0031 plus the tick
// counter) and add them with 0x5445e0, probably visual effects placed on
// the map (smoke, splashes, spell effects). Field meanings are unknown; the
// layout below is what the two constructors write.
//
// MapEffect::MapEffect (0x00543830): () default constructor: dwords +0x0,
//   +0x8..+0x24, +0x44, +0x48 = 0; words +0x4, +0x6, +0x28, +0x32, +0x3c
//   = 0; dwords +0x2c, +0x34 = -1; byte +0x38 = 0xff; bytes +0x39, +0x3a
//   = 0. +0x30, +0x40 and the padding bytes are left alone. EAX = this
//   (ECX/EDX are left 0/-1, not used by callers). ret.
// MapEffect::MapEffect (0x00543880): (20 arguments) constructor: a1 dword
//   +0x0, a2 word +0x4, a3 word +0x6, a4 byte +0x3a, a5 word +0x3c, a6..a9
//   dwords +0x8..+0x14, a10 word +0x28, a11..a14 dwords +0x18..+0x24, a15
//   dword +0x2c, a16 word +0x30, a17 word +0x32, a18 byte +0x38, a19 byte
//   +0x39, a20 dword +0x34; dwords +0x40..+0x48 = 0. The make functions
//   pass their caller's EDX (uninitialized) as a1. EAX = this. ret 0x50.
// thiscall (ECX = the record).

#include "game/debug_log.h"
#include "game/layout.h"
#include "game/raw.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"

#include <cstdint>
#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using layout::MapEffect;
using layout::MapEffectTable;

namespace {

// The defaults of the record fields the constructors fill with -1 / 0xff
// (meaning unknown, probably "none").
constexpr std::uint32_t kUnset32 = 0xffffffffu;
constexpr std::uint8_t kUnset8 = 0xff;
// MapEffect_SetLinks: -1 keeps a link as it is.
constexpr std::uint32_t kKeepLink = 0xffffffffu;

}  // namespace

// Purpose: Sets up an empty map effect record (probably a visual effect on the map) when the effect
// table is created.
s3re::game::layout::MapEffect* __fastcall MapEffect_DefaultConstruct(MapEffect* self, void*) {
    self->start_tick = 0;
    self->start_x = 0;
    self->start_y = 0;
    self->end_x = 0;
    self->end_y = 0;
    self->start_tile_x = 0;
    self->start_tile_y = 0;
    self->end_tile_x = 0;
    self->end_tile_y = 0;
    self->previous = 0;
    self->next = 0;
    self->duration = 0;
    self->anim_period = 0;
    self->arc = 0;
    self->frame_count = 0;
    self->source_id = 0;
    self->graphic = kUnset32;
    self->sound = kUnset32;
    self->colour = kUnset8;
    self->brightness = 0;
    self->source_kind = 0;
    return self;
}

// Purpose: Fills in a map effect record (type, position, graphics, timing; exact meaning of the fields
// unknown) before it is added to the effect table.
s3re::game::layout::MapEffect* __fastcall MapEffect_Construct(MapEffect* self, void*, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3,
                                     std::uint32_t a4, std::uint32_t a5, std::uint32_t a6, std::uint32_t a7,
                                     std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11,
                                     std::uint32_t a12, std::uint32_t a13, std::uint32_t a14, std::uint32_t a15,
                                     std::uint32_t a16, std::uint32_t a17, std::uint32_t a18, std::uint32_t a19,
                                     std::uint32_t a20) {
    self->start_tick = a1;
    self->duration = static_cast<std::int16_t>(a2);
    self->anim_period = static_cast<std::uint16_t>(a3);
    self->source_kind = static_cast<std::uint8_t>(a4);
    self->source_id = static_cast<std::uint16_t>(a5);
    self->start_x = static_cast<std::int32_t>(a6);
    self->start_y = static_cast<std::int32_t>(a7);
    self->end_x = static_cast<std::int32_t>(a8);
    self->end_y = static_cast<std::int32_t>(a9);
    self->arc = static_cast<std::int16_t>(a10);
    self->start_tile_x = a11;
    self->start_tile_y = a12;
    self->end_tile_x = a13;
    self->end_tile_y = a14;
    self->graphic = a15;
    self->first_frame = static_cast<std::uint16_t>(a16);
    self->frame_count = static_cast<std::uint16_t>(a17);
    self->colour = static_cast<std::uint8_t>(a18);
    self->brightness = static_cast<std::uint8_t>(a19);
    self->sound = a20;
    self->list = 0;
    self->previous = 0;
    self->next = 0;
    return self;
}

using DefaultEffectFn = decltype(&MapEffect_DefaultConstruct);
S3RE_HOOK(0x00543830, MapEffect_DefaultConstruct, DefaultEffectFn, Original_MapEffect_DefaultConstruct,
          MapEffect_DefaultConstruct);
using EffectFn = decltype(&MapEffect_Construct);
S3RE_HOOK(0x00543880, MapEffect_Construct, EffectFn, Original_MapEffect_Construct, MapEffect_Construct);

// MapEffect::SetLinks (0x00544290): (list, previous, next) thiscall, ret
// 0xc. The records are kept in doubly linked lists (heads at table +0x5cc60
// + list * 4, pushed by 0x545df0 and unlinked by 0x545e40): +0x40 = list;
// +0x44 = previous and +0x48 = next unless the argument is -1 (keep). EAX =
// next (the last argument loaded).

// Purpose: Links a map effect record into one of the effect table's lists
// (probably one list per kind or state of effect), or updates its links.
std::uint32_t __fastcall MapEffect_SetLinks(MapEffect* self, void*, std::uint32_t list, std::uint32_t previous,
                                            std::uint32_t next) {
    self->list = list;
    if (previous != kKeepLink) {
        self->previous = previous;
    }
    if (next != kKeepLink) {
        self->next = next;
    }
    return next;
}

using SetLinksFn = decltype(&MapEffect_SetLinks);
S3RE_HOOK(0x00544290, MapEffect_SetLinks, SetLinksFn, Original_MapEffect_SetLinks, MapEffect_SetLinks);

// The 13 make functions (0x543930..0x543f70; our names MapEffect_Make_<address>)
// are thiscall on the destination record, with 3 to 13 stack arguments (ret
// 4 * count). Each pushes a fixed mix of its arguments, constants and the
// caller's EDX (which the original code passes along as it is: a value left
// in the register by the caller) as the 20 constructor arguments, builds the
// record in a 0x4c-byte stack temporary with 0x543880 and copies all 19
// dwords into ECX (rep movs). EAX = ECX. The argument mapping per function
// (a<i> = stack argument i, edx = the caller's EDX) is written out below; it
// was read off the push sequences by a script and checked by the tests.
//
// The copy includes the five padding bytes the constructor never writes
// (+0x2a, +0x2b, +0x3b, +0x3e, +0x3f), so the original leaves whatever was
// on its stack there. Ours does the same with its own temporary; the values
// differ between the two (stack garbage), and the tests ignore exactly these
// bytes.

namespace {

// The record bytes the constructor never writes (MapEffect::pad*).
constexpr std::size_t kPaddingBytes[] = {offsetof(MapEffect, pad2a), offsetof(MapEffect, pad2a) + 1,
                                         offsetof(MapEffect, pad3b), offsetof(MapEffect, pad3e),
                                         offsetof(MapEffect, pad3e) + 1};

layout::MapEffect* MakeEffect(MapEffect* self, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                 std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                 std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, std::uint32_t a13, std::uint32_t a14,
                 std::uint32_t a15, std::uint32_t a16, std::uint32_t a17, std::uint32_t a18, std::uint32_t a19,
                 std::uint32_t a20) {
    MapEffect temporary;  // padding left uninitialized, as in the original
    MapEffect_Construct(&temporary, nullptr, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16,
                        a17, a18, a19, a20);
    std::memcpy(self, &temporary, sizeof(MapEffect));
    return self;
}

}  // namespace

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543930(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    return MakeEffect(self, tick, a0, a0, 0u, 0u, a1, a2, a1, a2, 0u, a3, a4, a3, a4,
                      a5, 0u, a0, kUnset8, 0u, kUnset32);
}

using Make6Fn = decltype(&MapEffect_Make_543930);
S3RE_HOOK(0x00543930, MapEffect_Make_543930, Make6Fn, Original_MapEffect_Make_543930, MapEffect_Make_543930);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_5439a0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6) {
    return MakeEffect(self, tick, a0, a0, 0u, 0u, a1, a2, a1, a2, 0u, a3, a4, a3, a4,
                      a5, 0u, a0, a6, 0u, kUnset32);
}

S3RE_HOOK(0x005439a0, MapEffect_Make_5439a0, decltype(&MapEffect_Make_5439a0), Original_MapEffect_Make_5439a0, MapEffect_Make_5439a0);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543a10(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    return MakeEffect(self, tick, a0, a9, 0u, 0u, a1, a2, a3, a4, 0u, a5, a6, a5, a6,
                      a7, a8, a9, kUnset8, 0u, kUnset32);
}

S3RE_HOOK(0x00543a10, MapEffect_Make_543a10, decltype(&MapEffect_Make_543a10), Original_MapEffect_Make_543a10, MapEffect_Make_543a10);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543aa0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                                       std::uint32_t a11, std::uint32_t a12) {
    return MakeEffect(self, tick, a0, a12, 0u, 0u, a1, a2, a3, a4, a5, a6, a7, a8, a9,
                      a10, a11, a12, kUnset8, 0u, kUnset32);
}

using Make13Fn = decltype(&MapEffect_Make_543aa0);
using Make7Fn = decltype(&MapEffect_Make_5439a0);
using Make10Fn = decltype(&MapEffect_Make_543a10);
S3RE_HOOK(0x00543aa0, MapEffect_Make_543aa0, Make13Fn, Original_MapEffect_Make_543aa0, MapEffect_Make_543aa0);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543b40(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7) {
    return MakeEffect(self, a1, a2, a2, tick, a0, a3, a4, a3, a4, 0u, a5, a6, a5, a6,
                      a7, 0u, a2, kUnset8, 0u, kUnset32);
}

using Make8Fn = decltype(&MapEffect_Make_543b40);
S3RE_HOOK(0x00543b40, MapEffect_Make_543b40, decltype(&MapEffect_Make_543b40), Original_MapEffect_Make_543b40, MapEffect_Make_543b40);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543bc0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    return MakeEffect(self, a1, a2, a9, tick, a0, a3, a4, a3, a4, 0u, a5, a6, a5, a6,
                      a7, a8, a9, kUnset8, 0u, kUnset32);
}

S3RE_HOOK(0x00543bc0, MapEffect_Make_543bc0, decltype(&MapEffect_Make_543bc0), Original_MapEffect_Make_543bc0, MapEffect_Make_543bc0);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543c40(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                                       std::uint32_t a11) {
    return MakeEffect(self, tick, a0, a11, 0u, 0u, a1, a2, a3, a4, a5, a6, a7, a8, a9,
                      a10, 0u, a11, kUnset8, 0u, kUnset32);
}

using Make12Fn = decltype(&MapEffect_Make_543c40);
S3RE_HOOK(0x00543c40, MapEffect_Make_543c40, Make12Fn, Original_MapEffect_Make_543c40, MapEffect_Make_543c40);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543ce0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8) {
    return MakeEffect(self, a1, a2, a8, tick, a0, a3, a4, a3, a4, 0u, a5, a6, a5, a6,
                      a7, 0u, a8, kUnset8, 0u, kUnset32);
}

using Make9Fn = decltype(&MapEffect_Make_543ce0);
S3RE_HOOK(0x00543ce0, MapEffect_Make_543ce0, Make9Fn, Original_MapEffect_Make_543ce0, MapEffect_Make_543ce0);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543d60(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    return MakeEffect(self, a1, a2, a3, tick, a0, a4, a5, a4, a5, 0u, a6, a7, a6, a7,
                      a8, 0u, a9, kUnset8, 0u, kUnset32);
}

S3RE_HOOK(0x00543d60, MapEffect_Make_543d60, decltype(&MapEffect_Make_543d60), Original_MapEffect_Make_543d60, MapEffect_Make_543d60);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543df0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10) {
    return MakeEffect(self, a1, a2, a3, tick, a0, a4, a5, a4, a5, 0u, a6, a7, a6, a7,
                      a8, a9, a10, kUnset8, 0u, kUnset32);
}

using Make11Fn = decltype(&MapEffect_Make_543df0);
S3RE_HOOK(0x00543df0, MapEffect_Make_543df0, Make11Fn, Original_MapEffect_Make_543df0, MapEffect_Make_543df0);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543e80(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6) {
    return MakeEffect(self, tick, a0, a0, 0u, 0u, a1, a2, a1, a2, 0u, a3, a4, a3, a4,
                      a5, 0u, a0, kUnset8, a6, kUnset32);
}

S3RE_HOOK(0x00543e80, MapEffect_Make_543e80, decltype(&MapEffect_Make_543e80), Original_MapEffect_Make_543e80, MapEffect_Make_543e80);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543ef0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                       std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                       std::uint32_t a7) {
    return MakeEffect(self, tick, a0, a1, 0u, 0u, a2, a3, a2, a3, 0u, a4, a5, a4, a5,
                      a6, 0u, a7, kUnset8, 0u, kUnset32);
}

S3RE_HOOK(0x00543ef0, MapEffect_Make_543ef0, decltype(&MapEffect_Make_543ef0), Original_MapEffect_Make_543ef0, MapEffect_Make_543ef0);

// Purpose: Builds a map effect record of one kind (probably one kind of
// visual effect; meaning of the fixed values unknown) in place.
layout::MapEffect* __fastcall MapEffect_Make_543f70(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2) {
    return MakeEffect(self, tick, kUnset32, 1u, 0u, 0u, a0, a1, a0, a1, 0u, 0u, 0u,
                      0u, 0u, kUnset32, 0u, 0u, kUnset8, 0u, a2);
}

using Make3Fn = decltype(&MapEffect_Make_543f70);
S3RE_HOOK(0x00543f70, MapEffect_Make_543f70, Make3Fn, Original_MapEffect_Make_543f70, MapEffect_Make_543f70);

// Batch 25.
//
// MapEffect_PositionAt (0x00544210): (tick, int* x, int* y) thiscall on a
//   record, ret 0xc. Linear interpolation from (+0x8, +0xc) at the start
//   tick +0x0 to (+0x10, +0x14) over the duration word +0x4 (signed):
//   *x = x0 + (x1 - x0) * (tick - start) / duration, the same for *y (32-bit
//   products, signed division). If the word +0x28 (signed, probably an arc
//   height) is not 0, *y -= arc * min(tick - start, duration - (tick -
//   start)) * 2 / duration: a hop that peaks halfway. The fields are read
//   again after each store, as in the original. EAX not used by callers.
// MapEffects_SetMapSize (0x00544320): (a, b) thiscall on the effect table
//   (world+0x14d2bc8), ret 8; called once at game start with (map size,
//   200). +0x668b4 = 24a + 2b and +0x668b8 = 9a + 2b (probably the map's
//   size in pixels plus a margin), +0x668a4 / +0x668a8 = (each - 1) / 256 +
//   1 (blocks of 256 pixels; signed division), +0x668b0 = the product of
//   the two block counts / 16 (signed). EAX = that last value.

using SetMapSizeFn = std::int32_t(__fastcall*)(MapEffectTable* self, void* edx, std::int32_t a, std::int32_t b);

void __fastcall MapEffect_PositionAt(MapEffect* self, void* edx, std::int32_t tick, std::int32_t* x, std::int32_t* y);
void __fastcall MapEffects_SetMapSize(MapEffectTable* self, void* edx, std::int32_t a, std::int32_t b);

namespace {

// The effect table's grid: blocks of 256 x 256 pixels, each with a list of
// the effects that end in it.
constexpr std::int32_t kBlockPixels = 256;
constexpr std::uint32_t kTileWidthPixels = 24;
constexpr std::uint32_t kTileHeightPixels = 9;

// The number of blocks that cover `pixels` (> 0): (pixels - 1) / 256 + 1,
// signed like the original.
std::int32_t BlocksFor(std::int32_t pixels) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(pixels) - 1) / kBlockPixels + 1;
}

// (a * b) / c with the 32-bit wrap-around of imul and a signed idiv.
std::int32_t MulDiv32(std::int32_t a, std::int32_t b, std::int32_t c) {
    const auto product = static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
    return product / c;
}

}  // namespace

using PositionAtFn = decltype(&MapEffect_PositionAt);
S3RE_HOOK(0x00544210, MapEffect_PositionAt, PositionAtFn, Original_MapEffect_PositionAt, MapEffect_PositionAt);

// Purpose: Where a moving map effect is at a given tick (probably flying
// objects such as stones or spells, with a parabolic hop).
// The outputs may alias the record (the tests check that): every field is
// read again after a store, as in the original (MSVC does no type-based
// alias analysis, so the later field reads see the int32 stores).
void __fastcall MapEffect_PositionAt(MapEffect* self, void* /*edx*/, std::int32_t tick, std::int32_t* x, std::int32_t* y) {
    const auto elapsed = [&]() {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(tick) - self->start_tick);
    };
    const std::int32_t x0 = self->start_x;
    *x = static_cast<std::int32_t>(static_cast<std::uint32_t>(MulDiv32(
                                       static_cast<std::int32_t>(static_cast<std::uint32_t>(self->end_x) - static_cast<std::uint32_t>(x0)),
                                       elapsed(), self->duration)) + static_cast<std::uint32_t>(x0));
    const std::int32_t y0 = self->start_y;
    std::int32_t yy = static_cast<std::int32_t>(static_cast<std::uint32_t>(MulDiv32(
                                                    static_cast<std::int32_t>(static_cast<std::uint32_t>(self->end_y) - static_cast<std::uint32_t>(y0)),
                                                    elapsed(), self->duration)) + static_cast<std::uint32_t>(y0));
    *y = yy;
    const std::int16_t arc = self->arc;
    if (arc != 0) {
        const std::int32_t duration = self->duration;
        const std::uint32_t start = self->start_tick;
        std::int32_t a = static_cast<std::int32_t>(static_cast<std::uint32_t>(tick) - start);
        const std::int32_t b = static_cast<std::int32_t>(static_cast<std::uint32_t>(duration) - static_cast<std::uint32_t>(tick) + start);
        if (a >= b) {
            a = b;
        }
        const std::uint32_t product = static_cast<std::uint32_t>(arc) * static_cast<std::uint32_t>(a) * 2u;
        yy = static_cast<std::int32_t>(static_cast<std::uint32_t>(yy) - static_cast<std::uint32_t>(static_cast<std::int32_t>(product) / duration));
        *y = yy;
    }
}

S3RE_HOOK(0x00544320, MapEffects_SetMapSize, decltype(&MapEffects_SetMapSize), Original_MapEffects_SetMapSize, MapEffects_SetMapSize);

// Purpose: Sets up the map effect table's grid of 256-pixel blocks for the
// map size at the start of a game (probably to find the effects to draw).
// `a` is the map size in tiles, `b` a margin (200 at the only call).
void __fastcall MapEffects_SetMapSize(MapEffectTable* self, void* /*edx*/, std::int32_t a, std::int32_t b) {
    const auto ua = static_cast<std::uint32_t>(a), ub = static_cast<std::uint32_t>(b);
    // Probably the map's size in pixels (24 per tile across, 9 down) plus
    // twice the margin; 32-bit wrap-around as in the original.
    const auto width = static_cast<std::int32_t>(kTileWidthPixels * ua + 2 * ub);
    const auto height = static_cast<std::int32_t>(kTileHeightPixels * ua + 2 * ub);
    self->width = width;
    self->height = height;
    const std::int32_t blocksX = BlocksFor(width);
    self->blocks_x = blocksX;
    const std::int32_t blocksY = BlocksFor(height);
    self->blocks_y = blocksY;
    // Meaning of the sixteenth unknown.
    const std::int32_t cells = static_cast<std::int32_t>(static_cast<std::uint32_t>(blocksY) * static_cast<std::uint32_t>(blocksX)) / 16;
    self->block_count_16 = cells;
}

// ---------------------------------------------------------------------------
// Batch 26: adding effects to the table and the functions that create them
// ---------------------------------------------------------------------------
//
// The effect table (ECX; world+0x14d2bc8): records 1..4999 at this + slot *
// 0x4c (slot 0 is never used; a record is free while its dword +0 is 0),
// list heads at +0x5cc60 + cell * 4 (one list per 256x256-pixel block of
// the map, cell = by * blocksX + bx + 1), the number of slots in use so far
// at +0x668a0, blocks per row at +0x668a4 (see MapEffects_SetMapSize).
//
// MapEffects_FindFreeSlot (0x00545ee0): () the first slot 1..count whose
//   record's dword +0 is 0; otherwise count + 1 if that is below 5000
//   (count is increased), else DebugLog "EFFECT: Effect overflow" and 0.
//   EAX = the slot.
// MapEffects_CellOfPosition (0x00545eb0): (x, y) ret 8: (y / 256) *
//   blocksX + x / 256 + 1 (signed divisions rounding towards 0; 32-bit
//   product). EAX = the cell.
// MapEffects_LinkIntoCell (0x00545df0): (cell, slot) ret 8: SetLinks(cell,
//   0, head) on the record (head = the cell's list head), then, if the
//   record's next (+0x48) is not 0, SetLinks(cell, slot, -1) on that next
//   record; head = slot. EAX = 0 when there was no next record, else -1
//   (SetLinks' result).
// MapEffects_Add (0x005445e0): (const MapEffect* effect) ret 4: slot =
//   FindFreeSlot(); if not 0: copies the 0x4c bytes into the slot, then
//   LinkIntoCell(CellOfPosition(effect+0x10, effect+0x14), slot) (the
//   effect's end position, read from the source). EAX = 0 without a slot,
//   else LinkIntoCell's result.
//
// The "spawn" functions below (our names; thiscall on the table, all in
// Volker\LogicInit.cpp's range) build records with the make functions in a
// 0x4c-byte stack temporary and add them; a<i> are the stack arguments,
// "edx" is what each passes as the make function's EDX (the record's start
// tick). EAX = the last Add's result unless noted.
//   0x005450d0 (5 args): Make_543ef0(edx a1; 0x23, 0xa, a2, a3, a4, a5,
//              0x30001, 2).
//   0x00545120 (5 args, a4/a5 unused): Make_543f70(edx a1; a2, a3, 0x18).
//   0x00544f20 (5 args): Make_543930(edx a1; 0x10, a2, a3, a4, a5 + 5,
//              0xd0026), then Make_543f70(edx a1; a2, a3, 0x5d).
//   0x00545070 (5 args): the same with 0x63 instead of 0x5d.
//   0x00544dc0 (7 args): with k = a2 (0..3; the original indexes stack
//              arrays with it, other values read its stack):
//              Make_543ce0(edx 0; a3, a1 + T0[k], T1[k], a4, a5, a6, a7,
//              G[k], 0xc), T0 = S3.EXE 0x65a19c, T1 = 0x65a1ac, G =
//              {0xd000f, 0x170016, 0x210015, 0x2b0014}.
//   0x00545860 (9 args, a4..a9 unused): Make_543f70(edx a1 + 0x14 * n;
//              a2, a3, 0x70) for n = 0, 1, 2. EAX = 0x3c.
//   0x00544e70 (7 args): if the low byte of a7 is 3: Make_5439a0(edx a1;
//              0x16, a2, a3, a4, a5, 0x2a0012, a6), then Make_543f70(edx
//              a1; a2, a3, 0x71); otherwise 0xc0012 and 0x23.
//   0x00544f80 (5 args): Make_543930(edx a1 + d; 9, a2 + dx, a3 + dy, a4,
//              a5, 0xd0031) for (d, dx, dy) = (0, 10, -5), (7, -2, 20),
//              (1, 0, 0), (5, 20, 5), then Make_543f70(edx a1; a2, a3,
//              0x5d).
// The records' five padding bytes come from the make functions' stack
// temporaries (see the make functions), in the original as in ours.

using Spawn5Fn = std::uint32_t(__fastcall*)(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3,
                                            std::uint32_t a4, std::uint32_t a5);

std::uint32_t __fastcall MapEffects_FindFreeSlot(MapEffectTable* self, void* edx);
std::int32_t __fastcall MapEffects_CellOfPosition(MapEffectTable* self, void* edx, std::int32_t x, std::int32_t y);
std::uint32_t __fastcall MapEffects_LinkIntoCell(MapEffectTable* self, void* edx, std::uint32_t cell, std::uint32_t slot);
std::uint32_t __fastcall MapEffects_Add(MapEffectTable* self, void* edx, const MapEffect* effect);

namespace {

constexpr std::size_t kEffectSlots = sizeof(MapEffectTable::records) / sizeof(MapEffect);  // 5000

}  // namespace

using FindFreeSlotFn = decltype(&MapEffects_FindFreeSlot);
S3RE_HOOK(0x00545ee0, MapEffects_FindFreeSlot, FindFreeSlotFn, Original_MapEffects_FindFreeSlot,
          MapEffects_FindFreeSlot);

// Purpose: Finds a free record in the map effect table (reusing freed ones
// first); 0 when all 4999 are taken.
std::uint32_t __fastcall MapEffects_FindFreeSlot(MapEffectTable* self, void* /*edx*/) {
    const std::int32_t used = self->slots_used;
    std::int32_t slot = 1;  // slot 0 is never used
    for (; slot <= used; ++slot) {
        if (self->records[slot].start_tick == 0) {  // a free record
            return static_cast<std::uint32_t>(slot);
        }
    }
    slot = used + 1;
    if (slot < static_cast<std::int32_t>(kEffectSlots)) {
        self->slots_used = slot;
        return static_cast<std::uint32_t>(slot);
    }
    GameDebugLog(texts::kEffectOverflow);
    return 0;
}

using CellOfPositionFn = decltype(&MapEffects_CellOfPosition);
S3RE_HOOK(0x00545eb0, MapEffects_CellOfPosition, CellOfPositionFn, Original_MapEffects_CellOfPosition,
          MapEffects_CellOfPosition);

// Purpose: The 256x256-pixel block of the map that a position (in pixels)
// falls into; each block keeps a list of the effects in it (probably so the
// drawing only visits the effects on screen).
std::int32_t __fastcall MapEffects_CellOfPosition(MapEffectTable* self, void* /*edx*/, std::int32_t x, std::int32_t y) {
    // Cells count from 1 (cell 0 is not used).
    const std::uint32_t row = static_cast<std::uint32_t>(y / kBlockPixels) * static_cast<std::uint32_t>(self->blocks_x);
    return static_cast<std::int32_t>(row + static_cast<std::uint32_t>(x / kBlockPixels) + 1);
}

using LinkIntoCellFn = decltype(&MapEffects_LinkIntoCell);
S3RE_HOOK(0x00545df0, MapEffects_LinkIntoCell, LinkIntoCellFn, Original_MapEffects_LinkIntoCell,
          MapEffects_LinkIntoCell);

// Purpose: Puts an effect record at the front of its block's list.
// Slots and cells are not range-checked (as in the original): indexing with
// any 32-bit value gives the original's 32-bit address arithmetic.
std::uint32_t __fastcall MapEffects_LinkIntoCell(MapEffectTable* self, void* /*edx*/, std::uint32_t cell, std::uint32_t slot) {
    MapEffect* record = &self->records[slot];
    MapEffect_SetLinks(record, nullptr, cell, 0, self->cell_heads[cell]);
    std::uint32_t result = record->next;
    if (result != 0) {
        result = MapEffect_SetLinks(&self->records[result], nullptr, cell, slot, kKeepLink);
    }
    self->cell_heads[cell] = slot;
    return result;
}

using AddEffectFn = decltype(&MapEffects_Add);
S3RE_HOOK(0x005445e0, MapEffects_Add, AddEffectFn, Original_MapEffects_Add, MapEffects_Add);

// Purpose: Adds a map effect (probably a visual effect such as smoke or a
// spell) to the table and to the list of its map block; dropped when the
// table is full.
std::uint32_t __fastcall MapEffects_Add(MapEffectTable* self, void* /*edx*/, const MapEffect* effect) {
    const std::uint32_t slot = MapEffects_FindFreeSlot(self, nullptr);
    if (slot == 0) {
        return 0;
    }
    std::memcpy(&self->records[slot], effect, sizeof(MapEffect));
    const std::int32_t cell = MapEffects_CellOfPosition(self, nullptr, effect->end_x, effect->end_y);
    return MapEffects_LinkIntoCell(self, nullptr, static_cast<std::uint32_t>(cell), slot);
}

void __fastcall MapEffects_Spawn_5450d0(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
void __fastcall MapEffects_Spawn_545120(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
void __fastcall MapEffects_Spawn_544f20(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
void __fastcall MapEffects_Spawn_545070(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
void __fastcall MapEffects_Spawn_544f80(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
void __fastcall MapEffects_Spawn_544dc0(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                                 std::uint32_t a6, std::uint32_t a7);
std::uint32_t __fastcall MapEffects_Spawn_544e70(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                                 std::uint32_t a6, std::uint32_t a7);
std::uint32_t __fastcall MapEffects_Spawn_545860(MapEffectTable* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                                 std::uint32_t a6, std::uint32_t a7, std::uint32_t a8,
                                                 std::uint32_t a9);

S3RE_HOOK(0x005450d0, MapEffects_Spawn_5450d0, decltype(&MapEffects_Spawn_5450d0), Original_MapEffects_Spawn_5450d0, MapEffects_Spawn_5450d0);

// Purpose: Adds one map effect of a fixed kind (35 ticks, graphics
// 0x30001; meaning unknown).
void __fastcall MapEffects_Spawn_5450d0(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    MapEffect effect;
    MapEffect_Make_543ef0(&effect, a1, /*duration*/ 35, /*+0x06*/ 10, a2, a3, a4, a5, /*+0x2c*/ 0x30001,
                          /*+0x32*/ 2);
    MapEffects_Add(self, nullptr, &effect);
}

S3RE_HOOK(0x00545120, MapEffects_Spawn_545120, decltype(&MapEffects_Spawn_545120), Original_MapEffects_Spawn_545120, MapEffects_Spawn_545120);

// Purpose: Adds one stationary map effect with the value 24 (0x18; record
// +0x34, meaning unknown) at a position.
void __fastcall MapEffects_Spawn_545120(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t, std::uint32_t) {
    MapEffect effect;
    MapEffect_Make_543f70(&effect, a1, a2, a3, /*+0x34*/ 24);
    MapEffects_Add(self, nullptr, &effect);
}

namespace {

// 0x544f20 / 0x545070: a 16-tick flight from (a2, a3) to (a4, a5 + 5)
// and a stationary effect at the start; they differ only in the latter's
// value `kind` (record +0x34).
std::uint32_t SpawnPair(MapEffectTable* self, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                        std::uint32_t a5, std::uint32_t kind) {
    MapEffect effect;
    MapEffect_Make_543930(&effect, a1, /*duration*/ 16, a2, a3, a4, a5 + 5, /*+0x2c*/ 0xd0026);
    MapEffects_Add(self, nullptr, &effect);
    MapEffect_Make_543f70(&effect, a1, a2, a3, kind);
    return MapEffects_Add(self, nullptr, &effect);
}

}  // namespace

S3RE_HOOK(0x00544f20, MapEffects_Spawn_544f20, decltype(&MapEffects_Spawn_544f20), Original_MapEffects_Spawn_544f20, MapEffects_Spawn_544f20);

// Purpose: Adds a moving effect (graphics 0xd0026) plus a stationary one
// with the value 93 (0x5d) at the start (probably a projectile and its
// launch effect).
void __fastcall MapEffects_Spawn_544f20(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    SpawnPair(self, a1, a2, a3, a4, a5, 93);
}

S3RE_HOOK(0x00545070, MapEffects_Spawn_545070, decltype(&MapEffects_Spawn_545070), Original_MapEffects_Spawn_545070, MapEffects_Spawn_545070);

// Purpose: The same pair of effects as 0x544f20 with the value 99 (0x63)
// for the stationary one.
void __fastcall MapEffects_Spawn_545070(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    SpawnPair(self, a1, a2, a3, a4, a5, 99);
}

S3RE_HOOK(0x00544f80, MapEffects_Spawn_544f80, decltype(&MapEffects_Spawn_544f80), Original_MapEffects_Spawn_544f80, MapEffects_Spawn_544f80);

// Purpose: Adds four staggered effects (graphics 0xd0031) around a position
// plus a stationary one with the value 93 (0x5d) (probably a burst of
// sparks or smoke).
void __fastcall MapEffects_Spawn_544f80(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    struct Burst {
        std::uint32_t delay;  // ticks after a1
        std::int32_t dx, dy;  // pixels from (a2, a3)
    };
    static constexpr Burst kBursts[4] = {{0, 10, -5}, {7, -2, 20}, {1, 0, 0}, {5, 20, 5}};
    MapEffect effect;
    for (const Burst& burst : kBursts) {
        MapEffect_Make_543930(&effect, a1 + burst.delay, /*duration*/ 9,
                              a2 + static_cast<std::uint32_t>(burst.dx), a3 + static_cast<std::uint32_t>(burst.dy),
                              a4, a5, /*+0x2c*/ 0xd0031);
        MapEffects_Add(self, nullptr, &effect);
    }
    MapEffect_Make_543f70(&effect, a1, a2, a3, /*+0x34*/ 93);
    MapEffects_Add(self, nullptr, &effect);
}

S3RE_HOOK(0x00544dc0, MapEffects_Spawn_544dc0, decltype(&MapEffects_Spawn_544dc0), Original_MapEffects_Spawn_544dc0, MapEffects_Spawn_544dc0);

// Purpose: Adds one effect whose graphics and offsets depend on a variant
// 0..3 (probably a direction or a race).
void __fastcall MapEffects_Spawn_544dc0(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                                 std::uint32_t a6, std::uint32_t a7) {
    static constexpr std::uint32_t kGraphics[4] = {0xd000f, 0x170016, 0x210015, 0x2b0014};
    const std::uint32_t* offsets0 = g_spawnOffsetsX;
    const std::uint32_t* offsets1 = g_spawnOffsetsY;
    MapEffect effect;
    MapEffect_Make_543ce0(&effect, 0, a3, offsets0[a2] + a1, offsets1[a2], a4, a5, a6, a7, kGraphics[a2],
                          /*+0x32*/ 12);
    MapEffects_Add(self, nullptr, &effect);
}

using Spawn7Fn = decltype(&MapEffects_Spawn_544e70);
S3RE_HOOK(0x00544e70, MapEffects_Spawn_544e70, Spawn7Fn, Original_MapEffects_Spawn_544e70, MapEffects_Spawn_544e70);

// Purpose: Adds a moving effect of 22 ticks and a stationary one; variant
// 3 (probably the Amazons) uses other graphics (0x2a0012, value 113) than
// the rest (0xc0012, 35).
std::uint32_t __fastcall MapEffects_Spawn_544e70(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                                 std::uint32_t a6, std::uint32_t a7) {
    const bool three = static_cast<std::uint8_t>(a7) == 3;
    MapEffect effect;
    MapEffect_Make_5439a0(&effect, a1, /*duration*/ 22, a2, a3, a4, a5,
                          /*+0x2c*/ three ? 0x2a0012u : 0xc0012u, a6);
    MapEffects_Add(self, nullptr, &effect);
    MapEffect_Make_543f70(&effect, a1, a2, a3, /*+0x34*/ three ? 113u : 35u);
    return MapEffects_Add(self, nullptr, &effect);
}

using Spawn9Fn = decltype(&MapEffects_Spawn_545860);
S3RE_HOOK(0x00545860, MapEffects_Spawn_545860, Spawn9Fn, Original_MapEffects_Spawn_545860, MapEffects_Spawn_545860);

// Purpose: Adds three stationary effects with the value 112 (0x70) at one
// position, starting 20 ticks apart (probably a repeating animation).
// Returns 60 (probably the total duration).
std::uint32_t __fastcall MapEffects_Spawn_545860(MapEffectTable* self, void* /*edx*/, std::uint32_t a1, std::uint32_t a2,
                                                 std::uint32_t a3, std::uint32_t, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t, std::uint32_t) {
    constexpr std::uint32_t kRepeats = 3;
    constexpr std::uint32_t kInterval = 20;  // ticks
    MapEffect effect;
    for (std::uint32_t n = 0; n < kRepeats; ++n) {
        MapEffect_Make_543f70(&effect, a1 + kInterval * n, a2, a3, /*+0x34*/ 112);
        MapEffects_Add(self, nullptr, &effect);
    }
    return kRepeats * kInterval;
}

}  // namespace s3re::game
