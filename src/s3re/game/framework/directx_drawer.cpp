// DirectX::CGameDrawer (the original's DirectX\Gamebase.cpp): the CDirectDraw the game draws with. It keeps every
// surface it made in a list (so that a lost display restores them all), its palettes in another, the devices and
// display modes, and the primary surface.

#include "game/framework/directx_devices.h"
#include "game/framework/directx_drawer.h"

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CGameDrawer;
using framework::CSurface;

CSurface* PrimaryPartOrNull(const CGameDrawer* drawer) { return drawer->primary; }

void ClearPrimaryRect() {
    for (std::int32_t& value : g_primarySurfaceRect.get()) {
        value = 0;
    }
}

}  // namespace

// --- DirectX::CDisplayMode

S3RE_METHOD(0x005b6c60, ddraw::SurfaceDesc::operator==);

// Compares two display modes (their whole descriptions).
bool ddraw::SurfaceDesc::operator==(const SurfaceDesc& other) const {
    return std::memcmp(this, &other, sizeof(other)) == 0;
}

// --- DirectX::CGameDrawer

S3RE_METHOD(0x005b6ed0, framework::CGameDrawer::Initialize);

// Starts the drawer for the game window: lists the DirectDraw devices, sets up the display mode and creates the
// surfaces.
std::uint32_t framework::CGameDrawer::Initialize(void* gameWindow) {
    window = gameWindow;
    framework::CDirectDraw::DDDirectDrawEnumerate(&DirectX_CGameDrawer_EnumDevicesCallback, this);
    SetConfiguredDisplayMode();
    return CreateSurfaces(0);
}

namespace {

std::uint32_t ConnectAndListModes(framework::CGameDrawer* self, const void* device) {
    self->CDirectDraw::Connect(device);
    return self->DDEnumDisplayModes(0, nullptr, self, &DirectX_CGameDrawer_EnumModesCallback);
}

}  // namespace

S3RE_METHOD(0x005b6f60, framework::CGameDrawer::CreateOnDevice);

// Connects to DirectDraw on a chosen device and collects its display modes.
std::uint32_t framework::CGameDrawer::CreateOnDevice(void* device) { return ConnectAndListModes(this, device); }

S3RE_METHOD(0x005b6f90, framework::CGameDrawer::Connect);

// Connects to DirectDraw (a device GUID or the default) and collects the display modes.
void framework::CGameDrawer::Connect(const void* device) { ConnectAndListModes(this, device); }

S3RE_METHOD(0x005b6fc0, framework::CGameDrawer::Disconnect);

// Disconnects from DirectDraw and forgets the display modes.
void framework::CGameDrawer::Disconnect() {
    CDirectDraw::Disconnect();
    modes.Clear();
}

S3RE_METHOD(0x005b7000, framework::CGameDrawer::AddSurface);

// Registers a surface with the drawer, so it is restored and released with the others.
void framework::CGameDrawer::AddSurface(CSurface* surface) { surfaces.Append(surface); }

S3RE_METHOD(0x005b7040, framework::CGameDrawer::SetPrimarySurface);

// Registers the primary (screen) surface and keeps its size as the screen rectangle.
void framework::CGameDrawer::SetPrimarySurface(framework::CPrimarySurface* primary) {
    CGameDrawer* const drawer = this;
    drawer->surfaces.Append(primary);
    drawer->primary = primary;
    const std::int32_t* const rect = primary->rect;
    std::int32_t* const screen = g_primarySurfaceRect.get();
    screen[0] = rect[0];
    screen[3] = rect[3];
    screen[1] = rect[1];
    screen[2] = rect[2];
}

S3RE_METHOD(0x005b70c0, framework::CGameDrawer::RemoveSurface);

// Unregisters a surface (when it is deleted); forgets the primary surface if it was that one. One that isn't in the
// list takes the first one out, as in the original (the index -1 means the nearest element).
void framework::CGameDrawer::RemoveSurface(CSurface* surface) {
    CGameDrawer* const drawer = this;
    drawer->surfaces.RemoveAt(drawer->surfaces.IndexOf(surface));
    CSurface* const primary = PrimaryPartOrNull(drawer);
    if (surface != primary) {
        return;
    }
    drawer->primary = nullptr;
    ClearPrimaryRect();
}

S3RE_METHOD(0x005b7160, framework::CGameDrawer::MarkSurfacesMade);

// Marks the drawer's surfaces as made.
void framework::CGameDrawer::MarkSurfacesMade() { surfacesMade = 1; }

S3RE_METHOD(0x005b7170, framework::CGameDrawer::ReleaseSurfaces);

// Releases and deletes every surface of the drawer (before a display mode change or at the end), the primary surface
// last.
void framework::CGameDrawer::ReleaseSurfaces(std::uint32_t /*keepGraphics*/) {
    for (CSurface* const surface : surfaces) {
        if (surface != PrimaryPartOrNull(this)) {
            surface->Release();
        }
    }
    if (primary != nullptr) {
        primary->Release();
    }
    primary = nullptr;
    ClearPrimaryRect();
    containers::DeleteAll(surfaces);
    surfacesMade = 0;
}

S3RE_METHOD(0x005b72e0, framework::CGameDrawer::RestoreSurfaces);

// Restores every surface DirectDraw lost (after Alt+Tab or a mode change).
std::uint32_t framework::CGameDrawer::RestoreSurfaces() {
    for (CSurface* const surface : surfaces) {
        surface->RestoreIfLost();
    }
    return 0;
}

S3RE_METHOD(0x005b7390, framework::CGameDrawer::ReleasePalettes);

// Releases the DirectDraw palette of every palette the drawer keeps.
std::uint32_t framework::CGameDrawer::ReleasePalettes(std::uint32_t /*unused*/) {
    for (framework::CPalette* const palette : palettes) {
        palette->Release();
    }
    return 0;
}

// --- DirectX::CGameDrawThread

S3RE_METHOD(0x005b6730, framework::CGameDrawThread::RequestFullRedraw);

// Asks the draw thread to draw the next frame completely (after a display mode change).
std::uint32_t framework::CGameDrawThread::RequestFullRedraw() {
    full_redraw = 1;
    return 0;
}

}  // namespace s3re::game
