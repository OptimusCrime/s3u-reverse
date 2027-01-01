#include "game/ui/screen_element.h"
#include "game/call.h"
#include "game/ui/ui_dialog_gdi.h"
#include "registration.h"
#include "system/drawing.h"
#include "system/fonts.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace ui::gdi;

constexpr std::uint32_t kLineHeightFont = 2;  // the list box font (iFontTypeListBox)
constexpr std::uint32_t kLineSelectListBoxFont = 0x25e;
constexpr std::uint32_t kLineTextMetrics = 0x260;

}  // namespace

// The height of one line of list box text (rows of text views, list views and the game launch dialog).
std::int32_t ui::CScreenElement::GetLineHeight(std::uint32_t) {
    DeviceContext dc = nullptr;
    ddraw::GetDCChecked(Dialog_Surface(), &dc);
    if (UseForDrawing(dc, Dialog_Font(kLineHeightFont)) == nullptr) {
        ThrowVerify(texts::kSelectListBoxFont, kLineSelectListBoxFont);
    }
    FontMetrics metrics;
    if (MeasureFont(dc, &metrics) == 0) {
        ThrowVerify(texts::kGetTextMetrics, kLineTextMetrics);
    }
    const std::int32_t height = metrics.external_leading + metrics.descent + metrics.ascent;
    ddraw::ReleaseDCChecked(Dialog_Surface(), dc);
    return height;
}

S3RE_METHOD(0x004168d0, ui::CScreenElement::GetLineHeight);

}  // namespace s3re::game
