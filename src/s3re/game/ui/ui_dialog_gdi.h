#pragma once

// Shared pieces of the GDI text code of Dirk\dialog.cpp (wip/dialog-r10:
// ui_text_draws.cpp, ui_dialog_fonts.cpp, ui_edit_text.cpp).
//
// Error checks: every GDI call of this code is wrapped in the framework's
// VERIFY macro: when the expression is false it builds an empty
// std::string message (from "" 0x7a7868 through two temporaries that never
// allocate) and calls Win32::ThrowWin32Error (0x610de0; fastcall: ECX = the
// expression text, EDX = the source file, stack: line, GetLastError(),
// const std::string* message), which throws a Win32::CHResult and never
// returns. The message's allocator byte (copied into the exception's
// location string) is the low byte of one of the function's arguments,
// whose stack slot the compiler reused, or an uninitialized stack byte
// (ours 0). Should ThrowWin32Error ever return (a test stub), the original
// destroys the message and goes on; so does ours.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(framework::CSurface* self, void*, std::int32_t hr, const char* where);
// ui/screen_element.cpp
std::uint32_t __stdcall Dialog_Color(std::uint32_t index);
std::uint32_t __stdcall Dialog_Font(std::uint32_t index);
// ui/ui_dialog_setters.cpp
std::int32_t __fastcall CScreenElement_ReleaseDC(std::uintptr_t, void*, std::uintptr_t surface, std::uint32_t dc);
// ui/ui_text_draws.cpp
HDC __fastcall CScreenElement_GetClippedDC(ui::CScreenElement*, void*, std::uint32_t surface, std::int32_t left,
                                           std::int32_t top, std::int32_t right, std::int32_t bottom);
}  // namespace s3re::game

namespace s3re::game::ui::gdi {

S3RE_CODE_CONSTANT std::uintptr_t kThrowWin32Error = S3RE_CODE(0x00610de0, Win32_ThrowWin32Error);  // Win32::ThrowWin32Error (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSurfaceCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSurface_CheckResult);  // DirectX::CSurface::CheckResult (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDialogSurface = S3RE_CODE(0x00416870, Dialog_Surface);       // Dialog::Surface (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDialogFont = S3RE_CODE(0x004168a0, Dialog_Font);          // Dialog::Font (ours)
constexpr std::uintptr_t kDialogColor = 0x004168b0;         // Dialog::Color (ours)
constexpr std::uintptr_t kElementReleaseDC = 0x00416080;    // CScreenElement::ReleaseDC (ours)
constexpr std::uintptr_t kGetClippedDC = 0x00415cd0;        // CScreenElement::GetClippedDC

constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);  // DDERR_WASSTILLDRAWING
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);      // DDERR_SURFACELOST
constexpr std::uint32_t kGetDCSlot = 0x44;      // IDirectDrawSurface::GetDC
constexpr std::uint32_t kReleaseDCSlot = 0x68;  // IDirectDrawSurface::ReleaseDC

constexpr std::uint32_t kClrInvalid = 0xffffffff;  // CLR_INVALID
constexpr std::int32_t kTransparent = 1;           // SetBkMode's TRANSPARENT
constexpr std::int32_t kRegionError = 0;           // SelectClipRgn's ERROR

// DirectX::CSurface: the IDirectDrawSurface at +8.
#pragma pack(push, 1)
struct Surface {
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint32_t interface_;  // 0x08 IDirectDrawSurface*
};
#pragma pack(pop)

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const msvc6::String* message);
using CheckResultFn = std::int32_t(__fastcall*)(Surface* self, void* edx, std::int32_t hr, const char* where);
using DialogSurfaceFn = Surface*(__cdecl*)();
using DialogTableFn = std::uint32_t(__stdcall*)(std::uint32_t index);
using GetDCFn = std::int32_t(__stdcall*)(std::uint32_t self, HDC* dc);
using ReleaseDCFn = std::int32_t(__stdcall*)(std::uint32_t self, HDC dc);
// CScreenElement::ReleaseDC (thiscall, `this` unused) -> CheckResult's.
using ElementReleaseDCFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface, HDC dc);
using GetClippedDCFn = HDC(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface, std::int32_t left,
                                        std::int32_t top, std::int32_t right, std::int32_t bottom);

// VERIFY failed (see the header): never returns in the game.
inline void ThrowVerify(const char* expression, std::uint32_t line, std::uint32_t allocator) {
    msvc6::String message{};
    message.allocator = static_cast<std::uint8_t>(allocator);
    const std::uint32_t error = g_importGetLastError.get()();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(expression, texts::kDialogFile, line, error, &message);
}

// Dialog::Font / Dialog::Color: the font table 0x7a809c, the colour table
// 0x7a8064 (called as the original does).
inline std::uint32_t Font(std::uint32_t index) { return S3RE_CALL(kDialogFont, Dialog_Font)(index); }
inline std::uint32_t Color(std::uint32_t index) { return S3RE_CALL(kDialogColor, Dialog_Color)(index); }

template <typename Fn>
Fn ComMethod(std::uint32_t object, std::uint32_t slot) {
    const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(object);
    return reinterpret_cast<Fn>(vtable[slot / 4]);
}

// IDirectDrawSurface::GetDC until DD_OK: DDERR_WASSTILLDRAWING retries at
// once, other results go through CSurface::CheckResult ("CSurface::
// DDGetDC", restores a lost surface or throws) and retry while it returns
// non-zero. The DC variable is the caller's (GetDC may leave it as it was).
inline void SurfaceGetDC(Surface* surface, HDC* dc) {
    for (;;) {
        std::int32_t hr = ComMethod<GetDCFn>(surface->interface_, kGetDCSlot)(surface->interface_, dc);
        if (hr == 0) {
            return;
        }
        if (hr != kWasStillDrawing) {
            hr = S3RE_CALL(kSurfaceCheckResult, DirectX_CSurface_CheckResult)(reinterpret_cast<framework::CSurface*>(surface), nullptr, hr, texts::kDDGetDC);
        }
        if (hr == 0) {
            return;
        }
    }
}

// ReleaseDC, checked with "CSurface::DDReleaseDC", once more if that gave
// DDERR_SURFACELOST (CScreenElement::ReleaseDC's code, inlined). Returns
// CheckResult's last result.
inline std::int32_t SurfaceReleaseDC(Surface* surface, HDC dc) {
    std::int32_t result = 0;
    for (int attempt = 0; attempt < 2; ++attempt) {
        const std::int32_t hr = ComMethod<ReleaseDCFn>(surface->interface_, kReleaseDCSlot)(surface->interface_, dc);
        result =
            S3RE_CALL(kSurfaceCheckResult, DirectX_CSurface_CheckResult)(reinterpret_cast<framework::CSurface*>(surface), nullptr, hr, texts::kDDReleaseDC);
        if (result != kSurfaceLost) {
            break;
        }
    }
    return result;
}

inline HDC GetClippedDC(std::uintptr_t element, std::uint32_t surface, const RECT& clip) {
    return S3RE_CALL(kGetClippedDC, CScreenElement_GetClippedDC)(reinterpret_cast<ui::CScreenElement*>(element), nullptr, surface, clip.left, clip.top,
                                                                 clip.right, clip.bottom);
}

inline std::int32_t ElementReleaseDC(std::uintptr_t element, std::uint32_t surface, HDC dc) {
    return S3RE_CALL_AS(kElementReleaseDC, CScreenElement_ReleaseDC, ElementReleaseDCFn)(element, nullptr, surface, dc);
}

// A string's characters as the original passes them: its buffer, or the
// shared empty buffer 0x6553a0 when it has none.
inline const char* Chars(const msvc6::String& text) {
    return text.ptr != nullptr ? text.ptr : g_stringNullBuffer.get();
}

}  // namespace s3re::game::ui::gdi
