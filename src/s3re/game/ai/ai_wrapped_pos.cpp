// A position on a width x height grid that wraps around at the edges, used by the computer players' site searches
// (Rainer\CompMapWorkerAgent.cpp).

#include "game/ai/ai_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

using namespace ai;

namespace {

// The directions of Step and Advance (jump tables 0x5971d8, 0x5973b8).
enum class GridDirection : std::uint16_t {
    Right = 0,      // x + 1
    DownRight = 1,  // x + 1, y + 1
    Down = 2,       // y + 1
    Left = 3,       // x - 1
    UpLeft = 4,     // x - 1, y - 1
    Up = 5,         // y - 1
};

// One coordinate of WrapCoords.
int WrapCoordinate(std::int16_t& value, std::uint16_t size) {
    const int v = value;
    const int limit = size;
    if (v >= limit) {
        value = static_cast<std::int16_t>(v % limit);
        return v / limit;
    }
    if (value < 0) {
        value = static_cast<std::int16_t>(size - (-v) % limit);
        const int wrapped = static_cast<int>(value);
        if (value == limit) {
            value = 0;
        }
        return wrapped;
    }
    return v;
}

// Advances a coordinate by one and wraps it to 0 at the size (equality only).
void StepUp(std::int16_t& value, std::uint16_t size) {
    ++value;
    if (value == size) {
        value = 0;
    }
}

void StepDown(std::int16_t& value, std::uint16_t size) {
    --value;
    if (value < 0) {
        value = static_cast<std::int16_t>(size - 1);
    }
}

// |delta| of one axis, folded at half the size.
int FoldedDelta(std::int16_t delta, std::uint16_t size) {
    const int magnitude = delta < 0 ? -static_cast<int>(delta) : delta;
    const auto half = static_cast<std::uint16_t>(size >> 1);
    if (static_cast<std::int16_t>(magnitude) > static_cast<std::int16_t>(half)) {
        return size - magnitude;
    }
    return magnitude;
}

}  // namespace

S3RE_METHOD(0x00597070, ai::WrappedPos::WrappedPos);
S3RE_METHOD(0x00597090, ai::WrappedPos::WrappedPos);
S3RE_METHOD(0x005970c0, ai::WrappedPos::SetPosition);
S3RE_METHOD(0x005970f0, ai::WrappedPos::SetSize);
S3RE_METHOD(0x00597110, ai::WrappedPos::Step);
S3RE_METHOD(0x005971f0, ai::WrappedPos::Distance);
S3RE_METHOD(0x00597250, ai::WrappedPos::Wrap);
S3RE_METHOD(0x00597260, ai::WrappedPos::WrapCoords);
S3RE_METHOD(0x00597300, ai::WrappedPos::Advance);

// 0x597090: A wrapping position on a grid of the given size (a site search's cursor, starting at the search's centre).
ai::WrappedPos::WrappedPos(int x, int y, int width, int height)
    : width(static_cast<std::uint16_t>(width)), height(static_cast<std::uint16_t>(height)) {
    SetPosition(x, y);
}

// 0x5970c0: Moves a wrapping position to a new place (wrapped onto the grid).
void ai::WrappedPos::SetPosition(int x, int y) {
    this->x = static_cast<std::int16_t>(x);
    this->y = static_cast<std::int16_t>(y);
    Wrap();
}

// 0x5970f0: Sets the grid size a wrapping position lives on.
void ai::WrappedPos::SetSize(int width, int height) {
    this->width = static_cast<std::uint16_t>(width);
    this->height = static_cast<std::uint16_t>(height);
    Wrap();
}

// 0x597110: Moves a wrapping position one step in one of six directions (the steps of a spiral search around a site).
void ai::WrappedPos::Step(int direction) {
    switch (static_cast<GridDirection>(static_cast<std::uint16_t>(direction))) {
    case GridDirection::Right: StepUp(x, width); break;
    case GridDirection::DownRight:
        StepUp(x, width);
        StepUp(y, height);
        break;
    case GridDirection::Down: StepUp(y, height); break;
    case GridDirection::Left: StepDown(x, width); break;
    case GridDirection::UpLeft:
        StepDown(x, width);
        StepDown(y, height);
        break;
    case GridDirection::Up: StepDown(y, height); break;
    default: break;
    }
}

// 0x5971f0: The walking distance (in grid steps, around the edges where that is shorter) from a wrapping position to a
// point.
std::uint16_t ai::WrappedPos::Distance(int x, int y) {
    const auto dx = static_cast<std::int16_t>(static_cast<std::uint16_t>(x) - this->x);
    const auto dy = static_cast<std::int16_t>(static_cast<std::uint16_t>(y) - this->y);
    return static_cast<std::uint16_t>(FoldedDelta(dx, width) + FoldedDelta(dy, height));
}

// 0x597250: Wraps the position onto its grid.
void ai::WrappedPos::Wrap() { WrapCoords(&x, &y); }

// 0x597260: Wraps a pair of coordinates onto the position's grid.
int ai::WrappedPos::WrapCoords(std::int16_t* x, std::int16_t* y) {
    WrapCoordinate(*x, width);
    return WrapCoordinate(*y, height);
}

// 0x597300: Moves a position several steps in one direction without wrapping and tells whether it is still on the grid.
int ai::WrappedPos::Advance(int direction, int countArg) {
    const auto count = static_cast<std::int16_t>(countArg);
    const auto add = [count](std::int16_t& value) { value = static_cast<std::int16_t>(value + count); };
    const auto subtract = [count](std::int16_t& value) { value = static_cast<std::int16_t>(value - count); };
    const auto below = [](std::int16_t value, std::uint16_t size) { return value < size; };
    switch (static_cast<GridDirection>(static_cast<std::uint16_t>(direction))) {
    case GridDirection::Right: add(x); return below(x, width) ? 1 : 0;
    case GridDirection::DownRight:
        add(x);
        if (!below(x, width)) {
            return 0;
        }
        add(y);
        return below(y, height) ? 1 : 0;
    case GridDirection::Down: add(y); return below(y, height) ? 1 : 0;
    case GridDirection::Left: subtract(x); return x >= 0 ? 1 : 0;
    case GridDirection::UpLeft:
        subtract(x);
        if (x < 0) {
            return 0;
        }
        subtract(y);
        return y >= 0 ? 1 : 0;
    case GridDirection::Up: subtract(y); return y >= 0 ? 1 : 0;
    default: return 1;
    }
}

}  // namespace s3re::game
