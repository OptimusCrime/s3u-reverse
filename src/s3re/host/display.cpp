// Our own DirectDraw, for the 64-bit build.
//
// The game draws in 16-bit colour and asks DirectDraw for a 16-bit screen.
// Windows gives such modes to 32-bit programs only (with the compatibility
// layer DWM8And16BitMitigation); in a 64-bit program SetDisplayMode(..., 16)
// fails with DDERR_UNSUPPORTED. So this file implements what the game uses of
// IDirectDraw2 and IDirectDrawSurface (versions 1 to 3, declared in
// game/graphics/direct_draw.h):
//   - every surface is RGB 565 in ordinary memory (a DIB section, so that GetDC
//     works); blits, fills and colour keys are done here;
//   - the screen gets the size the game asks for in 32-bit colour, or keeps the
//     desktop's mode when it has no such size (the picture is then scaled up
//     with its proportions kept);
//   - Flip exchanges the two buffers of the front surface like a real flip
//     chain and shows the new front in the game's window; a blit into the front,
//     Unlock and ReleaseDC of it show it too.
// When another program becomes active, the desktop's mode comes back and the
// window is minimized, as DirectDraw does for an exclusive window; when the
// game is active again its mode is set again. Surfaces are never lost.
//
// Errors are DirectDraw's own where the game can cause them (a rectangle
// outside a surface: DDERR_INVALIDRECT). Overlays, palettes and clippers are
// not there; GetCaps says so, and the calls are logged.
//
// tooling/windowed.cpp patches the vtables of these objects as it patches
// Windows' (it reaches private data through "IDirectDrawSurface7": the methods
// after the game's 36 follow that interface).

#include "host/display.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

#include "game/framework/direct_play.h"
#include "game/framework/guid.h"
#include "game/graphics/direct_draw.h"
#include "host/display_screen.h"
#include "log.h"
#include "system/drawing.h"
#include "system/geometry.h"
#include "tooling/windowed.h"

namespace s3re::host {

namespace {

namespace ddraw = game::ddraw;

using game::framework::Guid;
constexpr Guid kClsidDirectDraw = {{0xd7b70ee0, 0x11cf4340, 0x200063b0, 0x35cdc2af}};

// DirectDraw's results (HRESULTs).
constexpr std::int32_t kInvalidRect = static_cast<std::int32_t>(0x88760096);    // DDERR_INVALIDRECT
constexpr std::int32_t kInvalidParams = static_cast<std::int32_t>(0x80070057);  // DDERR_INVALIDPARAMS
constexpr std::int32_t kUnsupported = static_cast<std::int32_t>(0x80004001);    // DDERR_UNSUPPORTED
constexpr std::int32_t kNotFound = static_cast<std::int32_t>(0x887600ff);       // DDERR_NOTFOUND
constexpr std::int32_t kNotFlippable = static_cast<std::int32_t>(0x88760246);   // DDERR_NOTFLIPPABLE
constexpr std::int32_t kNoOverlays = static_cast<std::int32_t>(0x887600f0);     // DDERR_NOOVERLAYHW
constexpr std::int32_t kOutOfMemory = static_cast<std::int32_t>(0x8007000e);    // DDERR_OUTOFMEMORY

// DDSURFACEDESC::flags.
constexpr std::uint32_t kHasCaps = 0x1;
constexpr std::uint32_t kHasHeight = 0x2;
constexpr std::uint32_t kHasWidth = 0x4;
constexpr std::uint32_t kHasPitch = 0x8;
constexpr std::uint32_t kHasBackBuffers = 0x20;
constexpr std::uint32_t kHasPixelFormat = 0x1000;
constexpr std::uint32_t kHasRefreshRate = 1u << 18;
constexpr std::uint32_t kHasSurface = 0x800;
// DDSCAPS.
constexpr std::uint32_t kCapsBackBuffer = 0x4;
constexpr std::uint32_t kCapsFrontBuffer = 0x20;
constexpr std::uint32_t kCapsOverlay = 0x80;
constexpr std::uint32_t kCapsPrimary = 0x200;
constexpr std::uint32_t kCapsSystemMemory = 0x800;
constexpr std::uint32_t kCapsVideoMemory = 0x10004000;  // raw-ok: DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM
// DDPIXELFORMAT::flags.
constexpr std::uint32_t kFormatRgb = 0x40;
// SetCooperativeLevel.
constexpr std::uint32_t kExclusive = 0x10;  // DDSCL_EXCLUSIVE
// Blt and BltFast.
constexpr std::uint32_t kBltColourFill = 0x400;
constexpr std::uint32_t kBltDdfx = 0x800;
constexpr std::uint32_t kBltDestKeyed = 0x2000 | 0x4000;  // DDBLT_KEYDEST, DDBLT_KEYDESTOVERRIDE
constexpr std::uint32_t kBltSourceKey = 0x8000;           // DDBLT_KEYSRC
constexpr std::uint32_t kBltSourceKeyGiven = 0x10000;     // DDBLT_KEYSRCOVERRIDE
constexpr std::uint32_t kBltRop = 0x20000;                // DDBLT_ROP
constexpr std::uint32_t kRopCopy = 0x00cc0020;            // raw-ok: SRCCOPY
constexpr std::uint32_t kBltFastSourceKey = 0x1;          // DDBLTFAST_SRCCOLORKEY
constexpr std::uint32_t kBltFastDestKey = 0x2;            // DDBLTFAST_DESTCOLORKEY
constexpr std::uint32_t kKeySourceBlt = 0x8;              // DDCKEY_SRCBLT

constexpr std::uint32_t kGameBits = 16;
constexpr std::uint32_t kRedMask = 0xf800;
constexpr std::uint32_t kGreenMask = 0x07e0;
constexpr std::uint32_t kBlueMask = 0x001f;
constexpr std::chrono::microseconds kFlipTime{16667};

using screen::Size;

std::recursive_mutex& g_lock = screen::Lock();

void LogOnce(const char* what, std::uint32_t value) {
    static std::map<std::pair<const char*, std::uint32_t>, bool> seen;
    const std::lock_guard<std::recursive_mutex> guard(g_lock);
    if (!seen.emplace(std::make_pair(what, value), true).second) {
        return;
    }
    S3RE_LOG("display: %s (0x%x) is not provided", what, value);
}

// ---------------------------------------------------------------------------
// Pixels
// ---------------------------------------------------------------------------

// What NewDrawingPicture is told (a BITMAPINFO).
struct BitmapInfo {
    std::uint32_t size = 40;  // up to the masks
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::uint16_t planes = 1;
    std::uint16_t bits = kGameBits;
    std::uint32_t compression = 3;  // BI_BITFIELDS: the masks say where the colours are
    std::uint32_t imageBytes = 0;
    std::int32_t pixelsPerMetre[2] = {};
    std::uint32_t colours[2] = {};
    std::uint32_t masks[3] = {kRedMask, kGreenMask, kBlueMask};
};
static_assert(sizeof(BitmapInfo) == 52);

BitmapInfo InfoOf(std::uint32_t width, std::uint32_t height) {
    BitmapInfo info{};
    info.width = static_cast<std::int32_t>(width);
    info.height = -static_cast<std::int32_t>(height);  // the top row first
    return info;
}

struct Pixels {
    void* bitmap = nullptr;
    void* dc = nullptr;  // made by the first GetDC
    void* previous = nullptr;
    std::uint8_t* bytes = nullptr;

    bool Create(std::uint32_t width, std::uint32_t height) {
        const BitmapInfo info = InfoOf(width, height);
        void* memory = nullptr;
        bitmap = NewDrawingPicture(nullptr, &info, 0, &memory, nullptr, 0);
        bytes = static_cast<std::uint8_t*>(memory);
        return bitmap != nullptr;
    }
    void Free() {
        if (dc != nullptr) {
            UseForDrawing(dc, previous);
            DropDeviceContext(dc);
        }
        if (bitmap != nullptr) {
            DropDrawingObject(bitmap);
        }
        *this = Pixels{};
    }
    void* DeviceContext() {
        if (dc == nullptr) {
            dc = NewDeviceContext(nullptr);
            previous = UseForDrawing(dc, bitmap);
        }
        return dc;
    }
};

void FillFormat(ddraw::PixelFormat* format, std::uint32_t bits) {
    *format = ddraw::PixelFormat{};
    format->size = sizeof(*format);
    format->flags = kFormatRgb;
    format->bit_count = bits;
    format->red_mask = bits == kGameBits ? kRedMask : 0xff0000;
    format->green_mask = bits == kGameBits ? kGreenMask : 0xff00;
    format->blue_mask = bits == kGameBits ? kBlueMask : 0xff;
}

// The description's fields after its size (which may be a DDSURFACEDESC2's:
// the same fields, then more).
void ClearDesc(ddraw::SurfaceDesc* desc) {
    std::memset(&desc->flags, 0, sizeof(*desc) - offsetof(ddraw::SurfaceDesc, flags));
}

// ---------------------------------------------------------------------------
// Surfaces
// ---------------------------------------------------------------------------

class Surface final : public ddraw::Surface {
public:
    Surface(std::uint32_t width, std::uint32_t height, std::uint32_t caps)
        : width_(width), height_(height), caps_(caps) {}
    bool Create() { return pixels_.Create(width_, height_); }
    void Attach(Surface* back) { back_ = back; }

    std::int32_t QueryInterface(const void* /*id*/, void** object) override {
        AddRef();
        *object = this;
        return ddraw::kOk;
    }
    std::uint32_t AddRef() override { return ++references_; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            if (back_ != nullptr) {
                back_->Release();
            }
            for (const auto& [tag, data] : data_) {
                data.Drop();
            }
            pixels_.Free();
            delete this;
        }
        return left;
    }

    std::int32_t Blt(const void* to, ddraw::Surface* from, const void* fromRect, std::uint32_t flags,
                     void* effects) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const auto* const fx = static_cast<const ddraw::BltFx*>(effects);
        PixelRect target;
        if (!TakeRect(to, &target)) {
            return kInvalidRect;
        }
        if ((flags & kBltColourFill) != 0) {
            if (fx == nullptr) {
                return kInvalidParams;
            }
            Fill(target, static_cast<std::uint16_t>(fx->fill_colour));
            ShowIfFront();
            return ddraw::kOk;
        }
        if ((flags & kBltRop) != 0 && (fx == nullptr || fx->rop != kRopCopy)) {
            LogOnce("a raster operation", fx != nullptr ? fx->rop : 0);
            return kUnsupported;
        }
        if ((flags & kBltDestKeyed) != 0) {
            LogOnce("a destination key (Blt)", flags);
        }
        if ((flags & kBltDdfx) != 0 && fx != nullptr && (fx->ddfx & ~8u) != 0) {
            LogOnce("a blit effect", fx->ddfx);
        }
        auto* const source = static_cast<Surface*>(from);
        if (source == nullptr) {
            return kInvalidParams;
        }
        PixelRect area;
        if (!source->TakeRect(fromRect, &area)) {
            return kInvalidRect;
        }
        const ddraw::ColorKey* key = nullptr;
        if ((flags & kBltSourceKeyGiven) != 0 && fx != nullptr) {
            key = &fx->src_key;
        } else if ((flags & kBltSourceKey) != 0) {
            key = &source->sourceKey_;
        }
        Copy(target, *source, area, key);
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t BltFast(std::uint32_t x, std::uint32_t y, ddraw::Surface* from, const void* fromRect,
                         std::uint32_t flags) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        auto* const source = static_cast<Surface*>(from);
        PixelRect area;
        if (source == nullptr) {
            return kInvalidParams;
        }
        if (!source->TakeRect(fromRect, &area)) {
            return kInvalidRect;
        }
        const PixelRect wanted = {static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
                                  static_cast<std::int32_t>(x) + area.right - area.left,
                                  static_cast<std::int32_t>(y) + area.bottom - area.top};
        PixelRect target;
        if (!TakeRect(&wanted, &target)) {
            return kInvalidRect;
        }
        if ((flags & kBltFastDestKey) != 0) {
            LogOnce("a destination key (BltFast)", flags);
        }
        Copy(target, *source, area, (flags & kBltFastSourceKey) != 0 ? &source->sourceKey_ : nullptr);
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t Flip(ddraw::Surface* /*target*/, std::uint32_t /*flags*/) override {
        if (back_ == nullptr) {
            return kNotFlippable;
        }
        {
            const std::lock_guard<std::recursive_mutex> guard(g_lock);
            std::swap(pixels_, back_->pixels_);
            Show();
        }
        // A flip chain changes at most once per screen refresh.
        using Clock = std::chrono::steady_clock;
        if (Clock::now() - lastFlip_ < kFlipTime) {
            screen::WaitForRefresh();
        }
        lastFlip_ = Clock::now();
        return ddraw::kOk;
    }

    std::int32_t GetAttachedSurface(const std::uint32_t* /*caps*/, ddraw::Surface** surface) override {
        if (back_ == nullptr) {
            return kNotFound;
        }
        back_->AddRef();
        *surface = back_;
        return ddraw::kOk;
    }

    std::int32_t Lock(const void* rect, ddraw::SurfaceDesc* desc, std::uint32_t /*flags*/, void* /*event*/) override {
        PixelRect area;
        if (!TakeRect(rect, &area)) {
            return kInvalidRect;
        }
        if (pixels_.dc != nullptr) {
            FinishDrawing();
        }
        Describe(desc);
        desc->flags |= kHasSurface;
        desc->surface = Row(area.top) + 2 * static_cast<std::ptrdiff_t>(area.left);
        return ddraw::kOk;
    }
    std::int32_t Unlock(void* /*pixels*/) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t GetDC(ddraw::DeviceContext* dc) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        *dc = reinterpret_cast<SystemDeviceContext*>(pixels_.DeviceContext());
        return ddraw::kOk;
    }
    std::int32_t ReleaseDC(void* /*dc*/) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        FinishDrawing();
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t GetSurfaceDesc(ddraw::SurfaceDesc* desc) override {
        Describe(desc);
        return ddraw::kOk;
    }
    std::int32_t GetPixelFormat(ddraw::PixelFormat* format) override {
        FillFormat(format, kGameBits);
        return ddraw::kOk;
    }
    std::int32_t GetCaps(std::uint32_t* caps) override {
        *caps = caps_;
        return ddraw::kOk;
    }
    std::int32_t GetColorKey(std::uint32_t /*flags*/, ddraw::ColorKey* key) override {
        *key = sourceKey_;
        return ddraw::kOk;
    }
    std::int32_t SetColorKey(std::uint32_t flags, const ddraw::ColorKey* key) override {
        if ((flags & kKeySourceBlt) == 0) {
            LogOnce("a colour key other than the source's", flags);
        }
        sourceKey_ = key != nullptr ? *key : ddraw::ColorKey{};
        return ddraw::kOk;
    }
    // Copies are done when the call returns, and nothing is ever lost.
    std::int32_t GetBltStatus(std::uint32_t /*flags*/) override { return ddraw::kOk; }
    std::int32_t GetFlipStatus(std::uint32_t /*flags*/) override { return ddraw::kOk; }
    std::int32_t IsLost() override { return ddraw::kOk; }
    std::int32_t Restore() override { return ddraw::kOk; }

    std::int32_t AddAttachedSurface(ddraw::Surface*) override { return No("AddAttachedSurface"); }
    std::int32_t AddOverlayDirtyRect(const void*) override { return No("AddOverlayDirtyRect"); }
    std::int32_t BltBatch(void*, std::uint32_t, std::uint32_t) override { return No("BltBatch"); }
    std::int32_t DeleteAttachedSurface(std::uint32_t, ddraw::Surface*) override { return No("DeleteAttachedSurface"); }
    std::int32_t EnumAttachedSurfaces(void*, void*) override { return No("EnumAttachedSurfaces"); }
    std::int32_t EnumOverlayZOrders(std::uint32_t, void*, void*) override { return No("EnumOverlayZOrders"); }
    std::int32_t GetClipper(void**) override { return No("GetClipper"); }
    std::int32_t GetOverlayPosition(std::int32_t*, std::int32_t*) override { return No("GetOverlayPosition"); }
    std::int32_t GetPalette(void**) override { return No("GetPalette"); }
    std::int32_t Initialize(void*, ddraw::SurfaceDesc*) override { return No("Surface::Initialize"); }
    std::int32_t SetClipper(void*) override { return No("SetClipper"); }
    std::int32_t SetOverlayPosition(std::int32_t, std::int32_t) override { return No("SetOverlayPosition"); }
    std::int32_t SetPalette(void*) override { return No("SetPalette"); }
    std::int32_t UpdateOverlay(const void*, ddraw::Surface*, const void*, std::uint32_t, void*) override {
        return No("UpdateOverlay");
    }
    std::int32_t UpdateOverlayDisplay(std::uint32_t) override { return No("UpdateOverlayDisplay"); }
    std::int32_t UpdateOverlayZOrder(std::uint32_t, ddraw::Surface*) override { return No("UpdateOverlayZOrder"); }

    // The methods later versions of the interface add, in their order.
    virtual std::int32_t GetDDInterface(void**) { return No("GetDDInterface"); }
    virtual std::int32_t PageLock(std::uint32_t) { return ddraw::kOk; }
    virtual std::int32_t PageUnlock(std::uint32_t) { return ddraw::kOk; }
    virtual std::int32_t SetSurfaceDesc(ddraw::SurfaceDesc*, std::uint32_t) { return No("SetSurfaceDesc"); }
    virtual std::int32_t SetPrivateData(const Guid& tag, void* data, std::uint32_t size, std::uint32_t flags) {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        Data entry;
        entry.isObject = (flags & 1) != 0;  // DDSPD_IUNKNOWNPOINTER: `data` is the object itself
        if (entry.isObject) {
            entry.bytes.resize(sizeof(void*));
            std::memcpy(entry.bytes.data(), &data, sizeof(void*));
            static_cast<game::framework::IUnknownVirtuals*>(data)->AddRef();
        } else {
            entry.bytes.assign(static_cast<const std::uint8_t*>(data), static_cast<const std::uint8_t*>(data) + size);
        }
        const auto it = data_.find(tag);
        if (it != data_.end()) {
            it->second.Drop();
        }
        data_[tag] = std::move(entry);
        return ddraw::kOk;
    }
    virtual std::int32_t GetPrivateData(const Guid& tag, void* data, std::uint32_t* size) {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const auto it = data_.find(tag);
        if (it == data_.end() || *size < it->second.bytes.size()) {
            return kNotFound;
        }
        *size = static_cast<std::uint32_t>(it->second.bytes.size());
        std::memcpy(data, it->second.bytes.data(), *size);
        return ddraw::kOk;
    }

private:
    struct Data {
        std::vector<std::uint8_t> bytes;
        bool isObject = false;
        void Drop() const {
            if (!isObject) {
                return;
            }
            game::framework::IUnknownVirtuals* object = nullptr;
            std::memcpy(&object, bytes.data(), sizeof(object));
            object->Release();
        }
    };
    struct GuidLess {
        bool operator()(const Guid& a, const Guid& b) const { return std::memcmp(&a, &b, sizeof(a)) < 0; }
    };

    static std::int32_t No(const char* method) {
        LogOnce(method, 0);
        return kUnsupported;
    }

    std::uint32_t Pitch() const { return (width_ * 2 + 3) & ~3u; }  // a DIB's rows are whole dwords
    std::uint8_t* Row(std::int32_t y) const { return pixels_.bytes + static_cast<std::ptrdiff_t>(y) * Pitch(); }

    void Describe(ddraw::SurfaceDesc* desc) const {
        ClearDesc(desc);
        desc->flags = kHasCaps | kHasHeight | kHasWidth | kHasPitch | kHasPixelFormat;
        desc->width = width_;
        desc->height = height_;
        desc->pitch = static_cast<std::int32_t>(Pitch());
        desc->src_blt = sourceKey_;
        desc->caps = caps_;
        if (back_ != nullptr) {
            desc->flags |= kHasBackBuffers;
            desc->back_buffer_count = 1;
        }
        FillFormat(&desc->pixel_format, kGameBits);
    }

    // The rectangle, or the whole surface; false when it is empty or reaches outside.
    bool TakeRect(const void* rect, PixelRect* out) const {
        *out = {0, 0, static_cast<std::int32_t>(width_), static_cast<std::int32_t>(height_)};
        if (rect == nullptr) {
            return true;
        }
        const PixelRect whole = *out;
        *out = *static_cast<const PixelRect*>(rect);
        return out->left >= 0 && out->top >= 0 && out->left < out->right && out->top < out->bottom &&
               out->right <= whole.right && out->bottom <= whole.bottom;
    }

    void Fill(const PixelRect& target, std::uint16_t colour) {
        for (std::int32_t y = target.top; y < target.bottom; ++y) {
            auto* const row = reinterpret_cast<std::uint16_t*>(Row(y));
            std::fill(row + target.left, row + target.right, colour);
        }
    }

    // Copies `area` of `source` onto `target` (scaled by taking the nearest
    // pixel when the sizes differ), without the pixels in `key`'s range.
    void Copy(const PixelRect& target, const Surface& source, const PixelRect& area, const ddraw::ColorKey* key) {
        const std::int32_t width = target.right - target.left;
        const std::int32_t height = target.bottom - target.top;
        const std::int32_t sourceWidth = area.right - area.left;
        const std::int32_t sourceHeight = area.bottom - area.top;
        const bool scaled = width != sourceWidth || height != sourceHeight;
        const bool upwards = &source == this && target.top > area.top;  // (overlapping: the last row first)
        std::vector<std::uint16_t> line(static_cast<std::size_t>(width));
        for (std::int32_t k = 0; k < height; ++k) {
            const std::int32_t y = upwards ? height - 1 - k : k;
            const std::int32_t fromY =
                scaled ? static_cast<std::int32_t>(static_cast<std::int64_t>(y) * sourceHeight / height) : y;
            const auto* const from = reinterpret_cast<const std::uint16_t*>(source.Row(area.top + fromY)) + area.left;
            auto* const to = reinterpret_cast<std::uint16_t*>(Row(target.top + y)) + target.left;
            if (!scaled && key == nullptr) {
                std::memmove(to, from, static_cast<std::size_t>(width) * 2);
                continue;
            }
            for (std::int32_t x = 0; x < width; ++x) {
                line[x] = from[scaled ? static_cast<std::int64_t>(x) * sourceWidth / width : x];
            }
            for (std::int32_t x = 0; x < width; ++x) {
                if (key == nullptr || line[x] < (key->low & 0xffff) || line[x] > (key->high & 0xffff)) {
                    to[x] = line[x];
                }
            }
        }
    }

    void ShowIfFront() {
        if ((caps_ & kCapsPrimary) != 0) {
            Show();
        }
    }

    void Show() {
        FinishDrawing();
        screen::Show(pixels_.bytes, {width_, height_});
    }

    std::atomic<std::uint32_t> references_{1};
    std::uint32_t width_;
    std::uint32_t height_;
    std::uint32_t caps_;
    ddraw::ColorKey sourceKey_{};
    Pixels pixels_;
    Surface* back_ = nullptr;  // the front surface's back buffer
    std::chrono::steady_clock::time_point lastFlip_{};
    std::map<Guid, Data, GuidLess> data_;
};

// ---------------------------------------------------------------------------
// IDirectDraw2
// ---------------------------------------------------------------------------

class DirectDraw final : public ddraw::DirectDraw {
public:
    std::int32_t QueryInterface(const void* /*id*/, void** object) override {
        AddRef();
        *object = this;
        return ddraw::kOk;
    }
    std::uint32_t AddRef() override { return ++references_; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            RestoreDisplayMode();
            delete this;
        }
        return left;
    }

    std::int32_t Initialize(const void* /*device*/) override { return ddraw::kOk; }

    std::int32_t SetCooperativeLevel(void* window, std::uint32_t flags) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        if ((flags & kExclusive) != 0) {
            screen::UseWindow(window);
        }
        return ddraw::kOk;
    }

    std::int32_t SetDisplayMode(std::uint32_t width, std::uint32_t height, std::uint32_t bits,
                                std::uint32_t /*refreshRate*/, std::uint32_t /*flags*/) override {
        if (bits != kGameBits) {
            LogOnce("a screen mode of other than 16 bits", bits);
            return kUnsupported;
        }
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        S3RE_LOG("display: %ux%u, 16-bit surfaces shown in 32-bit colour", width, height);
        screen::EnterMode({width, height});
        return ddraw::kOk;
    }

    std::int32_t RestoreDisplayMode() override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        screen::LeaveMode();
        return ddraw::kOk;
    }

    std::int32_t GetDisplayMode(ddraw::SurfaceDesc* desc) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const std::uint32_t bits = screen::HasMode() ? kGameBits : 32;
        DescribeMode(desc, screen::GameSize(), bits);
        return ddraw::kOk;
    }

    // Every size the screen has, in 8, 16 and 32 bits, as DirectDraw lists
    // them for S3.EXE.
    std::int32_t EnumDisplayModes(std::uint32_t /*flags*/, ddraw::SurfaceDesc* /*desc*/,
                                  game::framework::CGameDrawer* context,
                                  std::uint32_t (*callback)(const void* desc, void* drawer)) override {
        std::vector<Size> sizes = screen::Sizes();
        // The game's own sizes always work (scaled when the screen has no such mode).
        for (const Size size : {Size{640, 480}, Size{800, 600}, Size{1024, 768}}) {
            const bool known = std::any_of(sizes.begin(), sizes.end(), [&](const Size& other) {
                return other.width == size.width && other.height == size.height;
            });
            if (!known) {
                sizes.push_back(size);
            }
        }
        for (const std::uint32_t bits : {8u, 16u, 32u}) {
            for (const Size& size : sizes) {
                ddraw::SurfaceDesc desc{};
                desc.size = sizeof(desc);
                DescribeMode(&desc, size, bits);
                if (callback(&desc, context) == 0) {
                    return ddraw::kOk;  // DDENUMRET_CANCEL
                }
            }
        }
        return ddraw::kOk;
    }

    std::int32_t CreateSurface(ddraw::SurfaceDesc* desc, ddraw::Surface** surface, void* /*outer*/) override {
        const std::uint32_t caps = (desc->flags & kHasCaps) != 0 ? desc->caps : 0;
        if ((caps & kCapsOverlay) != 0) {
            return kNoOverlays;
        }
        if ((desc->flags & kHasPixelFormat) != 0 &&
            (desc->pixel_format.bit_count != kGameBits || desc->pixel_format.red_mask != kRedMask)) {
            LogOnce("a surface of another pixel format", desc->pixel_format.bit_count);
            return kUnsupported;
        }
        const bool primary = (caps & kCapsPrimary) != 0;
        const Size size = primary ? screen::GameSize() : Size{desc->width, desc->height};
        const std::uint32_t memory = (caps & kCapsSystemMemory) != 0 ? 0 : kCapsVideoMemory;
        if (size.width == 0 || size.height == 0) {
            return kInvalidParams;
        }
        auto* const front = Make(size, caps | memory | (primary ? kCapsFrontBuffer : 0));
        if (front == nullptr) {
            return kOutOfMemory;
        }
        if (primary && (desc->flags & kHasBackBuffers) != 0 && desc->back_buffer_count > 0) {
            auto* const back = Make(size, (caps & ~kCapsPrimary) | memory | kCapsBackBuffer);
            if (back == nullptr) {
                front->Release();
                return kOutOfMemory;
            }
            front->Attach(back);
        }
        *surface = front;
        return ddraw::kOk;
    }

    // The sizes only: no overlays, plenty of memory.
    std::int32_t GetCaps(void* driver, void* emulation) override {
        constexpr std::uint32_t kCapsBlt = 0x40;                   // DDCAPS_BLT
        constexpr std::uint32_t kCapsStretchAndFill = 0x04000200;  // raw-ok: DDCAPS_BLTSTRETCH, DDCAPS_BLTCOLORFILL
        constexpr std::uint32_t kCapsColourKey = 0x00400000;       // raw-ok: DDCAPS_COLORKEY
        constexpr std::uint32_t kMemory = 64 * 1024 * 1024;
        constexpr int kMemoryTotal = 15;  // the dword dwVidMemTotal; dwVidMemFree follows
        for (void* const caps : {driver, emulation}) {
            if (caps == nullptr) {
                continue;
            }
            auto* const words = static_cast<std::uint32_t*>(caps);
            std::memset(words + 1, 0, words[0] - sizeof(std::uint32_t));
            words[1] = kCapsBlt | kCapsStretchAndFill | kCapsColourKey;
            words[kMemoryTotal] = kMemory;
            words[kMemoryTotal + 1] = kMemory;
        }
        return ddraw::kOk;
    }

    std::int32_t WaitForVerticalBlank(std::uint32_t /*flags*/, void* /*event*/) override {
        screen::WaitForRefresh();
        return ddraw::kOk;
    }
    std::int32_t GetVerticalBlankStatus(std::int32_t* inBlank) override {
        *inBlank = 1;
        return ddraw::kOk;
    }
    std::int32_t GetMonitorFrequency(std::uint32_t* frequency) override {
        *frequency = 60;
        return ddraw::kOk;
    }
    std::int32_t GetAvailableVidMem(std::uint32_t*, std::uint32_t* total, std::uint32_t* free) override {
        constexpr std::uint32_t kMemory = 64 * 1024 * 1024;
        if (total != nullptr) {
            *total = kMemory;
        }
        if (free != nullptr) {
            *free = kMemory;
        }
        return ddraw::kOk;
    }
    std::int32_t Compact() override { return ddraw::kOk; }
    std::int32_t FlipToGDISurface() override { return ddraw::kOk; }

    std::int32_t CreateClipper(std::uint32_t, void**, void*) override { return No("CreateClipper"); }
    std::int32_t CreatePalette(std::uint32_t, void*, void**, void*) override { return No("CreatePalette"); }
    std::int32_t DuplicateSurface(ddraw::Surface*, ddraw::Surface**) override { return No("DuplicateSurface"); }
    std::int32_t EnumSurfaces(std::uint32_t, ddraw::SurfaceDesc*, void*, void*) override { return No("EnumSurfaces"); }
    std::int32_t GetFourCCCodes(std::uint32_t*, std::uint32_t*) override { return No("GetFourCCCodes"); }
    std::int32_t GetGDISurface(ddraw::Surface**) override { return No("GetGDISurface"); }
    std::int32_t GetScanLine(std::uint32_t*) override { return No("GetScanLine"); }

private:
    static std::int32_t No(const char* method) {
        LogOnce(method, 0);
        return kUnsupported;
    }

    static Surface* Make(Size size, std::uint32_t caps) {
        auto* const surface = new Surface(size.width, size.height, caps);
        if (surface->Create()) {
            return surface;
        }
        S3RE_LOG("display: no memory for a surface of %ux%u", size.width, size.height);
        surface->Release();
        return nullptr;
    }

    static void DescribeMode(ddraw::SurfaceDesc* desc, Size size, std::uint32_t bits) {
        ClearDesc(desc);
        desc->flags = kHasWidth | kHasHeight | kHasPitch | kHasPixelFormat | kHasRefreshRate;
        desc->width = size.width;
        desc->height = size.height;
        desc->pitch = static_cast<std::int32_t>(size.width * bits / 8);
        FillFormat(&desc->pixel_format, bits);
        if (bits == 8) {
            constexpr std::uint32_t kPalette8 = 0x20;  // DDPF_PALETTEINDEXED8
            desc->pixel_format.flags |= kPalette8;
            desc->pixel_format.red_mask = desc->pixel_format.green_mask = desc->pixel_format.blue_mask = 0;
        }
    }

    std::atomic<std::uint32_t> references_{1};
};

}  // namespace

void PrepareOwnDisplay() { screen::Prepare(); }

bool NewOwnDisplay(const void* classId, void** object) {
    if (std::memcmp(classId, &kClsidDirectDraw, sizeof(Guid)) != 0) {
        return false;
    }
    auto* const directDraw = new DirectDraw();
    tooling::PatchDirectDraw(directDraw);  // --windowed
    *object = directDraw;
    return true;
}

}  // namespace s3re::host
