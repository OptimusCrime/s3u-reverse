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

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

#include <dwmapi.h>
#include <unknwn.h>

#include "game/globals.h"
#include "game/graphics/direct_draw.h"
#include "log.h"
#include "tooling/windowed.h"

#pragma comment(lib, "dwmapi.lib")

namespace s3re::host {

namespace {

namespace ddraw = game::ddraw;

constexpr GUID kClsidDirectDraw = {0xd7b70ee0, 0x4340, 0x11cf, {0xb0, 0x63, 0x00, 0x20, 0xaf, 0xc2, 0xcd, 0x35}};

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
constexpr std::uint32_t kBltDestKeyed = 0x2000 | 0x4000;     // DDBLT_KEYDEST, DDBLT_KEYDESTOVERRIDE
constexpr std::uint32_t kBltSourceKey = 0x8000;              // DDBLT_KEYSRC
constexpr std::uint32_t kBltSourceKeyGiven = 0x10000;        // DDBLT_KEYSRCOVERRIDE
constexpr std::uint32_t kBltRop = 0x20000;                   // DDBLT_ROP
constexpr std::uint32_t kRopCopy = 0x00cc0020;               // raw-ok: SRCCOPY
constexpr std::uint32_t kBltFastSourceKey = 0x1;             // DDBLTFAST_SRCCOLORKEY
constexpr std::uint32_t kBltFastDestKey = 0x2;               // DDBLTFAST_DESTCOLORKEY
constexpr std::uint32_t kKeySourceBlt = 0x8;                 // DDCKEY_SRCBLT

constexpr std::uint32_t kGameBits = 16;
constexpr std::uint32_t kRedMask = 0xf800;
constexpr std::uint32_t kGreenMask = 0x07e0;
constexpr std::uint32_t kBlueMask = 0x001f;
constexpr double kSecondsPerFlip = 1.0 / 60.0;

// Guards the pixels against an exchange of the flip chain while they are
// copied, and the screen's state below.
std::recursive_mutex g_lock;

void LogOnce(const char* what, std::uint32_t value) {
    static std::map<std::pair<const char*, std::uint32_t>, bool> seen;
    const std::lock_guard<std::recursive_mutex> guard(g_lock);
    if (!seen.emplace(std::make_pair(what, value), true).second) return;
    S3RE_LOG("display: %s (0x%x) is not provided", what, value);
}

// ---------------------------------------------------------------------------
// The screen
// ---------------------------------------------------------------------------

struct Screen {
    HWND window = nullptr;
    WNDPROC gameProcedure = nullptr;  // the window's own procedure
    std::uint32_t width = 0;          // the game's mode (0: none set)
    std::uint32_t height = 0;
    bool active = true;               // the game is the active program
    bool modeChanged = false;         // the desktop's mode is not in place
};
Screen g_screen;

struct Size {
    std::uint32_t width;
    std::uint32_t height;
};

Size DesktopSize() {
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    EnumDisplaySettingsA(nullptr, ENUM_CURRENT_SETTINGS, &mode);
    return {mode.dmPelsWidth, mode.dmPelsHeight};
}

Size GameSize() {
    return g_screen.width != 0 ? Size{g_screen.width, g_screen.height} : DesktopSize();
}

void CoverScreen() {
    if (g_screen.window == nullptr) return;
    const Size size = DesktopSize();
    // (not waited for when another thread owns the window: that one may be waiting for this one)
    const bool own = GetWindowThreadProcessId(g_screen.window, nullptr) == GetCurrentThreadId();
    SetWindowPos(g_screen.window, HWND_TOPMOST, 0, 0, static_cast<int>(size.width), static_cast<int>(size.height),
                 SWP_NOACTIVATE | SWP_SHOWWINDOW | (own ? 0 : SWP_ASYNCWINDOWPOS));
}

void EnterMode() {
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    mode.dmPelsWidth = g_screen.width;
    mode.dmPelsHeight = g_screen.height;
    mode.dmBitsPerPel = 32;
    mode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL;
    const LONG result = ChangeDisplaySettingsExA(nullptr, &mode, nullptr, CDS_FULLSCREEN, nullptr);
    g_screen.modeChanged = result == DISP_CHANGE_SUCCESSFUL;
    if (!g_screen.modeChanged) {
        S3RE_LOG("display: the screen has no mode %ux%u (%ld): the picture is scaled", g_screen.width,
                 g_screen.height, result);
    }
    CoverScreen();
}

void LeaveMode() {
    if (g_screen.modeChanged) ChangeDisplaySettingsExA(nullptr, nullptr, nullptr, 0, nullptr);
    g_screen.modeChanged = false;
}

LRESULT CALLBACK ScreenWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_ACTIVATEAPP) {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const bool active = wParam != 0;
        if (g_screen.width != 0 && active != g_screen.active) {
            g_screen.active = active;
            if (active) {
                ShowWindow(window, SW_RESTORE);
                EnterMode();
            } else {
                LeaveMode();
                SetWindowPos(window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                ShowWindow(window, SW_MINIMIZE);
            }
        }
        g_screen.active = active;
    }
    return CallWindowProcA(g_screen.gameProcedure, window, message, wParam, lParam);
}

void UseWindow(HWND window) {
    if (window == nullptr || window == g_screen.window) return;
    if (g_screen.window != nullptr && IsWindow(g_screen.window)) {
        SetWindowLongPtrA(g_screen.window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_screen.gameProcedure));
    }
    g_screen.window = window;
    g_screen.gameProcedure = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&ScreenWindowProc)));
}

// ---------------------------------------------------------------------------
// Pixels
// ---------------------------------------------------------------------------

struct BitmapInfo {
    BITMAPINFOHEADER header;
    std::uint32_t masks[3];
};

BitmapInfo InfoOf(std::uint32_t width, std::uint32_t height) {
    BitmapInfo info{};
    info.header.biSize = sizeof(info.header);
    info.header.biWidth = static_cast<LONG>(width);
    info.header.biHeight = -static_cast<LONG>(height);  // the top row first
    info.header.biPlanes = 1;
    info.header.biBitCount = kGameBits;
    info.header.biCompression = BI_BITFIELDS;
    info.masks[0] = kRedMask;
    info.masks[1] = kGreenMask;
    info.masks[2] = kBlueMask;
    return info;
}

struct Pixels {
    HBITMAP bitmap = nullptr;
    HDC dc = nullptr;  // made by the first GetDC
    HGDIOBJ previous = nullptr;
    std::uint8_t* bytes = nullptr;

    bool Create(std::uint32_t width, std::uint32_t height) {
        const BitmapInfo info = InfoOf(width, height);
        void* memory = nullptr;
        bitmap = CreateDIBSection(nullptr, reinterpret_cast<const BITMAPINFO*>(&info), DIB_RGB_COLORS, &memory,
                                  nullptr, 0);
        bytes = static_cast<std::uint8_t*>(memory);
        return bitmap != nullptr;
    }
    void Free() {
        if (dc != nullptr) {
            SelectObject(dc, previous);
            DeleteDC(dc);
        }
        if (bitmap != nullptr) DeleteObject(bitmap);
        *this = Pixels{};
    }
    HDC DeviceContext() {
        if (dc == nullptr) {
            dc = CreateCompatibleDC(nullptr);
            previous = SelectObject(dc, bitmap);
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

    std::int32_t __stdcall QueryInterface(const void* /*id*/, void** object) override {
        AddRef();
        *object = this;
        return ddraw::kOk;
    }
    std::uint32_t __stdcall AddRef() override { return ++references_; }
    std::uint32_t __stdcall Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            if (back_ != nullptr) back_->Release();
            for (const auto& [tag, data] : data_) data.Drop();
            pixels_.Free();
            delete this;
        }
        return left;
    }

    std::int32_t __stdcall Blt(const void* to, ddraw::Surface* from, const void* fromRect, std::uint32_t flags,
                               void* effects) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const auto* const fx = static_cast<const ddraw::BltFx*>(effects);
        RECT target;
        if (!TakeRect(to, &target)) return kInvalidRect;
        if ((flags & kBltColourFill) != 0) {
            if (fx == nullptr) return kInvalidParams;
            Fill(target, static_cast<std::uint16_t>(fx->fill_colour));
            ShowIfFront();
            return ddraw::kOk;
        }
        if ((flags & kBltRop) != 0 && (fx == nullptr || fx->rop != kRopCopy)) {
            LogOnce("a raster operation", fx != nullptr ? fx->rop : 0);
            return kUnsupported;
        }
        if ((flags & kBltDestKeyed) != 0) LogOnce("a destination key (Blt)", flags);
        if ((flags & kBltDdfx) != 0 && fx != nullptr && (fx->ddfx & ~8u) != 0) LogOnce("a blit effect", fx->ddfx);
        auto* const source = static_cast<Surface*>(from);
        if (source == nullptr) return kInvalidParams;
        RECT area;
        if (!source->TakeRect(fromRect, &area)) return kInvalidRect;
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

    std::int32_t __stdcall BltFast(std::uint32_t x, std::uint32_t y, ddraw::Surface* from, const void* fromRect,
                                   std::uint32_t flags) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        auto* const source = static_cast<Surface*>(from);
        RECT area;
        if (source == nullptr) return kInvalidParams;
        if (!source->TakeRect(fromRect, &area)) return kInvalidRect;
        const RECT wanted = {static_cast<LONG>(x), static_cast<LONG>(y),
                             static_cast<LONG>(x) + area.right - area.left,
                             static_cast<LONG>(y) + area.bottom - area.top};
        RECT target;
        if (!TakeRect(&wanted, &target)) return kInvalidRect;
        if ((flags & kBltFastDestKey) != 0) LogOnce("a destination key (BltFast)", flags);
        Copy(target, *source, area, (flags & kBltFastSourceKey) != 0 ? &source->sourceKey_ : nullptr);
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t __stdcall Flip(ddraw::Surface* /*target*/, std::uint32_t /*flags*/) override {
        if (back_ == nullptr) return kNotFlippable;
        {
            const std::lock_guard<std::recursive_mutex> guard(g_lock);
            std::swap(pixels_, back_->pixels_);
            Show();
        }
        // A flip chain changes at most once per screen refresh.
        LARGE_INTEGER now;
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&now);
        if (static_cast<double>(now.QuadPart - lastFlip_) < kSecondsPerFlip * static_cast<double>(frequency.QuadPart)) {
            DwmFlush();
            QueryPerformanceCounter(&now);
        }
        lastFlip_ = now.QuadPart;
        return ddraw::kOk;
    }

    std::int32_t __stdcall GetAttachedSurface(const std::uint32_t* /*caps*/, ddraw::Surface** surface) override {
        if (back_ == nullptr) return kNotFound;
        back_->AddRef();
        *surface = back_;
        return ddraw::kOk;
    }

    std::int32_t __stdcall Lock(const void* rect, ddraw::SurfaceDesc* desc, std::uint32_t /*flags*/,
                                void* /*event*/) override {
        RECT area;
        if (!TakeRect(rect, &area)) return kInvalidRect;
        if (pixels_.dc != nullptr) GdiFlush();
        Describe(desc);
        desc->flags |= kHasSurface;
        desc->surface = Row(area.top) + 2 * static_cast<std::ptrdiff_t>(area.left);
        return ddraw::kOk;
    }
    std::int32_t __stdcall Unlock(void* /*pixels*/) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t __stdcall GetDC(ddraw::DeviceContext* dc) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        *dc = pixels_.DeviceContext();
        return ddraw::kOk;
    }
    std::int32_t __stdcall ReleaseDC(void* /*dc*/) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        GdiFlush();
        ShowIfFront();
        return ddraw::kOk;
    }

    std::int32_t __stdcall GetSurfaceDesc(ddraw::SurfaceDesc* desc) override {
        Describe(desc);
        return ddraw::kOk;
    }
    std::int32_t __stdcall GetPixelFormat(ddraw::PixelFormat* format) override {
        FillFormat(format, kGameBits);
        return ddraw::kOk;
    }
    std::int32_t __stdcall GetCaps(std::uint32_t* caps) override {
        *caps = caps_;
        return ddraw::kOk;
    }
    std::int32_t __stdcall GetColorKey(std::uint32_t /*flags*/, ddraw::ColorKey* key) override {
        *key = sourceKey_;
        return ddraw::kOk;
    }
    std::int32_t __stdcall SetColorKey(std::uint32_t flags, const ddraw::ColorKey* key) override {
        if ((flags & kKeySourceBlt) == 0) LogOnce("a colour key other than the source's", flags);
        sourceKey_ = key != nullptr ? *key : ddraw::ColorKey{};
        return ddraw::kOk;
    }
    // Copies are done when the call returns, and nothing is ever lost.
    std::int32_t __stdcall GetBltStatus(std::uint32_t /*flags*/) override { return ddraw::kOk; }
    std::int32_t __stdcall GetFlipStatus(std::uint32_t /*flags*/) override { return ddraw::kOk; }
    std::int32_t __stdcall IsLost() override { return ddraw::kOk; }
    std::int32_t __stdcall Restore() override { return ddraw::kOk; }

    std::int32_t __stdcall AddAttachedSurface(ddraw::Surface*) override { return No("AddAttachedSurface"); }
    std::int32_t __stdcall AddOverlayDirtyRect(const void*) override { return No("AddOverlayDirtyRect"); }
    std::int32_t __stdcall BltBatch(void*, std::uint32_t, std::uint32_t) override { return No("BltBatch"); }
    std::int32_t __stdcall DeleteAttachedSurface(std::uint32_t, ddraw::Surface*) override {
        return No("DeleteAttachedSurface");
    }
    std::int32_t __stdcall EnumAttachedSurfaces(void*, void*) override { return No("EnumAttachedSurfaces"); }
    std::int32_t __stdcall EnumOverlayZOrders(std::uint32_t, void*, void*) override { return No("EnumOverlayZOrders"); }
    std::int32_t __stdcall GetClipper(void**) override { return No("GetClipper"); }
    std::int32_t __stdcall GetOverlayPosition(std::int32_t*, std::int32_t*) override { return No("GetOverlayPosition"); }
    std::int32_t __stdcall GetPalette(void**) override { return No("GetPalette"); }
    std::int32_t __stdcall Initialize(void*, ddraw::SurfaceDesc*) override { return No("Surface::Initialize"); }
    std::int32_t __stdcall SetClipper(void*) override { return No("SetClipper"); }
    std::int32_t __stdcall SetOverlayPosition(std::int32_t, std::int32_t) override { return No("SetOverlayPosition"); }
    std::int32_t __stdcall SetPalette(void*) override { return No("SetPalette"); }
    std::int32_t __stdcall UpdateOverlay(const void*, ddraw::Surface*, const void*, std::uint32_t, void*) override {
        return No("UpdateOverlay");
    }
    std::int32_t __stdcall UpdateOverlayDisplay(std::uint32_t) override { return No("UpdateOverlayDisplay"); }
    std::int32_t __stdcall UpdateOverlayZOrder(std::uint32_t, ddraw::Surface*) override {
        return No("UpdateOverlayZOrder");
    }

    // The methods later versions of the interface add, in their order.
    virtual std::int32_t __stdcall GetDDInterface(void**) { return No("GetDDInterface"); }
    virtual std::int32_t __stdcall PageLock(std::uint32_t) { return ddraw::kOk; }
    virtual std::int32_t __stdcall PageUnlock(std::uint32_t) { return ddraw::kOk; }
    virtual std::int32_t __stdcall SetSurfaceDesc(ddraw::SurfaceDesc*, std::uint32_t) { return No("SetSurfaceDesc"); }
    virtual std::int32_t __stdcall SetPrivateData(const GUID& tag, void* data, std::uint32_t size,
                                                  std::uint32_t flags) {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        Data entry;
        entry.isObject = (flags & 1) != 0;  // DDSPD_IUNKNOWNPOINTER: `data` is the object itself
        if (entry.isObject) {
            entry.bytes.resize(sizeof(void*));
            std::memcpy(entry.bytes.data(), &data, sizeof(void*));
            static_cast<IUnknown*>(data)->AddRef();
        } else {
            entry.bytes.assign(static_cast<const std::uint8_t*>(data), static_cast<const std::uint8_t*>(data) + size);
        }
        const auto it = data_.find(tag);
        if (it != data_.end()) it->second.Drop();
        data_[tag] = std::move(entry);
        return ddraw::kOk;
    }
    virtual std::int32_t __stdcall GetPrivateData(const GUID& tag, void* data, std::uint32_t* size) {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const auto it = data_.find(tag);
        if (it == data_.end() || *size < it->second.bytes.size()) return kNotFound;
        *size = static_cast<std::uint32_t>(it->second.bytes.size());
        std::memcpy(data, it->second.bytes.data(), *size);
        return ddraw::kOk;
    }

private:
    struct Data {
        std::vector<std::uint8_t> bytes;
        bool isObject = false;
        void Drop() const {
            if (!isObject) return;
            IUnknown* object = nullptr;
            std::memcpy(&object, bytes.data(), sizeof(object));
            object->Release();
        }
    };
    struct GuidLess {
        bool operator()(const GUID& a, const GUID& b) const { return std::memcmp(&a, &b, sizeof(a)) < 0; }
    };

    static std::int32_t No(const char* method) {
        LogOnce(method, 0);
        return kUnsupported;
    }

    std::uint32_t Pitch() const { return (width_ * 2 + 3) & ~3u; }  // a DIB's rows are whole dwords
    std::uint8_t* Row(LONG y) const { return pixels_.bytes + static_cast<std::ptrdiff_t>(y) * Pitch(); }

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
    bool TakeRect(const void* rect, RECT* out) const {
        *out = {0, 0, static_cast<LONG>(width_), static_cast<LONG>(height_)};
        if (rect == nullptr) return true;
        const RECT whole = *out;
        *out = *static_cast<const RECT*>(rect);
        return out->left >= 0 && out->top >= 0 && out->left < out->right && out->top < out->bottom &&
               out->right <= whole.right && out->bottom <= whole.bottom;
    }

    void Fill(const RECT& target, std::uint16_t colour) {
        for (LONG y = target.top; y < target.bottom; ++y) {
            auto* const row = reinterpret_cast<std::uint16_t*>(Row(y));
            std::fill(row + target.left, row + target.right, colour);
        }
    }

    // Copies `area` of `source` onto `target` (scaled by taking the nearest
    // pixel when the sizes differ), without the pixels in `key`'s range.
    void Copy(const RECT& target, const Surface& source, const RECT& area, const ddraw::ColorKey* key) {
        const LONG width = target.right - target.left;
        const LONG height = target.bottom - target.top;
        const LONG sourceWidth = area.right - area.left;
        const LONG sourceHeight = area.bottom - area.top;
        const bool scaled = width != sourceWidth || height != sourceHeight;
        const bool upwards = &source == this && target.top > area.top;  // (overlapping: the last row first)
        std::vector<std::uint16_t> line(static_cast<std::size_t>(width));
        for (LONG k = 0; k < height; ++k) {
            const LONG y = upwards ? height - 1 - k : k;
            const LONG fromY = scaled ? static_cast<LONG>(static_cast<std::int64_t>(y) * sourceHeight / height) : y;
            const auto* const from = reinterpret_cast<const std::uint16_t*>(source.Row(area.top + fromY)) + area.left;
            auto* const to = reinterpret_cast<std::uint16_t*>(Row(target.top + y)) + target.left;
            if (!scaled && key == nullptr) {
                std::memmove(to, from, static_cast<std::size_t>(width) * 2);
                continue;
            }
            for (LONG x = 0; x < width; ++x) {
                line[x] = from[scaled ? static_cast<std::int64_t>(x) * sourceWidth / width : x];
            }
            for (LONG x = 0; x < width; ++x) {
                if (key == nullptr || line[x] < (key->low & 0xffff) || line[x] > (key->high & 0xffff)) to[x] = line[x];
            }
        }
    }

    void ShowIfFront() {
        if ((caps_ & kCapsPrimary) != 0) Show();
    }

    // The front surface in the game's window, as large as fits.
    void Show() {
        if (g_screen.window == nullptr || !g_screen.active) return;
        RECT client;
        if (!GetClientRect(g_screen.window, &client) || client.right <= 0 || client.bottom <= 0) return;
        const double scale = (std::min)(static_cast<double>(client.right) / width_,
                                        static_cast<double>(client.bottom) / height_);
        const int width = static_cast<int>(width_ * scale + 0.5);
        const int height = static_cast<int>(height_ * scale + 0.5);
        const HDC dc = ::GetDC(g_screen.window);
        if (dc == nullptr) return;
        GdiFlush();
        const BitmapInfo info = InfoOf(width_, height_);
        SetStretchBltMode(dc, COLORONCOLOR);
        StretchDIBits(dc, (client.right - width) / 2, (client.bottom - height) / 2, width, height, 0, 0,
                      static_cast<int>(width_), static_cast<int>(height_), pixels_.bytes,
                      reinterpret_cast<const BITMAPINFO*>(&info), DIB_RGB_COLORS, SRCCOPY);
        ::ReleaseDC(g_screen.window, dc);
    }

    std::atomic<std::uint32_t> references_{1};
    std::uint32_t width_;
    std::uint32_t height_;
    std::uint32_t caps_;
    ddraw::ColorKey sourceKey_{};
    Pixels pixels_;
    Surface* back_ = nullptr;  // the front surface's back buffer
    long long lastFlip_ = 0;
    std::map<GUID, Data, GuidLess> data_;
};

// ---------------------------------------------------------------------------
// IDirectDraw2
// ---------------------------------------------------------------------------

class DirectDraw final : public ddraw::DirectDraw {
public:
    std::int32_t __stdcall QueryInterface(const void* /*id*/, void** object) override {
        AddRef();
        *object = this;
        return ddraw::kOk;
    }
    std::uint32_t __stdcall AddRef() override { return ++references_; }
    std::uint32_t __stdcall Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            RestoreDisplayMode();
            delete this;
        }
        return left;
    }

    std::int32_t __stdcall Initialize(const void* /*device*/) override { return ddraw::kOk; }

    std::int32_t __stdcall SetCooperativeLevel(void* window, std::uint32_t flags) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        if ((flags & kExclusive) != 0) {
            UseWindow(static_cast<HWND>(window));
            CoverScreen();
        }
        return ddraw::kOk;
    }

    std::int32_t __stdcall SetDisplayMode(std::uint32_t width, std::uint32_t height, std::uint32_t bits,
                                          std::uint32_t /*refreshRate*/, std::uint32_t /*flags*/) override {
        if (bits != kGameBits) {
            LogOnce("a screen mode of other than 16 bits", bits);
            return kUnsupported;
        }
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        g_screen.width = width;
        g_screen.height = height;
        S3RE_LOG("display: %ux%u, 16-bit surfaces shown in 32-bit colour", width, height);
        EnterMode();
        return ddraw::kOk;
    }

    std::int32_t __stdcall RestoreDisplayMode() override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        LeaveMode();
        g_screen.width = 0;
        g_screen.height = 0;
        return ddraw::kOk;
    }

    std::int32_t __stdcall GetDisplayMode(ddraw::SurfaceDesc* desc) override {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const std::uint32_t bits = g_screen.width != 0 ? kGameBits : 32;
        DescribeMode(desc, GameSize(), bits);
        return ddraw::kOk;
    }

    // Every size the screen has, in 8, 16 and 32 bits, as DirectDraw lists
    // them for S3.EXE.
    std::int32_t __stdcall EnumDisplayModes(
        std::uint32_t /*flags*/, ddraw::SurfaceDesc* /*desc*/, game::framework::CGameDrawer* context,
        std::uint32_t(__stdcall* callback)(const void* desc, void* drawer)) override {
        std::vector<Size> sizes;
        DEVMODEA mode{};
        mode.dmSize = sizeof(mode);
        for (DWORD k = 0; EnumDisplaySettingsA(nullptr, k, &mode); ++k) {
            const Size size{mode.dmPelsWidth, mode.dmPelsHeight};
            const bool known = std::any_of(sizes.begin(), sizes.end(), [&](const Size& other) {
                return other.width == size.width && other.height == size.height;
            });
            if (!known) sizes.push_back(size);
        }
        // The game's own sizes always work (scaled when the screen has no such mode).
        for (const Size size : {Size{640, 480}, Size{800, 600}, Size{1024, 768}}) {
            const bool known = std::any_of(sizes.begin(), sizes.end(), [&](const Size& other) {
                return other.width == size.width && other.height == size.height;
            });
            if (!known) sizes.push_back(size);
        }
        for (const std::uint32_t bits : {8u, 16u, 32u}) {
            for (const Size& size : sizes) {
                ddraw::SurfaceDesc desc{};
                desc.size = sizeof(desc);
                DescribeMode(&desc, size, bits);
                if (callback(&desc, context) == 0) return ddraw::kOk;  // DDENUMRET_CANCEL
            }
        }
        return ddraw::kOk;
    }

    std::int32_t __stdcall CreateSurface(ddraw::SurfaceDesc* desc, ddraw::Surface** surface, void* /*outer*/) override {
        const std::uint32_t caps = (desc->flags & kHasCaps) != 0 ? desc->caps : 0;
        if ((caps & kCapsOverlay) != 0) return kNoOverlays;
        if ((desc->flags & kHasPixelFormat) != 0 &&
            (desc->pixel_format.bit_count != kGameBits || desc->pixel_format.red_mask != kRedMask)) {
            LogOnce("a surface of another pixel format", desc->pixel_format.bit_count);
            return kUnsupported;
        }
        const bool primary = (caps & kCapsPrimary) != 0;
        const Size size = primary ? GameSize() : Size{desc->width, desc->height};
        const std::uint32_t memory = (caps & kCapsSystemMemory) != 0 ? 0 : kCapsVideoMemory;
        if (size.width == 0 || size.height == 0) return kInvalidParams;
        auto* const front = Make(size, caps | memory | (primary ? kCapsFrontBuffer : 0));
        if (front == nullptr) return kOutOfMemory;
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
    std::int32_t __stdcall GetCaps(void* driver, void* emulation) override {
        constexpr std::uint32_t kCapsBlt = 0x40;                     // DDCAPS_BLT
        constexpr std::uint32_t kCapsStretchAndFill = 0x04000200;    // raw-ok: DDCAPS_BLTSTRETCH, DDCAPS_BLTCOLORFILL
        constexpr std::uint32_t kCapsColourKey = 0x00400000;         // raw-ok: DDCAPS_COLORKEY
        constexpr std::uint32_t kMemory = 64 * 1024 * 1024;
        constexpr int kMemoryTotal = 15;  // the dword dwVidMemTotal; dwVidMemFree follows
        for (void* const caps : {driver, emulation}) {
            if (caps == nullptr) continue;
            auto* const words = static_cast<std::uint32_t*>(caps);
            std::memset(words + 1, 0, words[0] - sizeof(std::uint32_t));
            words[1] = kCapsBlt | kCapsStretchAndFill | kCapsColourKey;
            words[kMemoryTotal] = kMemory;
            words[kMemoryTotal + 1] = kMemory;
        }
        return ddraw::kOk;
    }

    std::int32_t __stdcall WaitForVerticalBlank(std::uint32_t /*flags*/, void* /*event*/) override {
        DwmFlush();
        return ddraw::kOk;
    }
    std::int32_t __stdcall GetVerticalBlankStatus(std::int32_t* inBlank) override {
        *inBlank = 1;
        return ddraw::kOk;
    }
    std::int32_t __stdcall GetMonitorFrequency(std::uint32_t* frequency) override {
        *frequency = 60;
        return ddraw::kOk;
    }
    std::int32_t __stdcall GetAvailableVidMem(std::uint32_t*, std::uint32_t* total, std::uint32_t* free) override {
        constexpr std::uint32_t kMemory = 64 * 1024 * 1024;
        if (total != nullptr) *total = kMemory;
        if (free != nullptr) *free = kMemory;
        return ddraw::kOk;
    }
    std::int32_t __stdcall Compact() override { return ddraw::kOk; }
    std::int32_t __stdcall FlipToGDISurface() override { return ddraw::kOk; }

    std::int32_t __stdcall CreateClipper(std::uint32_t, void**, void*) override { return No("CreateClipper"); }
    std::int32_t __stdcall CreatePalette(std::uint32_t, void*, void**, void*) override { return No("CreatePalette"); }
    std::int32_t __stdcall DuplicateSurface(ddraw::Surface*, ddraw::Surface**) override { return No("DuplicateSurface"); }
    std::int32_t __stdcall EnumSurfaces(std::uint32_t, ddraw::SurfaceDesc*, void*, void*) override {
        return No("EnumSurfaces");
    }
    std::int32_t __stdcall GetFourCCCodes(std::uint32_t*, std::uint32_t*) override { return No("GetFourCCCodes"); }
    std::int32_t __stdcall GetGDISurface(ddraw::Surface**) override { return No("GetGDISurface"); }
    std::int32_t __stdcall GetScanLine(std::uint32_t*) override { return No("GetScanLine"); }

private:
    static std::int32_t No(const char* method) {
        LogOnce(method, 0);
        return kUnsupported;
    }

    static Surface* Make(Size size, std::uint32_t caps) {
        auto* const surface = new Surface(size.width, size.height, caps);
        if (surface->Create()) return surface;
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

game::CoCreateInstanceImport g_windowsCoCreateInstance = nullptr;

std::int32_t __stdcall CreateInstance(const void* clsid, void* outer, std::uint32_t context, const void* iid,
                                      void** out) {
    if (std::memcmp(clsid, &kClsidDirectDraw, sizeof(GUID)) != 0) {
        return g_windowsCoCreateInstance(clsid, outer, context, iid, out);
    }
    auto* const directDraw = new DirectDraw();
    tooling::PatchDirectDraw(directDraw);  // --windowed
    *out = directDraw;
    return ddraw::kOk;
}

}  // namespace

void InstallOwnDisplay() {
    if (sizeof(void*) == 4) {
        char value[4] = {};
        if (GetEnvironmentVariableA("S3RE_OWN_DISPLAY", value, sizeof(value)) != 1 || value[0] != '1') return;
    }
    SetProcessDPIAware();  // (else Windows scales the window, in the game's screen mode too)
    g_windowsCoCreateInstance = game::g_importCoCreateInstance.get();
    game::g_importCoCreateInstance = &CreateInstance;
    S3RE_LOG("host: our own DirectDraw");
}

}  // namespace s3re::host

#else

namespace s3re::host {

void InstallOwnDisplay() {}

}  // namespace s3re::host

#endif
