// The frame drawer's surface set-up (Dirk\DrawInitSurfaces.cpp; source
// file names from the asserts): CDrawer::ShowTextScreen.
//
// CDrawer::ShowTextScreen (0x0042dbb0): thiscall (CSurface* surface,
//   std::string text by value) ret 14h: the surface's DC
//   (IDirectDrawSurface::GetDC, COM slot 0x44 of +8, repeated until it
//   returns DD_OK: DDERR_WASSTILLDRAWING at once, other results after
//   CSurface::CheckResult(hr, "CSurface::DDGetDC") 0x5bf2e0, which restores
//   lost surfaces and throws for failures); SetBkMode(dc, TRANSPARENT)
//   (VERIFY "SetBkMode (hDC, TRANSPARENT)", DrawInitSurfaces.cpp line 28:
//   Win32::ThrowWin32Error 0x610de0 with GetLastError() and an empty
//   message whose allocator byte is the low byte of `surface`);
//   DrawTextA(dc, the text (or the static empty one), -1, (0, 0,
//   g_displayWidth, g_displayHeight), DT_WORDBREAK); ReleaseDC (slot 0x68)
//   through CheckResult("CSurface::DDReleaseDC"), once more when that says
//   DDERR_SURFACELOST; DoFlip (0x42cd70); the text destroyed (split, erase,
//   then the buffer freed or its count decremented, the fields left as they
//   are: the parameter dies). EAX: 0 without a buffer, the buffer pointer
//   when only the count was decremented, else operator delete's.

#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "system/drawing.h"
#include "system/program.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Types of the declarations below.
struct CDrawer;
}  // namespace s3re::game

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error, const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using framework::CSimpleSurface;
using msvc6::String;

constexpr std::uintptr_t kCheckResult = 0x005bf2e0;     // DirectX::CSurface::CheckResult(hr, where)
constexpr std::uintptr_t kDoFlip = 0x0042cd70;          // CDrawer::DoFlip
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error (ECX text, EDX file, line, error, msg)
constexpr std::int32_t kTransparent = 1;           // TRANSPARENT
constexpr std::uint32_t kWordBreak = 0x10;         // DT_WORDBREAK
constexpr std::uint32_t kLineSetBkMode = 28;       // DrawInitSurfaces.cpp
constexpr std::uint8_t kRefCountFrozen = 0xff;

// The by-value parameter's destructor as inlined at the end (0x42dda0..):
// split and erase(0, npos), then the buffer released without clearing the
// fields.
void DestroyParameter(String* text) {
    msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    char* const ptr = text->ptr;
    if (ptr == nullptr) {
        return;
    }
    const auto count = static_cast<std::uint8_t>(ptr[-1]);
    if (count != 0 && count != kRefCountFrozen) {
        ptr[-1] = static_cast<char>(count - 1);
        return;
    }
    msvc6::GameOperatorDelete(ptr - 1);
}

}  // namespace

void __fastcall CDrawer_ShowTextScreen(CDrawer* self, void* edx, s3re::game::framework::CSurface* surface, String text);
using ShowTextScreenFn = decltype(&CDrawer_ShowTextScreen);

S3RE_HOOK(0x0042dbb0, CDrawer_ShowTextScreen, decltype(&CDrawer_ShowTextScreen), Original_CDrawer_ShowTextScreen,
          CDrawer_ShowTextScreen);

// Purpose: shows a full-screen text (probably the start-up and network
// status messages) on a surface through GDI and flips it to the screen.
void __fastcall CDrawer_ShowTextScreen(CDrawer* self, void* /*edx*/, s3re::game::framework::CSurface* surface, String text) {
    PixelRect rect{0, 0, g_displayWidth, g_displayHeight};
    ddraw::DeviceContext dc = nullptr;
    ddraw::GetDCChecked(surface, &dc);
    if (SetPaperMode(dc, kTransparent) == 0) {
        String message{};
        message.allocator = msvc6::AllocatorByteFrom(surface);
        const std::uint32_t error = LastSystemError();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kSetBkModeTransparent, texts::kDrawInitSurfacesFile,
                                                              kLineSetBkMode, error, &message);
    }
    DrawTextInside(dc, msvc6::detail::CStr(&text), -1, &rect, kWordBreak);
    ddraw::ReleaseDCChecked(surface, dc);
    self->DoFlip();
    DestroyParameter(&text);
}

}  // namespace s3re::game
