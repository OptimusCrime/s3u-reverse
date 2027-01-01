// The menus' drawing surfaces. The in-game drawer's: graphics/drawer_surface_setup.cpp.

#include "game/framework/directx_draw.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/win32_throwers.h"
#include "game/framework/directx_input_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/framework/surface_access.h"
#include "game/framework/win32_api_idioms.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/sound/sound_layout.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/compiler.h"
#include "system/program.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

namespace {

using menus::CDrawer;

constexpr std::uint32_t kLineGetCursorPos = 6471;
constexpr std::uint32_t kColorFill = 0x400;  // DDBLT_COLORFILL
constexpr std::uint32_t kNoLanguage = 0xffffffffu;
constexpr std::uint32_t kMessageSurfacesChanged = 0x803;
constexpr std::uint32_t kLockTimeout = 5000;  // ms
constexpr std::int32_t kCursorWait = 6;
constexpr std::uint32_t kMouseSurfaceSize = 32;
constexpr std::uint32_t kMouseHotspot = 10;
constexpr std::uint32_t kCursorAnimation = 0x20014;  // GFX group 2, animation list 0x14: the cursor images
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;  // DrawSprite's visible fraction (16.16)

GameConfig* Config() { return &g_config.get(); }
// 0x497f36..0x4980c7: the primary surface (cleared, its description read)
// and the back surface of the same size.
void CreateMainSurfaces(CDrawer* self, ddraw::SurfaceDesc* desc) {
    auto* const primary = new framework::CPrimarySurface();
    self->primary = primary;
    primary->SetDirectDraw(self);
    DirectX_CPrimarySurface_Create(primary);
    self->CGameDrawer::SetPrimarySurface(primary);
    ddraw::BltFx fx;  // only these two fields are set, as in the original (0x497fc5, 0x497fd1)
    fx.size = sizeof(fx);
    fx.fill_colour = 0;
    primary->DDBlt(nullptr, nullptr, nullptr, kColorFill, &fx);
    framework::CSurface* const primaryBase = primary;
    primaryBase->Lock(nullptr, desc, 0);
    ddraw::UnlockChecked(primary, desc->surface);

    auto* const back = new framework::COffscreenSurface();
    self->back = back;
    back->SetDirectDraw(self);
    back->Create(desc->width, desc->height);
    self->CGameDrawer::AddSurface(back);
}

// 0x4980c7..0x49815e: the graphics and sound data, the language.
void OpenData(CDrawer* self, const ddraw::SurfaceDesc* desc) {
    self->graphics->Open(&desc->pixel_format, &g_gameFolder.get(), g_config.get().GetDetachFlags(),
                         g_gfxGroupSet.get());
    const std::uint32_t soundFormat = g_config.get().GetSoundFormat();
    self->sound->Open(static_cast<WindowHandle>(self->window), &g_gameFolder.get(), g_config.get().GetDetachFlags(),
                      soundFormat);
    std::uint32_t language = self->sound->GetSetNumber();
    if (language == kNoLanguage ||
        static_cast<std::int32_t>(language) >= static_cast<std::int32_t>(self->graphics->LanguageCount())) {
        language = 0;
    }
    Config()->SetDword28(language);
    self->graphics->SetLanguage(language);
    self->sound->Close();
}

// 0x498223..0x49828b, the inner try: frame 0 of the cursor images at (10, 10).
void DrawCursorImage(CDrawer* self, const ddraw::SurfaceDesc* desc) {
    const gfx::ClipRect clip{0, 0, static_cast<std::int32_t>(kMouseSurfaceSize),
                             static_cast<std::int32_t>(kMouseSurfaceSize)};
    try {
        const gfx::GfxDword cursors = gfx::Animation(self->graphics, kCursorAnimation);
        gfx::GfxDword image{cursors.image + gfx::RecordOf<gfx::ImageList>(cursors)->offsets[0]};
        const gfx::Point16 position = gfx::MakePoint(kMouseHotspot, kMouseHotspot);
        image.DrawSprite(desc, &position, &clip, kFullBrightness, kWholeSprite);
    } catch (...) {
        ddraw::UnlockChecked(self->mouse_surface, desc->surface);
        throw;
    }
}

// 0x4982ed..0x4983ed: VERIFY(::GetCursorPos (&pCursor)) failed.
[[noreturn]] void ThrowGetCursorPosFailed() {
    std::string location = texts::kEmpty.c_str();
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(texts::kVerifyGetCursorPosCursor.c_str(), texts::kNetdialogsFile.c_str(), kLineGetCursorPos,
                          error, &location);
    S3RE_UNREACHABLE();
}

// 0x4981cf..0x4984f6, the outer try: the mouse surface set up and placed.
void SetUpMouseSurface(CDrawer* self, ddraw::SurfaceDesc* desc) {
    gfx::CMouseSurface* const mouse = self->mouse_surface;
    mouse->SetPixelFormat(&desc->pixel_format);
    mouse->Create(self->primary, kMouseSurfaceSize, kMouseSurfaceSize, kMouseHotspot, kMouseHotspot);
    mouse->Clear();
    mouse->Lock(nullptr, desc, 0);
    DrawCursorImage(self, desc);
    ddraw::UnlockChecked(mouse, desc->surface);
    PixelPoint cursor;
    if (PointerPlace(&cursor) == 0) {
        ThrowGetCursorPosFailed();
    }
    mouse->SetPosition(cursor.x, cursor.y);
    self->SetCursor(static_cast<std::uint32_t>(kCursorWait));
}

// try { SetUpMouseSurface } catch (CDirectDrawException* e) { delete e; Hide;
// delete the surface } (0x498557). True when the surface stays.
bool TryMouseSurface(CDrawer* self, ddraw::SurfaceDesc* desc) {
    try {
        SetUpMouseSurface(self, desc);
    } catch (framework::CDirectDrawException* caught) {
        const std::unique_ptr<framework::CDirectDrawException> owned(caught);
        self->mouse_surface->Hide();
        return false;
    }
    return true;
}

// 0x498169..0x4984fb: the software cursor's surface; false without one.
bool CreateMouseSurface(CDrawer* self, ddraw::SurfaceDesc* desc) {
    auto mouse = std::make_unique<gfx::CMouseSurface>();
    self->mouse_surface = mouse.get();
    mouse->SetDirectDraw(self);
    if ((mouse->IsOverlaySupported() & 0xff) == 0 || !TryMouseSurface(self, desc)) {
        self->mouse_surface = nullptr;
        return false;
    }
    self->AddSurface(mouse.release());  // 0x4985e9: the drawer's list of surfaces frees it
    return true;
}

void WaitForMouseType() { g_mouseTypeChanged->Wait(kLockTimeout, 1); }

}  // namespace

// Creates the menus' drawing surfaces (the screen, the back buffer the menus are drawn into, the software mouse
// cursor), opens the graphics and sound data and shows the wait cursor.
std::uint32_t CDrawer::CreateSurfaces(std::uint32_t keepGraphics) {
    const bool noSoftwareCursor = (Config()->Byte59() & 0xff) != 0;
    SetMemberByte7CToOne(this, keepGraphics);
    ddraw::SurfaceDesc desc;
    CreateMainSurfaces(this, &desc);
    OpenData(this, &desc);
    if (!noSoftwareCursor && CreateMouseSurface(this, &desc)) {
        // The mouse surface announced to the window.
        PostToWindow(window, kMessageSurfacesChanged, 0,
                     static_cast<std::uintptr_t>(framework::MessageParameterOf(mouse_surface)));
    } else {
        // 0x4985a7..: no software cursor.
        PostToWindow(window, kMessageSurfacesChanged, 0, 0);
    }
    WaitForMouseType();
    return SetCursor(static_cast<std::uint32_t>(kCursorWait));
}

S3RE_METHOD(0x00497ef0, CDrawer::CreateSurfaces);

}  // namespace s3re::game
