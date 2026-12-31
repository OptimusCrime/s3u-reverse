// Pictures the game draws on, what it draws with, and lines (system/drawing.h), as Windows'
// GDI does it: platform/drawing_check.cpp compares the two. Texts: drawing_texts.cpp.

#include "system/drawing.h"

#include "drawing_parts.h"
#include "log.h"
#include "system/objects.h"
#include "system/texts.h"
#include "system/fonts.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>

namespace s3re::portable::drawing {
namespace {

constexpr std::uint32_t kKindPen = 1;  // UsedForDrawing
constexpr std::uint32_t kKindFont = 6;
constexpr std::uint32_t kKindBitmap = 7;
constexpr std::int32_t kNoBrush = 5;  // SystemDrawingObject
constexpr std::int32_t kDialogFont = 17;
constexpr std::uint8_t kSharpLetters = 3;  // FontDescription::quality

Font* DefaultFont() {
    static Font* const font = [] {
        auto* const made = new Font;
        made->stock = true;
        platform::FontWish wish;
        wish.systemDefault = true;
        made->shapes.reset(platform::OpenFont(wish));
        return made;
    }();
    return font;
}

// Which font stands in for one this computer doesn't have: once for each name.
void LogOtherFont(const std::string& wanted, const std::string& taken) {
    const bool same = std::equal(wanted.begin(), wanted.end(), taken.begin(), taken.end(), [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    });
    static std::mutex lock;
    static std::set<std::string> told;
    const std::lock_guard guard(lock);
    if (!same && told.insert(wanted).second) {
        S3RE_LOG("font: \"%s\" is not here, %s%s", wanted.c_str(),
                 taken.empty() ? "nor any other: its texts are missing" : "instead: ", taken.c_str());
    }
}

struct Channels {
    int red;
    int green;
    int blue;
};
Channels ChannelsOf(std::uint32_t colour) {
    return {static_cast<int>(colour & 0xff), static_cast<int>(colour >> 8 & 0xff),
            static_cast<int>(colour >> 16 & 0xff)};
}

}  // namespace

// The objects there are, by their handles. The game drops its pens twice when it is closed
// during the intro (PlayIntroVideo and CDrawThread::OnExit both call Dialog_Shutdown);
// Windows knows that the second handle is of nothing any more, so we have to know it too.
namespace {

struct Drawables {
    std::mutex lock;
    std::uintptr_t last = 0;
    std::unordered_map<std::uintptr_t, Drawable*> all;
};
Drawables& Known() {
    static auto* const known = new Drawables;  // (used until the very end)
    return *known;
}

void* HandleOf(const Drawable* object) { return object == nullptr ? nullptr : reinterpret_cast<void*>(object->handle); }

// Null: nothing has this handle, or nothing any more.
Drawable* DrawableOf(const void* handle) {
    Drawables& known = Known();
    const std::lock_guard guard(known.lock);
    const auto found = known.all.find(reinterpret_cast<std::uintptr_t>(handle));
    return found == known.all.end() ? nullptr : found->second;
}

}  // namespace

Drawable::Drawable() {
    Drawables& known = Known();
    const std::lock_guard guard(known.lock);
    handle = known.last += 4;
    known.all.emplace(handle, this);
}
Drawable::~Drawable() {
    Drawables& known = Known();
    const std::lock_guard guard(known.lock);
    known.all.erase(handle);
}

PixelRect Bounds(const Context& context) {
    if (context.bitmap == nullptr) {
        return {0, 0, 0, 0};
    }
    return {(std::max)(context.clip.left, std::int32_t{0}), (std::max)(context.clip.top, std::int32_t{0}),
            (std::min)(context.clip.right, std::int32_t{context.bitmap->width}),
            (std::min)(context.clip.bottom, std::int32_t{context.bitmap->height})};
}

void Put(Bitmap* bitmap, std::int32_t x, std::int32_t y, std::uint32_t colour, int coverage) {
    std::uint8_t* const row = bitmap->bytes.data() + static_cast<std::size_t>(y) * bitmap->pitch;
    const Channels wanted = ChannelsOf(colour);
    if (bitmap->bits == 1) {
        const auto bit = static_cast<std::uint8_t>(0x80 >> (x & 7));
        if (coverage >= 128) {
            const bool light = wanted.red * 3 + wanted.green * 6 + wanted.blue > 1275;
            row[x >> 3] = static_cast<std::uint8_t>(light ? row[x >> 3] | bit : row[x >> 3] & ~bit);
        }
        return;
    }
    std::uint16_t pixel;
    std::memcpy(&pixel, row + x * 2, sizeof(pixel));
    Channels now{wanted.red >> 3, wanted.green >> 2, wanted.blue >> 3};
    if (coverage < 255) {
        const auto mix = [&](int from, int to) {
            return from + ((to - from) * coverage + (to >= from ? 127 : -127)) / 255;
        };
        now = {mix(pixel >> 11, now.red), mix(pixel >> 5 & 0x3f, now.green), mix(pixel & 0x1f, now.blue)};
    }
    pixel = static_cast<std::uint16_t>(now.red << 11 | now.green << 5 | now.blue);
    std::memcpy(row + x * 2, &pixel, sizeof(pixel));
}

void FillArea(Context* context, PixelRect area, std::uint32_t colour) {
    const PixelRect bounds = Bounds(*context);
    area = {(std::max)(area.left, bounds.left), (std::max)(area.top, bounds.top), (std::min)(area.right, bounds.right),
            (std::min)(area.bottom, bounds.bottom)};
    for (std::int32_t y = area.top; y < area.bottom; ++y) {
        for (std::int32_t x = area.left; x < area.right; ++x) {
            Put(context->bitmap, x, y, colour, 255);
        }
    }
}

}  // namespace s3re::portable::drawing

namespace s3re {

using namespace portable::drawing;

// ---------------------------------------------------------------------------
// Device contexts and what is selected into them
// ---------------------------------------------------------------------------

void* NewDeviceContext(void*) {
    auto* const context = new Context;
    context->font = DefaultFont();
    return context;
}
int DropDeviceContext(void* dc) {
    delete ContextOf(dc);
    return 1;
}
// (The window's and the screen's: only to ask or to make pictures with.)
void* ScreenDeviceContext(void*) { return NewDeviceContext(nullptr); }
int ReleaseScreenDeviceContext(void*, void* dc) { return DropDeviceContext(dc); }
int FinishDrawing() { return 1; }

std::int32_t DeviceProperty(void*, std::int32_t index) {
    constexpr std::int32_t kPixelsAnInchAcross = 88;
    constexpr std::int32_t kPixelsAnInchDown = 90;
    return index == kPixelsAnInchDown || index == kPixelsAnInchAcross ? 96 : 0;
}

void* NewDrawingPicture(void*, const void* info, std::uint32_t, void** bits, void*, std::uint32_t) {
    std::int32_t header[4];  // the size, width, height, then planes and bits a pixel
    std::memcpy(header, info, sizeof(header));
    auto* const bitmap = new Bitmap;
    bitmap->width = header[1];
    bitmap->height = header[2] < 0 ? -header[2] : header[2];  // (the game's are all from the top down)
    bitmap->bits = header[3] >> 16;
    bitmap->pitch = static_cast<std::size_t>((bitmap->width * bitmap->bits + 31) / 32 * 4);
    bitmap->bytes.resize(bitmap->pitch * static_cast<std::size_t>(bitmap->height));
    *bits = bitmap->bytes.data();
    return HandleOf(bitmap);
}

void* NewFontLike(const void* logFont) {
    const auto& wanted = *static_cast<const FontDescription*>(logFont);
    platform::FontWish wish;
    wish.face = portable::Utf8Of(wanted.face);
    wish.height = wanted.height;
    wish.bold = wanted.weight > 550;
    wish.italic = wanted.italic != 0;
    auto* const font = new Font;
    font->shapes.reset(platform::OpenFont(wish));
    LogOtherFont(wish.face, font->shapes->Name());
    font->smooth = wanted.quality != kSharpLetters;
    font->underline = wanted.underline != 0;
    return HandleOf(font);
}

void* NewFont(std::int32_t height, std::int32_t width, std::int32_t, std::int32_t, std::int32_t weight,
              std::uint32_t italic, std::uint32_t underline, std::uint32_t strikeOut, std::uint32_t charSet,
              std::uint32_t, std::uint32_t, std::uint32_t quality, std::uint32_t pitchAndFamily, const char* face) {
    FontDescription font{};
    font.height = height;
    font.width = width;
    font.weight = weight;
    font.italic = italic != 0 ? 1 : 0;
    font.underline = underline != 0 ? 1 : 0;
    font.strike_out = strikeOut != 0 ? 1 : 0;
    font.char_set = static_cast<std::uint8_t>(charSet);
    font.quality = static_cast<std::uint8_t>(quality);
    font.pitch_and_family = static_cast<std::uint8_t>(pitchAndFamily);
    std::strncpy(font.face, face, sizeof(font.face) - 1);
    return NewFontLike(&font);
}

void* NewPen(std::int32_t, std::int32_t width, std::uint32_t colour) {
    auto* const pen = new Pen;
    pen->width = width;
    pen->colour = colour;
    return HandleOf(pen);
}

void* NewDrawingArea(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    auto* const region = new Region;
    region->rect = {(std::min)(left, right), (std::min)(top, bottom), (std::max)(left, right), (std::max)(top, bottom)};
    return HandleOf(region);
}

void* SystemDrawingObject(std::int32_t object) {
    if (object == kDialogFont) {
        return HandleOf(DefaultFont());
    }
    static Brush* const brush = [] {
        auto* const made = new Brush;
        made->stock = true;
        return made;
    }();
    return HandleOf(brush);
}

int DropDrawingObject(void* object) {
    Drawable* const drawable = DrawableOf(object);
    if (drawable == nullptr) {
        return 0;
    }
    if (!drawable->stock) {
        delete drawable;
    }
    return 1;
}

void* UseForDrawing(void* dc, void* object) {
    Context* const context = ContextOf(dc);
    Drawable* const drawable = DrawableOf(object);
    // (Nothing selected yet: any object that isn't null, which would be an error.)
    const auto exchange = [](auto*& slot, auto* chosen) -> void* {
        void* const before = slot != nullptr ? HandleOf(slot) : SystemDrawingObject(kNoBrush);
        slot = chosen;
        return before;
    };
    if (auto* const bitmap = dynamic_cast<Bitmap*>(drawable)) {
        return exchange(context->bitmap, bitmap);
    }
    if (auto* const font = dynamic_cast<Font*>(drawable)) {
        return exchange(context->font, font);
    }
    if (auto* const pen = dynamic_cast<Pen*>(drawable)) {
        return exchange(context->pen, pen);
    }
    if (dynamic_cast<Brush*>(drawable) != nullptr) {
        context->bitmap = nullptr;  // (what UseForDrawing gave for "no picture" goes back)
        return object;
    }
    return nullptr;
}

void* UsedForDrawing(void* dc, std::uint32_t type) {
    const Context* const context = ContextOf(dc);
    switch (type) {
    case kKindPen: return HandleOf(context->pen);
    case kKindFont: return HandleOf(context->font);
    case kKindBitmap: return HandleOf(context->bitmap);
    default: return nullptr;
    }
}

std::int32_t DrawOnlyInside(void* dc, void* region) {
    constexpr std::int32_t kFailed = 0, kNoArea = 1, kOneRectangle = 2;
    Context* const context = ContextOf(dc);
    if (region == nullptr) {
        context->clip = Context{}.clip;
        return kOneRectangle;
    }
    const auto* const area = dynamic_cast<Region*>(DrawableOf(region));
    if (area == nullptr) {
        return kFailed;
    }
    context->clip = area->rect;
    const PixelRect& clip = context->clip;
    return clip.left >= clip.right || clip.top >= clip.bottom ? kNoArea : kOneRectangle;
}

std::uint32_t SetTextColour(void* dc, std::uint32_t colour) { return std::exchange(ContextOf(dc)->text, colour); }
std::uint32_t SetPaperColour(void* dc, std::uint32_t colour) { return std::exchange(ContextOf(dc)->back, colour); }
std::int32_t SetPaperMode(void* dc, std::int32_t mode) { return std::exchange(ContextOf(dc)->backMode, mode); }

// ---------------------------------------------------------------------------
// Lines
// ---------------------------------------------------------------------------

int MovePen(void* dc, std::int32_t x, std::int32_t y, void* point) {
    Context* const context = ContextOf(dc);
    if (point != nullptr) {
        *static_cast<PixelPoint*>(point) = context->position;
    }
    context->position = {x, y};
    return 1;
}

// As in Windows, the end point stays out with a pen of one pixel; one of two pixels (the text
// fields' cursor, a line downwards, is the game's only one) also covers the end and the column before.
int DrawLineTo(void* dc, std::int32_t x, std::int32_t y) {
    Context* const context = ContextOf(dc);
    const PixelPoint from = context->position;
    context->position = {x, y};
    if (context->bitmap == nullptr) {
        return 1;
    }
    const PixelRect bounds = Bounds(*context);
    const std::int32_t dx = x - from.x;
    const std::int32_t dy = y - from.y;
    const std::int32_t steps = (std::max)(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy);
    const std::uint32_t colour = context->pen != nullptr ? context->pen->colour : 0;
    const bool wide = context->pen != nullptr && context->pen->width == 2 && steps > 0;
    for (std::int32_t k = 0; k < (wide ? steps + 1 : steps); ++k) {
        const std::int32_t right = from.x + dx * k / steps;
        const std::int32_t py = from.y + dy * k / steps;
        for (std::int32_t px = wide ? right - 1 : right; px <= right; ++px) {
            if (px >= bounds.left && px < bounds.right && py >= bounds.top && py < bounds.bottom) {
                Put(context->bitmap, px, py, colour, 255);
            }
        }
    }
    return 1;
}

}  // namespace s3re
