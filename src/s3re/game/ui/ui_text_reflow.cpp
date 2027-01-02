// The text view's line count.

#include "game/ui/screen_element.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_dialog_gdi.h"
#include "registration.h"
#include "system/drawing.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::gdi;

constexpr int kNoLimit = -1;
constexpr int kMeasureHeight = 10000;
constexpr std::uint32_t kStaticTextFont = 5;
constexpr std::uint32_t kLineSelectFont = 0xacc;
constexpr std::uint32_t kCalcRect = 0x400;  // DT_CALCRECT
constexpr int kWholeText = -1;              // DrawTextA's length: up to the zero

// The text after its first "\n" (all of it when there
// is none: npos + 1 = 0).
void DropFirstLine(std::string& text) { text.erase(0, text.find('\n') + 1); }

}  // namespace

// Releases a surface's GDI device context (repeated once when the surface was lost).
void framework::CSurface::ReleaseDC(DeviceContext dc) { ddraw::ReleaseDCChecked(this, dc); }

// Counts the lines of a text view's text at its width; with a line limit, drops the oldest lines until the text fits it
// (a log window).
void ui::CTextView::Reflow() {
    PixelRect box{client.left, 0, client.right, kMeasureHeight};
    auto* text = &this->text;
    for (;;) {
        DeviceContext dc = nullptr;
        ddraw::GetDCChecked(Dialog_Surface(), &dc);
        if (UseForDrawing(dc, Dialog_Font(kStaticTextFont)) == nullptr) {
            ThrowVerify(texts::kSelectStaticTextFont, kLineSelectFont);
        }
        const int height = DrawTextInside(dc, text->c_str(), kWholeText, &box, format | kCalcRect);
        Dialog_Surface()->ReleaseDC(dc);
        const int lineHeight = line_height;
        // lea eax, [ecx + esi - 1] wraps; idiv is signed.
        const auto sum =
            static_cast<int>(static_cast<std::uint32_t>(lineHeight) + static_cast<std::uint32_t>(height) - 1);
        line_count = sum / lineHeight;
        const int limit = static_cast<int>(max_lines);
        if (limit == kNoLimit || line_count <= limit) {
            break;
        }
        DropFirstLine(*text);
    }
}

S3RE_METHOD(0x00421210, framework::CSurface::ReleaseDC);
S3RE_METHOD(0x00420eb0, ui::CTextView::Reflow);

}  // namespace s3re::game
