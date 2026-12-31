#pragma once

// What drawing.cpp and drawing_texts.cpp share: the objects behind the handles of
// system/drawing.h, and single pixels.

#include "platform/platform.h"
#include "system/geometry.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace s3re::portable::drawing {

constexpr int kPaperDrawn = 2;                 // SetPaperMode: with the colour behind the letters
constexpr std::uint32_t kWhite = 0xffffff;     // raw-ok: a colour
constexpr std::int32_t kFarAway = 0x3fffffff;  // raw-ok: a coordinate no bitmap has

struct Drawable {
    Drawable();
    virtual ~Drawable();
    std::uintptr_t handle;  // what the game holds instead of a pointer, never used twice
    bool stock = false;
};
struct Bitmap : Drawable {
    int width = 0;
    int height = 0;
    int bits = 0;  // 1 or 16
    std::size_t pitch = 0;
    std::vector<std::uint8_t> bytes;
};
struct Font : Drawable {
    std::unique_ptr<platform::Font> shapes;
    bool smooth = true;
    bool underline = false;
};
struct Pen : Drawable {
    std::uint32_t colour = 0;
    std::int32_t width = 1;
};
struct Region : Drawable {
    PixelRect rect{};
};
struct Brush : Drawable {};

struct Context {
    Bitmap* bitmap = nullptr;
    Font* font = nullptr;
    Pen* pen = nullptr;
    std::uint32_t text = 0;
    std::uint32_t back = kWhite;
    int backMode = kPaperDrawn;
    PixelRect clip{-kFarAway, -kFarAway, kFarAway, kFarAway};
    PixelPoint position{};
};

inline Context* ContextOf(void* dc) { return static_cast<Context*>(dc); }

// The part of the picture that may be drawn on.
PixelRect Bounds(const Context& context);
// Puts `coverage` of 255 parts of a colour on a pixel inside the bounds.
void Put(Bitmap* bitmap, std::int32_t x, std::int32_t y, std::uint32_t colour, int coverage);
void FillArea(Context* context, PixelRect area, std::uint32_t colour);

}  // namespace s3re::portable::drawing
