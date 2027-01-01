// Backgrounds filled by colour, the progress bar, and the tooltip that is sized to its text.

#include "game/ui/screen_element.h"
#include "game/framework/surface_access.h"
#include "msvc6/address_number.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "system/drawing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <string>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

using ddraw::BltFx;

// Dialog::PixelFormat's copy of the screen format (0x7a8020, 8 dwords).
struct ScreenPixelFormat {
    std::uint32_t unk00[4];
    std::uint32_t red_mask;    // 0x10
    std::uint32_t green_mask;  // 0x14
    std::uint32_t blue_mask;   // 0x18
    std::uint32_t unk1c;
};
static_assert(sizeof(ScreenPixelFormat) == 0x20);

constexpr std::uint32_t kBltColourFill = 0x400;  // DDBLT_COLORFILL

constexpr std::uint32_t kTooltipFont = 12;        // Dialog::Font index for measuring
constexpr std::uint32_t kTooltipTextFont = 0x20;  // the CStaticText's font argument
constexpr std::uint32_t kTooltipStyle = 0xc;
constexpr std::int32_t kTooltipPadding = 5;      // added to the text width
constexpr std::int32_t kTooltipBelowMouse = 30;  // the box starts this far below the mouse

// RGB565 (the masks of a 16-bit 5-6-5 screen); anything else is packed
// as RGB555.
constexpr std::uint32_t kRed565 = 0xf800, kGreen565 = 0x7e0, kBlue565 = 0x1f;

// A COM method of the IDirectDrawSurface (`slot` is the byte offset).
// The colour-fill blit both FillBackgrounds end with.
std::uint32_t ColourFill(framework::CSurface* surface, const PixelRect* area, std::uint32_t colour) {
    BltFx fx;
    fx.size = sizeof(BltFx);
    fx.fill_colour = colour;
    return surface->DDBlt(area, nullptr, nullptr, kBltColourFill, &fx);
}

// An RGB colour (red in the low byte) as a 16-bit pixel. 0x423368..0x4233fc
std::uint32_t PackColour(std::uint32_t rgb, bool rgb565) {
    const std::uint32_t r = rgb & 0xff, g = (rgb >> 8) & 0xff, b = (rgb >> 16) & 0xff;
    if (rgb565) {
        return (r & 0xf8) << 8 | (g & 0xfc) << 3 | b >> 3;
    }
    return (r & 0xf8) << 7 | (g & 0xf8) << 2 | b >> 3;
}

}  // namespace

// Draws a static image control: blits its surface to the screen surface at the control's position.
std::uint32_t ui::CStaticSurface::Draw(framework::CSurface* surface, const PixelRect* /*rectA*/,
                                       const PixelRect* /*rectB*/) {
    ui::CScreenElement* const element = this;
    const std::uint32_t y = element->Rect()->top;
    const std::uint32_t x = element->Rect()->left;
    return surface->DDBltFast(x, y, this->surface.get(), nullptr, 0);
}

// Fills a text view's background in its colour (nothing for a transparent one), after its children's group.
std::uint32_t ui::CTextView::FillBackground(framework::CSurface* surface, const PixelRect* rect) {
    if (Element()->flag1f != 0) {
        return Element()->flag1f;
    }
    PixelRect area;
    Intersect(&area, *rect, client);
    CScreenGroup::FillBackground(surface, rect);
    return ColourFill(surface, &area, background_colour);
}

// Fills a list box's background in its colour; a transparent list box is filled anyway when it is a dropdown's list.
std::uint32_t ui::CListBox::FillBackground(framework::CSurface* surface, const PixelRect* rect) {
    const ui::CScreenElement* const element = Element();
    bool inDropdown = false;
    if (element->parent != nullptr) {
        inDropdown = typeid(*element->parent) == typeid(CDropdown);
    }
    if (!inDropdown && element->flag1f != 0) {
        return 0;
    }
    PixelRect area;
    Intersect(&area, *rect, text_rect);
    CScreenGroup::FillBackground(surface, rect);
    return ColourFill(surface, &area, background_colour);
}

// Draws a progress bar: the background, the filled part for the current value, then its children.
std::uint32_t ui::CProgressBar::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) {
    PixelRect box = Element()->rect;
    ScreenPixelFormat format;
    Dialog_PixelFormat(&format);
    const bool rgb565 = format.red_mask == kRed565 && format.green_mask == kGreen565 && format.blue_mask == kBlue565;
    const std::uint32_t background = PackColour(back_colour, rgb565);
    const std::uint32_t bar = PackColour(bar_colour, rgb565);

    BltFx fx;  // shared by both fills, as in the original
    box.left += 2;
    box.top += 1;
    box.right -= 2;
    box.bottom -= 1;
    Intersect(&box, box, *clip);
    if (box.right - box.left > 0) {
        fx.size = sizeof(BltFx);
        fx.fill_colour = background;
        surface->DDBlt(&box, nullptr, nullptr, kBltColourFill, &fx);
    }
    box.left += 1;
    box.top += 1;
    box.right -= 1;
    box.bottom -= 1;
    const std::int32_t maximum = static_cast<std::int32_t>(this->maximum);
    if (maximum != 0) {
        // imul (32 bits, wrapping) then idiv, as the original.
        const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(box.right - box.left) * value);
        box.right = box.left + scaled / maximum;
    }
    Intersect(&box, box, *clip);
    if (box.right - box.left > 0) {
        fx.size = sizeof(BltFx);
        fx.fill_colour = bar;
        surface->DDBlt(&box, nullptr, nullptr, kBltColourFill, &fx);
    }
    return CScreenGroup::Draw(surface, clip, b);
}

// Opens a control's tooltip: a text box below the mouse, sized to the text and kept on the screen, added to the root
// screen.
void ui::CControl::ShowTooltip() {
    if (tooltip != nullptr) {
        return;
    }
    if (tooltip_text.empty()) {
        return;
    }
    auto* const screen = Element()->GetScreen();
    const PixelRect screenRect = *screen->Element()->Rect();

    // Measure the text on the screen surface's DC.
    framework::CSurface* surface = Dialog_Surface();
    ddraw::DeviceContext dc = nullptr;
    ddraw::GetDCChecked(surface, &dc);
    UseForDrawing(dc, Dialog_Font(kTooltipFont));
    const char* text = tooltip_text.c_str();
    PixelSize size;
    MeasureText(dc, text, static_cast<std::int32_t>(tooltip_text.size()), &size);
    ddraw::ReleaseDCChecked(Dialog_Surface(), dc);

    // The box below the mouse, kept inside the screen.
    const auto mouseX = static_cast<std::int32_t>(mouse_x);
    const auto mouseY = static_cast<std::int32_t>(mouse_y);
    tooltip_x = mouse_x;
    tooltip_y = mouse_y;
    const std::int32_t width = size.width + kTooltipPadding;
    std::int32_t x = screenRect.right - width < mouseX ? screenRect.right - width : mouseX;
    if (x <= 0) {
        x = 0;
    }
    std::int32_t y = screenRect.bottom - size.height < mouseY + kTooltipBelowMouse ? screenRect.bottom - size.height
                                                                                   : mouseY + kTooltipBelowMouse;
    if (y <= 0) {
        y = 0;
    }
    const PixelRect box{x, y, x + width, y + size.height};

    tooltip = std::make_unique<ui::CStaticText>(&box, &tooltip_text, kTooltipTextFont);
    tooltip->SetFontType(kTooltipStyle);
    auto* const root = Element()->GetScreen();
    root->AddChild(tooltip.get());
}

S3RE_METHOD(0x0041df40, ui::CStaticSurface::Draw);
S3RE_METHOD(0x00421a20, ui::CTextView::FillBackground);
S3RE_METHOD(0x00420340, ui::CListBox::FillBackground);
S3RE_METHOD(0x004232f0, ui::CProgressBar::Draw);
S3RE_METHOD(0x00418550, ui::CControl::ShowTooltip);

}  // namespace s3re::game
