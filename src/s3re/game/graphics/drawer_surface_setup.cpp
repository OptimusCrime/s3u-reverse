// CDrawer::InitSurfaces (0x0042e430, Dirk\DrawInitSurfaces.cpp; vtable slot
// 12, called by CreateSurfaces 0x42ca90): (keepGraphics) thiscall, ret 4.
// Creates the drawer's DirectDraw surfaces and the drawing helpers on them,
// in this order (texts are DebugLog formats; "OOM" = Win32::ThrowOutOfMemory
// 0x610960 (name, DrawInitSurfaces.cpp, line) when operator new fails):
//  1. "DRAW: Flags" with the config bytes 5B, 5A, 5C, 5D (each read for the
//     log, twice: before and after SetMemberByte7CToOne(keepGraphics) on the
//     drawer, 0x5b7160).
//  2. Inside try { } (the outer catch (...) below):
//     - config Byte5B: a CPrimarySurface(1) (0x50 bytes, OOM "lpPrimary"
//       line 96) and a COffscreenSurface (OOM "lpBack" 102): SetDirectDraw
//       on both (the primary through its virtual base, the back through
//       dynamic_cast<COffscreenSurface*> of the CSimpleSurface, which also
//       gets SetCaps(0x800) and Create(display width, height)); the
//       primary's Create. "May set caps" = 1, not flipping.
//     - else Byte5A: the same (lines 114 / 120) without SetCaps; "may set
//       caps" = 0.
//     - else: a CPrimaryFlipSurface(1, 1) (0x60 bytes, OOM
//       "lpFlipPrimary" 130) is +0x5f6c0 and +0x5f6c4, its back buffer
//       (CFlipSurface::GetBackBuffer of its +4) +0x5f6c8; flipping.
//     The primary is locked and unlocked once (IDirectDrawSurface::Unlock
//     with the CheckResult "CSurface::DDUnlock" retry as everywhere) to read
//     its description; without "may set caps" its ddsCaps bit 0 decides it.
//  3. Graphics files: without keepGraphics they are (re)opened; with it
//     only when the primary's pixel format (32 bytes) differs from
//     CGraphicsData::GetPixelFormat's ("DRAW: Reopening graphics files"),
//     after the graphics lock's Wait(5000, 1), g_gfxData = 0 and Close.
//     Opening: "DRAW: DetachFlags" (config +0x2c, read by the folded getter
//     0x49d8f0), Open(primary's pixel format, g_gameFolder, that flag,
//     g_gfxGroupSet), "Open.1", g_gfxData = the graphics, "Open.2", the
//     language (config Dword28, "Open.3"; not below LanguageCount: 0 and
//     SetDword28(0)), "Open.4", SetLanguage, "Open.5".
//  4. The loading-screen image: 0x300000; 0x2001c without the Amazons;
//     0x3d0000 with GFX group 61; then by g_campaignMission 1..24 0x2001c,
//     25..48 0x3c0000, 49..72 0x300000. "Open.6".
//  5. Without keepGraphics ("Open.7"): the image is drawn into the back
//     surface (Lock, GfxDword::DrawGuiImage at ((w - 1024) / 2,
//     (h - 768) / 2) clipped to the display, 255, Unlock); not flipping:
//     the draw thread's priority 2 around SurfaceCopy_SelectFastest(back,
//     primary's virtual base or 0) into +0x5f6f8 (then priority 0);
//     flipping: drawn, DoFlip, drawn again, DoFlip. Then
//     ShowPeerConnectionMessages(back, graphics). "Open.23".
//  6. Reopened: DetachFromMedium(detach flag == 2) unless the flag is 1 (the
//     argument's upper bytes are those of the config's address 0x7a7af0).
//     Without keepGraphics: CSoundData::Open(window, g_gameFolder, detach
//     flag, config +0x84), DetachFromMedium likewise (upper bytes: the
//     flag's) and g_soundData = the sound data.
//  7. SetShadowMethod(config Byte5D ? 0 : 1); software cursor = !Byte59:
//     a CMouseSurface (0xc4 bytes, OOM "lpMouseSurface" 283) with
//     SetDirectDraw; if IsOverlaySupported: inside try { SetPixelFormat
//     (primary's), Create(primary, 32, 32, 0, 0), SetMouseCursor(6),
//     software cursor = 1 } catch (DirectX::CDirectDrawException* e) {
//     delete e (slot 0 with 1), Hide the mouse surface, delete it, forget
//     it, software cursor = 0 }; else it is deleted and forgotten.
//  8. PostMessageA(window, 0x803, 0, mouse surface or 0); the mouse-type
//     event's Wait(5000, 1); SetMouseCursor(6); the landscape view rect
//     +0x5f6e8 = (g_sidebarWidth, g_layout7dfd58, + g_screenWidth,
//     + g_screenHeight).
//  9. A CLandscapeSurface(graphics) (0xa8 bytes, OOM "lpLandscape" 380):
//     SetCaps(0x800) if "may set caps", SetDirectDraw, Create(screen width
//     + 32, screen height + 102, back, view rect), Lock / Unlock; when its
//     pitch is not twice its width: Release (slot 1) and Create(pitch / 2,
//     height, ...), Lock / Unlock; still not: Release, SetCaps(0x800), the
//     first Create again, Lock / Unlock.
// 10. Without keepGraphics: +0x5f6fc = SurfaceCopy_SelectFastest(landscape,
//     back) at priority 2. SetBlitFunction(+0x5f6fc).
// 11. A CTextSurface (0x94 bytes, OOM "lpTextSurface" 428), Create(display
//     width, height); SetMouseCursor(0).
// 12. Reopened: VERIFY(ReleaseSemaphore(graphics lock, 1, NULL))
//     (synchronize.ipp line 299; the location string built inline through
//     two shared copies, allocator bytes: the byte 3 of the text surface's
//     allocation, and of the empty text's length for the middle copy).
// 13. After the try: flipping: SetPrimarySurface(flip surface); else
//     SetPrimarySurface(primary) and AddSurface(dynamic_cast back); then
//     AddSurface(landscape) and, with a software cursor, AddSurface(mouse
//     surface); InitPanelFonts; "PROTECTION" with the seven protection
//     values 0x730eec..0x730f04. EAX: the value of 0x730ef0 (the last
//     DebugLog argument loaded; DebugLog is a bare ret).
// catch (...) of 2..12: "DRAW: Error during creation", PostMessageA(window,
//   0x803, 0, 0), deletes (slot 0 with 1) and forgets the mouse, text and
//   landscape surfaces, CGraphicsData::Close, deletes the flip surface (or
//   the primary, through its virtual base, and the back surface), forgets
//   the three surface pointers, rethrows. Ours runs both catches with SEH:
//   the outer one through msvc6::CatchAllCleanUpRethrow (the inner frames
//   unwind first, then the cleanup, then the same exception is raised
//   again, as the original's order); the inner typed catch is an __except
//   whose filter matches the thrown type as the C++ runtime does
//   (msvc6::MatchPointerCatch, as CDrawer::DoFlip's).

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using msvc6::String;

#pragma pack(push, 1)
struct SetupDesc {  // DDSURFACEDESC (0x6c bytes)
    std::uint32_t size;          // +0x00
    std::uint8_t unk04[4];
    std::uint32_t height;        // +0x08
    std::uint32_t width;         // +0x0c
    std::uint32_t pitch;         // +0x10
    std::uint8_t unk14[0x24 - 0x14];
    void* bits;                  // +0x24 lpSurface
    std::uint8_t unk28[0x48 - 0x28];
    std::uint32_t pixelFormat[8];  // +0x48 DDPIXELFORMAT
    std::uint32_t caps;          // +0x68 ddsCaps.dwCaps
};
struct SetupRect {
    std::int32_t left, top, right, bottom;
};
struct SurfaceInterfaceView {  // DirectX::CSurface: the IDirectDrawSurface at +8
    std::uint8_t unk00[8];
    void* interface;
};
#pragma pack(pop)
static_assert(offsetof(SetupDesc, bits) == 0x24);
static_assert(offsetof(SetupDesc, pixelFormat) == 0x48);
static_assert(offsetof(SetupDesc, caps) == 0x68);
static_assert(sizeof(SetupDesc) == 0x6c);

// GameConfig members (ECX = &g_config).
constexpr std::uintptr_t kConfigDword28 = 0x004120a0;
constexpr std::uintptr_t kConfigSetDword28 = 0x004120b0;
constexpr std::uintptr_t kConfigByte59 = 0x004122a0;
constexpr std::uintptr_t kConfigByte5A = 0x004122b0;
constexpr std::uintptr_t kConfigByte5B = 0x004122c0;
constexpr std::uintptr_t kConfigByte5D = 0x004122d0;
constexpr std::uintptr_t kConfigByte5C = 0x004122e0;
constexpr std::uintptr_t kConfigDword84 = 0x00412340;          // GetMemberDword84
constexpr std::uintptr_t kConfigAmazons = 0x00413bd0;          // RandomRaceAmazons
constexpr std::uintptr_t kConfigGfxGroup61 = 0x00413be0;
constexpr std::uintptr_t kConfigDetachFlags = 0x0049d8f0;      // the folded getter of +0x2c
// The drawer and its helpers.
constexpr std::uintptr_t kSetByte7C = 0x005b7160;              // SetMemberByte7CToOne(arg)
constexpr std::uintptr_t kSetMouseCursor = 0x0042cb60;
constexpr std::uintptr_t kDoFlip = 0x0042cd70;
constexpr std::uintptr_t kShowPeerMessages = 0x0042de80;       // ShowPeerConnectionMessages(surface, graphics)
constexpr std::uintptr_t kInitPanelFonts = 0x004c6f60;
constexpr std::uintptr_t kAddSurface = 0x005b7000;             // CGameDrawer::AddSurface
constexpr std::uintptr_t kSetPrimarySurface = 0x005b7040;      // CGameDrawer::SetPrimarySurface
constexpr std::uintptr_t kSetPriority = 0x0060e9d0;            // Win32::CThread::SetPriority
constexpr std::uintptr_t kSelectFastest = 0x005c3740;          // SurfaceCopy_SelectFastest(ECX, EDX)
// Surfaces.
constexpr std::uintptr_t kPrimaryConstruct = 0x005bf790;       // CPrimarySurface(int)
constexpr std::uintptr_t kPrimaryCreate = 0x005bf800;
constexpr std::uintptr_t kFlipConstruct = 0x005bf890;          // CPrimaryFlipSurface(int, int)
constexpr std::uintptr_t kFlipCreate = 0x005bf9b0;
constexpr std::uintptr_t kGetBackBuffer = 0x005bf670;          // CFlipSurface::GetBackBuffer
constexpr std::uintptr_t kOffscreenConstruct = 0x005bfab0;
constexpr std::uintptr_t kOffscreenCreate = 0x005bfaf0;        // (width, height)
constexpr std::uintptr_t kSetDirectDraw = 0x005bf2b0;
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;            // (rect, desc, flags)
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;
constexpr std::uintptr_t kSetCaps = 0x005bf3d0;
constexpr std::uintptr_t kSetPixelFormat = 0x005bf3e0;
constexpr std::uintptr_t kMouseConstruct = 0x00468fe0;
constexpr std::uintptr_t kMouseCreate = 0x004690c0;            // (surface, width, height, x, y)
constexpr std::uintptr_t kMouseHide = 0x00469190;
constexpr std::uintptr_t kMouseOverlay = 0x00469470;           // IsOverlaySupported
constexpr std::uintptr_t kLandscapeConstruct = 0x0054bd30;     // CLandscapeSurface(graphics)
constexpr std::uintptr_t kLandscapeCreate = 0x0054bec0;        // (width, height, context, rect by value)
constexpr std::uintptr_t kLandscapeSetBlit = 0x0054c930;
constexpr std::uintptr_t kTextConstruct = 0x004a77c0;
constexpr std::uintptr_t kTextCreate = 0x004a78f0;             // (width, height)
// Graphics and sound data.
constexpr std::uintptr_t kGfxOpen = 0x005f6fd0;
constexpr std::uintptr_t kGfxClose = 0x005fa690;
constexpr std::uintptr_t kGfxGetPixelFormat = 0x005fa730;
constexpr std::uintptr_t kGfxDetach = 0x005fa7c0;
constexpr std::uintptr_t kGfxLanguageCount = 0x005faa50;
constexpr std::uintptr_t kGfxSetLanguage = 0x005faa60;
constexpr std::uintptr_t kGfxSetShadowMethod = 0x005faa70;
constexpr std::uintptr_t kGfxGuiImagePointer = 0x005fac70;     // (GfxDword* out, id)
constexpr std::uintptr_t kDrawGuiImage = 0x005f64c0;           // GfxDword::DrawGuiImage
constexpr std::uintptr_t kPoint16 = 0x005fdab0;                // Point16(x, y)
constexpr std::uintptr_t kSoundOpen = 0x005fe760;
constexpr std::uintptr_t kSoundDetach = 0x005ff230;
// Runtime.
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;            // __RTDynamicCast (CRT)
constexpr std::uintptr_t kRethrow = 0x0061f027;                // _CxxThrowException(0, 0)

constexpr std::uint32_t kPrimaryBytes = 0x50;
constexpr std::uint32_t kOffscreenBytes = 0x50;
constexpr std::uint32_t kFlipBytes = 0x60;
constexpr std::uint32_t kMouseBytes = 0xc4;
constexpr std::uint32_t kLandscapeBytes = 0xa8;
constexpr std::uint32_t kTextBytes = 0x94;
// Source lines of the out-of-memory checks (DrawInitSurfaces.cpp).
constexpr std::uint32_t kLinePrimary = 96;
constexpr std::uint32_t kLineBack = 102;
constexpr std::uint32_t kLinePrimaryNoCaps = 114;
constexpr std::uint32_t kLineBackNoCaps = 120;
constexpr std::uint32_t kLineFlipPrimary = 130;
constexpr std::uint32_t kLineMouseSurface = 283;
constexpr std::uint32_t kLineLandscape = 380;
constexpr std::uint32_t kLineTextSurface = 428;
constexpr std::uint32_t kLineReleaseSemaphore = 299;   // Win32\synchronize.ipp

constexpr std::uint32_t kSystemMemoryCaps = 0x800;     // SetCaps(DDSCAPS_SYSTEMMEMORY)
constexpr std::uint32_t kPriorityHigh = 2;
constexpr std::uint32_t kPriorityNormal = 0;
constexpr std::uint32_t kLockTimeout = 5000;           // ms
constexpr std::uint32_t kMessageSurfacesChanged = 0x803;
constexpr std::int32_t kCursorWait = 6;
constexpr std::int32_t kCursorArrow = 0;
constexpr std::int32_t kMouseSurfaceSize = 32;
constexpr std::uint32_t kUnlockSlot = 0x80 / 4;        // IDirectDrawSurface::Unlock
constexpr std::uint32_t kSurfaceLost = 0x887601c2;
constexpr std::uint32_t kDeleteSlot = 0;               // the deleting destructor (with 1)
constexpr std::uint32_t kReleaseSlot = 1;              // CLandscapeSurface: release the DirectDraw surface
constexpr std::uint32_t kLockWaitSlot = 0;             // Win32::CWaitable::Wait(timeout, flag)
constexpr std::int32_t kLoadingImageWidth = 1024;
constexpr std::int32_t kLoadingImageHeight = 768;
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kDetachNever = 1;              // the detach flag that leaves the files on the medium
constexpr std::uint32_t kDetachAlways = 2;
// The loading-screen images (GUI image ids).
constexpr std::uint32_t kLoadingDefault = 0x300000;  // raw-ok: a GUI image id
constexpr std::uint32_t kLoadingNoAmazons = 0x2001c;  // raw-ok: a GUI image id
constexpr std::uint32_t kLoadingGroup61 = 0x3d0000;  // raw-ok: a GUI image id
constexpr std::uint32_t kLoadingMissions1 = 0x2001c;   // campaign missions 1..24  // raw-ok: a GUI image id
constexpr std::uint32_t kLoadingMissions2 = 0x3c0000;  // 25..48  // raw-ok: a GUI image id
constexpr std::uint32_t kLoadingMissions3 = 0x300000;  // 49..72  // raw-ok: a GUI image id
constexpr std::uint32_t kMissionsPerSet = 24;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using This3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using This4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                           std::uint32_t d);
using This5Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                           std::uint32_t d, std::uint32_t e);
using NewFn = void*(__cdecl*)(std::uint32_t size);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* name, const char* file, std::uint32_t line);
using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);
using DynamicCastFn = void*(__cdecl*)(void* object, std::int32_t vfDelta, std::uintptr_t source,
                                      std::uintptr_t target, std::int32_t isReference);
using RethrowFn = void(__stdcall*)(void* object, void* info);
using UnlockFn = std::uint32_t(__stdcall*)(void* self, void* bits);
using CheckResultFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t hr, const char* where);
using SelectFastestFn = std::uint32_t(__fastcall*)(void* src, void* dst);
using LandscapeCreateFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t width, std::uint32_t height,
                                                     void* context, SetupRect rect);
using DrawGuiImageFn = void(__fastcall*)(const void* self, void* edx, const SetupDesc* desc, std::uint32_t pos,
                                         SetupRect clip, std::uint32_t brightness);
using DebugLogFn = std::uint32_t(__cdecl*)(const char* format, ...);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Pointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call(std::uintptr_t f, void* self) { return reinterpret_cast<ThisFn>(f)(self, nullptr); }
std::uint32_t Call(std::uintptr_t f, void* self, std::uint32_t a) {
    return reinterpret_cast<This1Fn>(f)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t f, void* self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<This2Fn>(f)(self, nullptr, a, b);
}
std::uint32_t Call(std::uintptr_t f, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<This3Fn>(f)(self, nullptr, a, b, c);
}
std::uint32_t Call(std::uintptr_t f, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    return reinterpret_cast<This4Fn>(f)(self, nullptr, a, b, c, d);
}
std::uint32_t Call(std::uintptr_t f, void* self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                   std::uint32_t e) {
    return reinterpret_cast<This5Fn>(f)(self, nullptr, a, b, c, d, e);
}
std::uint32_t Slot(void* object, std::uint32_t slot) {
    return reinterpret_cast<ThisFn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr);
}
std::uint32_t Slot(void* object, std::uint32_t slot, std::uint32_t a) {
    return reinterpret_cast<This1Fn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr, a);
}
std::uint32_t Slot(void* object, std::uint32_t slot, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<This2Fn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr, a, b);
}

void* Config() { return &g_config.get(); }
std::uint32_t ConfigByte(std::uintptr_t getter) { return Call(getter, Config()) & 0xff; }
void* New(std::uint32_t size) { return reinterpret_cast<NewFn>(kOperatorNew)(size); }
void OutOfMemory(const GameText& name, std::uint32_t line) {
    reinterpret_cast<ThrowOutOfMemoryFn>(kThrowOutOfMemory)(name.c_str(), texts::kDrawInitSurfacesFile.c_str(), line);
}

// The object at the surface's virtual base (vbtable entry 1).
void* VirtualBase(void* surface) {
    const auto* const vbtable = *static_cast<const std::int32_t* const*>(surface);
    return static_cast<std::uint8_t*>(surface) + vbtable[1];
}
void* VirtualBaseOrNull(void* surface) { return surface == nullptr ? nullptr : VirtualBase(surface); }

// dynamic_cast<COffscreenSurface*>(CSimpleSurface*) through the CRT.
void* AsOffscreen(void* surface) {
    return reinterpret_cast<DynamicCastFn>(kDynamicCast)(surface, 0, type_descriptor::kCSimpleSurface,
                                                         type_descriptor::kCOffscreenSurface, 0);
}

// IDirectDrawSurface::Unlock(bits), checked; once more when lost.
void UnlockChecked(void* surface, void* bits) {
    void* const iface = static_cast<SurfaceInterfaceView*>(surface)->interface;
    const auto unlock = [&] { return (*static_cast<UnlockFn* const*>(iface))[kUnlockSlot](iface, bits); };
    const auto check = reinterpret_cast<CheckResultFn>(kCheckResult);
    if (check(surface, nullptr, unlock(), texts::kDDUnlock.c_str()) == kSurfaceLost) {
        void* const again = static_cast<SurfaceInterfaceView*>(surface)->interface;
        check(surface, nullptr, (*static_cast<UnlockFn* const*>(again))[kUnlockSlot](again, bits),
              texts::kDDUnlock.c_str());
    }
}

// Lock(0, desc, 0) and the unlock: reads the surface's description.
void ReadDescription(void* surface, SetupDesc* desc) {
    Call(kSurfaceLock, surface, 0, Word(desc), 0);
    UnlockChecked(surface, desc->bits);
}

void LogConfigFlags() {
    const std::uint32_t byte5D = ConfigByte(kConfigByte5D);
    const std::uint32_t byte5C = ConfigByte(kConfigByte5C);
    const std::uint32_t byte5A = ConfigByte(kConfigByte5A);
    const std::uint32_t byte5B = ConfigByte(kConfigByte5B);
    GameDebugLog(texts::kDrawFlags, byte5B, byte5A, byte5C, byte5D);
}

// The state InitSurfaces keeps in its frame.
struct Setup {
    CDrawer* self;
    std::uint32_t argument;    // keepGraphics in the low byte
    bool keepGraphics;
    std::uint8_t maySetCaps;   // [ebp-11h]
    bool reopen;               // [ebp-12h]
    std::uint32_t loadingImage;
    std::int32_t displayWidth;
    std::int32_t displayHeight;
    SetupDesc desc;
};

// 0x42e534..0x42e7f0: the primary / back (or flip) surfaces.
void CreateMainSurfaces(Setup& s) {
    CDrawer* const self = s.self;
    const bool withCaps = ConfigByte(kConfigByte5B) != 0;
    if (withCaps || ConfigByte(kConfigByte5A) != 0) {
        s.maySetCaps = withCaps ? 1 : 0;
        void* const primaryMemory = New(kPrimaryBytes);
        self->back_surface = primaryMemory != nullptr ? Pointer(Call(kPrimaryConstruct, primaryMemory, 1)) : nullptr;
        if (self->back_surface == nullptr) {
            OutOfMemory(texts::kLpPrimary, withCaps ? kLinePrimary : kLinePrimaryNoCaps);
        }
        Call(kSetDirectDraw, VirtualBase(self->back_surface), Word(self));
        Call(kPrimaryCreate, self->back_surface);
        void* const backMemory = New(kOffscreenBytes);
        self->draw_surface = backMemory != nullptr ? Pointer(Call(kOffscreenConstruct, backMemory)) : nullptr;
        if (self->draw_surface == nullptr) {
            OutOfMemory(texts::kLpBack, withCaps ? kLineBack : kLineBackNoCaps);
        }
        Call(kSetDirectDraw, AsOffscreen(self->draw_surface), Word(self));
        if (withCaps) {
            Call(kSetCaps, AsOffscreen(self->draw_surface), kSystemMemoryCaps);
        }
        Call(kOffscreenCreate, AsOffscreen(self->draw_surface), static_cast<std::uint32_t>(g_displayWidth.get()),
             static_cast<std::uint32_t>(g_displayHeight.get()));
        self->flipping = 0;
        return;
    }
    void* const flipMemory = New(kFlipBytes);
    self->primary_surface = flipMemory != nullptr ? Pointer(Call(kFlipConstruct, flipMemory, 1, 1)) : nullptr;
    if (self->primary_surface == nullptr) {
        OutOfMemory(texts::kLpFlipPrimary, kLineFlipPrimary);
    }
    Call(kSetDirectDraw, VirtualBase(self->primary_surface), Word(self));
    Call(kFlipCreate, self->primary_surface);
    self->back_surface = self->primary_surface;
    self->draw_surface = Pointer(Call(kGetBackBuffer, static_cast<std::uint8_t*>(self->primary_surface) + 4));
    s.maySetCaps = 0;
    self->flipping = 1;
}

// 0x42e8e5..0x42e9a3: the graphics files opened.
void OpenGraphics(Setup& s) {
    void* const graphics = s.self->graphics;
    GameDebugLog(texts::kDrawDetachFlags, Call(kConfigDetachFlags, Config()));
    reinterpret_cast<This4Fn>(kGfxOpen)(graphics, nullptr, Word(s.desc.pixelFormat), Word(&g_gameFolder.get()),
                                       Call(kConfigDetachFlags, Config()), g_gfxGroupSet.get());
    GameDebugLog(texts::kDrawOpen1);
    g_gfxData.get() = static_cast<gfx::CGraphicsData*>(graphics);
    GameDebugLog(texts::kDrawOpen2);
    std::uint32_t language = Call(kConfigDword28, Config());
    GameDebugLog(texts::kDrawOpen3);
    if (static_cast<std::int32_t>(language) >= static_cast<std::int32_t>(Call(kGfxLanguageCount, graphics))) {
        language = 0;
        Call(kConfigSetDword28, Config(), language);
    }
    GameDebugLog(texts::kDrawOpen4);
    Call(kGfxSetLanguage, graphics, language);
    GameDebugLog(texts::kDrawOpen5);
}

// 0x42e9a6..0x42ea0f: the loading-screen image.
std::uint32_t LoadingImage(std::uint32_t image) {
    if (ConfigByte(kConfigAmazons) == 0) {
        image = kLoadingNoAmazons;
    }
    if (ConfigByte(kConfigGfxGroup61) != 0) {
        image = kLoadingGroup61;
    }
    const auto mission = static_cast<std::uint32_t>(g_campaignMission.get());
    if (mission >= 1 && mission < 1 + kMissionsPerSet) {
        image = kLoadingMissions1;
    }
    if (mission >= 1 + kMissionsPerSet && mission < 1 + 2 * kMissionsPerSet) {
        image = kLoadingMissions2;
    }
    if (mission >= 1 + 2 * kMissionsPerSet && mission < 1 + 3 * kMissionsPerSet) {
        image = kLoadingMissions3;
    }
    return image;
}

// One loading-screen draw into the back surface (0x42ea47..0x42eb09).
void DrawLoadingImage(Setup& s, std::uint32_t image) {
    void* const back = s.self->draw_surface;
    Call(kSurfaceLock, back, 0, Word(&s.desc), 0);
    std::uint32_t position = 0;  // Point16
    const std::uint32_t* const point =
        reinterpret_cast<const std::uint32_t*>(Call(kPoint16, &position,
                                                    static_cast<std::uint32_t>((g_displayWidth.get() - kLoadingImageWidth) / 2),
                                                    static_cast<std::uint32_t>((g_displayHeight.get() - kLoadingImageHeight) / 2)));
    std::uint32_t gfxImage = 0;  // GfxDword
    const void* const imageObject = Pointer(Call(kGfxGuiImagePointer, s.self->graphics, Word(&gfxImage), image));
    const SetupRect clip{0, 0, s.displayWidth, s.displayHeight};  // the size at the start
    reinterpret_cast<DrawGuiImageFn>(kDrawGuiImage)(imageObject, nullptr, &s.desc, *point, clip, kFullBrightness);
    UnlockChecked(back, s.desc.bits);
}

// 0x42ea2a..0x42ed1a: the loading screen, the copy routine, the peers' messages.
void ShowLoadingScreen(Setup& s) {
    CDrawer* const self = s.self;
    GameDebugLog(texts::kDrawOpen7);
    if (self->flipping == 0) {
        DrawLoadingImage(s, s.loadingImage);
        Call(kSetPriority, self->draw_thread, kPriorityHigh);
        self->flip_callback = Pointer(reinterpret_cast<SelectFastestFn>(kSelectFastest)(
            self->draw_surface, VirtualBaseOrNull(self->back_surface)));
        Call(kSetPriority, self->draw_thread, kPriorityNormal);
    } else {
        DrawLoadingImage(s, s.loadingImage);
        Call(kDoFlip, self);
        DrawLoadingImage(s, s.loadingImage);
        Call(kDoFlip, self);
    }
    Call(kShowPeerMessages, self, Word(self->draw_surface), Word(self->graphics));
}

// 0x42ed1f..0x42edc2: detached from the medium, the sound data.
void OpenSound(Setup& s) {
    CDrawer* const self = s.self;
    GameDebugLog(texts::kDrawOpen23);
    if (s.reopen && Call(kConfigDetachFlags, Config()) != kDetachNever) {
        // sete cl with ECX still the config's address: its upper bytes stay
        const std::uint32_t always = Call(kConfigDetachFlags, Config()) == kDetachAlways ? 1 : 0;
        Call(kGfxDetach, self->graphics, (Word(Config()) & 0xffffff00u) | always);
    }
    if (s.keepGraphics) {
        return;
    }
    const std::uint32_t format = Call(kConfigDword84, Config());
    const std::uint32_t detach = Call(kConfigDetachFlags, Config());
    Call(kSoundOpen, self->sound, Word(self->window), Word(&g_gameFolder.get()), detach, format);
    if (Call(kConfigDetachFlags, Config()) != kDetachNever) {
        const std::uint32_t flag = Call(kConfigDetachFlags, Config());
        Call(kSoundDetach, self->sound, (flag & 0xffffff00u) | (flag == kDetachAlways ? 1 : 0));
    }
    g_soundData.get() = self->sound;
}

// catch (CDirectDrawException* e) of the mouse surface's set-up
// (0x42eeb1..0x42eef2): e deleted, the surface hidden, deleted, forgotten.
void DropMouseSurface(void* caught, Setup& s) {
    CDrawer* const self = s.self;
    msvc6::DeleteCaughtException(caught);
    Call(kMouseHide, self->mouse_surface);
    if (self->mouse_surface != nullptr) {
        Slot(self->mouse_surface, kDeleteSlot, 1);
    }
    self->mouse_surface = nullptr;
    self->software_cursor = 0;
}

constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";

// catch (DirectX::CDirectDrawException* e): the caught pointer.
int DirectDrawExceptionFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(
        record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x42ee68..0x42eea1, inside try { }: the mouse surface over the primary.
void TryMouseSurface(Setup& s) {
    CDrawer* const self = s.self;
    void* caught = nullptr;
    __try {
        Call(kSetPixelFormat, self->mouse_surface, Word(s.desc.pixelFormat));
        Call(kMouseCreate, self->mouse_surface, Word(self->back_surface), kMouseSurfaceSize, kMouseSurfaceSize, 0, 0);
        Call(kSetMouseCursor, self, kCursorWait);
        self->software_cursor = 1;
    } __except (DirectDrawExceptionFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        DropMouseSurface(caught, s);
    }
}

// 0x42ede7..0x42ef19: the software cursor's surface.
void CreateMouseSurface(Setup& s) {
    CDrawer* const self = s.self;
    self->software_cursor = ConfigByte(kConfigByte59) == 0 ? 1 : 0;
    if (self->software_cursor == 0) {
        return;
    }
    void* const memory = New(kMouseBytes);
    self->mouse_surface = memory != nullptr ? Pointer(Call(kMouseConstruct, memory)) : nullptr;
    if (self->mouse_surface == nullptr) {
        OutOfMemory(texts::kLpMouseSurface, kLineMouseSurface);
    }
    Call(kSetDirectDraw, self->mouse_surface, Word(self));
    if ((Call(kMouseOverlay, self->mouse_surface) & 0xff) != 0) {
        TryMouseSurface(s);
        return;
    }
    if (self->mouse_surface != nullptr) {
        Slot(self->mouse_surface, kDeleteSlot, 1);
    }
    self->mouse_surface = nullptr;
    self->software_cursor = 0;
}

// Create(width, height, back, view rect) of the landscape surface.
void CreateLandscape(CDrawer* self, std::uint32_t width, std::uint32_t height) {
    const SetupRect view{self->landscape_view[0], self->landscape_view[1], self->landscape_view[2],
                         self->landscape_view[3]};
    reinterpret_cast<LandscapeCreateFn>(kLandscapeCreate)(self->surface_5f6cc, nullptr, width, height,
                                                          self->draw_surface, view);
}

bool PitchMatchesWidth(const SetupDesc& desc) { return desc.width * 2 == desc.pitch; }

// 0x42efb0..0x42f263: the landscape surface, 16 bits per pixel without padding.
void CreateLandscapeSurface(Setup& s) {
    CDrawer* const self = s.self;
    void* const memory = New(kLandscapeBytes);
    self->surface_5f6cc = memory != nullptr ? Pointer(Call(kLandscapeConstruct, memory, Word(self->graphics))) : nullptr;
    if (self->surface_5f6cc == nullptr) {
        OutOfMemory(texts::kLpLandscape, kLineLandscape);
    }
    if (s.maySetCaps != 0) {
        Call(kSetCaps, self->surface_5f6cc, kSystemMemoryCaps);
    }
    Call(kSetDirectDraw, self->surface_5f6cc, Word(self));
    const auto width = static_cast<std::uint32_t>(g_landscapeExtraWidth.get()) + g_screenWidth.get();
    const auto height = static_cast<std::uint32_t>(g_landscapeExtraHeight.get()) + g_screenHeight.get();
    CreateLandscape(self, width, height);
    ReadDescription(self->surface_5f6cc, &s.desc);
    if (PitchMatchesWidth(s.desc)) {
        return;
    }
    Slot(self->surface_5f6cc, kReleaseSlot);
    CreateLandscape(self, s.desc.pitch >> 1, s.desc.height);
    ReadDescription(self->surface_5f6cc, &s.desc);
    if (PitchMatchesWidth(s.desc)) {
        return;
    }
    Slot(self->surface_5f6cc, kReleaseSlot);
    Call(kSetCaps, self->surface_5f6cc, kSystemMemoryCaps);
    CreateLandscape(self, width, height);
    ReadDescription(self->surface_5f6cc, &s.desc);
}

// 0x42f327..0x42f70d: VERIFY(ReleaseSemaphore(lock, 1, NULL)), with the
// location string built through two shared copies of "".
void ReleaseGraphicsLock(std::uint32_t textAllocation) {
    void* const lock = g_graphicsDataLock.get();
    void* const handle = *reinterpret_cast<void* const*>(static_cast<std::uint8_t*>(lock) + 8);  // raw-ok: CSemaphore +8 handle
    if (g_importReleaseSemaphore.get()(handle, 1, nullptr) != 0) {
        return;
    }
    const auto allocator = static_cast<std::uint8_t>(textAllocation >> 24);
    String location{allocator, nullptr, 0, 0};
    {
        String text{allocator, nullptr, 0, 0};
        const auto length = static_cast<std::uint32_t>(std::strlen(texts::kEmpty.c_str()));
        msvc6::String_AssignChars(&text, nullptr, texts::kEmpty.c_str(), length);
        String copy{static_cast<std::uint8_t>(length >> 24), nullptr, 0, 0};
        msvc6::String_AssignSubstr(&copy, nullptr, &text, 0, 0xffffffffu);
        msvc6::String_AssignSubstr(&location, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    const std::uint32_t error = g_importGetLastError.get()();
    reinterpret_cast<ThrowWin32ErrorFn>(kThrowWin32Error)(texts::kVerifyReleaseSemaphore.c_str(),
                                                          texts::kSynchronizeIpp.c_str(), kLineReleaseSemaphore, error,
                                                          &location);
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
}

// 2..12, the outer try block.
void BuildSurfaces(Setup& s) {
    CDrawer* const self = s.self;
    CreateMainSurfaces(s);
    ReadDescription(VirtualBase(self->back_surface), &s.desc);
    if (s.maySetCaps == 0) {
        s.maySetCaps = static_cast<std::uint8_t>(s.desc.caps & 1);
    }
    if (!s.keepGraphics) {
        s.reopen = true;
    } else {
        std::uint32_t format[8];
        const auto* const current =
            reinterpret_cast<const std::uint32_t*>(Call(kGfxGetPixelFormat, self->graphics, Word(format)));
        if (std::memcmp(s.desc.pixelFormat, current, sizeof(s.desc.pixelFormat)) != 0) {
            GameDebugLog(texts::kDrawReopening);
            s.reopen = true;
        }
        if (s.reopen) {
            Slot(g_graphicsDataLock.get(), kLockWaitSlot, kLockTimeout, 1);
            g_gfxData.get() = nullptr;
            Call(kGfxClose, self->graphics);
        }
    }
    if (s.reopen) {
        OpenGraphics(s);
    }
    s.loadingImage = LoadingImage(s.loadingImage);
    GameDebugLog(texts::kDrawOpen6);
    if (!s.keepGraphics) {
        ShowLoadingScreen(s);
    }
    OpenSound(s);
    Call(kGfxSetShadowMethod, self->graphics, ConfigByte(kConfigByte5D) != 0 ? 0 : 1);
    CreateMouseSurface(s);
    g_importPostMessageA.get()(self->window, kMessageSurfacesChanged, 0,
                               self->software_cursor != 0 ? Word(self->mouse_surface) : 0);
    Slot(g_mouseTypeChanged.get(), kLockWaitSlot, kLockTimeout, 1);
    Call(kSetMouseCursor, self, kCursorWait);
    self->landscape_view[1] = g_layout7dfd58.get();
    self->landscape_view[0] = g_sidebarWidth.get();
    self->landscape_view[3] = static_cast<std::int32_t>(g_screenHeight.get()) + g_layout7dfd58.get();
    self->landscape_view[2] = static_cast<std::int32_t>(g_screenWidth.get()) + g_sidebarWidth.get();
    CreateLandscapeSurface(s);
    if (!s.keepGraphics) {
        Call(kSetPriority, self->draw_thread, kPriorityHigh);
        self->landscape_blit = reinterpret_cast<SelectFastestFn>(kSelectFastest)(self->surface_5f6cc, self->draw_surface);
        Call(kSetPriority, self->draw_thread, kPriorityNormal);
    }
    Call(kLandscapeSetBlit, self->surface_5f6cc, self->landscape_blit);
    void* const textMemory = New(kTextBytes);
    self->text_surface = textMemory != nullptr ? Pointer(Call(kTextConstruct, textMemory)) : nullptr;
    if (self->text_surface == nullptr) {
        OutOfMemory(texts::kLpTextSurface, kLineTextSurface);
    }
    Call(kTextCreate, self->text_surface, static_cast<std::uint32_t>(g_displayWidth.get()),
         static_cast<std::uint32_t>(g_displayHeight.get()));
    Call(kSetMouseCursor, self, static_cast<std::uint32_t>(kCursorArrow));
    if (s.reopen) {
        ReleaseGraphicsLock(Word(textMemory));
    }
}

void DeleteIfAny(void* object) {
    if (object != nullptr) {
        Slot(object, kDeleteSlot, 1);
    }
}

// catch (...) { clean up; throw; } (0x42f7de..0x42f8b0).
void CleanUpOnException(CDrawer* self) {
    GameDebugLog(texts::kDrawCreationError);
    g_importPostMessageA.get()(self->window, kMessageSurfacesChanged, 0, 0);
    DeleteIfAny(self->mouse_surface);
    self->mouse_surface = nullptr;
    DeleteIfAny(self->text_surface);
    self->text_surface = nullptr;
    DeleteIfAny(self->surface_5f6cc);
    self->surface_5f6cc = nullptr;
    Call(kGfxClose, self->graphics);
    if (self->flipping != 0) {
        if (self->primary_surface != nullptr) {
            Slot(VirtualBase(self->primary_surface), kDeleteSlot, 1);
        }
    } else {
        if (self->back_surface != nullptr) {
            Slot(VirtualBase(self->back_surface), kDeleteSlot, 1);
        }
        DeleteIfAny(self->draw_surface);
    }
    self->back_surface = nullptr;
    self->primary_surface = nullptr;
    self->draw_surface = nullptr;
}

void BuildSurfacesProtected(Setup& s) {
    msvc6::CatchAllCleanUpRethrow([&] { BuildSurfaces(s); }, [&] { CleanUpOnException(s.self); });
}

}  // namespace

using InitSurfacesFn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::uint32_t keepGraphics);
std::uint32_t __fastcall CDrawer_InitSurfaces(CDrawer* self, void* edx, std::uint32_t keepGraphics);

S3RE_HOOK(0x0042e430, CDrawer_InitSurfaces, InitSurfacesFn, Original_CDrawer_InitSurfaces,
          CDrawer_InitSurfaces);

// Purpose: (re)creates the in-game drawer's surfaces after a display mode
// change or at the start: primary / back surfaces, the graphics and sound
// files when needed, the loading screen, the cursor, landscape and text
// surfaces, and picks the fastest copy routines.
std::uint32_t __fastcall CDrawer_InitSurfaces(CDrawer* self, void* /*edx*/, std::uint32_t keepGraphics) {
    Setup s{};
    s.self = self;
    s.argument = keepGraphics;
    s.keepGraphics = (keepGraphics & 0xff) != 0;
    s.loadingImage = kLoadingDefault;
    s.displayWidth = g_displayWidth.get();
    s.displayHeight = g_displayHeight.get();
    LogConfigFlags();
    Call(kSetByte7C, self, keepGraphics);
    LogConfigFlags();
    BuildSurfacesProtected(s);
    if (self->flipping != 0) {
        Call(kSetPrimarySurface, self, Word(self->primary_surface));
    } else {
        Call(kSetPrimarySurface, self, Word(self->back_surface));
        Call(kAddSurface, self, Word(AsOffscreen(self->draw_surface)));
    }
    Call(kAddSurface, self, Word(self->surface_5f6cc));
    if (self->software_cursor != 0) {
        Call(kAddSurface, self, Word(self->mouse_surface));
    }
    Call(kInitPanelFonts, self);
    // The seven dwords 0x730eec..0x730f04 (declared under other names by
    // their other readers), read as dwords like the original's pushes.
    const auto* const protection = reinterpret_cast<const std::uint32_t*>(g_damageDivisor.address());  // raw-ok
    GameDebugLog(texts::kProtectionLog, protection[0], protection[1], protection[2], protection[3], protection[4],
                 protection[5], protection[6]);
    return protection[1];
}

}  // namespace s3re::game
