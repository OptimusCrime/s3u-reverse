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

#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"
#include "system/program.h"

#include <cstdint>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSimpleSurface_CheckResult(framework::CSimpleSurface* self, void*, std::int32_t hr, const char* where);
// ui/screen_element.cpp
std::uint32_t __stdcall Dialog_Color(std::uint32_t index);
void* __stdcall Dialog_Font(std::uint32_t index);
// ui/ui_text_draws.cpp
DeviceContext __fastcall CScreenElement_GetClippedDC(ui::CScreenElement*, void*, framework::CSurface* surface, std::int32_t left,
                                                     std::int32_t top, std::int32_t right, std::int32_t bottom);
}  // namespace s3re::game

namespace s3re::game::ui::gdi {

S3RE_CODE_CONSTANT std::uintptr_t kThrowWin32Error = S3RE_CODE(0x00610de0, Win32_ThrowWin32Error);  // Win32::ThrowWin32Error (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSurfaceCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSimpleSurface_CheckResult);  // DirectX::CSurface::CheckResult (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDialogSurface = S3RE_CODE(0x00416870, Dialog_Surface);       // Dialog::Surface (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDialogFont = S3RE_CODE(0x004168a0, Dialog_Font);          // Dialog::Font (ours)
constexpr std::uintptr_t kDialogColor = 0x004168b0;         // Dialog::Color (ours)
constexpr std::uintptr_t kGetClippedDC = 0x00415cd0;        // CScreenElement::GetClippedDC


constexpr std::uint32_t kClrInvalid = 0xffffffff;  // CLR_INVALID
constexpr std::int32_t kTransparent = 1;           // SetBkMode's TRANSPARENT
constexpr std::int32_t kRegionError = 0;           // SelectClipRgn's ERROR

using framework::CSurface;
using ddraw::kSurfaceLost;
using ddraw::kWasStillDrawing;

// VERIFY failed (see the header): never returns in the game.
inline void ThrowVerify(const char* expression, std::uint32_t line, std::uint8_t allocator) {
    msvc6::String message{};
    message.allocator = allocator;
    const std::uint32_t error = LastSystemError();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(expression, texts::kDialogFile, line, error, &message);
}

// Dialog::Font / Dialog::Color: the font table 0x7a809c, the colour table
// 0x7a8064 (called as the original does).
inline void* Font(std::uint32_t index) { return S3RE_CALL(kDialogFont, Dialog_Font)(index); }
inline std::uint32_t Color(std::uint32_t index) { return S3RE_CALL(kDialogColor, Dialog_Color)(index); }

// IDirectDrawSurface::GetDC until it works (ddraw::GetDCChecked).
inline void SurfaceGetDC(CSurface* surface, DeviceContext* dc) { ddraw::GetDCChecked(surface, dc); }

// ReleaseDC, checked (CScreenElement::ReleaseDC's code, inlined).
inline std::int32_t SurfaceReleaseDC(CSurface* surface, DeviceContext dc) { return ddraw::ReleaseDCChecked(surface, dc); }

inline DeviceContext GetClippedDC(ui::CScreenElement* element, CSurface* surface, const PixelRect& clip) {
    return S3RE_CALL(kGetClippedDC, CScreenElement_GetClippedDC)(element, nullptr, surface, clip.left, clip.top,
                                                                 clip.right, clip.bottom);
}

// A string's characters as the original passes them: its buffer, or the
// shared empty buffer 0x6553a0 when it has none.
inline const char* Chars(const msvc6::String& text) {
    return text.ptr != nullptr ? text.ptr : g_stringNullBuffer.get();
}

}  // namespace s3re::game::ui::gdi
