// Screen hashes: what a DirectDraw surface shows, as one 64-bit number, so
// that a check can compare the original's screen with ours at defined
// points (tools/check_menus.py). Tooling; runs in original mode too and
// only reads the game's surfaces (a read-only Lock / Unlock through
// IDirectDrawSurface7, which the windowed mode does not patch, so no
// presentation happens either).
//
// The hash is FNV-1a 64 over each row's visible bytes (width * bytes per
// pixel; the pitch padding is left out). The menus draw into their
// drawer's back surface (Menus::priv::CDrawer +0x90, a COffscreenSurface,
// menu_drawer_surfaces.cpp) and copy it to the primary; the mouse cursor is
// not in it (a CMouseSurface overlay, or the Windows cursor without overlay
// support, as in a window), so the hash does not depend on where the mouse
// is. Button highlights under the mouse do: the check scripts park the
// cursor outside the window.

#include "tooling/screen_hash.h"

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/direct_draw.h"
#include "game/graphics/drawer_layout.h"
#include "game/ui/menus_layout.h"
#include "log.h"
#include "msvc6/system_c.h"
#include "system/environment_variables.h"

#ifndef S3RE_PORTABLE
#include <windows.h>
#include <ddraw.h>
#endif

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace s3re::tooling {

namespace {

#ifndef S3RE_PORTABLE
constexpr GUID kIidSurface7 = {0x06675a80, 0x3b9b, 0x11d2, {0xb9, 0x2f, 0x00, 0x60, 0x97, 0x97, 0xea, 0x5b}};
#endif
constexpr std::uint64_t kFnvOffset = 0xcbf29ce484222325ull;
constexpr std::uint64_t kFnvPrime = 0x100000001b3ull;

// The start of a .bmp file with 24 bits a pixel.
#pragma pack(push, 2)
struct BitmapHeader {
    std::uint16_t kind = 0x4d42;  // "BM"
    std::uint32_t bytes = 0;
    std::uint32_t reserved = 0;
    std::uint32_t pixelsAt = 54;
    std::uint32_t infoBytes = 40;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint16_t planes = 1;
    std::uint16_t bits = 24;
    std::uint32_t unused[6] = {};
};
#pragma pack(pop)
static_assert(sizeof(BitmapHeader) == 54);

void WriteBmp(const char* path, const std::uint8_t* pixels, std::int32_t pitch, std::uint32_t width,
              std::uint32_t height, std::uint32_t bits) {
    std::FILE* const file = system_c::OpenFile(path, "wb");
    if (file == nullptr) {
        return;
    }
    const std::uint32_t rowBytes = (width * 3 + 3) & ~3u;
    BitmapHeader header;
    header.bytes = sizeof(header) + rowBytes * height;
    header.width = width;
    header.height = height;  // bottom-up
    std::fwrite(&header, sizeof(header), 1, file);
    std::vector<std::uint8_t> row(rowBytes, 0);
    for (std::uint32_t y = height; y-- > 0;) {
        const std::uint8_t* source = pixels + static_cast<std::ptrdiff_t>(y) * pitch;
        for (std::uint32_t x = 0; x < width; ++x) {
            std::uint8_t r = 0;
            std::uint8_t g = 0;
            std::uint8_t b = 0;
            if (bits == 16) {
                const unsigned v = source[2 * x] | (source[2 * x + 1] << 8);
                r = static_cast<std::uint8_t>(((v >> 11) & 31) * 255 / 31);
                g = static_cast<std::uint8_t>(((v >> 5) & 63) * 255 / 63);
                b = static_cast<std::uint8_t>((v & 31) * 255 / 31);
            } else if (bits == 32 || bits == 24) {
                const std::uint32_t step = bits / 8;
                b = source[step * x];
                g = source[step * x + 1];
                r = source[step * x + 2];
            }
            row[3 * x] = b;
            row[3 * x + 1] = g;
            row[3 * x + 2] = r;
        }
        std::fwrite(row.data(), 1, rowBytes, file);
    }
    std::fclose(file);
}

std::uint64_t HashPixels(const std::uint8_t* pixels, std::ptrdiff_t pitch, std::uint32_t rowBytes,
                         std::uint32_t height) {
    std::uint64_t hash = kFnvOffset;
    for (std::uint32_t y = 0; y < height; ++y) {
        const std::uint8_t* const row = pixels + static_cast<std::ptrdiff_t>(y) * pitch;
        for (std::uint32_t i = 0; i < rowBytes; ++i) {
            hash = (hash ^ row[i]) * kFnvPrime;
        }
    }
    return hash;
}

}  // namespace

#if defined(S3RE_PORTABLE)
// (The surfaces are our own: host/display.cpp.)
bool HashDirectDrawSurface(void* surface, ScreenHash* out, const char* dumpPath) {
    auto* const own = static_cast<game::ddraw::Surface*>(surface);
    game::ddraw::SurfaceDesc desc{};
    desc.size = sizeof(desc);
    if (own == nullptr || own->Lock(nullptr, &desc, 0, nullptr) != game::ddraw::kOk) {
        return false;
    }
    const auto* const pixels = static_cast<const std::uint8_t*>(desc.surface);
    const std::uint32_t bits = desc.pixel_format.bit_count;
    out->hash = HashPixels(pixels, desc.pitch, desc.width * (bits / 8), desc.height);
    out->width = desc.width;
    out->height = desc.height;
    out->bits = bits;
    if (dumpPath != nullptr) {
        WriteBmp(dumpPath, pixels, desc.pitch, desc.width, desc.height, bits);
    }
    own->Unlock(nullptr);
    return true;
}
#else
bool HashDirectDrawSurface(void* surface, ScreenHash* out, const char* dumpPath) {
    if (surface == nullptr) {
        return false;
    }
    IDirectDrawSurface7* surface7 = nullptr;
    auto* unknown = static_cast<IUnknown*>(surface);
    if (FAILED(unknown->QueryInterface(kIidSurface7, reinterpret_cast<void**>(&surface7))) || surface7 == nullptr) {
        return false;
    }
    DDSURFACEDESC2 desc{};
    desc.dwSize = sizeof(desc);
    HRESULT hr = surface7->Lock(nullptr, &desc, DDLOCK_WAIT | DDLOCK_READONLY | DDLOCK_SURFACEMEMORYPTR, nullptr);
    if (FAILED(hr)) {
        surface7->Release();
        return false;
    }
    const std::uint32_t bits = desc.ddpfPixelFormat.dwRGBBitCount;
    const std::uint32_t rowBytes = desc.dwWidth * (bits / 8);
    const auto* pixels = static_cast<const std::uint8_t*>(desc.lpSurface);
    const std::uint64_t hash = HashPixels(pixels, desc.lPitch, rowBytes, desc.dwHeight);
    if (dumpPath != nullptr) {
        WriteBmp(dumpPath, pixels, desc.lPitch, desc.dwWidth, desc.dwHeight, bits);
    }
    surface7->Unlock(nullptr);
    surface7->Release();
    out->hash = hash;
    out->width = desc.dwWidth;
    out->height = desc.dwHeight;
    out->bits = bits;
    return true;
}
#endif

namespace {

void LogSurface(void* surface, const char* label) {
    char dir[260] = {};
    char path[260 * 2] = {};
    const char* dump = nullptr;
    const std::uint32_t length = LauncherOption("S3RE_SCREEN_DUMP", dir, sizeof(dir));
    if (length > 0 && length < sizeof(dir)) {
        std::snprintf(path, sizeof(path), "%s\\%s.bmp", dir, label);
        dump = path;
    }
    ScreenHash hash;
    if (!HashDirectDrawSurface(surface, &hash, dump)) {
        S3RE_LOG("screen: %s unavailable", label);
        return;
    }
    S3RE_LOG("screen: %s %016llx %lux%lux%lu", label, static_cast<unsigned long long>(hash.hash),
             static_cast<unsigned long>(hash.width), static_cast<unsigned long>(hash.height),
             static_cast<unsigned long>(hash.bits));
}

}  // namespace

void LogMenuScreen(const game::menus::CDrawThread* thread, const char* label) {
    const auto* drawer = reinterpret_cast<const game::menus::CDrawer*>(thread->drawer);
    LogSurface(drawer != nullptr && drawer->back != nullptr ? drawer->back->surface : nullptr, label);
}

void LogGameScreen(const char* label) {
    const auto* const drawer = static_cast<const game::CDrawer*>(game::g_drawer.get());
    void* surface = nullptr;
    if (drawer != nullptr && drawer->flipping != 0 && drawer->primary_surface != nullptr) {
        surface = drawer->primary_surface->surface;
    } else if (drawer != nullptr && drawer->draw_surface != nullptr) {
        surface = drawer->draw_surface->surface;
    }
    LogSurface(surface, label);
    // Where the minimap is (tools/check_screens.py).
    S3RE_LOG("minimap: %s %d,%d %d", label, static_cast<int>(game::g_minimapLeft), static_cast<int>(game::g_minimapTop),
             static_cast<int>(game::g_minimapWidth));
}

}  // namespace s3re::tooling
