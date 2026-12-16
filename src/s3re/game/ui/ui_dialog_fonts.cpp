// The dialog fonts (Dirk\dialog.cpp, wip/dialog-r10). VERIFY checks and DC
// helpers: ui_dialog_gdi.h.
//
// CScreenElement::GetLineHeight (0x004168d0): thiscall (`this` unused; one unused
//   argument) ret 4: the dialog surface's DC (Dialog::Surface 0x416870, the
//   GetDC retry loop), SelectObject of Dialog::Font(2) (VERIFY line 0x25e;
//   the old font is not put back), GetTextMetricsA (0x260), ReleaseDC on a
//   second Dialog::Surface() (repeated once on DDERR_SURFACELOST). Both
//   messages' allocator byte is an uninitialized stack byte. EAX =
//   tmAscent + tmDescent + tmExternalLeading.

#include "game/call.h"
#include "game/ui/ui_dialog_gdi.h"
#include "hooks.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_Surface();

namespace {

using namespace ui::gdi;

constexpr std::uint32_t kLineHeightFont = 2;  // the list box font (iFontTypeListBox)
constexpr std::uint32_t kLineSelectListBoxFont = 0x25e;
constexpr std::uint32_t kLineTextMetrics = 0x260;

framework::CSurface* DialogSurface() { return reinterpret_cast<framework::CSurface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)()); }

}  // namespace

// Purpose: The height of one line of list box text (rows of text views,
// list views and the game launch dialog).
std::int32_t __fastcall CScreenElement_GetLineHeight(ui::CScreenElement*, void*, std::uint32_t) {
    HDC dc = nullptr;
    SurfaceGetDC(DialogSurface(), &dc);
    if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(Font(kLineHeightFont))) == nullptr) {
        ThrowVerify(texts::kSelectListBoxFont, kLineSelectListBoxFont, 0);
    }
    TEXTMETRICA metrics;
    if (g_importGetTextMetricsA.get()(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineTextMetrics, 0);
    }
    const std::int32_t height = metrics.tmExternalLeading + metrics.tmDescent + metrics.tmAscent;
    SurfaceReleaseDC(DialogSurface(), dc);
    return height;
}

using GetLineHeightFn = decltype(&CScreenElement_GetLineHeight);

S3RE_HOOK(0x004168d0, CScreenElement_GetLineHeight, GetLineHeightFn, Original_CScreenElement_GetLineHeight,
          CScreenElement_GetLineHeight);

}  // namespace s3re::game
