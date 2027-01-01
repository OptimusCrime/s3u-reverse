// The text view's line count.

#include "game/ui/screen_element.h"
#include "game/call.h"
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

constexpr std::int32_t kNoLimit = -1;
constexpr std::int32_t kMeasureHeight = 10000;
constexpr std::uint32_t kStaticTextFont = 5;
constexpr std::uint32_t kLineSelectFont = 0xacc;
constexpr std::uint32_t kCalcRect = 0x400;  // DT_CALCRECT
constexpr std::int32_t kWholeText = -1;     // DrawTextA's length: up to the zero

// 0x4210c0..0x4211d8: the text after its first "\n" (all of it when there
// is none: npos + 1 = 0).
void DropFirstLine(std::string* text) { *text = text->substr(text->find('\n') + 1); }

framework::CSurface* DialogSurface() { return Dialog_Surface(); }

}  // namespace

// Releases a surface's GDI device context (repeated once when the surface was lost).
void framework::CSurface::ReleaseDC(DeviceContext dc) { SurfaceReleaseDC(this, dc); }

// Counts the lines of a text view's text at its width; with a line limit, drops the oldest lines until the text fits it
// (a log window).
std::int32_t ui::CTextView::Reflow() {
    PixelRect box{client.left, 0, client.right, kMeasureHeight};
    auto* text = &this->text;
    for (;;) {
        DeviceContext dc = nullptr;
        SurfaceGetDC(DialogSurface(), &dc);
        if (UseForDrawing(dc, Font(kStaticTextFont)) == nullptr) {
            ThrowVerify(texts::kSelectStaticTextFont, kLineSelectFont);
        }
        const std::int32_t height = DrawTextInside(dc, Chars(*text), kWholeText, &box, format | kCalcRect);
        DialogSurface()->ReleaseDC(dc);
        const std::int32_t lineHeight = line_height;
        // lea eax, [ecx + esi - 1] wraps; idiv is signed.
        const auto sum =
            static_cast<std::int32_t>(static_cast<std::uint32_t>(lineHeight) + static_cast<std::uint32_t>(height) - 1);
        line_count = sum / lineHeight;
        const std::int32_t limit = static_cast<std::int32_t>(max_lines);
        if (limit == kNoLimit || line_count <= limit) {
            break;
        }
        DropFirstLine(text);
    }
    return static_cast<std::int32_t>(max_lines);
}

S3RE_METHOD(0x00421210, framework::CSurface::ReleaseDC);
S3RE_METHOD(0x00420eb0, ui::CTextView::Reflow);

}  // namespace s3re::game
