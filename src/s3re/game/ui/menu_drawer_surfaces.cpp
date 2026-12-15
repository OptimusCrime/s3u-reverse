// The menus' drawer surface set-up (Dirk\netdialogs.cpp; re/ui_classes.md,
// "Menus::priv::CDrawer"). The in-game counterpart is CDrawer::InitSurfaces
// 0x42e430 (graphics/drawer_surface_setup.cpp), whose helpers this follows.
//
// Menus::priv::CDrawer::InitSurfaces (0x00497ef0; with its tail 0x49859c,
//   a false start): vtable slot 11, (flag) thiscall, ret 4.
//   - noSoftwareCursor = GameConfig::Byte59 0x4122a0; SetMemberByte7CToOne
//     0x5b7160 (flag).
//   - +0x8c = new CPrimarySurface(1) (0x50 bytes, 0x5bf790); null:
//     ThrowOutOfMemory("lpPrimary", line 6409). SetDirectDraw 0x5bf2b0
//     (this) on its virtual base, CPrimarySurface::Create 0x5bf800,
//     CGameDrawer::SetPrimarySurface 0x5b7040. On the virtual base:
//     DDBlt 0x5bf0c0 (0, 0, 0, DDBLT_COLORFILL, fx: only dwSize 100 and
//     dwFillColor 0 are set (0x497fc5, 0x497fd1), the other bytes stay
//     unset in ours too, as in CLandscapeSurface::Create; DirectDraw reads
//     only dwFillColor for a colour fill),
//     Lock 0x5bf050 (0, &desc, 0) and the checked Unlock (once more when
//     the surface was lost): desc gives the screen size and pixel format.
//   - +0x90 = new COffscreenSurface (0x50 bytes, 0x5bfab0); null:
//     ThrowOutOfMemory("lpBack", line 6420). SetDirectDraw(this),
//     COffscreenSurface::Create 0x5bfaf0 (width, height),
//     CGameDrawer::AddSurface 0x5b7000.
//   - CGraphicsData::Open 0x5f6fd0 of +0x98 (the pixel format, the game
//     folder 0x7a7c80, the config's +0x2c, g_gfxGroupSet); CSoundData::Open
//     0x5fe760 of +0x9c (window, game folder, the config's +0x2c and +0x84).
//     language = CSoundData::GetSetNumber 0x5ff4e0; -1 or not below
//     CGraphicsData::LanguageCount: 0. GameConfig::SetDword28 (language),
//     CGraphicsData::SetLanguage (language), CSoundData::Close 0x5ff1c0.
//   - With noSoftwareCursor: PostMessageA(window, 0x803, 0, 0), the
//     g_mouseTypeChanged object's slot 0 (5000, 1), SetCursor(6) 0x4986b0.
//   - Otherwise +0x94 = new Dirk::CMouseSurface (0xc4 bytes, 0x468fe0);
//     null: ThrowOutOfMemory("lpMouse", line 6451); SetDirectDraw(this).
//     Without overlay support (IsOverlaySupported 0x469470): deleted (slot
//     0 with 1), +0x94 = 0, then as without a software cursor. With it,
//     inside try { } catch (DirectX::CDirectDrawException* e) { delete e;
//     CMouseSurface::Hide; delete the surface; +0x94 = 0; then as without a
//     software cursor }: SetPixelFormat 0x5bf3e0 (the pixel format),
//     CMouseSurface::Create 0x4690c0 (primary, 32, 32, 10, 10), Clear
//     0x469310, Lock (0, &desc, 0); frame 0 of the cursor animation 0x20014
//     drawn with GfxDword::DrawSprite 0x5fadb0 (desc, Point16(10, 10)
//     0x5fdab0, clip (0, 0, 32, 32), 255, 0x10000) inside catch (...)
//     { unlock; throw; } (ours: msvc6::CatchAllCleanUpRethrow); the checked
//     unlock; VERIFY(::GetCursorPos (&pCursor)) (line 6471: ThrowWin32Error
//     with GetLastError and a location built from "");
//     CMouseSurface::SetPosition 0x4691e0 (x, y); SetCursor(6). Then
//     AddSurface(mouse surface), PostMessageA(window, 0x803, 0, mouse
//     surface), slot 0 (5000, 1) of g_mouseTypeChanged, SetCursor(6) again.
//   EAX: the last SetCursor's.
//
// Known differences: the original's EH states that free a block whose
// constructor throws are reproduced (NewObject); the frees of the VERIFY
// location's temporaries when their construction throws are not.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/ui/dialog_test_kit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>
#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/directx_surface.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawSprite(const void* self, void*, const gfx::SurfaceDesc* desc, const std::uint32_t* pos,
                                   const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
// framework/directx_draw.cpp
std::uint32_t __fastcall DirectX_COffscreenSurface_Create(void* self, void*, std::uint32_t width, std::uint32_t height);
std::uint32_t __fastcall DirectX_CPrimarySurface_Create(void* self, void*);
std::uint32_t __fastcall DirectX_CSimpleSurface_SetDirectDraw(void* self, void*, void* owner);
std::uint32_t __fastcall DirectX_CSurface_Lock(void* self, void*, void* rect, void* desc, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CSurface_SetPixelFormat(void* self, void*, const void* format);
void* __fastcall DirectX_COffscreenSurface_Construct(void* self, void*);
void* __fastcall DirectX_CPrimarySurface_Construct(void* self, void*, std::uint32_t mostDerived);
// framework/directx_drawer.cpp
std::uint32_t __fastcall DirectX_CGameDrawer_AddSurface(void* self, void*, void* surface);
std::uint32_t __fastcall DirectX_CGameDrawer_SetPrimarySurface(void* self, void*, void* primary);
std::uint32_t __fastcall SetMemberByte7CToOne(void* self, void*, std::uint32_t);
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_AnimationPointer(void* self, void*, std::uint32_t out, std::uint32_t id);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Byte59(const GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_SetDword28(GameConfig* self, void*, std::uint32_t value);
std::uint32_t __fastcall GetMemberDword84(const void* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);
std::uint32_t __fastcall DirectX_CSurface_DDBlt(void* self, void*, const RECT* dst, void* src, const RECT* srcRect,
                                                std::uint32_t flags, void* fx);
// graphics/gfx_images.cpp
std::uint32_t __fastcall CGraphicsData_LanguageCount(void* self, void*);
std::uint32_t __fastcall CGraphicsData_SetLanguage(void* self, void*, std::uint32_t language);
// graphics/gfx_loader.cpp
void __fastcall CGraphicsData_Open(void* self, void*, const void* format, const msvc6::String* basePath,
                                   std::uint32_t detachMode, std::uint32_t groupSet);
// graphics/graphics_helpers.cpp
void* __fastcall Point16_Construct(void* self, void*, std::uint32_t x, std::uint32_t y);
// graphics/mouse_surface.cpp
std::uint32_t __fastcall CMouseSurface_Clear(void* self, void*);
std::uint32_t __fastcall CMouseSurface_Construct(void* self, void*);
std::uint32_t __fastcall CMouseSurface_Create(void* self, void*, void* target, std::uint32_t width,
                                              std::uint32_t height, std::int32_t hotX, std::int32_t hotY);
std::uint32_t __fastcall CMouseSurface_Hide(void* self, void*);
std::uint32_t __fastcall CMouseSurface_IsOverlaySupported(void* self, void*);
std::uint32_t __fastcall CMouseSurface_SetPosition(void* self, void*, std::int32_t x, std::int32_t y);
// net/net_help_types.cpp
std::uint32_t __fastcall GetMemberDword2C(std::uintptr_t self, void*);
// sound/sound_data.cpp
std::uint32_t __fastcall CSoundData_GetSetNumber(const void* self, void*);
void __fastcall CSoundData_Close(void* self, void*);
void __fastcall CSoundData_Open(void* self, void*, std::uint32_t window, const msvc6::String* basePath,
                                std::uint32_t detachMode, std::uint32_t format);
// ui/menu_drawer_cursor.cpp
std::uint32_t __fastcall MenuDrawer_SetCursor(game::menus::CDrawer* self, void*, std::int32_t cursor);

namespace {

using menus::CDrawer;
using msvc6::String;

#pragma pack(push, 1)
struct MenuSurfaceDesc {  // DDSURFACEDESC (0x6c bytes)
    std::uint32_t size;            // +0x00
    std::uint8_t unk04[4];
    std::uint32_t height;          // +0x08
    std::uint32_t width;           // +0x0c
    std::uint8_t unk10[0x24 - 0x10];
    void* bits;                    // +0x24 lpSurface
    std::uint8_t unk28[0x48 - 0x28];
    std::uint32_t pixelFormat[8];  // +0x48 DDPIXELFORMAT
    std::uint8_t unk68[4];
};
struct ColorFillFx {  // DDBLTFX (100 bytes)
    std::uint32_t size;            // +0x00 dwSize
    std::uint8_t unk04[0x50 - 0x04];
    std::uint32_t fillColor;       // +0x50 dwFillColor
    std::uint8_t unk54[100 - 0x54];
};
struct ClipRect {
    std::int32_t left, top, right, bottom;
};
struct SurfaceInterfaceView {  // DirectX::CSurface: the IDirectDrawSurface at +8
    std::uint8_t unk00[8];
    void* interface;
};
struct ImageList {  // an animation list of CGraphicsData
    std::uint8_t unk00[8];
    std::uint32_t offsets[1];  // +0x08 per frame the image's offset from the list
};
#pragma pack(pop)
static_assert(offsetof(MenuSurfaceDesc, width) == 0x0c);
static_assert(offsetof(MenuSurfaceDesc, bits) == 0x24);
static_assert(offsetof(MenuSurfaceDesc, pixelFormat) == 0x48);
static_assert(sizeof(MenuSurfaceDesc) == 0x6c);
static_assert(offsetof(ColorFillFx, fillColor) == 0x50);
static_assert(sizeof(ColorFillFx) == 100);
static_assert(offsetof(ImageList, offsets) == 8);

constexpr std::uintptr_t kConfigByte59 = 0x004122a0;      // GameConfig::Byte59: no software cursor
constexpr std::uintptr_t kConfigDword84 = 0x00412340;     // GetMemberDword84
constexpr std::uintptr_t kConfigDword2C = 0x0049d8f0;     // GetMemberDword2C (the detach flags)
constexpr std::uintptr_t kConfigSetDword28 = 0x004120b0;  // GameConfig::SetDword28 (language)
constexpr std::uintptr_t kSetByte7C = 0x005b7160;         // SetMemberByte7CToOne(arg)
constexpr std::uintptr_t kPrimaryConstruct = 0x005bf790;  // CPrimarySurface(int)
constexpr std::uintptr_t kPrimaryCreate = 0x005bf800;
constexpr std::uintptr_t kSetPrimarySurface = 0x005b7040; // CGameDrawer::SetPrimarySurface
constexpr std::uintptr_t kOffscreenConstruct = 0x005bfab0;
constexpr std::uintptr_t kOffscreenCreate = 0x005bfaf0;   // (width, height)
constexpr std::uintptr_t kAddSurface = 0x005b7000;        // CGameDrawer::AddSurface
constexpr std::uintptr_t kSetDirectDraw = 0x005bf2b0;
constexpr std::uintptr_t kSurfaceBlt = 0x005bf0c0;        // CSurface::DDBlt(dstRect, src, srcRect, flags, fx)
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;       // (rect, desc, flags)
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;
constexpr std::uintptr_t kSetPixelFormat = 0x005bf3e0;
constexpr std::uintptr_t kGfxOpen = 0x005f6fd0;
constexpr std::uintptr_t kGfxLanguageCount = 0x005faa50;
constexpr std::uintptr_t kGfxSetLanguage = 0x005faa60;
constexpr std::uintptr_t kAnimationPointer = 0x005faaf0;  // CGraphicsData::AnimationPointer(out, id)
constexpr std::uintptr_t kDrawSprite = 0x005fadb0;        // GfxDword::DrawSprite(desc, pos, clip, brightness, fraction)
constexpr std::uintptr_t kPoint16 = 0x005fdab0;           // Point16(x, y)
constexpr std::uintptr_t kSoundOpen = 0x005fe760;
constexpr std::uintptr_t kSoundSetNumber = 0x005ff4e0;    // CSoundData::GetSetNumber
constexpr std::uintptr_t kSoundClose = 0x005ff1c0;
constexpr std::uintptr_t kMouseConstruct = 0x00468fe0;
constexpr std::uintptr_t kMouseCreate = 0x004690c0;       // (surface, width, height, x, y)
constexpr std::uintptr_t kMouseHide = 0x00469190;
constexpr std::uintptr_t kMouseClear = 0x00469310;
constexpr std::uintptr_t kMouseOverlay = 0x00469470;      // IsOverlaySupported
constexpr std::uintptr_t kMouseSetPosition = 0x004691e0;  // (x, y)
constexpr std::uintptr_t kSetCursor = 0x004986b0;         // Menus::priv::CDrawer::SetCursor
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;

constexpr std::uint32_t kPrimaryBytes = 0x50;
constexpr std::uint32_t kOffscreenBytes = 0x50;
constexpr std::uint32_t kMouseBytes = 0xc4;
constexpr std::uint32_t kLinePrimary = 6409;     // netdialogs.cpp
constexpr std::uint32_t kLineBack = 6420;
constexpr std::uint32_t kLineMouse = 6451;
constexpr std::uint32_t kLineGetCursorPos = 6471;
constexpr std::uint32_t kColorFill = 0x400;      // DDBLT_COLORFILL
constexpr std::uint32_t kColorFillFxSize = 100;
constexpr std::uint32_t kUnlockSlot = 0x80 / 4;  // IDirectDrawSurface::Unlock
constexpr std::uint32_t kSurfaceLost = 0x887601c2;
constexpr std::uint32_t kNoLanguage = 0xffffffffu;
constexpr std::uint32_t kMessageSurfacesChanged = 0x803;
constexpr std::uint32_t kLockTimeout = 5000;     // ms
constexpr std::uint32_t kDeleteSlot = 0;         // the deleting destructor (with 1)
constexpr std::uint32_t kWaitSlot = 0;           // (timeout, flag)
constexpr std::int32_t kCursorWait = 6;
constexpr std::uint32_t kMouseSurfaceSize = 32;
constexpr std::uint32_t kMouseHotspot = 10;
constexpr std::uint32_t kCursorAnimation = 0x20014;  // GFX group 2, animation list 0x14: the cursor images
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;      // DrawSprite's visible fraction (16.16)
constexpr std::uint8_t kAllocator = 0;               // uninitialized stack bytes in the original

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using This3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using This4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                           std::uint32_t d);
using This5Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                           std::uint32_t d, std::uint32_t e);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* name, const char* file, std::uint32_t line);
using UnlockFn = std::uint32_t(__stdcall*)(void* self, void* bits);
using DrawSpriteFn = void(__fastcall*)(const std::uint32_t* image, void* edx, const MenuSurfaceDesc* desc,
                                       const std::uint32_t* pos, const ClipRect* clip, std::uint32_t brightness,
                                       std::uint32_t fraction);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Pointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

template <typename F>
std::uint32_t Call(F f, void* self) {
    return reinterpret_cast<ThisFn>(f)(self, nullptr);
}
template <typename F>
std::uint32_t Call(F f, void* self, std::uint32_t a) {
    return reinterpret_cast<This1Fn>(f)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call(F f, void* self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<This2Fn>(f)(self, nullptr, a, b);
}
template <typename F>
std::uint32_t Call(F f, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<This3Fn>(f)(self, nullptr, a, b, c);
}
template <typename F>
std::uint32_t Call(F f, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return reinterpret_cast<This4Fn>(f)(self, nullptr, a, b, c, d);
}
template <typename F>
std::uint32_t Call(F f, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                   std::uint32_t e) {
    return reinterpret_cast<This5Fn>(f)(self, nullptr, a, b, c, d, e);
}
std::uint32_t Slot(void* object, std::uint32_t slot, std::uint32_t a) {
    return reinterpret_cast<This1Fn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr, a);
}
std::uint32_t Slot(void* object, std::uint32_t slot, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<This2Fn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr, a, b);
}

void* Config() { return &g_config.get(); }
void OutOfMemory(const GameText& name, std::uint32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(name.c_str(), texts::kNetdialogsFile.c_str(), line);
}

// operator new + a constructor; the block is freed when the constructor
// throws (the original's EH states 0..2), null when operator new fails.
template <typename Construct>
void* NewObject(std::uint32_t size, Construct construct) {
    void* const block = msvc6::GameOperatorNew(size);
    if (block == nullptr) {
        return nullptr;
    }
    void* object = nullptr;
    __try {
        object = Pointer(construct(block));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return object;
}

// The object at the surface's virtual base (vbtable entry 1, vbptr at +0).
void* VirtualBase(void* surface) {
    const auto* const vbtable = *static_cast<const std::int32_t* const*>(surface);
    return static_cast<std::uint8_t*>(surface) + vbtable[1];
}

// IDirectDrawSurface::Unlock(bits), checked; once more when lost.
void UnlockChecked(void* surface, void* bits) {
    const auto unlock = [&] {
        void* const iface = static_cast<SurfaceInterfaceView*>(surface)->interface;
        return (*static_cast<UnlockFn* const*>(iface))[kUnlockSlot](iface, bits);
    };
    const auto check = [&](std::uint32_t hr) {
        return S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(
            surface, nullptr, hr, reinterpret_cast<const char*>(Word(texts::kDDUnlock.c_str())));
    };
    if (check(unlock()) == kSurfaceLost) {
        check(unlock());
    }
}

// 0x497f36..0x4980c7: the primary surface (cleared, its description read)
// and the back surface of the same size.
void CreateMainSurfaces(CDrawer* self, MenuSurfaceDesc* desc) {
    void* const primary = NewObject(kPrimaryBytes, [](void* block) {
        return Call(S3RE_CALL(kPrimaryConstruct, DirectX_CPrimarySurface_Construct), block, 1);
    });
    self->primary = Word(primary);
    if (primary == nullptr) {
        OutOfMemory(texts::kLpPrimary, kLinePrimary);
    }
    Call(S3RE_CALL(kSetDirectDraw, DirectX_CSimpleSurface_SetDirectDraw), VirtualBase(primary), Word(self));
    Call(S3RE_CALL(kPrimaryCreate, DirectX_CPrimarySurface_Create), primary);
    Call(S3RE_CALL(kSetPrimarySurface, DirectX_CGameDrawer_SetPrimarySurface), self, Word(primary));
    ColorFillFx fx;  // only these two fields are set, as in the original (0x497fc5, 0x497fd1)
    fx.size = kColorFillFxSize;
    fx.fillColor = 0;
    Call(S3RE_CALL(kSurfaceBlt, DirectX_CSurface_DDBlt), VirtualBase(primary), 0, 0, 0, kColorFill, Word(&fx));
    void* const primaryBase = VirtualBase(primary);
    Call(S3RE_CALL(kSurfaceLock, DirectX_CSurface_Lock), primaryBase, 0, Word(desc), 0);
    UnlockChecked(VirtualBase(primary), desc->bits);

    void* const back = NewObject(kOffscreenBytes, [](void* block) {
        return Call(S3RE_CALL(kOffscreenConstruct, DirectX_COffscreenSurface_Construct), block);
    });
    self->back = Word(back);
    if (back == nullptr) {
        OutOfMemory(texts::kLpBack, kLineBack);
    }
    Call(S3RE_CALL(kSetDirectDraw, DirectX_CSimpleSurface_SetDirectDraw), back, Word(self));
    Call(S3RE_CALL(kOffscreenCreate, DirectX_COffscreenSurface_Create), back, desc->width, desc->height);
    Call(S3RE_CALL(kAddSurface, DirectX_CGameDrawer_AddSurface), self, Word(back));
}

// 0x4980c7..0x49815e: the graphics and sound data, the language.
void OpenData(CDrawer* self, const MenuSurfaceDesc* desc) {
    Call(S3RE_CALL(kGfxOpen, CGraphicsData_Open), Pointer(self->graphics), Word(desc->pixelFormat),
         Word(&g_gameFolder.get()), Call(S3RE_CALL(kConfigDword2C, GetMemberDword2C), Config()), g_gfxGroupSet.get());
    const std::uint32_t format = Call(S3RE_CALL(kConfigDword84, GetMemberDword84), Config());
    Call(S3RE_CALL(kSoundOpen, CSoundData_Open), Pointer(self->unk9c), self->window, Word(&g_gameFolder.get()),
         Call(S3RE_CALL(kConfigDword2C, GetMemberDword2C), Config()), format);
    std::uint32_t language = Call(S3RE_CALL(kSoundSetNumber, CSoundData_GetSetNumber), Pointer(self->unk9c));
    if (language == kNoLanguage ||
        static_cast<std::int32_t>(language) >=
            static_cast<std::int32_t>(
                Call(S3RE_CALL(kGfxLanguageCount, CGraphicsData_LanguageCount), Pointer(self->graphics)))) {
        language = 0;
    }
    Call(S3RE_CALL(kConfigSetDword28, GameConfig_SetDword28), Config(), language);
    Call(S3RE_CALL(kGfxSetLanguage, CGraphicsData_SetLanguage), Pointer(self->graphics), language);
    Call(S3RE_CALL(kSoundClose, CSoundData_Close), Pointer(self->unk9c));
}

// 0x498223..0x49828b, the inner try: frame 0 of the cursor images at (10, 10).
void DrawCursorImage(CDrawer* self, const MenuSurfaceDesc* desc) {
    const ClipRect clip{0, 0, static_cast<std::int32_t>(kMouseSurfaceSize),
                        static_cast<std::int32_t>(kMouseSurfaceSize)};
    msvc6::CatchAllCleanUpRethrow(  // catch (...) { unlock; throw; } (0x498502)
        [&] {
            std::uint32_t slot = 0;
            const auto* const list = reinterpret_cast<const ImageList*>(static_cast<std::uintptr_t>(
                *reinterpret_cast<std::uint32_t*>(S3RE_CALL(kAnimationPointer, CGraphicsData_AnimationPointer)(
                    Pointer(self->graphics), nullptr, reinterpret_cast<std::uint32_t>(&slot), kCursorAnimation))));
            const std::uint32_t image = Word(list) + list->offsets[0];  // a GfxDword
            std::uint32_t point = 0;                                     // Point16
            const auto* const position = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
                Call(S3RE_CALL(kPoint16, Point16_Construct), &point, kMouseHotspot, kMouseHotspot)));
            S3RE_CALL_AS(kDrawSprite, GfxDword_DrawSprite, DrawSpriteFn)(&image, nullptr, desc, position, &clip, kFullBrightness,
                                                        kWholeSprite);
        },
        [&] { UnlockChecked(Pointer(self->mouse_surface), desc->bits); });
}

// 0x4982ed..0x4983ed: VERIFY(::GetCursorPos (&pCursor)) failed.
[[noreturn]] void ThrowGetCursorPosFailed() {
    String location;
    framework::MakeEmpty(&location, kAllocator);
    framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), kAllocator);
    const std::uint32_t error = g_importGetLastError.get()();
    framework::DestroyedOnUnwind(&location, [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyGetCursorPosCursor.c_str(),
                                                           texts::kNetdialogsFile.c_str(), kLineGetCursorPos, error,
                                                           &location);
    });
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    __assume(0);
}

// 0x4981cf..0x4984f6, the outer try: the mouse surface set up and placed.
void SetUpMouseSurface(CDrawer* self, MenuSurfaceDesc* desc) {
    void* const mouse = Pointer(self->mouse_surface);
    Call(S3RE_CALL(kSetPixelFormat, DirectX_CSurface_SetPixelFormat), mouse, Word(desc->pixelFormat));
    Call(S3RE_CALL(kMouseCreate, CMouseSurface_Create), mouse, self->primary, kMouseSurfaceSize, kMouseSurfaceSize,
         kMouseHotspot, kMouseHotspot);
    Call(S3RE_CALL(kMouseClear, CMouseSurface_Clear), mouse);
    Call(S3RE_CALL(kSurfaceLock, DirectX_CSurface_Lock), mouse, 0, Word(desc), 0);
    DrawCursorImage(self, desc);
    UnlockChecked(mouse, desc->bits);
    POINT cursor;
    if (g_importGetCursorPos.get()(&cursor) == 0) {
        ThrowGetCursorPosFailed();
    }
    Call(S3RE_CALL(kMouseSetPosition, CMouseSurface_SetPosition), mouse, static_cast<std::uint32_t>(cursor.x),
         static_cast<std::uint32_t>(cursor.y));
    Call(S3RE_CALL(kSetCursor, MenuDrawer_SetCursor), self, static_cast<std::uint32_t>(kCursorWait));
}

void DeleteMouseSurface(CDrawer* self) {
    if (self->mouse_surface != 0) {
        Slot(Pointer(self->mouse_surface), kDeleteSlot, 1);
    }
    self->mouse_surface = 0;
}

constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";

int DirectDrawExceptionFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(
        record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// try { SetUpMouseSurface } catch (CDirectDrawException* e) { delete e; Hide;
// delete the surface } (0x498557). True when the surface stays.
bool TryMouseSurface(CDrawer* self, MenuSurfaceDesc* desc) {
    void* caught = nullptr;
    __try {
        SetUpMouseSurface(self, desc);
    } __except (DirectDrawExceptionFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
        Call(S3RE_CALL(kMouseHide, CMouseSurface_Hide), Pointer(self->mouse_surface));
        DeleteMouseSurface(self);
        return false;
    }
    return true;
}

// 0x498169..0x4984fb: the software cursor's surface; false without one.
bool CreateMouseSurface(CDrawer* self, MenuSurfaceDesc* desc) {
    void* const mouse = NewObject(
        kMouseBytes, [](void* block) { return Call(S3RE_CALL(kMouseConstruct, CMouseSurface_Construct), block); });
    self->mouse_surface = Word(mouse);
    if (mouse == nullptr) {
        OutOfMemory(texts::kLpMouse, kLineMouse);
    }
    Call(S3RE_CALL(kSetDirectDraw, DirectX_CSimpleSurface_SetDirectDraw), mouse, Word(self));
    if ((Call(S3RE_CALL(kMouseOverlay, CMouseSurface_IsOverlaySupported), mouse) & 0xff) == 0) {
        DeleteMouseSurface(self);
        return false;
    }
    return TryMouseSurface(self, desc);
}

void WaitForMouseType() {
    Slot(g_mouseTypeChanged.get(), kWaitSlot, kLockTimeout, 1);
}

}  // namespace

// Purpose: creates the menus' drawing surfaces (the screen, the back buffer
// the menus are drawn into, the software mouse cursor), opens the graphics
// and sound data and shows the wait cursor.
std::uint32_t __fastcall MenuDrawer_InitSurfaces(CDrawer* self, void* /*edx*/, std::uint32_t flag) {
    const bool noSoftwareCursor = (Call(S3RE_CALL(kConfigByte59, GameConfig_Byte59), Config()) & 0xff) != 0;
    Call(S3RE_CALL(kSetByte7C, SetMemberByte7CToOne), self, flag);
    MenuSurfaceDesc desc;
    CreateMainSurfaces(self, &desc);
    OpenData(self, &desc);
    if (!noSoftwareCursor && CreateMouseSurface(self, &desc)) {
        // 0x4985e9..: the mouse surface announced to the window.
        Call(S3RE_CALL(kAddSurface, DirectX_CGameDrawer_AddSurface), self, self->mouse_surface);
        g_importPostMessageA.get()(Pointer(self->window), kMessageSurfacesChanged, 0, self->mouse_surface);
    } else {
        // 0x4985a7..: no software cursor.
        g_importPostMessageA.get()(Pointer(self->window), kMessageSurfacesChanged, 0, 0);
    }
    WaitForMouseType();
    return Call(S3RE_CALL(kSetCursor, MenuDrawer_SetCursor), self, static_cast<std::uint32_t>(kCursorWait));
}

using MenuDrawerInitSurfacesFn = decltype(&MenuDrawer_InitSurfaces);
S3RE_HOOK(0x00497ef0, MenuDrawer_InitSurfaces, MenuDrawerInitSurfacesFn, Original_MenuDrawer_InitSurfaces,
          MenuDrawer_InitSurfaces);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the drawer in the
// scene; every S3.EXE callee a recording stub (the constructors give their
// block a vbptr / vtable and an IDirectDrawSurface, a scene FakeCom whose
// Unlock is recorded; Lock fills the description; CheckResult reports a lost
// surface one time in three; IsOverlaySupported and Byte59 at random;
// ThrowWin32Error logs and throws a game exception; DDBlt's DDBLTFX logged
// by its two set fields, DrawSprite's position by its 4 bytes); PostMessageA,
// GetCursorPos (fails one time in eight) and GetLastError recording stubs in
// the import table; g_mouseTypeChanged a scene object. Some cases make an
// allocation fail (the ThrowOutOfMemory paths, real) or the n-th stub throw.
// CMouseSurface::Create throws a CDirectDrawException* one time in four
// (the real DirectX::ThrowIfDDFailed 0x405d10; the catch around the mouse
// surface deletes it and goes on without a software cursor).
// Compared: the scene, the heap, the calls, the throw, EAX.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestVbTable = 0x300;     // the surfaces' vbtable: virtual base at +0x10
constexpr std::size_t kTestSurfaceCom = 0x340;  // the FakeCom IDirectDrawSurface
constexpr std::size_t kTestMouseVtable = 0x380; // slot 0: the deleting destructor (1 argument)
constexpr std::size_t kTestEvent = 0x3c0;       // g_mouseTypeChanged (the scene's thiscall vtable)
constexpr std::size_t kTestList = 0x2000;       // the cursor images
constexpr std::int32_t kTestVirtualBase = 0x10;
constexpr std::uint32_t kTestMouseDelete = 0x0de1e7e0u;
constexpr std::uint32_t kTestPostMessage = 0x0c0de803u;
constexpr std::uintptr_t kThrowIfDDFailed = 0x00405d10;  // DirectX::ThrowIfDDFailed(hr, where), stdcall (real)

std::uint32_t Hash(const void* p) { return scene::Norm(scene::Address(p)); }

std::uint32_t __stdcall GetCursorPosStub(POINT* point) {
    scene::Log({0x6552c4u, Hash(point)});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 8)) {
        return 0;
    }
    point->x = static_cast<LONG>(rng.Below(1600));
    point->y = static_cast<LONG>(rng.Below(1200));
    return 1;
}

// The CRT's _getptd 0x62293a (statically linked in S3.EXE) calls
// GetLastError through the same import slot: it runs while a C++ exception
// is dispatched through the original's frames (its __CxxFrameHandler), not
// ours, so those calls are not InitSurfaces' and are left out of the log.
constexpr std::uintptr_t kGetptdGetLastErrorReturn = 0x00622942;  // after `call [GetLastError]` at 0x62293c

std::uint32_t __stdcall GetLastErrorStub() {
    if (reinterpret_cast<std::uintptr_t>(_ReturnAddress()) == kGetptdGetLastErrorReturn) {
        return 5;
    }
    scene::Log({0x6550e8u});
    return 5;
}

void __fastcall ThrowWin32ErrorStub(const char* expression, const char* file, std::uint32_t line,
                                    std::uint32_t error, const String* location) {
    scene::Log({static_cast<std::uint32_t>(kThrowWin32Error), Hash(expression), Hash(file), line, error,
                dt::StringContents(scene::Address(location))});
    reinterpret_cast<ThrowOutOfMemoryFn>(dt::kThrowOutOfMemory)("x", "y", 1);
}

void PatchImportSlot(std::uintptr_t slot, const void* stub) {
    const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stub));
    test::PatchBytes(slot, &value, 4);
}

void Compare(test::Context& ctx, MenuDrawerInitSurfacesFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kConfigByte59, 0>()
        .This<kConfigDword84, 0>()
        .This<kConfigDword2C, 0>()
        .This<kConfigSetDword28, 1>()
        .This<kSetByte7C, 1>()
        .This<kPrimaryConstruct, 1>()
        .This<kPrimaryCreate, 0>()
        .This<kSetPrimarySurface, 1>()
        .This<kOffscreenConstruct, 0>()
        .This<kOffscreenCreate, 2>()
        .This<kAddSurface, 1>()
        .This<kSetDirectDraw, 1>()
        .This<kSurfaceBlt, 5>()
        .This<kSurfaceLock, 3>()
        .This<kCheckResult, 2>()
        .This<kSetPixelFormat, 1>()
        .This<kGfxOpen, 4>()
        .This<kGfxLanguageCount, 0>()
        .This<kGfxSetLanguage, 1>()
        .This<kAnimationPointer, 2>()
        .This<kDrawSprite, 5>()
        .This<kPoint16, 2>()
        .This<kSoundOpen, 4>()
        .This<kSoundSetNumber, 0>()
        .This<kSoundClose, 0>()
        .This<kMouseConstruct, 0>()
        .This<kMouseCreate, 5>()
        .This<kMouseHide, 0>()
        .This<kMouseClear, 0>()
        .This<kMouseOverlay, 0>()
        .This<kMouseSetPosition, 2>()
        .This<kSetCursor, 1>()
        .Custom(static_cast<std::uint32_t>(kThrowWin32Error), reinterpret_cast<const void*>(&ThrowWin32ErrorStub));
    PatchImportSlot(g_importPostMessageA.address(),
                    reinterpret_cast<const void*>(&dt::StdStub<kTestPostMessage, 0, 1, 2, 3>));
    PatchImportSlot(g_importGetCursorPos.address(), reinterpret_cast<const void*>(&GetCursorPosStub));
    PatchImportSlot(g_importGetLastError.address(), reinterpret_cast<const void*>(&GetLastErrorStub));
    void* const savedEvent = g_mouseTypeChanged.get();
    scene::ComSlot(0x80, 1);
    scene::ThisSlot(0, 2);
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kSurfaceLock), 2u},
                            {static_cast<std::uint32_t>(kAnimationPointer), 1u},
                            {static_cast<std::uint32_t>(kDrawSprite), 3u},
                            {static_cast<std::uint32_t>(kSurfaceBlt), 0x10u}};
    // The kit dumps 16 bytes behind a stack argument. DDBlt's DDBLTFX has
    // only dwSize and dwFillColor set by the original (its other bytes are
    // frame leftovers, never read by DirectDraw for DDBLT_COLORFILL), and
    // DrawSprite's position is a 4-byte Point16 followed by unrelated frame
    // bytes: both are logged by exactly their set bytes in the effect below.
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int,
                          std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        auto* const object = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(self));
        auto put = [](std::uint8_t* at, std::uint32_t value) { std::memcpy(at, &value, 4); };
        switch (id) {
        case kPrimaryConstruct:
        case kOffscreenConstruct:
            put(object, scene::SceneAt(kTestVbTable));
            put(object + 8, scene::SceneAt(kTestSurfaceCom));
            put(object + kTestVirtualBase + 8, scene::SceneAt(kTestSurfaceCom));
            *eax = self;
            break;
        case kMouseCreate:
            if (rng.Chance(1, 4)) {
                S3RE_CALL(kThrowIfDDFailed, DirectX_ThrowIfDDFailed)(static_cast<std::int32_t>(0x88760005u), "test");  // DDERR_ALREADYINITIALIZED
            }
            break;
        case kMouseConstruct:
            put(object, scene::SceneAt(kTestMouseVtable));
            put(object + 8, scene::SceneAt(kTestSurfaceCom));
            *eax = self;
            break;
        case kSurfaceLock: {
            auto* const desc = reinterpret_cast<MenuSurfaceDesc*>(static_cast<std::uintptr_t>(args[1]));
            desc->width = 640 + rng.Below(4) * 160;
            desc->height = 480 + rng.Below(4) * 120;
            desc->bits = Pointer(scene::SceneAt(0x3000));
            for (std::uint32_t& word : desc->pixelFormat) {
                word = rng.Next32();
            }
            *eax = 0;
            break;
        }
        case kCheckResult:
            *eax = rng.Chance(1, 3) ? kSurfaceLost : rng.Next32();
            break;
        case kConfigByte59:
        case kMouseOverlay:
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 3) ? 0u : 1u);
            break;
        case kSoundSetNumber:
            *eax = rng.Chance(1, 4) ? kNoLanguage : rng.Below(12);
            break;
        case kGfxLanguageCount:
            *eax = rng.Below(10);
            break;
        case kAnimationPointer:
            put(reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(args[0])), scene::SceneAt(kTestList));
            *eax = args[0];
            break;
        case kSurfaceBlt: {
            const auto* const fx = reinterpret_cast<const ColorFillFx*>(static_cast<std::uintptr_t>(args[4]));
            scene::Log({fx->size, fx->fillColor});
            break;
        }
        case kDrawSprite:
            scene::Log({*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[1]))});
            break;
        case kPoint16:
            put(object, args[0] | (args[1] << 16));
            *eax = self;
            break;
        default:
            break;
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        scene::Put32(kTestVbTable, 0);
        scene::Put32(kTestVbTable + 4, static_cast<std::uint32_t>(kTestVirtualBase));
        scene::Put32(kTestSurfaceCom, scene::Address(scene::ComVtable()));
        scene::Put32(kTestMouseVtable, scene::Address(reinterpret_cast<const void*>(&dt::ThisStub<kTestMouseDelete, 0>)));
        scene::Put32(kTestEvent, scene::ThisVtableAddress());
        scene::Put32(kTestList + 8, 0x40);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        g_mouseTypeChanged.get() = scene::ScenePtr(kTestEvent);
        const std::uint32_t self = scene::SceneAt(kTestThis);
        const std::uint32_t flag = fill.Below(3);
        scene::RunOptions options;
        options.seed = fill.Next64();
        if (fill.Chance(1, 8)) {
            options.failAllocation = static_cast<int>(fill.Below(3));
        }
        const int throwAt = fill.Chance(1, 8) ? static_cast<int>(fill.Below(40)) : -1;
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return Original_MenuDrawer_InitSurfaces(reinterpret_cast<CDrawer*>(self), nullptr, flag);
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return ours(reinterpret_cast<CDrawer*>(self), nullptr, flag);
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MenuDrawer_InitSurfaces", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    g_mouseTypeChanged.get() = savedEvent;
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importGetCursorPos.address());
    test::UnpatchBytes(g_importPostMessageA.address());
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: the language is not checked against the graphics' language count.
std::uint32_t __fastcall WrongInitSurfaces(CDrawer* self, void* edx, std::uint32_t flag) {
    const bool noSoftwareCursor = (Call(kConfigByte59, Config()) & 0xff) != 0;
    Call(kSetByte7C, self, flag);
    MenuSurfaceDesc desc;
    CreateMainSurfaces(self, &desc);
    Call(kGfxOpen, Pointer(self->graphics), Word(desc.pixelFormat), Word(&g_gameFolder.get()),
         Call(kConfigDword2C, Config()), g_gfxGroupSet.get());
    const std::uint32_t format = Call(kConfigDword84, Config());
    Call(kSoundOpen, Pointer(self->unk9c), self->window, Word(&g_gameFolder.get()), Call(kConfigDword2C, Config()),
         format);
    std::uint32_t language = Call(kSoundSetNumber, Pointer(self->unk9c));
    if (language == kNoLanguage) {
        language = 0;
    }
    Call(kConfigSetDword28, Config(), language);
    Call(kGfxSetLanguage, Pointer(self->graphics), language);
    Call(kSoundClose, Pointer(self->unk9c));
    if (!noSoftwareCursor && CreateMouseSurface(self, &desc)) {
        Call(kAddSurface, self, self->mouse_surface);
        g_importPostMessageA.get()(Pointer(self->window), kMessageSurfacesChanged, 0, self->mouse_surface);
    } else {
        g_importPostMessageA.get()(Pointer(self->window), kMessageSurfacesChanged, 0, 0);
    }
    WaitForMouseType();
    (void)edx;
    return Call(kSetCursor, self, static_cast<std::uint32_t>(kCursorWait));
}

}  // namespace

S3RE_TEST(MenuDrawerInitSurfaces_MatchOriginal) {
    Compare(ctx, &MenuDrawer_InitSurfaces, 1500);
}

S3RE_TEST(MenuDrawerInitSurfaces_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongInitSurfaces, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
