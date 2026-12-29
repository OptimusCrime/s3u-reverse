// AI::WrappedPos (our name; Rainer\CompMapWorkerAgent.cpp): a position on a
// width x height grid that wraps around at the edges, used by the computer
// players' site searches (a spiral around a start position,
// HOUSE_GROUND_REQUEST_NOTE::NextSpiralPosition 0x5763a0; MakeBuildOrders
// 0x56cd90; 0x571c40, 0x571fa0). All thiscall.
//
//   0x00597070 WrappedPos() : SetSize(1, 1), SetPosition(0, 0). EAX = this.
//   0x00597090 WrappedPos(x, y, width, height), ret 0x10: SetSize(width,
//              height), SetPosition(x, y). EAX = this.
//   0x005970c0 SetPosition(x, y), ret 8: words +0/+2, dwords +8/+0xc = 0,
//              then Wrap. EAX = Wrap's.
//   0x005970f0 SetSize(width, height), ret 8: words +4/+6, then Wrap.
//   0x00597110 Step(direction), ret 4: one step with wrap-around: 0 x+1,
//              1 x+1 and y+1, 2 y+1, 3 x-1, 4 x-1 and y-1, 5 y-1 (jump table
//              0x5971d8); other directions do nothing. EAX is left over
//              (the callers don't use it).
//   0x005971f0 Distance(x, y), ret 8: |dx| + |dy| on the torus (a delta
//              above half the size counts as size - delta; 16-bit signed
//              compares). The upper half of EAX is left over (reproduced):
//              that of the sign extension of dx and of `this`.
//   0x00597250 Wrap(): WrapCoords(&x, &y) on its own fields.
//   0x00597260 WrapCoords(s16* x, s16* y), ret 8: x into [0, width), y
//              into [0, height): a value >= size by the remainder, a
//              negative one as size - (-v mod size), 0 when that equals the
//              size. EAX: the y step's quotient (y >= height) or y's new
//              value, sign-extended.
//   0x00597300 Advance(direction, count), ret 8: count steps in a
//              direction (as Step) without wrapping; EAX = 0 if the
//              position left the grid (the second coordinate isn't moved
//              then), else 1 (also for other directions).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

using namespace ai;

namespace {

// Calls of the other replaced members through their S3.EXE addresses.

// The directions of Step and Advance (jump tables 0x5971d8, 0x5973b8).
enum class GridDirection : std::uint16_t {
    Right = 0,      // x + 1
    DownRight = 1,  // x + 1, y + 1
    Down = 2,       // y + 1
    Left = 3,       // x - 1
    UpLeft = 4,     // x - 1, y - 1
    Up = 5,         // y - 1
};

using PairFn = std::uint32_t(__fastcall*)(WrappedPos* self, void* edx, std::uint32_t a, std::uint32_t b);
using WrapFn = std::uint32_t(__fastcall*)(WrappedPos* self, void* edx);

// One coordinate of WrapCoords (0x597267..0x5972a8, 0x5972a8..0x5972f1).
// Returns what the original leaves in EAX.
std::uint32_t WrapCoordinate(std::int16_t& value, std::uint16_t size) {
    const std::int32_t v = value;
    const std::int32_t limit = size;
    if (v >= limit) {
        value = static_cast<std::int16_t>(v % limit);
        return static_cast<std::uint32_t>(v / limit);
    }
    if (value < 0) {
        value = static_cast<std::int16_t>(size - (-v) % limit);
        // EAX keeps the value from before this correction.
        const auto wrapped = static_cast<std::uint32_t>(static_cast<std::int32_t>(value));
        if (static_cast<std::int32_t>(value) == limit) {
            value = 0;
        }
        return wrapped;
    }
    return static_cast<std::uint32_t>(v);
}

// Advances a coordinate by one and wraps it to 0 at the size (equality
// only, as the original compares).
void StepUp(std::int16_t& value, std::uint16_t size) {
    ++value;
    if (static_cast<std::int32_t>(value) == static_cast<std::int32_t>(size)) {
        value = 0;
    }
}

void StepDown(std::int16_t& value, std::uint16_t size) {
    --value;
    if (value < 0) {
        value = static_cast<std::int16_t>(size - 1);
    }
}

// |delta| of one axis, folded at half the size (0x5971f2..0x597218).
std::uint32_t FoldedDelta(std::int16_t delta, std::uint16_t size) {
    const auto magnitude = static_cast<std::uint32_t>(delta < 0 ? -static_cast<std::int32_t>(delta) : delta);
    const auto half = static_cast<std::uint16_t>(size >> 1);
    if (static_cast<std::int16_t>(magnitude) > static_cast<std::int16_t>(half)) {
        return size - magnitude;
    }
    return magnitude;
}

}  // namespace

WrappedPos* __fastcall AI_WrappedPos_Construct(WrappedPos* self, void* edx);
WrappedPos* __fastcall AI_WrappedPos_ConstructXywh(WrappedPos* self, void* edx, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t width, std::uint32_t height);
void __fastcall AI_WrappedPos_SetPosition(WrappedPos* self, void* edx, std::uint32_t x, std::uint32_t y);
void __fastcall AI_WrappedPos_SetSize(WrappedPos* self, void* edx, std::uint32_t width,
                                               std::uint32_t height);
void __fastcall AI_WrappedPos_Step(WrappedPos* self, void* edx, std::uint32_t direction);
std::uint16_t __fastcall AI_WrappedPos_Distance(WrappedPos* self, void* edx, std::uint32_t x, std::uint32_t y);
void __fastcall AI_WrappedPos_Wrap(WrappedPos* self, void* edx);
std::uint32_t __fastcall AI_WrappedPos_WrapCoords(WrappedPos* self, void* edx, std::int16_t* x, std::int16_t* y);
std::uint32_t __fastcall AI_WrappedPos_Advance(WrappedPos* self, void* edx, std::uint32_t direction,
                                               std::uint32_t count);

using ConstructFn = decltype(&AI_WrappedPos_Construct);
S3RE_HOOK(0x00597070, AI_WrappedPos_Construct, ConstructFn, Original_AI_WrappedPos_Construct,
          AI_WrappedPos_Construct);
using ConstructXywhFn = decltype(&AI_WrappedPos_ConstructXywh);
S3RE_HOOK(0x00597090, AI_WrappedPos_ConstructXywh, ConstructXywhFn, Original_AI_WrappedPos_ConstructXywh,
          AI_WrappedPos_ConstructXywh);
S3RE_HOOK(0x005970c0, AI_WrappedPos_SetPosition, decltype(&AI_WrappedPos_SetPosition), Original_AI_WrappedPos_SetPosition,
          AI_WrappedPos_SetPosition);
S3RE_HOOK(0x005970f0, AI_WrappedPos_SetSize, decltype(&AI_WrappedPos_SetSize), Original_AI_WrappedPos_SetSize, AI_WrappedPos_SetSize);
using StepFn = decltype(&AI_WrappedPos_Step);
S3RE_HOOK(0x00597110, AI_WrappedPos_Step, StepFn, Original_AI_WrappedPos_Step, AI_WrappedPos_Step);
S3RE_HOOK(0x005971f0, AI_WrappedPos_Distance, decltype(&AI_WrappedPos_Distance), Original_AI_WrappedPos_Distance, AI_WrappedPos_Distance);
S3RE_HOOK(0x00597250, AI_WrappedPos_Wrap, decltype(&AI_WrappedPos_Wrap), Original_AI_WrappedPos_Wrap, AI_WrappedPos_Wrap);
using WrapCoordsFn = decltype(&AI_WrappedPos_WrapCoords);
S3RE_HOOK(0x00597260, AI_WrappedPos_WrapCoords, WrapCoordsFn, Original_AI_WrappedPos_WrapCoords,
          AI_WrappedPos_WrapCoords);
S3RE_HOOK(0x00597300, AI_WrappedPos_Advance, decltype(&AI_WrappedPos_Advance), Original_AI_WrappedPos_Advance, AI_WrappedPos_Advance);

// Purpose: Makes a 1 x 1 wrapping position at (0, 0) (a site search's
// cursor before it gets its real size).
WrappedPos* __fastcall AI_WrappedPos_Construct(WrappedPos* self, void* /*edx*/) {
    self->SetSize(1, 1);
    self->SetPosition(0, 0);
    return self;
}

// Purpose: Makes a wrapping position on a grid of the given size (a site
// search's cursor, starting at the search's centre).
WrappedPos* __fastcall AI_WrappedPos_ConstructXywh(WrappedPos* self, void* /*edx*/, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t width, std::uint32_t height) {
    self->SetSize(width, height);
    self->SetPosition(x, y);
    return self;
}

// Purpose: Moves a wrapping position to a new place (wrapped onto the grid).
void __fastcall AI_WrappedPos_SetPosition(WrappedPos* self, void* /*edx*/, std::uint32_t x,
                                                   std::uint32_t y) {
    self->x = static_cast<std::int16_t>(x);
    self->y = static_cast<std::int16_t>(y);
    self->unk08 = 0;
    self->unk0c = 0;
    self->Wrap();
}

// Purpose: Sets the grid size a wrapping position lives on.
void __fastcall AI_WrappedPos_SetSize(WrappedPos* self, void* /*edx*/, std::uint32_t width,
                                               std::uint32_t height) {
    self->width = static_cast<std::uint16_t>(width);
    self->height = static_cast<std::uint16_t>(height);
    self->Wrap();
}

// Purpose: Moves a wrapping position one step in one of six directions
// (the steps of a spiral search around a site).
void __fastcall AI_WrappedPos_Step(WrappedPos* self, void* /*edx*/, std::uint32_t direction) {
    switch (static_cast<GridDirection>(static_cast<std::uint16_t>(direction))) {  // the low word, as the original
    case GridDirection::Right: StepUp(self->x, self->width); break;
    case GridDirection::DownRight:
        StepUp(self->x, self->width);
        StepUp(self->y, self->height);
        break;
    case GridDirection::Down: StepUp(self->y, self->height); break;
    case GridDirection::Left: StepDown(self->x, self->width); break;
    case GridDirection::UpLeft:
        StepDown(self->x, self->width);
        StepDown(self->y, self->height);
        break;
    case GridDirection::Up: StepDown(self->y, self->height); break;
    default: break;
    }
}

// Purpose: The walking distance (in grid steps, around the edges where that
// is shorter) from a wrapping position to a point.
std::uint16_t __fastcall AI_WrappedPos_Distance(WrappedPos* self, void* /*edx*/, std::uint32_t x, std::uint32_t y) {
    const auto dx = static_cast<std::int16_t>(static_cast<std::uint16_t>(x) - self->x);
    const auto dy = static_cast<std::int16_t>(static_cast<std::uint16_t>(y) - self->y);
    // (AX: the site search, 0x571ca5 and 0x571ccb, compares the low word only)
    return static_cast<std::uint16_t>(FoldedDelta(dx, self->width) + FoldedDelta(dy, self->height));
}

// Purpose: Wraps the position onto its grid.
void __fastcall AI_WrappedPos_Wrap(WrappedPos* self, void* /*edx*/) {
    self->WrapCoords(&self->x, &self->y);
}

// Purpose: Wraps a pair of coordinates onto the position's grid.
std::uint32_t __fastcall AI_WrappedPos_WrapCoords(WrappedPos* self, void* /*edx*/, std::int16_t* x, std::int16_t* y) {
    WrapCoordinate(*x, self->width);
    return WrapCoordinate(*y, self->height);
}

// Purpose: Moves a position several steps in one direction without
// wrapping and tells whether it is still on the grid (e.g. whether a
// building's other end fits on the map).
std::uint32_t __fastcall AI_WrappedPos_Advance(WrappedPos* self, void* /*edx*/, std::uint32_t direction,
                                               std::uint32_t countArg) {
    const auto count = static_cast<std::int16_t>(countArg);
    const auto add = [count](std::int16_t& value) { value = static_cast<std::int16_t>(value + count); };
    const auto subtract = [count](std::int16_t& value) { value = static_cast<std::int16_t>(value - count); };
    const auto below = [](std::int16_t value, std::uint16_t size) {
        return static_cast<std::int32_t>(value) < static_cast<std::int32_t>(size);
    };
    switch (static_cast<GridDirection>(static_cast<std::uint16_t>(direction))) {  // the low word, as the original
    case GridDirection::Right: add(self->x); return below(self->x, self->width) ? 1 : 0;
    case GridDirection::DownRight:
        add(self->x);
        if (!below(self->x, self->width)) {
            return 0;
        }
        add(self->y);
        return below(self->y, self->height) ? 1 : 0;
    case GridDirection::Down: add(self->y); return below(self->y, self->height) ? 1 : 0;
    case GridDirection::Left: subtract(self->x); return self->x >= 0 ? 1 : 0;
    case GridDirection::UpLeft:
        subtract(self->x);
        if (self->x < 0) {
            return 0;
        }
        subtract(self->y);
        return self->y >= 0 ? 1 : 0;
    case GridDirection::Up: subtract(self->y); return self->y >= 0 ? 1 : 0;
    default: return 1;
    }
}

}  // namespace s3re::game
