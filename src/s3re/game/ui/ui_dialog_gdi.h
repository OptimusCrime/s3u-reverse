#pragma once

// The text drawing helpers of the controls (ui_text_draws.cpp, ui_dialog_fonts.cpp, ui_edit_text.cpp).

#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "system/program.h"

#include <cstdint>
#include <string>

namespace s3re::game {
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const std::string* location);
// graphics/directx_surface.cpp
// ui/screen_element.cpp
std::uint32_t Dialog_Color(std::uint32_t index);
void* Dialog_Font(std::uint32_t index);
// ui/ui_text_draws.cpp
}  // namespace s3re::game

namespace s3re::game::ui::gdi {

constexpr std::uint32_t kClrInvalid = 0xffffffff;  // CLR_INVALID
constexpr std::int32_t kTransparent = 1;           // SetBkMode's TRANSPARENT
constexpr std::int32_t kRegionError = 0;           // SelectClipRgn's ERROR

using ddraw::kSurfaceLost;
using ddraw::kWasStillDrawing;
using framework::CSurface;

// VERIFY failed: throws.
inline void ThrowVerify(const char* expression, std::uint32_t line) {
    std::string message;
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression, texts::kDialogFile, line, error, &message);
}

inline DeviceContext GetClippedDC(ui::CScreenElement* element, CSurface* surface, const PixelRect& clip) {
    return element->GetClippedDC(surface, clip.left, clip.top, clip.right, clip.bottom);
}

}  // namespace s3re::game::ui::gdi
