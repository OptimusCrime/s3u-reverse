// The DirectDraw wrapper classes (the original's DirectX\Ddraw.cpp, error names from the
// strings its calls report; re/directx_framework.md "Surface classes"). A CSurface has the interface it was created
// with and the one it draws into, which differ only in a flip chain.

#include "game/framework/directx_com_start.h"
#include "game/framework/directx_gamebase.h"
#include "game/framework/win32_errors.h"
#include "game/graphics/directx_surface.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/surface_access.h"
#include "game/framework/directx_draw.h"
#include "msvc6/virtual_class.h"

#include "game/framework/app_not_active.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/replacements.h"
#include "system/drawing.h"
#include "system/program.h"
#include "system/threads.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CDirectDraw;
using framework::CFlipSurface;
using framework::CPalette;
using framework::CSimpleSurface;
using framework::CSurface;

// HRESULTs (ddraw.h, winerror.h).
constexpr std::int32_t kOk = 0;
constexpr std::int32_t kNotImplemented = static_cast<std::int32_t>(0x80004001);   // E_NOTIMPL
constexpr std::int32_t kNoInterface = static_cast<std::int32_t>(0x80004002);      // E_NOINTERFACE
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);      // DDERR_SURFACELOST
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);  // DDERR_WASSTILLDRAWING
constexpr std::int32_t kNoBltHardware = static_cast<std::int32_t>(0x8876023f);    // DDERR_NOBLTHW
constexpr std::int32_t kWrongMode = static_cast<std::int32_t>(0x8876024b);        // DDERR_WRONGMODE
constexpr std::int32_t kNoExclusiveMode = static_cast<std::int32_t>(0x887600e1);  // DDERR_NOEXCLUSIVEMODE

constexpr std::uint32_t kAllContexts = 7;  // CLSCTX_ALL

// DDCAPS: 0x13c bytes of the 0x16c the game zeroes.
constexpr std::uint32_t kCapsZeroBytes = 0x16c;
constexpr std::uint32_t kCapsSize = 0x13c;
constexpr std::uint32_t kPixelFormatBytes = 32;
// DDSURFACEDESC flags.
constexpr std::uint32_t kSdCaps = 0x1;                // DDSD_CAPS
constexpr std::uint32_t kSdSize = 0x6;                // DDSD_HEIGHT | DDSD_WIDTH
constexpr std::uint32_t kSdBackBufferCount = 0x20;    // DDSD_BACKBUFFERCOUNT
constexpr std::uint32_t kSdPixelFormat = 0x1000;      // DDSD_PIXELFORMAT
constexpr std::uint32_t kCapsBackBuffer = 0x4;        // DDSCAPS_BACKBUFFER
constexpr std::uint32_t kCapsFlip = 0x10;             // DDSCAPS_FLIP
constexpr std::uint32_t kCapsComplex = 0x8;           // DDSCAPS_COMPLEX
constexpr std::uint32_t kCapsOffscreenPlain = 0x40;   // DDSCAPS_OFFSCREENPLAIN
constexpr std::uint32_t kCapsOverlay = 0x80;          // DDSCAPS_OVERLAY
constexpr std::uint32_t kCapsPrimarySurface = 0x200;  // DDSCAPS_PRIMARYSURFACE
constexpr std::uint32_t kCapsVideoMemory = 0x4000;    // DDSCAPS_VIDEOMEMORY
constexpr std::uint32_t kLockWait = 0x1;              // DDLOCK_WAIT
constexpr std::uint32_t kLockFlagsVersion1 = 0x33;    // the DDLOCK flags of IDirectDrawSurface
constexpr std::uint32_t kLockFlagsVersion3 = 0x833;   // ... and of IDirectDrawSurface3
constexpr std::uint32_t kOverlayHide = 0x200;         // DDOVER_HIDE
constexpr std::uint32_t kLineTripleBuffering = 734;   // 0x2de

void ThrowIfDDFailed(std::int32_t hr, const char* where) { DirectX_ThrowIfDDFailed(hr, where); }

CSurface* AsSurface(framework::CSurface* self) { return self; }

template <typename Surface>
Surface* FromSurfacePart(void* part) {
    return reinterpret_cast<Surface*>(static_cast<std::uint8_t*>(part) - (sizeof(Surface) - sizeof(CSurface)));
}

using ddraw::SurfaceDesc;

// The common end of every Create: the owner makes the surface.
void CreateWithOwner(CSurface* surface, SurfaceDesc& desc) {
    CSimpleSurface& simple = static_cast<CSimpleSurface&>(*surface);
    simple.version = (simple.owner)->DDCreateSurface(&desc, &simple.createdInterface);
}

// A non-zero pixel format goes into the description (DDSD_PIXELFORMAT).
void AddPixelFormat(const CSurface* surface, SurfaceDesc& desc, std::uint32_t flagsWithFormat) {
    if (surface->pixelFormat[0] != 0) {
        desc.flags = flagsWithFormat;
        std::memcpy(&desc.pixel_format, surface->pixelFormat, sizeof(desc.pixel_format));
    }
}

}  // namespace

// --- DirectX::CDirectDraw

S3RE_METHOD(0x005bead0, framework::CDirectDraw::CDirectDraw);

// Made from another one it shares (but does not own) that one's DirectDraw object.
framework::CDirectDraw::CDirectDraw(const CDirectDraw* other) : directDraw(nullptr), owns(other == nullptr ? 1 : 0) {
    if (other != nullptr) {
        directDraw = other->directDraw;
    }
}

framework::CDirectDraw::~CDirectDraw() noexcept(false) {
    if (directDraw != nullptr) {
        CDirectDraw::Disconnect();
    }
}

S3RE_FUNCTION(0x005beb90, DirectX_CDirectDraw_DDDirectDrawEnumerate);

// Lists the DirectDraw devices (graphics cards) through ddraw.dll's DirectDrawEnumerateA, calling `callback` for each
// (the game collects them for the device choice).
std::uint32_t DirectX_CDirectDraw_DDDirectDrawEnumerate(void* /*self*/, framework::DriverCallback* callback,
                                                        void* context) {
    void* const library = OpenLibrary(texts::kDDrawDll.c_str());
    if (library == nullptr) {
        ThrowIfDDFailed(kNotImplemented, texts::kDDEnumerate1.c_str());
    }
    void* const procedure = FunctionInLibrary(library, texts::kDirectDrawEnumerateA.c_str());
    if (procedure == nullptr) {
        ThrowIfDDFailed(kNotImplemented, texts::kDDEnumerate2.c_str());
    }
    using EnumerateFn = std::int32_t (*)(framework::DriverCallback* callback, void* context);
    const std::int32_t hr = framework::ProcedureAs<EnumerateFn>(procedure)(callback, context);
    ThrowIfDDFailed(hr, texts::kDDEnumerate3.c_str());
    return 0;
}

S3RE_METHOD(0x005bec00, framework::CDirectDraw::Connect);

// Creates the DirectDraw object and initializes it for a device (null: the primary display driver).
std::uint32_t framework::CDirectDraw::Connect(const void* device) {
    std::int32_t hr = NewComponent(&g_clsidDirectDraw, nullptr, kAllContexts, &g_iidDirectDraw2,
                                   framework::UntypedOutArgument(&directDraw));
    ThrowIfDDFailed(hr, texts::kDDConnect1.c_str());
    hr = directDraw->Initialize(device);
    ThrowIfDDFailed(hr, texts::kDDConnect2.c_str());
    return 0;
}

S3RE_METHOD(0x005bec50, framework::CDirectDraw::Disconnect);

// Releases the surfaces and palettes, then the DirectDraw object if this wrapper owns it.
std::uint32_t framework::CDirectDraw::Disconnect() {
    ReleaseSurfaces(0);
    std::uint32_t eax = ReleasePalettes(0);
    eax = (eax & 0xffffff00u) | owns;
    if (owns != 0) {
        eax = directDraw->Release();
    }
    directDraw = nullptr;
    return eax;
}

S3RE_METHOD(0x005bec80, framework::CDirectDraw::DDCreateSurface);

// Creates a DirectDraw surface from a description and returns it as an IDirectDrawSurface3 if the driver has that
// interface (version 3), else as the plain IDirectDrawSurface (version 1).
std::uint32_t framework::CDirectDraw::DDCreateSurface(ddraw::SurfaceDesc* desc, ddraw::Surface** out) {
    auto* const directDraw = this->directDraw;
    ddraw::Surface* created = nullptr;
    void* surface = nullptr;
    std::int32_t hr = directDraw->CreateSurface(desc, &created, nullptr);
    ThrowIfDDFailed(hr, texts::kDDCreateSurface1.c_str());
    hr = created->QueryInterface(&g_iidDirectDrawSurface3, &surface);
    std::uint32_t version;
    if (hr == kNoInterface) {
        created->AddRef();
        version = 1;
        surface = created;
    } else {
        ThrowIfDDFailed(hr, texts::kDDCreateSurface3.c_str());
        version = 3;
    }
    *out = static_cast<ddraw::Surface*>(surface);
    created->Release();
    return version;
}

S3RE_FUNCTION(0x005bed10, DirectX_CDirectDraw_DDEnumDisplayModes);

// Lists the display modes of the device (the game collects them for the resolution check).
std::uint32_t DirectX_CDirectDraw_DDEnumDisplayModes(framework::CDirectDraw* self, std::uint32_t flags,
                                                     ddraw::SurfaceDesc* desc, framework::CGameDrawer* context,
                                                     s3re::game::framework::EnumModesFn callback) {
    auto* const directDraw = self->directDraw;
    const std::int32_t hr = directDraw->EnumDisplayModes(flags, desc, context, callback);
    ThrowIfDDFailed(hr, texts::kDDEnumDisplayModes.c_str());
    return 0;
}

S3RE_METHOD(0x005bed50, framework::CDirectDraw::DDRestoreDisplayMode);

// Restores the desktop's display mode (when the game leaves full screen).
std::uint32_t framework::CDirectDraw::DDRestoreDisplayMode() {
    auto* const directDraw = this->directDraw;
    ThrowIfDDFailed(directDraw->RestoreDisplayMode(), texts::kDDRestoreDisplayMode.c_str());
    return 0;
}

S3RE_METHOD(0x005bed70, framework::CDirectDraw::DDGetDisplayMode);

// Reads the current display mode (size, pixel format, refresh rate) into a surface description.
std::uint32_t framework::CDirectDraw::DDGetDisplayMode(ddraw::SurfaceDesc* desc) {
    std::memset(desc, 0, sizeof(SurfaceDesc));
    desc->size = sizeof(SurfaceDesc);
    auto* const directDraw = this->directDraw;
    const std::int32_t hr = directDraw->GetDisplayMode(desc);
    ThrowIfDDFailed(hr, texts::kDDGetDisplayMode.c_str());
    return 0;
}

S3RE_METHOD(0x005bedb0, framework::CDirectDraw::DDGetCaps);

// Reads the capabilities of the driver and of the emulation layer.
std::uint32_t framework::CDirectDraw::DDGetCaps(void* driverCaps, void* helCaps) {
    std::memset(driverCaps, 0, kCapsZeroBytes);
    std::memset(helCaps, 0, kCapsZeroBytes);
    static_cast<std::uint32_t*>(driverCaps)[0] = kCapsSize;
    static_cast<std::uint32_t*>(helCaps)[0] = kCapsSize;
    auto* const directDraw = this->directDraw;
    const std::int32_t hr = directDraw->GetCaps(driverCaps, helCaps);
    ThrowIfDDFailed(hr, texts::kDDGetCaps.c_str());
    return 0;
}

S3RE_METHOD(0x005bee00, framework::CDirectDraw::DDWaitForVerticalBlank);

// Waits for the monitor's vertical blank (before presenting a frame).
std::uint32_t framework::CDirectDraw::DDWaitForVerticalBlank(std::uint32_t flags, void* event) {
    auto* const directDraw = this->directDraw;
    const std::int32_t hr = directDraw->WaitForVerticalBlank(flags, event);
    ThrowIfDDFailed(hr, texts::kDDWaitForVerticalBlank.c_str());
    return 0;
}

S3RE_METHOD(0x005bee30, framework::CDirectDraw::RestoreLostSurfaces);

// Called when a surface was lost (e.g. after Alt+Tab): restores every surface if the game is the active application,
// otherwise throws "not active" (the draw thread waits until it is activated again).
std::uint32_t framework::CDirectDraw::RestoreLostSurfaces() {
    const auto* const application = static_cast<const framework::CDirectXApplication*>(DirectX_GetApplication());
    if ((DirectX_CApplication_IsActive(application) & 0xff) == 0) {
        framework::ThrowAppNotActive();
    }
    return RestoreSurfaces();
}

// CGameDrawer, which has surfaces, answers these.
std::uint32_t framework::CDirectDraw::RestoreSurfaces() { return 0; }
void framework::CDirectDraw::ReleaseSurfaces(std::uint32_t /*keepGraphics*/) {}
std::uint32_t framework::CDirectDraw::ReleasePalettes(std::uint32_t /*unused*/) { return 0; }

// --- DirectX::CSimpleSurface / DirectX::CSurface

S3RE_METHOD(0x005bf010, framework::CSimpleSurface::DDLock);

// One attempt to lock the surface's memory for drawing.
std::int32_t framework::CSimpleSurface::DDLock(void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags, void* event) {
    auto* const surface = this->surface;
    std::int32_t hr = surface->Lock(rect, desc, flags, event);
    if (hr != kOk && hr != kWasStillDrawing) {
        hr = CheckResult(hr, texts::kDDLock.c_str());
    }
    return hr;
}

S3RE_METHOD(0x005bf050, framework::CSimpleSurface::Lock);

// Locks the surface's memory (or a rectangle of it) so the game can draw into it directly, retrying until DirectDraw
// grants it.
std::uint32_t framework::CSimpleSurface::Lock(void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags) {
    std::memset(desc, 0, sizeof(SurfaceDesc));
    desc->size = sizeof(SurfaceDesc);
    if (flags == 0) {
        flags = kLockWait;
    }
    switch (version) {
    case 1:
    case 2: flags &= kLockFlagsVersion1; break;
    case 3: flags &= kLockFlagsVersion3; break;
    default: break;
    }
    for (;;) {
        const std::int32_t hr = DDLock(rect, desc, flags, nullptr);
        if (hr == kWasStillDrawing) {
            PauseThread(0);
            continue;
        }
        if (hr == kOk) {
            return 0;
        }
    }
}

S3RE_METHOD(0x005bf1a0, framework::CSimpleSurface::DDGetBltStatus);

// Asks whether a blit to or from the surface can be started or is done (the surface-copy benchmark waits on it).
std::int32_t framework::CSimpleSurface::DDGetBltStatus(std::uint32_t flags) {
    auto* const surface = this->surface;
    std::int32_t hr = surface->GetBltStatus(flags);
    if (hr != kWasStillDrawing && hr != kOk && hr != kNoBltHardware) {
        hr = CheckResult(hr, texts::kDDGetBltStatus.c_str());
    }
    return hr;
}

S3RE_METHOD(0x005bf1e0, framework::CSimpleSurface::GetInterface);

// Hands out the surface's DirectDraw interface with a reference of its own (the caller releases it).
ddraw::Surface* framework::CSimpleSurface::GetInterface() {
    CSimpleSurface& simple = static_cast<CSimpleSurface&>(*this);
    if (simple.createdInterface != nullptr) {
        simple.createdInterface->AddRef();
    }
    return simple.createdInterface;
}

S3RE_METHOD(0x005bf2a0, framework::CSurface::UseOwnInterfaceForDrawing);

// After creating a surface: draw into the surface itself (a flip chain draws into its back buffer instead).
void framework::CSurface::UseOwnInterfaceForDrawing() {
    CSimpleSurface& simple = static_cast<CSimpleSurface&>(*this);
    simple.surface = simple.createdInterface;
}

S3RE_METHOD(0x005bf2b0, framework::CSimpleSurface::SetDirectDraw);

// Sets the DirectDraw wrapper that creates and restores the surface.
void framework::CSimpleSurface::SetDirectDraw(s3re::game::framework::CDirectDraw* owner) { this->owner = owner; }

S3RE_METHOD(0x005bf310, framework::CSurface::DDGetSurfaceDesc);

// Reads the surface's size after creating it and keeps it as the rectangle (0, 0, width, height).
std::uint32_t framework::CSurface::DDGetSurfaceDesc() {
    CSurface* const object = this;
    SurfaceDesc desc{};
    desc.size = sizeof(SurfaceDesc);
    ddraw::GetSurfaceDescChecked(object, &desc);
    return static_cast<std::uint32_t>(FillRectangle(object->rect, 0, 0, static_cast<std::int32_t>(desc.width),
                                                    static_cast<std::int32_t>(desc.height)));
}

S3RE_METHOD(0x005bf390, framework::CSurface::RestoreIfLost);

// Restores the surface if DirectDraw lost it (display mode change, Alt+Tab); 1 if it had to be restored (its contents
// are gone).
std::uint32_t framework::CSurface::RestoreIfLost() {
    const std::int32_t hr = createdInterface->IsLost();
    if (hr == kOk) {
        return 0;
    }
    if (hr != kSurfaceLost) {
        CheckResult(hr, texts::kDDIsLost.c_str());
    }
    DDRestore();
    return 1;
}

S3RE_METHOD(0x005bf3d0, framework::CSurface::SetCaps);

// Sets extra DirectDraw capability bits for the next Create (e.g. system memory for the window's back buffer).
void framework::CSurface::SetCaps(std::uint32_t caps) { this->caps = caps; }

S3RE_METHOD(0x005bf3e0, framework::CSurface::SetPixelFormat);

// Sets the pixel format for the next Create.
void framework::CSurface::SetPixelFormat(const void* format) { std::memcpy(pixelFormat, format, kPixelFormatBytes); }

S3RE_METHOD(0x005bf400, framework::CSurface::DDRestore);

// Restores a lost surface's memory; a display mode that isn't the game's (another program in full screen) counts as
// "not active".
std::int32_t framework::CSurface::DDRestore() {
    auto* const surface = createdInterface;
    const std::int32_t hr = surface->Restore();
    if (hr == kWrongMode || hr == kNoExclusiveMode) {
        DebugLog(texts::kDDWrongMode);
        framework::ThrowAppNotActive();
    }
    if (hr < 0) {
        ThrowIfDDFailed(hr, texts::kDDRestore.c_str());
    }
    return hr;
}

// --- DirectX::CFlipSurface

S3RE_METHOD(0x005bf5c0, framework::CFlipSurface::CFlipSurface);

framework::CFlipSurface::CFlipSurface(std::uint32_t backBuffers) : backBufferCount(backBuffers) {}

framework::CFlipSurface::~CFlipSurface() noexcept(false) = default;

S3RE_FUNCTION(0x005bf670, DirectX_CFlipSurface_GetBackBuffer);

// The back buffer of a flip chain as a surface wrapper the game draws into (made on first use: same owner, the attached
// back buffer as both interfaces).
CSimpleSurface* DirectX_CFlipSurface_GetBackBuffer(CFlipSurface* flip) {
    if (flip->backBuffer == nullptr) {
        const CSurface& front = *flip;
        flip->backBuffer = std::make_unique<CSimpleSurface>(front.owner, front.surface, front.surface, front.version);
    }
    return flip->backBuffer.get();
}

S3RE_FUNCTION(0x005bf740, DirectX_CFlipSurface_DDFlip);

// One attempt to flip the chain (show the back buffer).
std::int32_t DirectX_CFlipSurface_DDFlip(s3re::game::framework::CFlipSurface* self, s3re::game::ddraw::Surface* target,
                                         std::uint32_t flags) {
    const std::int32_t hr = self->createdInterface->Flip(target, flags);
    if (hr != kOk && hr != kWasStillDrawing) {
        self->CheckResult(hr, texts::kDDFlip.c_str());
    }
    return hr;
}

S3RE_FUNCTION(0x005bf710, DirectX_CFlipSurface_Flip);

// Presents the frame in full screen: flips until DirectDraw has done it.
std::int32_t DirectX_CFlipSurface_Flip(s3re::game::framework::CFlipSurface* self, s3re::game::ddraw::Surface* target) {
    for (;;) {
        const std::int32_t hr = DirectX_CFlipSurface_DDFlip(self, target, 0);
        if (hr == kWasStillDrawing) {
            PauseThread(0);
            continue;
        }
        if (hr == kOk) {
            return hr;
        }
    }
}

// --- DirectX::CPrimarySurface / DirectX::CPrimaryFlipSurface

S3RE_METHOD(0x005bf790, framework::CPrimarySurface::CPrimarySurface);

framework::CPrimarySurface::CPrimarySurface() = default;

S3RE_FUNCTION(0x005bf800, DirectX_CPrimarySurface_Create);

// Creates the primary surface (the screen) for windowed drawing.
void DirectX_CPrimarySurface_Create(framework::CPrimarySurface* self) {
    CSurface* const base = self;
    SurfaceDesc desc{};
    desc.size = sizeof(SurfaceDesc);
    desc.flags = kSdCaps;
    desc.caps = base->caps | kCapsPrimarySurface;
    AddPixelFormat(base, desc, kSdCaps | kSdPixelFormat);
    CreateWithOwner(base, desc);
    base->UseOwnInterfaceForDrawing();
    base->DDGetSurfaceDesc();
}

S3RE_METHOD(0x005bf890, framework::CPrimaryFlipSurface::CPrimaryFlipSurface);

framework::CPrimaryFlipSurface::CPrimaryFlipSurface(std::uint32_t backBuffers) : CFlipSurface(backBuffers) {}

S3RE_FUNCTION(0x005bf9b0, DirectX_CPrimaryFlipSurface_Create);

// Creates the full-screen flip chain: the primary surface with one back buffer, and gets the back buffer as the surface
// to draw into.
std::uint32_t DirectX_CPrimaryFlipSurface_Create(framework::CPrimaryFlipSurface* object) {
    CSurface* const base = object;
    SurfaceDesc desc{};
    desc.size = sizeof(SurfaceDesc);
    desc.flags = kSdCaps | kSdBackBufferCount;
    desc.back_buffer_count = 1;
    desc.caps = base->caps | kCapsPrimarySurface | kCapsFlip | kCapsComplex;
    AddPixelFormat(base, desc, kSdCaps | kSdBackBufferCount | kSdPixelFormat);
    CreateWithOwner(base, desc);
    std::uint32_t attachedCaps;
    switch (object->backBufferCount) {
    case 1: attachedCaps = kCapsBackBuffer; break;
    case 2: attachedCaps = 0; break;
    default: {
        Win32_ThrowAssertmentFailed(texts::kNoMoreThanTripleBuffering.c_str(), texts::kDdrawCppFile.c_str(),
                                    kLineTripleBuffering);
        return object->DDGetSurfaceDesc();
    }
    }
    CSurface* const target = object;
    auto* const front = target->createdInterface;
    const std::int32_t hr = front->GetAttachedSurface(&attachedCaps, &target->surface);
    target->CheckResult(hr, texts::kDDGetAttachedSurface.c_str());
    return object->DDGetSurfaceDesc();
}

// --- DirectX::COffscreenSurface / DirectX::COverlaySurface / DirectX::CPalette

S3RE_METHOD(0x005bfab0, framework::COffscreenSurface::COffscreenSurface);

// An off-screen surface (back buffers, the landscape and static images are drawn into such surfaces).
framework::COffscreenSurface::COffscreenSurface() { contentsValid = 0; }

namespace {

// COffscreenSurface::Create and COverlaySurface::Create: a surface of the
// given size with these caps.
std::uint32_t CreateSized(CSurface* surface, std::uint32_t width, std::uint32_t height, std::uint32_t caps) {
    SurfaceDesc desc{};
    desc.caps = surface->caps | caps;
    desc.size = sizeof(SurfaceDesc);
    desc.flags = kSdCaps | kSdSize;
    desc.width = width;
    desc.height = height;
    AddPixelFormat(surface, desc, kSdCaps | kSdSize | kSdPixelFormat);
    CreateWithOwner(surface, desc);
    surface->UseOwnInterfaceForDrawing();
    return surface->DDGetSurfaceDesc();
}

}  // namespace

S3RE_METHOD(0x005bfaf0, framework::COffscreenSurface::Create);

// Creates the off-screen surface with the given size.
void framework::COffscreenSurface::Create(std::uint32_t width, std::uint32_t height) {
    CreateSized(AsSurface(this), width, height, kCapsOffscreenPlain);
    contentsValid = 1;
}

S3RE_METHOD(0x005bfb80, framework::COffscreenSurface::RestoreIfLost);

// Restores a lost off-screen surface and marks its contents as gone, so the game redraws them.
std::uint32_t framework::COffscreenSurface::RestoreIfLost() {
    const std::uint32_t restored = CSurface::RestoreIfLost();
    if (restored == 1) {
        contentsValid = 0;
    }
    return restored;
}

S3RE_METHOD(0x005bfba0, framework::COverlaySurface::COverlaySurface);

// The hardware mouse pointer's surface.
framework::COverlaySurface::COverlaySurface() = default;

S3RE_METHOD(0x005bfbc0, framework::COverlaySurface::Create);

// Creates the overlay surface (in video memory) with the given size.
void framework::COverlaySurface::Create(std::uint32_t width, std::uint32_t height) {
    CreateSized(this, width, height, kCapsOverlay | kCapsVideoMemory);
}

S3RE_METHOD(0x005bfc70, framework::COverlaySurface::DDUpdateOverlay);

// Shows, moves or hides the overlay on a destination surface (the screen); retried once after a lost surface.
std::uint32_t framework::COverlaySurface::DDUpdateOverlay(void* sourceRect,
                                                          s3re::game::framework::CSurface* destination,
                                                          void* destinationRect, std::uint32_t flags, void* fx) {
    const auto update = [&](void* destinationInterface) {
        auto* const overlay = createdInterface;
        const std::int32_t hr = overlay->UpdateOverlay(sourceRect, static_cast<ddraw::Surface*>(destinationInterface),
                                                       destinationRect, flags, fx);
        return CheckResult(hr, texts::kDDUpdateOverlay.c_str());
    };
    if (destination == nullptr) {
        std::int32_t hr = update(nullptr);
        if (hr == kSurfaceLost) {
            hr = update(nullptr);
        }
        return static_cast<std::uint32_t>(hr);
    }
    ddraw::Surface* const destinationInterface = destination->GetInterface();
    if (update(destinationInterface) == kSurfaceLost) {
        update(destinationInterface);
    }
    return destinationInterface->Release();
}

S3RE_METHOD(0x005bfc50, framework::COverlaySurface::Hide);

// Hides the overlay (the hardware mouse cursor).
std::uint32_t framework::COverlaySurface::Hide(framework::CSurface* destination) {
    return DDUpdateOverlay(nullptr, destination, nullptr, kOverlayHide, nullptr);
}

S3RE_FUNCTION(0x005bfd60, DirectX_CPalette_Release);

// Releases a palette's DirectDraw palette object (when the surfaces are released).
std::uint32_t DirectX_CPalette_Release(CPalette* palette) {
    std::uint32_t eax = 0;
    if (palette->palette != nullptr) {
        eax = palette->palette->Release();
        palette->palette = nullptr;
    }
    return eax;
}

}  // namespace s3re::game
