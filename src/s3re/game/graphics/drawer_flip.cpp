// CDrawer::DoFlip (0x0042cd70, between Dirk\dialog.cpp and Draw.cpp): shows
// the finished frame. thiscall (), no arguments; called at the end of the
// frame drawer 0x4b26c0 (whose caller ignores EAX).
//
// Inside `try { } catch (...) { DebugLog("CRASH in DoFlip %i", config byte
// +0x5a); throw; }`:
//   - config byte +0x5a (GameConfig::Byte5A 0x4122b0) clear: flips the
//     primary surface (DirectX::CFlipSurface::Flip 0x5bf710 on its
//     CFlipSurface part, primary + 4, with 0). EAX = Flip's.
//   - otherwise: the rect (0, 0, g_displayWidth, g_displayHeight); if config
//     byte +0x5c (Byte5C 0x4122e0) is set, waits for the vertical blank
//     (CDirectDraw::DDWaitForVerticalBlank 0x5bee00 (1, 0) on the drawer)
//     inside `try { } catch (DirectX::CDirectDrawException* e) { delete e
//     (slot 0 with 1, if not null); SetByte5C(0) (0x4122f0); }`, so a
//     failing wait turns the option off. Then the flip callback +0x5f6f8
//     (ECX = the draw surface +0x5f6c8, EDX = the back surface +0x5f6c4's
//     CSurface base (through its vbtable; 0 without a back surface), (1,
//     &rect, &rect): one rect, source = destination). EAX = the callback's.
//
// The catch (...) goes through msvc6::CatchAllCleanUpRethrow: the frames
// inside unwind first, then the DebugLog, then the same exception goes on,
// as in the original (b2-part4; was an SEH filter); the typed catch is a
// filter that matches like MSVC's handler (msvc6/catch_match.h) and an
// __except block.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

constexpr std::uintptr_t kFlip = 0x005bf710;                   // DirectX::CFlipSurface::Flip(flags) ret 4
constexpr std::uintptr_t kWaitForVerticalBlank = 0x005bee00;   // CDirectDraw::DDWaitForVerticalBlank(flags, event)
constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";
constexpr std::size_t kVsyncEnabled = 4;     // GameConfig::bytes58[4] (+0x5c): wait for the vertical blank
constexpr std::size_t kUseFlipCallback = 2;  // bytes58[2] (+0x5a): copy with the flip callback (else flip)
constexpr std::uint32_t kWaitBlankBegin = 1;  // DDWAITVB_BLOCKBEGIN

int DirectDrawExceptionFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(
        record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x42cdd2..0x42cdde: the wait; a CDirectDrawException turns the option off.
void WaitForVerticalBlank(CDrawer* self) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        self->DDWaitForVerticalBlank(kWaitBlankBegin, 0);
    } S3RE_CATCH(DirectDrawExceptionFilter(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
        g_config->bytes58[kVsyncEnabled] = 0;
    } S3RE_CATCH_END
}

std::uint32_t Flip(CDrawer* self) {
    if (g_config->bytes58[kUseFlipCallback] == 0) {
        return S3RE_CALL(kFlip, DirectX_CFlipSurface_Flip)(self->primary_surface, nullptr, 0);
    }
    const PixelRect rect{0, 0, g_displayWidth, g_displayHeight};
    if (g_config->bytes58[kVsyncEnabled] != 0) {
        WaitForVerticalBlank(self);
    }
    return self->flip_callback(self->draw_surface, self->back_surface, 1, &rect, &rect);
}

void LogFlipCrash() {
    GameDebugLog(texts::kDoFlipCrash, static_cast<std::uint32_t>(g_config->bytes58[kUseFlipCallback]));
}

}  // namespace

std::uint32_t __fastcall CDrawer_DoFlip(CDrawer* self, void* edx);
using DoFlipFn = decltype(&CDrawer_DoFlip);

S3RE_HOOK(0x0042cd70, CDrawer_DoFlip, DoFlipFn, Original_CDrawer_DoFlip, CDrawer_DoFlip);

// Purpose: puts the finished frame on the screen: flips the primary surface,
// or copies the drawn picture with the blit function chosen for the pixel
// format (optionally after waiting for the vertical blank).
std::uint32_t __fastcall CDrawer_DoFlip(CDrawer* self, void* /*edx*/) {
    std::uint32_t result = 0;
    msvc6::CatchAllCleanUpRethrow([&] { result = Flip(self); }, [] { LogFlipCrash(); });
    return result;
}

}  // namespace s3re::game
