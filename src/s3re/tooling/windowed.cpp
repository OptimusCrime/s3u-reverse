// --windowed (S3RE_WINDOWED=1): the game in a window instead of exclusive
// full screen. Tooling for runs with two instances on one machine
// (tools/check_multiplayer.py): in full screen only the instance in front
// owns DirectDraw's exclusive mode, and every surface of the other one is
// lost and cannot be restored (CSurface::DDRestore 0x5bf400 gets
// DDERR_NOEXCLUSIVEMODE and throws CAppNotActiveException), so a dialog
// that the background instance's menus open (e.g. CGameSetupDialog after
// "New Game") throws in its constructor and the menus never get there.
//
// Everything happens at the COM level, below the game's DirectDraw wrapper
// classes, so it works the same for our code and the original's
// (--original): nothing of the game's code changes.
//   - CoCreateInstance (Detours on the API) of CLSID_DirectDraw: the
//     returned IDirectDraw2's vtable is patched (again after Initialize, in
//     case DirectDraw switches it):
//       SetCooperativeLevel -> DDSCL_NORMAL; the game window is subclassed
//         (below) and gets a caption, no topmost;
//       SetDisplayMode -> no mode change: the mode is remembered, the window
//         resized to it (client area) at S3RE_WINDOW_POS, and
//         WM_DISPLAYCHANGE sent as a real mode change would;
//       RestoreDisplayMode -> DD_OK; GetDisplayMode -> the remembered mode
//         (16 bits, RGB 565; 640x480 before the first SetDisplayMode);
//       CreateSurface: a primary surface becomes an off-screen system-memory
//         surface of the mode's size in RGB 565 (the "front"); with a back
//         buffer count a second one (the "back"), kept as the front's
//         private data (IDirectDrawSurface7::SetPrivateData with
//         DDSPD_IUNKNOWNPOINTER, so it lives as long as the front). Other
//         off-screen surfaces get system memory and, without a pixel
//         format of their own, RGB 565 (the desktop's format is 32 bits).
//   - Every surface interface the game gets (CreateSurface, QueryInterface
//     for versions 1 to 3, GetAttachedSurface) has its vtable patched:
//       GetAttachedSurface on a front -> its back (in the caller's version);
//       Flip on a front -> the back copied to the front (Blt), shown;
//       Blt / BltFast into a front, Unlock of a front -> shown.
//     "Shown" = the front copied to the window's client area with GDI
//     (GetDC on the surface, BitBlt).
//   - The window: WM_ACTIVATEAPP with "inactive" is swallowed, so the
//     application stays active when the other instance gets the focus
//     (DirectX::CApplication's active flag, the draw threads' pause); if
//     the window is not in front when DirectDraw is set up, one
//     WM_ACTIVATEAPP "active" is posted. ClipCursor does nothing.
//     DirectInput: in the background the mouse is not acquired, which the
//     console thread's loop handles (DIERR_NOTACQUIRED,
//     console_main_loop.cpp). While another program's window is in front
//     Acquire answers DIERR_OTHERAPPHASPRIO, which the game shows in an
//     error box before the game starts; the answer is DI_OK then
//     (WindowedAcquire), and the loop finds the mouse not acquired.
// Not covered: overlay surfaces (pass through; DirectDraw has no overlays
// in a window), palettes (the game uses 16 bits), video playback's window.
// Activation changes and the patched vtables are logged ("windowed:").
//
// --focus-loss TICK[,MS] (S3RE_FOCUS_LOSS; needs --windowed): what the game
// sees when the player switches to another program and back, without
// touching the desktop's focus. At the first logic step that ends with
// g_gameTick >= TICK (FocusLossIfDue, from the CLogicThread::Step hook) a
// helper thread posts WM_ACTIVATEAPP 0 to the game window (let through this
// once), MS ms later (default 1500) WM_ACTIVATEAPP 1, and once the game's
// window procedure has handled that (the application is active again: its
// SetActive sets the threads' flags before its own) every surface and every
// DirectSound buffer counts as lost, as after a real switch from a
// full-screen game:
//   - surfaces (the patched vtables, also slots IsLost, Lock and Restore):
//     IsLost answers DDERR_SURFACELOST until the surface's Restore is
//     called; Lock, Blt, BltFast and Flip answer DDERR_SURFACELOST once
//     (then the surface counts as restored, so a surface the game does not
//     keep in its drawer's list cannot fail for ever). The game's
//     CSurface::CheckResult then runs CDirectDraw::RestoreLostSurfaces ->
//     CGameDrawer::RestoreSurfaces -> RestoreIfLost -> DDRestore on its
//     surfaces. Which surface is first is up to the draw threads' timing.
//   - DirectSound (GetProcAddress("DirectSoundCreate") through the game's
//     import hands out a wrapper; IDirectSound::CreateSoundBuffer and
//     DuplicateSoundBuffer patch the buffers' vtable): Play and Lock of a
//     buffer (and SetVolume: the primary buffer, when the volume keys
//     change it) answer DSERR_BUFFERLOST once, Restore clears it; the game's
//     CheckResult then restores (CSoundEffectBuffer::Restore,
//     CDirectSoundBuffer::RestoreAll -> CDirectSound::RestoreIfActive ->
//     CSoundData::Restore).
// Logged as "focus-loss:" lines (the first events of each kind, counts).

#include "tooling/windowed.h"

#include "tooling/fault_inject.h"

#include "game/globals.h"
#include "log.h"

#include <windows.h>
#include <ddraw.h>
#include <detours.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>

namespace s3re::tooling {

namespace {

// GUIDs from ddraw.h (defined here so no dxguid.lib is needed).
constexpr GUID kClsidDirectDraw = {0xd7b70ee0, 0x4340, 0x11cf, {0xb0, 0x63, 0x00, 0x20, 0xaf, 0xc2, 0xcd, 0x35}};
constexpr GUID kIidSurface1 = {0x6c14db81, 0xa733, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};
constexpr GUID kIidSurface2 = {0x57805885, 0x6eec, 0x11cf, {0x94, 0x41, 0xa8, 0x23, 0x03, 0xc1, 0x0e, 0x27}};
constexpr GUID kIidSurface3 = {0xda044e00, 0x69b2, 0x11d0, {0xa1, 0xd5, 0x00, 0xaa, 0x00, 0xb8, 0xdf, 0xbb}};
constexpr GUID kIidSurface7 = {0x06675a80, 0x3b9b, 0x11d2, {0xb9, 0x2f, 0x00, 0x60, 0x97, 0x97, 0xea, 0x5b}};
// Our private-data tag on a front surface: its back buffer.
constexpr GUID kBackBufferTag = {0x5c3e0001, 0x7a1d, 0x4b8e, {0x9e, 0x31, 0x53, 0x33, 0x52, 0x45, 0x77, 0x64}};
// --focus-loss: the loss generation a surface was last restored in (a DWORD).
constexpr GUID kRestoredTag = {0x5c3e0002, 0x7a1d, 0x4b8e, {0x9e, 0x31, 0x53, 0x33, 0x52, 0x45, 0x77, 0x64}};

// IDirectDraw2 vtable slots.
constexpr int kDDCreateSurface = 6;
constexpr int kDDGetCaps = 11;
constexpr int kDDGetDisplayMode = 12;
constexpr int kDDInitialize = 18;
constexpr int kDDRestoreDisplayMode = 19;
constexpr int kDDSetCooperativeLevel = 20;
constexpr int kDDSetDisplayMode = 21;
constexpr int kDDSlots = 24;
// IDirectDrawSurface (versions 1 to 3) vtable slots.
constexpr int kSurfQueryInterface = 0;
constexpr int kSurfRelease = 2;
constexpr int kSurfBlt = 5;
constexpr int kSurfBltFast = 7;
constexpr int kSurfFlip = 11;
constexpr int kSurfGetAttachedSurface = 12;
constexpr int kSurfGetDC = 17;
constexpr int kSurfIsLost = 24;
constexpr int kSurfLock = 25;
constexpr int kSurfRestore = 27;
constexpr int kSurfReleaseDC = 26;
constexpr int kSurfUnlock = 32;
constexpr int kSurfSlots = 36;  // version 1 (UpdateOverlayZOrder is the last)
constexpr int kMaxSlots = 36;

constexpr DWORD kVideoMemoryCaps = DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM | DDSCAPS_NONLOCALVIDMEM;

enum class Kind { DirectDraw, Surface };

struct VtablePatch {
    void** vtable = nullptr;
    Kind kind = Kind::DirectDraw;
    GUID iid{};  // the surface interface's version (Surface)
    void* original[kMaxSlots] = {};
};

constexpr int kMaxPatches = 16;
VtablePatch g_patches[kMaxPatches];
std::atomic<int> g_patchCount{0};
CRITICAL_SECTION g_patchLock;
CRITICAL_SECTION g_presentLock;

int g_windowX = 0;
int g_windowY = 0;
char g_windowTitle[128] = "";
HWND g_window = nullptr;
WNDPROC g_gameWindowProc = nullptr;
std::atomic<LONG> g_width{640};
std::atomic<LONG> g_height{480};

// --focus-loss
std::uint32_t g_focusTick = 0;
DWORD g_focusMs = 1500;
bool g_focusConfigured = false;
std::atomic<bool> g_focusStarted{false};
std::atomic<bool> g_letDeactivateThrough{false};
std::atomic<bool> g_reactivating{false};
std::atomic<DWORD> g_lostGeneration{0};  // 0: nothing was ever lost
std::atomic<long> g_lostEvents{0};
std::atomic<long> g_restoreEvents{0};
constexpr long kLoggedEvents = 12;

void LogLostEvent(const char* what, const void* object) {
    const long n = ++g_lostEvents;
    if (n <= kLoggedEvents) {
        S3RE_LOG("focus-loss: %s %p -> lost (event %ld)", what, object, n);
    }
}

void LogRestoreEvent(const char* what, const void* object) {
    const long n = ++g_restoreEvents;
    if (n <= kLoggedEvents) {
        S3RE_LOG("focus-loss: %s %p restored (restore %ld)", what, object, n);
    }
}

using QueryFn = HRESULT(__stdcall*)(void* self, const GUID& iid, void** out);
using ReleaseFn = ULONG(__stdcall*)(void* self);

const VtablePatch* FindPatch(void* object) {
    void** const vtable = *static_cast<void***>(object);
    const int count = g_patchCount.load(std::memory_order_acquire);
    for (int i = 0; i < count; ++i) {
        if (g_patches[i].vtable == vtable) {
            return &g_patches[i];
        }
    }
    return nullptr;
}

template <typename Fn>
Fn Original(void* object, int slot) {
    const VtablePatch* patch = FindPatch(object);
    if (patch != nullptr) {
        return reinterpret_cast<Fn>(patch->original[slot]);
    }
    return reinterpret_cast<Fn>((*static_cast<void***>(object))[slot]);  // not patched: the live entry
}

void EnsurePatched(void* object, Kind kind, const GUID& iid);

// ---------------------------------------------------------------------------
// The display mode, the window
// ---------------------------------------------------------------------------

void FillMode(DDSURFACEDESC* desc) {
    const DWORD size = desc->dwSize;
    std::memset(desc, 0, sizeof(DDSURFACEDESC));
    desc->dwSize = size;
    desc->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_REFRESHRATE;
    desc->dwWidth = static_cast<DWORD>(g_width.load());
    desc->dwHeight = static_cast<DWORD>(g_height.load());
    desc->lPitch = g_width.load() * 2;
    desc->dwRefreshRate = 60;
    desc->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
    desc->ddpfPixelFormat.dwFlags = DDPF_RGB;
    desc->ddpfPixelFormat.dwRGBBitCount = 16;
    desc->ddpfPixelFormat.dwRBitMask = 0xf800;
    desc->ddpfPixelFormat.dwGBitMask = 0x07e0;
    desc->ddpfPixelFormat.dwBBitMask = 0x001f;
}

LRESULT CALLBACK WindowedProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_ACTIVATEAPP && wParam == FALSE) {
        if (!g_letDeactivateThrough.exchange(false)) {
            S3RE_LOG("windowed: WM_ACTIVATEAPP 0 swallowed (the game stays active)");
            return 0;
        }
        S3RE_LOG("focus-loss: WM_ACTIVATEAPP 0 delivered");
    }
    if (message == WM_ACTIVATEAPP && wParam != FALSE && g_reactivating.exchange(false)) {
        S3RE_LOG("focus-loss: WM_ACTIVATEAPP 1 delivered");
        const LRESULT result = CallWindowProcA(g_gameWindowProc, window, message, wParam, lParam);
        const DWORD generation = ++g_lostGeneration;
        S3RE_LOG("focus-loss: every surface and sound buffer is lost now (generation %lu)", generation);
        return result;
    }
    return CallWindowProcA(g_gameWindowProc, window, message, wParam, lParam);
}

void SubclassWindow(HWND window) {
    if (g_gameWindowProc != nullptr || window == nullptr) {
        return;
    }
    g_window = window;
    g_gameWindowProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WindowedProc)));
    S3RE_LOG("windowed: the game window %p subclassed", static_cast<void*>(window));
    if (g_windowTitle[0] != 0) {
        SetWindowTextA(window, g_windowTitle);
    }
    if (GetForegroundWindow() != window) {
        S3RE_LOG("windowed: the window is not in front; posting WM_ACTIVATEAPP 1");
        PostMessageA(window, WM_ACTIVATEAPP, TRUE, 0);
    }
}

void PlaceWindow() {
    if (g_window == nullptr) {
        return;
    }
    constexpr DWORD kStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    SetWindowLongA(g_window, GWL_STYLE, static_cast<LONG>(kStyle | WS_VISIBLE));
    SetWindowLongA(g_window, GWL_EXSTYLE, 0);
    RECT rect{0, 0, g_width.load(), g_height.load()};
    AdjustWindowRectEx(&rect, kStyle, FALSE, 0);
    SetWindowPos(g_window, HWND_NOTOPMOST, g_windowX, g_windowY, rect.right - rect.left, rect.bottom - rect.top,
                 SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

// The front surface's picture into the window's client area.
void Present(void* front) {
    if (g_window == nullptr) {
        return;
    }
    using GetDCFn = HRESULT(__stdcall*)(void* self, HDC* dc);
    using ReleaseDCFn = HRESULT(__stdcall*)(void* self, HDC dc);
    EnterCriticalSection(&g_presentLock);
    HDC surfaceDC = nullptr;
    if (SUCCEEDED(Original<GetDCFn>(front, kSurfGetDC)(front, &surfaceDC))) {
        HDC windowDC = GetDC(g_window);
        if (windowDC != nullptr) {
            BitBlt(windowDC, 0, 0, g_width.load(), g_height.load(), surfaceDC, 0, 0, SRCCOPY);
            ReleaseDC(g_window, windowDC);
        }
        Original<ReleaseDCFn>(front, kSurfReleaseDC)(front, surfaceDC);
    }
    LeaveCriticalSection(&g_presentLock);
}

// ---------------------------------------------------------------------------
// Fronts and their back buffers
// ---------------------------------------------------------------------------

// Reads our tag from `surface`'s private data (shared by all its interface
// versions; IDirectDrawSurface7 has the accessors). False: not a front.
bool ReadTag(void* surface, IUnknown** back) {
    IDirectDrawSurface7* surface7 = nullptr;
    if (FAILED(Original<QueryFn>(surface, kSurfQueryInterface)(surface, kIidSurface7,
                                                               reinterpret_cast<void**>(&surface7)))) {
        return false;
    }
    DWORD size = sizeof(*back);
    const HRESULT hr = surface7->GetPrivateData(kBackBufferTag, back, &size);
    surface7->Release();
    return SUCCEEDED(hr);
}

// The back buffer of a front (an IUnknown of it, not AddRef'd), or null when
// `surface` is not one of our fronts or has no back buffer.
IUnknown* BackOf(void* surface) {
    IUnknown* back = nullptr;
    return ReadTag(surface, &back) ? back : nullptr;
}

// Whether `surface` is one of our fronts (with or without a back buffer).
bool IsFront(void* surface) {
    IUnknown* back = nullptr;
    return ReadTag(surface, &back);
}

// `back` (an interface of the back buffer) in the version of `front`'s interface.
void* BackInVersionOf(void* front, IUnknown* back) {
    const VtablePatch* patch = FindPatch(front);
    void* out = nullptr;
    if (patch == nullptr || FAILED(back->QueryInterface(patch->iid, &out))) {
        return nullptr;
    }
    EnsurePatched(out, Kind::Surface, patch->iid);
    return out;
}

// ---------------------------------------------------------------------------
// --focus-loss: lost surfaces
// ---------------------------------------------------------------------------

DWORD RestoredGeneration(void* surface) {
    IDirectDrawSurface7* surface7 = nullptr;
    if (FAILED(Original<QueryFn>(surface, kSurfQueryInterface)(surface, kIidSurface7,
                                                               reinterpret_cast<void**>(&surface7)))) {
        return g_lostGeneration.load();  // cannot tell: never lost
    }
    DWORD generation = 0;
    DWORD size = sizeof(generation);
    if (FAILED(surface7->GetPrivateData(kRestoredTag, &generation, &size))) {
        generation = 0;
    }
    surface7->Release();
    return generation;
}

void MarkRestored(void* surface) {
    IDirectDrawSurface7* surface7 = nullptr;
    if (FAILED(Original<QueryFn>(surface, kSurfQueryInterface)(surface, kIidSurface7,
                                                               reinterpret_cast<void**>(&surface7)))) {
        return;
    }
    DWORD generation = g_lostGeneration.load();
    surface7->SetPrivateData(kRestoredTag, &generation, sizeof(generation), 0);
    surface7->Release();
}

bool IsSurfaceLost(void* surface) {
    const DWORD generation = g_lostGeneration.load();
    return generation != 0 && RestoredGeneration(surface) < generation;
}

// Lock, Blt, BltFast, Flip on a lost surface: fails once, then the surface
// counts as restored.
bool FailOnceIfLost(void* surface, const char* what) {
    if (!IsSurfaceLost(surface)) {
        return false;
    }
    MarkRestored(surface);
    LogLostEvent(what, surface);
    return true;
}

// ---------------------------------------------------------------------------
// IDirectDrawSurface (1..3) replacements
// ---------------------------------------------------------------------------

HRESULT __stdcall SurfQueryInterface(void* self, const GUID& iid, void** out) {
    const HRESULT hr = Original<QueryFn>(self, kSurfQueryInterface)(self, iid, out);
    if (SUCCEEDED(hr) && out != nullptr && *out != nullptr &&
        (IsEqualGUID(iid, kIidSurface1) || IsEqualGUID(iid, kIidSurface2) || IsEqualGUID(iid, kIidSurface3))) {
        EnsurePatched(*out, Kind::Surface, iid);
    }
    return hr;
}

HRESULT __stdcall SurfBlt(void* self, RECT* dst, void* src, RECT* srcRect, DWORD flags, DDBLTFX* fx) {
    if (FailOnceIfLost(self, "Blt")) {
        return DDERR_SURFACELOST;
    }
    using Fn = HRESULT(__stdcall*)(void*, RECT*, void*, RECT*, DWORD, DDBLTFX*);
    const HRESULT hr = Original<Fn>(self, kSurfBlt)(self, dst, src, srcRect, flags, fx);
    if (SUCCEEDED(hr) && IsFront(self)) {
        Present(self);
    }
    return hr;
}

HRESULT __stdcall SurfBltFast(void* self, DWORD x, DWORD y, void* src, RECT* srcRect, DWORD flags) {
    if (FailOnceIfLost(self, "BltFast")) {
        return DDERR_SURFACELOST;
    }
    using Fn = HRESULT(__stdcall*)(void*, DWORD, DWORD, void*, RECT*, DWORD);
    const HRESULT hr = Original<Fn>(self, kSurfBltFast)(self, x, y, src, srcRect, flags);
    if (SUCCEEDED(hr) && IsFront(self)) {
        Present(self);
    }
    return hr;
}

HRESULT __stdcall SurfFlip(void* self, void* target, DWORD flags) {
    if (FailOnceIfLost(self, "Flip")) {
        return DDERR_SURFACELOST;
    }
    IUnknown* const back = BackOf(self);
    if (back == nullptr) {
        using Fn = HRESULT(__stdcall*)(void*, void*, DWORD);
        return Original<Fn>(self, kSurfFlip)(self, target, flags);
    }
    void* const source = BackInVersionOf(self, back);
    if (source != nullptr) {
        using BltFn = HRESULT(__stdcall*)(void*, RECT*, void*, RECT*, DWORD, DDBLTFX*);
        Original<BltFn>(self, kSurfBlt)(self, nullptr, source, nullptr, DDBLT_WAIT, nullptr);
        Original<ReleaseFn>(source, kSurfRelease)(source);
    }
    Present(self);
    return DD_OK;
}

HRESULT __stdcall SurfGetAttachedSurface(void* self, DDSCAPS* caps, void** out) {
    IUnknown* const back = BackOf(self);
    if (back != nullptr) {
        void* const attached = BackInVersionOf(self, back);
        if (attached == nullptr) {
            return DDERR_NOTFOUND;
        }
        *out = attached;  // AddRef'd by its QueryInterface, as GetAttachedSurface does
        return DD_OK;
    }
    using Fn = HRESULT(__stdcall*)(void*, DDSCAPS*, void**);
    const HRESULT hr = Original<Fn>(self, kSurfGetAttachedSurface)(self, caps, out);
    const VtablePatch* patch = FindPatch(self);
    if (SUCCEEDED(hr) && patch != nullptr && *out != nullptr) {
        EnsurePatched(*out, Kind::Surface, patch->iid);
    }
    return hr;
}

HRESULT __stdcall SurfIsLost(void* self) {
    if (IsSurfaceLost(self)) {
        return DDERR_SURFACELOST;
    }
    using Fn = HRESULT(__stdcall*)(void*);
    return Original<Fn>(self, kSurfIsLost)(self);
}

HRESULT __stdcall SurfLock(void* self, RECT* rect, DDSURFACEDESC* desc, DWORD flags, HANDLE event) {
    if (FailOnceIfLost(self, "Lock")) {
        return DDERR_SURFACELOST;
    }
    using Fn = HRESULT(__stdcall*)(void*, RECT*, DDSURFACEDESC*, DWORD, HANDLE);
    const HRESULT hr = Original<Fn>(self, kSurfLock)(self, rect, desc, flags, event);
    if (SUCCEEDED(hr) && desc != nullptr && PixelFormatFault() && IsFront(self)) {
        // --fault dd-pixel-format: a 16-bit format that is neither RGB 565
        // nor 555 (the surface itself stays 565).
        static std::atomic<bool> logged{false};
        if (!logged.exchange(true)) {
            S3RE_LOG("fault: Lock of the front surface reports RGB 444 (and every later one)");
        }
        desc->ddpfPixelFormat.dwRBitMask = 0x0f00;
        desc->ddpfPixelFormat.dwGBitMask = 0x00f0;
        desc->ddpfPixelFormat.dwBBitMask = 0x000f;
    }
    return hr;
}

HRESULT __stdcall SurfRestore(void* self) {
    const bool wasLost = IsSurfaceLost(self);
    using Fn = HRESULT(__stdcall*)(void*);
    if (wasLost && TakeRestoreFault()) {
        // --fault dd-restore: this restore of a lost surface fails as in a
        // full-screen game without the exclusive mode; the next one works.
        S3RE_LOG("fault: Restore of a lost surface -> DDERR_NOEXCLUSIVEMODE");
        return DDERR_NOEXCLUSIVEMODE;
    }
    const HRESULT hr = Original<Fn>(self, kSurfRestore)(self);
    if (wasLost) {
        MarkRestored(self);
        LogRestoreEvent("surface", self);
        return DD_OK;
    }
    return hr;
}

HRESULT __stdcall SurfUnlock(void* self, void* data) {
    using Fn = HRESULT(__stdcall*)(void*, void*);
    const HRESULT hr = Original<Fn>(self, kSurfUnlock)(self, data);
    if (SUCCEEDED(hr) && IsFront(self)) {
        Present(self);
    }
    return hr;
}

// ---------------------------------------------------------------------------
// IDirectDraw2 replacements
// ---------------------------------------------------------------------------

using CreateSurfaceFn = HRESULT(__stdcall*)(void* self, DDSURFACEDESC* desc, void** out, IUnknown* outer);

HRESULT CreatePlain(void* directDraw, void** out) {
    DDSURFACEDESC desc{};
    desc.dwSize = sizeof(desc);
    FillMode(&desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
    desc.lPitch = 0;
    desc.dwRefreshRate = 0;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    return Original<CreateSurfaceFn>(directDraw, kDDCreateSurface)(directDraw, &desc, out, nullptr);
}

HRESULT CreateFront(void* directDraw, const DDSURFACEDESC* asked, void** out) {
    void* front = nullptr;
    HRESULT hr = CreatePlain(directDraw, &front);
    if (FAILED(hr)) {
        S3RE_LOG("windowed: the front surface could not be made (0x%08lx)", static_cast<unsigned long>(hr));
        return hr;
    }
    const DWORD backBuffers = (asked->dwFlags & DDSD_BACKBUFFERCOUNT) != 0 ? asked->dwBackBufferCount : 0;
    IDirectDrawSurface7* surface7 = nullptr;
    hr = Original<QueryFn>(front, kSurfQueryInterface)(front, kIidSurface7, reinterpret_cast<void**>(&surface7));
    if (SUCCEEDED(hr)) {
        void* back = nullptr;
        if (backBuffers > 0 && SUCCEEDED(CreatePlain(directDraw, &back))) {
            // The private data holds a reference (DDSPD_IUNKNOWNPOINTER): the
            // back buffer lives as long as the front, like a flip chain's.
            surface7->SetPrivateData(kBackBufferTag, back, sizeof(back), DDSPD_IUNKNOWNPOINTER);
            Original<ReleaseFn>(back, kSurfRelease)(back);
        } else {
            void* none = nullptr;
            surface7->SetPrivateData(kBackBufferTag, &none, sizeof(none), 0);
        }
        surface7->Release();
    } else {
        S3RE_LOG("windowed: no IDirectDrawSurface7 on the front (0x%08lx)", static_cast<unsigned long>(hr));
    }
    S3RE_LOG("windowed: primary surface -> %ldx%ld system-memory front, %lu back buffer(s)",
             g_width.load(), g_height.load(), backBuffers);
    *out = front;
    return DD_OK;
}

HRESULT __stdcall DDCreateSurface(void* self, DDSURFACEDESC* desc, void** out, IUnknown* outer) {
    const DWORD caps = (desc->dwFlags & DDSD_CAPS) != 0 ? desc->ddsCaps.dwCaps : 0;
    HRESULT hr;
    if ((caps & DDSCAPS_PRIMARYSURFACE) != 0) {
        hr = CreateFront(self, desc, out);
    } else if ((caps & DDSCAPS_OVERLAY) != 0) {
        hr = Original<CreateSurfaceFn>(self, kDDCreateSurface)(self, desc, out, outer);
    } else {
        DDSURFACEDESC copy = *desc;
        if ((copy.dwFlags & DDSD_PIXELFORMAT) == 0) {
            DDSURFACEDESC mode{};
            mode.dwSize = sizeof(mode);
            FillMode(&mode);
            copy.dwFlags |= DDSD_PIXELFORMAT;
            copy.ddpfPixelFormat = mode.ddpfPixelFormat;
        }
        copy.dwFlags |= DDSD_CAPS;
        copy.ddsCaps.dwCaps = (copy.ddsCaps.dwCaps & ~kVideoMemoryCaps) | DDSCAPS_SYSTEMMEMORY;
        if ((copy.ddsCaps.dwCaps & (DDSCAPS_OFFSCREENPLAIN | DDSCAPS_TEXTURE)) == 0) {
            copy.ddsCaps.dwCaps |= DDSCAPS_OFFSCREENPLAIN;
        }
        hr = Original<CreateSurfaceFn>(self, kDDCreateSurface)(self, &copy, out, outer);
    }
    if (SUCCEEDED(hr) && out != nullptr && *out != nullptr) {
        EnsurePatched(*out, Kind::Surface, kIidSurface1);
        if (g_lostGeneration.load() != 0) {
            MarkRestored(*out);
        }
    }
    return hr;
}

// --fault dd-overlay-caps: the driver caps claim what CMouseSurface::
// IsOverlaySupported 0x469470 asks for (an overlay, one visible, no
// alignment or stretch limits, source colour keys on overlays); creating the
// overlay then fails in DirectDraw itself.
HRESULT __stdcall DDGetCaps(void* self, DDCAPS* driver, DDCAPS* hel) {
    using Fn = HRESULT(__stdcall*)(void*, DDCAPS*, DDCAPS*);
    const HRESULT hr = Original<Fn>(self, kDDGetCaps)(self, driver, hel);
    if (SUCCEEDED(hr) && driver != nullptr && OverlayCapsFault()) {
        S3RE_LOG("fault: GetCaps claims overlay support (caps 0x%lx -> overlay)", driver->dwCaps);
        driver->dwCaps = (driver->dwCaps | DDCAPS_OVERLAY) &
                         ~static_cast<DWORD>(DDCAPS_ALIGNBOUNDARYDEST | DDCAPS_ALIGNSIZEDEST | DDCAPS_ALIGNBOUNDARYSRC |
                                             DDCAPS_ALIGNSIZESRC | DDCAPS_OVERLAYSTRETCH);
        driver->dwMaxVisibleOverlays = 1;
        driver->dwCKeyCaps |= DDCKEYCAPS_SRCOVERLAY;
    }
    return hr;
}

HRESULT __stdcall DDGetDisplayMode(void* /*self*/, DDSURFACEDESC* desc) {
    FillMode(desc);
    return DD_OK;
}

HRESULT __stdcall DDInitialize(void* self, GUID* device) {
    using Fn = HRESULT(__stdcall*)(void*, GUID*);
    void* const before = *static_cast<void**>(self);
    const HRESULT hr = Original<Fn>(self, kDDInitialize)(self, device);
    if (*static_cast<void**>(self) != before) {
        S3RE_LOG("windowed: IDirectDraw2::Initialize changed the vtable %p -> %p", before, *static_cast<void**>(self));
    }
    EnsurePatched(self, Kind::DirectDraw, GUID{});  // in case Initialize switched the vtable
    return hr;
}

HRESULT __stdcall DDRestoreDisplayMode(void* /*self*/) { return DD_OK; }

HRESULT __stdcall DDSetCooperativeLevel(void* self, HWND window, DWORD flags) {
    using Fn = HRESULT(__stdcall*)(void*, HWND, DWORD);
    S3RE_LOG("windowed: SetCooperativeLevel(0x%lx) -> DDSCL_NORMAL", flags);
    SubclassWindow(window);
    PlaceWindow();
    return Original<Fn>(self, kDDSetCooperativeLevel)(self, window, DDSCL_NORMAL);
}

HRESULT __stdcall DDSetDisplayMode(void* /*self*/, DWORD width, DWORD height, DWORD bits, DWORD /*refresh*/,
                                   DWORD /*flags*/) {
    if (TakeDisplayModeFault()) {
        S3RE_LOG("fault: SetDisplayMode %lux%lux%lu -> DDERR_UNSUPPORTED", width, height, bits);
        return DDERR_UNSUPPORTED;
    }
    S3RE_LOG("windowed: SetDisplayMode %lux%lux%lu (no mode change; the window is resized)", width, height, bits);
    g_width = static_cast<LONG>(width);
    g_height = static_cast<LONG>(height);
    PlaceWindow();
    if (g_window != nullptr) {
        SendMessageA(g_window, WM_DISPLAYCHANGE, bits, MAKELPARAM(width, height));
    }
    return DD_OK;
}

// ---------------------------------------------------------------------------
// Patching
// ---------------------------------------------------------------------------

struct SlotReplacement {
    int slot;
    void* function;
};

const SlotReplacement kDirectDrawReplacements[] = {
    {kDDCreateSurface, reinterpret_cast<void*>(&DDCreateSurface)},
    {kDDGetCaps, reinterpret_cast<void*>(&DDGetCaps)},
    {kDDGetDisplayMode, reinterpret_cast<void*>(&DDGetDisplayMode)},
    {kDDInitialize, reinterpret_cast<void*>(&DDInitialize)},
    {kDDRestoreDisplayMode, reinterpret_cast<void*>(&DDRestoreDisplayMode)},
    {kDDSetCooperativeLevel, reinterpret_cast<void*>(&DDSetCooperativeLevel)},
    {kDDSetDisplayMode, reinterpret_cast<void*>(&DDSetDisplayMode)},
};
const SlotReplacement kSurfaceReplacements[] = {
    {kSurfQueryInterface, reinterpret_cast<void*>(&SurfQueryInterface)},
    {kSurfBlt, reinterpret_cast<void*>(&SurfBlt)},
    {kSurfBltFast, reinterpret_cast<void*>(&SurfBltFast)},
    {kSurfFlip, reinterpret_cast<void*>(&SurfFlip)},
    {kSurfGetAttachedSurface, reinterpret_cast<void*>(&SurfGetAttachedSurface)},
    {kSurfUnlock, reinterpret_cast<void*>(&SurfUnlock)},
    {kSurfIsLost, reinterpret_cast<void*>(&SurfIsLost)},
    {kSurfLock, reinterpret_cast<void*>(&SurfLock)},
    {kSurfRestore, reinterpret_cast<void*>(&SurfRestore)},
};

template <std::size_t N>
bool IsApplied(void** vtable, const SlotReplacement (&replacements)[N]) {
    for (const SlotReplacement& r : replacements) {
        if (vtable[r.slot] != r.function) {
            return false;
        }
    }
    return true;
}

// Writes our functions into the vtable; an entry that is not ours (a new
// vtable, or one DirectDraw rewrote: ddraw.dll is unloaded and loaded again
// at the same address when its last object goes) becomes the original.
template <std::size_t N>
void Apply(VtablePatch& patch, const SlotReplacement (&replacements)[N]) {
    const SIZE_T bytes = (patch.kind == Kind::DirectDraw ? kDDSlots : kSurfSlots) * sizeof(void*);
    DWORD oldProtect = 0;
    if (!VirtualProtect(patch.vtable, bytes, PAGE_READWRITE, &oldProtect)) {
        S3RE_LOG("windowed: VirtualProtect of the vtable %p failed (%lu)", static_cast<void*>(patch.vtable),
                 GetLastError());
        return;
    }
    for (const SlotReplacement& r : replacements) {
        if (patch.vtable[r.slot] != r.function) {
            patch.original[r.slot] = patch.vtable[r.slot];
            patch.vtable[r.slot] = r.function;
        }
    }
    VirtualProtect(patch.vtable, bytes, oldProtect, &oldProtect);
}

bool IsApplied(const VtablePatch& patch) {
    return patch.kind == Kind::DirectDraw ? IsApplied(patch.vtable, kDirectDrawReplacements)
                                          : IsApplied(patch.vtable, kSurfaceReplacements);
}

void EnsurePatched(void* object, Kind kind, const GUID& iid) {
    if (object == nullptr) {
        return;
    }
    const VtablePatch* found = FindPatch(object);
    if (found != nullptr && IsApplied(*found)) {
        return;
    }
    EnterCriticalSection(&g_patchLock);
    void** const vtable = *static_cast<void***>(object);
    VtablePatch* patch = const_cast<VtablePatch*>(FindPatch(object));
    const bool known = patch != nullptr;
    if (patch == nullptr && g_patchCount.load() < kMaxPatches) {
        patch = &g_patches[g_patchCount.load()];
        patch->vtable = vtable;
        patch->kind = kind;
        patch->iid = iid;
        std::memcpy(patch->original, vtable, (kind == Kind::DirectDraw ? kDDSlots : kSurfSlots) * sizeof(void*));
        g_patchCount.store(g_patchCount.load() + 1, std::memory_order_release);
    }
    if (patch != nullptr && !IsApplied(*patch)) {
        if (patch->kind == Kind::DirectDraw) {
            Apply(*patch, kDirectDrawReplacements);
        } else {
            Apply(*patch, kSurfaceReplacements);
        }
        S3RE_LOG("windowed: %s the %s vtable %p", known ? "patched again" : "patched",
                 patch->kind == Kind::DirectDraw ? "IDirectDraw2" : "surface", static_cast<void*>(vtable));
    }
    LeaveCriticalSection(&g_patchLock);
}

// ---------------------------------------------------------------------------
// --focus-loss: lost DirectSound buffers
// ---------------------------------------------------------------------------

// IDirectSound / IDirectSoundBuffer vtable slots (dsound.h).
constexpr int kDSCreateSoundBuffer = 3;
constexpr int kDSDuplicateSoundBuffer = 5;
constexpr int kDSSlots = 11;
constexpr int kBufLock = 11;
constexpr int kBufPlay = 12;
constexpr int kBufSetVolume = 15;
constexpr int kBufRestore = 20;
constexpr int kBufSlots = 21;

constexpr HRESULT kDsErrBufferLost = static_cast<HRESULT>(0x88780096);  // DSERR_BUFFERLOST

struct SoundPatch {
    void** vtable = nullptr;
    void* original[kBufSlots] = {};
};
constexpr int kMaxSoundPatches = 8;
SoundPatch g_soundPatches[kMaxSoundPatches];
int g_soundPatchCount = 0;
CRITICAL_SECTION g_soundLock;
std::map<void*, DWORD>* g_bufferRestored = nullptr;  // buffer -> the generation it was restored in

using GetProcAddressFn = void*(__stdcall*)(void* module, const char* name);
GetProcAddressFn g_soundRealGetProcAddress = nullptr;
using DirectSoundCreateFn = HRESULT(__stdcall*)(const GUID* device, void** sound, IUnknown* outer);
DirectSoundCreateFn g_realDirectSoundCreate = nullptr;

void* SoundOriginal(void* object, int slot) {
    void** const vtable = *static_cast<void***>(object);
    EnterCriticalSection(&g_soundLock);
    void* result = vtable[slot];
    for (int i = 0; i < g_soundPatchCount; ++i) {
        if (g_soundPatches[i].vtable == vtable) {
            result = g_soundPatches[i].original[slot];
            break;
        }
    }
    LeaveCriticalSection(&g_soundLock);
    return result;
}

void PatchSoundVtable(void* object, const int* slots, void* const* functions, int count, int size) {
    void** const vtable = *static_cast<void***>(object);
    EnterCriticalSection(&g_soundLock);
    SoundPatch* patch = nullptr;
    for (int i = 0; i < g_soundPatchCount; ++i) {
        if (g_soundPatches[i].vtable == vtable) patch = &g_soundPatches[i];
    }
    if (patch == nullptr && g_soundPatchCount < kMaxSoundPatches) {
        patch = &g_soundPatches[g_soundPatchCount++];
        patch->vtable = vtable;
        std::memcpy(patch->original, vtable, static_cast<std::size_t>(size) * sizeof(void*));
    }
    if (patch != nullptr) {
        DWORD oldProtect = 0;
        if (VirtualProtect(vtable, static_cast<SIZE_T>(size) * sizeof(void*), PAGE_READWRITE, &oldProtect)) {
            for (int i = 0; i < count; ++i) {
                if (vtable[slots[i]] != functions[i]) {
                    patch->original[slots[i]] = vtable[slots[i]];
                    vtable[slots[i]] = functions[i];
                }
            }
            VirtualProtect(vtable, static_cast<SIZE_T>(size) * sizeof(void*), oldProtect, &oldProtect);
        }
    }
    LeaveCriticalSection(&g_soundLock);
}

void NoteNewBuffer(void* buffer);

bool BufferFailOnceIfLost(void* buffer, const char* what) {
    const DWORD generation = g_lostGeneration.load();
    if (generation == 0) {
        return false;
    }
    EnterCriticalSection(&g_soundLock);
    DWORD& restored = (*g_bufferRestored)[buffer];
    const bool lost = restored < generation;
    if (lost) restored = generation;
    LeaveCriticalSection(&g_soundLock);
    if (lost) LogLostEvent(what, buffer);
    return lost;
}

HRESULT __stdcall BufLock(void* self, DWORD offset, DWORD bytes, void** p1, DWORD* n1, void** p2, DWORD* n2,
                          DWORD flags) {
    if (BufferFailOnceIfLost(self, "sound buffer Lock")) {
        return kDsErrBufferLost;
    }
    using Fn = HRESULT(__stdcall*)(void*, DWORD, DWORD, void**, DWORD*, void**, DWORD*, DWORD);
    return reinterpret_cast<Fn>(SoundOriginal(self, kBufLock))(self, offset, bytes, p1, n1, p2, n2, flags);
}

HRESULT __stdcall BufPlay(void* self, DWORD reserved, DWORD priority, DWORD flags) {
    if (BufferFailOnceIfLost(self, "sound buffer Play")) {
        return kDsErrBufferLost;
    }
    using Fn = HRESULT(__stdcall*)(void*, DWORD, DWORD, DWORD);
    return reinterpret_cast<Fn>(SoundOriginal(self, kBufPlay))(self, reserved, priority, flags);
}

HRESULT __stdcall BufSetVolume(void* self, LONG volume) {
    if (BufferFailOnceIfLost(self, "sound buffer SetVolume")) {
        return kDsErrBufferLost;
    }
    using Fn = HRESULT(__stdcall*)(void*, LONG);
    return reinterpret_cast<Fn>(SoundOriginal(self, kBufSetVolume))(self, volume);
}

HRESULT __stdcall BufRestore(void* self) {
    const DWORD generation = g_lostGeneration.load();
    bool wasLost = false;
    if (generation != 0) {
        EnterCriticalSection(&g_soundLock);
        DWORD& restored = (*g_bufferRestored)[self];
        wasLost = restored < generation;
        restored = generation;
        LeaveCriticalSection(&g_soundLock);
    }
    using Fn = HRESULT(__stdcall*)(void*);
    const HRESULT hr = reinterpret_cast<Fn>(SoundOriginal(self, kBufRestore))(self);
    if (wasLost) {
        LogRestoreEvent("sound buffer", self);
        return S_OK;  // DS_OK
    }
    return hr;
}

void NoteNewBuffer(void* buffer) {
    static const int kSlots[] = {kBufLock, kBufPlay, kBufSetVolume, kBufRestore};
    static void* const kFunctions[] = {reinterpret_cast<void*>(&BufLock), reinterpret_cast<void*>(&BufPlay),
                                       reinterpret_cast<void*>(&BufSetVolume), reinterpret_cast<void*>(&BufRestore)};
    PatchSoundVtable(buffer, kSlots, kFunctions, 4, kBufSlots);
    EnterCriticalSection(&g_soundLock);
    (*g_bufferRestored)[buffer] = g_lostGeneration.load();
    LeaveCriticalSection(&g_soundLock);
}

HRESULT __stdcall DSCreateSoundBuffer(void* self, const void* desc, void** out, IUnknown* outer) {
    using Fn = HRESULT(__stdcall*)(void*, const void*, void**, IUnknown*);
    const HRESULT hr = reinterpret_cast<Fn>(SoundOriginal(self, kDSCreateSoundBuffer))(self, desc, out, outer);
    if (SUCCEEDED(hr) && out != nullptr && *out != nullptr) {
        NoteNewBuffer(*out);
    }
    return hr;
}

HRESULT __stdcall DSDuplicateSoundBuffer(void* self, void* original, void** out) {
    using Fn = HRESULT(__stdcall*)(void*, void*, void**);
    const HRESULT hr = reinterpret_cast<Fn>(SoundOriginal(self, kDSDuplicateSoundBuffer))(self, original, out);
    if (SUCCEEDED(hr) && out != nullptr && *out != nullptr) {
        NoteNewBuffer(*out);
    }
    return hr;
}

HRESULT __stdcall FocusDirectSoundCreate(const GUID* device, void** sound, IUnknown* outer) {
    const HRESULT hr = g_realDirectSoundCreate(device, sound, outer);
    if (SUCCEEDED(hr) && sound != nullptr && *sound != nullptr) {
        static const int kSlots[] = {kDSCreateSoundBuffer, kDSDuplicateSoundBuffer};
        static void* const kFunctions[] = {reinterpret_cast<void*>(&DSCreateSoundBuffer),
                                           reinterpret_cast<void*>(&DSDuplicateSoundBuffer)};
        PatchSoundVtable(*sound, kSlots, kFunctions, 2, kDSSlots);
        S3RE_LOG("focus-loss: IDirectSound %p patched (lost buffers)", *sound);
    }
    return hr;
}

void* __stdcall FocusGetProcAddress(void* module, const char* name) {
    void* const result = g_soundRealGetProcAddress(module, name);
    if (result != nullptr && (reinterpret_cast<std::uintptr_t>(name) >> 16) != 0 &&
        std::strcmp(name, "DirectSoundCreate") == 0) {
        g_realDirectSoundCreate = reinterpret_cast<DirectSoundCreateFn>(result);
        return reinterpret_cast<void*>(&FocusDirectSoundCreate);
    }
    return result;
}

DWORD WINAPI FocusLossThread(void*) {
    HWND window = g_window;
    if (window == nullptr) {
        S3RE_LOG("focus-loss: no game window");
        return 0;
    }
    g_letDeactivateThrough = true;
    S3RE_LOG("focus-loss: posting WM_ACTIVATEAPP 0");
    PostMessageA(window, WM_ACTIVATEAPP, FALSE, 0);
    Sleep(g_focusMs);
    g_reactivating = true;
    S3RE_LOG("focus-loss: posting WM_ACTIVATEAPP 1 after %lu ms", g_focusMs);
    PostMessageA(window, WM_ACTIVATEAPP, TRUE, 0);
    Sleep(10000);
    S3RE_LOG("focus-loss: 10 s after the activation: %ld lost events, %ld restores", g_lostEvents.load(),
             g_restoreEvents.load());
    return 0;
}

// ---------------------------------------------------------------------------
// API detours
// ---------------------------------------------------------------------------

using CoCreateInstanceFn = HRESULT(STDAPICALLTYPE*)(REFCLSID clsid, LPUNKNOWN outer, DWORD context, REFIID iid,
                                                    LPVOID* out);
CoCreateInstanceFn g_trueCoCreateInstance = nullptr;
using ClipCursorFn = BOOL(WINAPI*)(const RECT* rect);
ClipCursorFn g_trueClipCursor = nullptr;

// IDirectInputDevice::Acquire of the system's DirectInput. Detoured rather
// than patched in a vtable: the device is only made after DirectDraw.
using AcquireFn = HRESULT(STDMETHODCALLTYPE*)(void* device);
AcquireFn g_trueAcquire = nullptr;
std::atomic<long> g_refusedAcquires{0};

HRESULT STDMETHODCALLTYPE WindowedAcquire(void* device) {
    constexpr HRESULT kOtherApplicationHasPriority = E_ACCESSDENIED;  // DIERR_OTHERAPPHASPRIO
    const HRESULT hr = g_trueAcquire(device);
    if (hr != kOtherApplicationHasPriority) {
        return hr;
    }
    if (g_refusedAcquires++ == 0) {
        S3RE_LOG("windowed: another window is in front: the mouse is not acquired");
    }
    return S_OK;
}

// Finds Acquire through a mouse device of our own and detours it, once.
void DetourAcquire() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    constexpr GUID kSystemMouse = {0x6f1d2b60, 0xd5a0, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};
    constexpr DWORD kDirectInputVersion = 0x300;  // as the game asks for
    constexpr int kRelease = 2, kCreateDevice = 3, kAcquire = 7;
    using CreateFn = HRESULT(WINAPI*)(HINSTANCE instance, DWORD version, void** out, IUnknown* outer);
    using CreateDeviceFn = HRESULT(STDMETHODCALLTYPE*)(void* self, const GUID& device, void** out, IUnknown* outer);
    using ReleaseFn = ULONG(STDMETHODCALLTYPE*)(void* self);
    const auto slot = [](void* object, int index) { return (*static_cast<void***>(object))[index]; };
    HMODULE library = LoadLibraryA("dinput.dll");
    const auto create =
        library != nullptr ? reinterpret_cast<CreateFn>(GetProcAddress(library, "DirectInputCreateA")) : nullptr;
    void* input = nullptr;
    void* mouse = nullptr;
    if (create == nullptr || FAILED(create(GetModuleHandleA(nullptr), kDirectInputVersion, &input, nullptr))) {
        S3RE_LOG("windowed: no DirectInput; Acquire is left alone");
        return;
    }
    LONG error = -1;
    if (SUCCEEDED(reinterpret_cast<CreateDeviceFn>(slot(input, kCreateDevice))(input, kSystemMouse, &mouse, nullptr))) {
        g_trueAcquire = reinterpret_cast<AcquireFn>(slot(mouse, kAcquire));
        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        DetourAttach(reinterpret_cast<void**>(&g_trueAcquire), reinterpret_cast<void*>(&WindowedAcquire));
        error = DetourTransactionCommit();
        reinterpret_cast<ReleaseFn>(slot(mouse, kRelease))(mouse);
    }
    reinterpret_cast<ReleaseFn>(slot(input, kRelease))(input);
    S3RE_LOG("windowed: IDirectInputDevice::Acquire detoured (%ld)", error);
}

HRESULT STDAPICALLTYPE WindowedCoCreateInstance(REFCLSID clsid, LPUNKNOWN outer, DWORD context, REFIID iid,
                                                LPVOID* out) {
    const HRESULT hr = g_trueCoCreateInstance(clsid, outer, context, iid, out);
    if (SUCCEEDED(hr) && IsEqualGUID(clsid, kClsidDirectDraw) && out != nullptr && *out != nullptr) {
        EnsurePatched(*out, Kind::DirectDraw, GUID{});
        DetourAcquire();
    }
    return hr;
}

BOOL WINAPI WindowedClipCursor(const RECT* /*rect*/) { return TRUE; }

}  // namespace

void FocusLossIfDue() {
    if (!g_focusConfigured || g_focusStarted.load() || game::g_gameTick < g_focusTick) {
        return;
    }
    g_focusStarted = true;
    S3RE_LOG("focus-loss: tick %lu", static_cast<unsigned long>(game::g_gameTick));
    HANDLE thread = CreateThread(nullptr, 0, &FocusLossThread, nullptr, 0, nullptr);
    if (thread != nullptr) CloseHandle(thread);
}

void PatchDirectDraw(void* directDraw) {
    if (g_trueClipCursor != nullptr) {  // --windowed is installed
        EnsurePatched(directDraw, Kind::DirectDraw, GUID{});
    }
}

void InstallWindowedMode() {
    char value[160] = {};
    if (GetEnvironmentVariableA("S3RE_WINDOWED", value, sizeof(value)) == 0 || std::strcmp(value, "1") != 0) {
        return;
    }
    if (GetEnvironmentVariableA("S3RE_WINDOW_POS", value, sizeof(value)) > 0) {
        char* end = nullptr;
        g_windowX = static_cast<int>(std::strtol(value, &end, 10));
        if (end != nullptr && *end == ',') {
            g_windowY = static_cast<int>(std::strtol(end + 1, nullptr, 10));
        }
    }
    GetEnvironmentVariableA("S3RE_WINDOW_TITLE", g_windowTitle, sizeof(g_windowTitle));
    InitializeCriticalSection(&g_patchLock);
    InitializeCriticalSection(&g_presentLock);
    HMODULE combase = GetModuleHandleA("combase.dll");
    HMODULE ole32 = GetModuleHandleA("ole32.dll");
    g_trueCoCreateInstance = reinterpret_cast<CoCreateInstanceFn>(
        GetProcAddress(combase != nullptr ? combase : ole32, "CoCreateInstance"));
    g_trueClipCursor = reinterpret_cast<ClipCursorFn>(GetProcAddress(GetModuleHandleA("user32.dll"), "ClipCursor"));
    if (g_trueCoCreateInstance == nullptr || g_trueClipCursor == nullptr) {
        S3RE_LOG("windowed: CoCreateInstance or ClipCursor not found; full screen as usual");
        return;
    }
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(reinterpret_cast<void**>(&g_trueCoCreateInstance), reinterpret_cast<void*>(&WindowedCoCreateInstance));
    DetourAttach(reinterpret_cast<void**>(&g_trueClipCursor), reinterpret_cast<void*>(&WindowedClipCursor));
    const LONG error = DetourTransactionCommit();
    S3RE_LOG("windowed: the game runs in a window at %d,%d (detours: %ld)", g_windowX, g_windowY, error);

    if (GetEnvironmentVariableA("S3RE_FOCUS_LOSS", value, sizeof(value)) > 0) {
        char* end = nullptr;
        g_focusTick = static_cast<std::uint32_t>(std::strtoul(value, &end, 10));
        if (end != nullptr && *end == ',') {
            g_focusMs = static_cast<DWORD>(std::strtoul(end + 1, nullptr, 10));
        }
        g_focusConfigured = true;
        InitializeCriticalSection(&g_soundLock);
        g_bufferRestored = new std::map<void*, DWORD>();
        DWORD old = 0;
        auto& slot = game::g_importGetProcAddress.get();
        VirtualProtect(&slot, sizeof(slot), PAGE_READWRITE, &old);
        g_soundRealGetProcAddress = slot;
        slot = &FocusGetProcAddress;
        VirtualProtect(&slot, sizeof(slot), old, &old);
        S3RE_LOG("focus-loss: at tick %lu for %lu ms", static_cast<unsigned long>(g_focusTick), g_focusMs);
    }
}

}  // namespace s3re::tooling
