// UI members that draw through DirectDraw blits and GDI text measuring
// (Dirk\dialog.cpp; layouts in re/ui_classes.md). All thiscall. As in
// ui_control_members.cpp, "this" of the slot-10/11 members is a subobject
// whose own fields sit before it (offsets relative to it).
//
// CStaticSurface::Draw (0x0041df40; this = the element, a CStaticControl):
//   (surface, a, b) ret 0xc: DDBltFast 0x5bf130 on `surface` of the image
//   surface (+0x20) at the element's top-left (CScreenElement::Rect
//   0x4156d0 called twice, top first), no source rect, flags 0. EAX = its.
// CTextView::FillBackground (0x00421a20): (surface, rect) ret 8: the element
//   (vbptr this-0x430) transparent (flag1f): nothing, EAX = the vbtable
//   pointer with the flag byte in AL. Otherwise the area = IntersectRect(
//   rect, client rect this-0x44), the group (this-0x37c) CScreenGroup::
//   FillBackground 0x417460(surface, rect), then the area colour-filled
//   with the dword at this-0x37c (CSurface::DDBlt 0x5bf0c0(area, 0, 0,
//   DDBLT_COLORFILL, fx); only fx.dwSize = 0x64 and dwFillColor set). EAX =
//   DDBlt's.
// CListBox::FillBackground (0x00420340): the same with the vbptr at
//   this-0x440, the client rect this-0x48, the group this-0x38c and the
//   colour this-0x388; the transparency is ignored when the element's
//   parent (+0x18) is a CDropdown part (typeid(*parent) == CDropdown:
//   __RTtypeid 0x61f911 and type_info::operator== 0x61f00c, the CRT's), so
//   a dropdown's list is always filled. Skipped: EAX = vbtable[1].
// CProgressBar::Draw (0x004232f0): (surface, clip, b) ret 0xc: the element
//   rect (vbptr this-0x108), the two colours (this-0x10 background,
//   this-0x14 bar; bytes R, G, B) packed for the screen's pixel format
//   (Dialog::PixelFormat 0x416880: masks 0xf800/0x7e0/0x1f give RGB565,
//   anything else RGB555); the rect inset by (2, 1, 2, 1) and clipped
//   (IntersectRect) is filled with the background if not empty; inset by 1
//   more, its width scaled by value (this-0xc) / max (this-8, unless 0;
//   32-bit signed imul/idiv) and clipped, it is filled with the bar colour
//   if not empty; then CScreenGroup::Draw 0x417480 of the group (this-0x54)
//   with (surface, clip, b). EAX = Draw's.
// CControl::ShowTooltip (0x00418550; this = the control): with no tooltip
//   (+0x20) and a non-empty tooltip text (+0x10, compared with ""
//   through std::string::compare 0x40a140): the root screen (element slot
//   30), its rect; the text measured on the DirectDraw surface's DC
//   (Dialog::Surface 0x416870; IDirectDrawSurface::GetDC, COM slot 0x44,
//   until DD_OK: DDERR_WASSTILLDRAWING retries at once, other results go
//   through CSurface::CheckResult 0x5bf2e0 "CSurface::DDGetDC", which
//   restores a lost surface or throws, and retry while it returns non-zero;
//   SelectObject of Dialog::Font(12) (the old font is not put back),
//   GetTextExtentPoint32A; ReleaseDC, COM slot 0x68, checked with
//   "CSurface::DDReleaseDC" and repeated once if that gives
//   DDERR_SURFACELOST); the mouse position (+0x28/+0x2c) saved at
//   +0x30/+0x34; the box {x, y, x + cx + 5, y + cy} with x = min(mouse x,
//   screen right - (cx + 5)) and y = min(screen bottom - cy, mouse y + 30),
//   both at least 0 (signed); new CStaticText(box, text, font 0x20) (0x44
//   bytes; out of memory: Win32::ThrowOutOfMemory "lpTooltip", dialog.cpp
//   line 0x42d), style 0xc (CStaticText::SetFontType 0x41ca60), added to the
//   screen (group slot 0). EAX = AddChild's; an existing tooltip: EAX = it;
//   an empty text: 0.

#include "common/word_size.h"
#include "game/framework/surface_access.h"
#include "msvc6/leftover_register.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/string.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "system/drawing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <vector>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/crt_misc.cpp
std::int32_t __fastcall TypeInfo_Equals(const rtti::TypeDescriptor* self, void*, const rtti::TypeDescriptor* other);
// msvc6/crt_rtti.cpp
const msvc6::rtti::TypeDescriptor* __cdecl Rtti_Typeid(const void* inptr);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSimpleSurface_CheckResult(framework::CSimpleSurface* self, void*, std::int32_t hr, const char* where);
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBlt(framework::CSimpleSurface* self, void*, const PixelRect* dst, s3re::game::framework::CSimpleSurface* src, const PixelRect* srcRect,
                                                std::uint32_t flags, void* fx);
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBltFast(framework::CSimpleSurface* self, void*, std::uint32_t x, std::uint32_t y, s3re::game::framework::CSimpleSurface* src,
                                                    const PixelRect* srcRect, std::uint32_t flags);
// ui/screen_element.cpp
PixelRect* __fastcall CScreenElement_Rect(ui::CScreenElement* self, void*);
framework::CSurface* __cdecl Dialog_Surface();
std::uint32_t __fastcall CScreenGroup_Draw(ui::ElementThis<ui::CScreenGroup>* self, void*, framework::CSurface* surface, const PixelRect* rectA,
                                           const PixelRect* rectB);
std::uint32_t __fastcall CScreenGroup_FillBackground(ui::ElementThis<ui::CScreenGroup>* self, void*, framework::CSurface* surface, const PixelRect* rect);
void* __stdcall Dialog_Font(std::uint32_t index);
void* __stdcall Dialog_PixelFormat(void* out);
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetFontType(ui::CStaticText* self, void*, std::uint32_t fontType);
ui::CStaticText* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void*, const PixelRect* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

}  // namespace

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

using ddraw::kSurfaceLost;
using ddraw::kWasStillDrawing;

constexpr std::uintptr_t kElementRect = 0x004156d0;         // CScreenElement::Rect (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSurfaceBlt = S3RE_CODE(0x005bf0c0, DirectX_CSimpleSurface_DDBlt);          // DirectX::CSurface::DDBlt (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSurfaceBltFast = S3RE_CODE(0x005bf130, DirectX_CSimpleSurface_DDBltFast);      // DirectX::CSurface::DDBltFast (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSurfaceCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSimpleSurface_CheckResult);  // DirectX::CSurface::CheckResult (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupFillBackground = S3RE_CODE(0x00417460, CScreenGroup_FillBackground);  // CScreenGroup::FillBackground (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGroupDraw = S3RE_CODE(0x00417480, CScreenGroup_Draw);           // CScreenGroup::Draw (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPixelFormat = S3RE_CODE(0x00416880, Dialog_PixelFormat);         // Dialog::PixelFormat (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDialogSurface = S3RE_CODE(0x00416870, Dialog_Surface);       // Dialog::Surface (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDialogFont = S3RE_CODE(0x004168a0, Dialog_Font);          // Dialog::Font (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextConstruct = S3RE_CODE(0x0041c3e0, CStaticText_Construct);  // CStaticText::CStaticText (ours)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextSetFontType = S3RE_CODE(0x0041ca60, CStaticText_SetFontType);  // CStaticText::SetFontType (ours)
S3RE_CODE_CONSTANT std::uintptr_t kThrowOutOfMemory = S3RE_CODE(0x00610960, Win32_ThrowOutOfMemory);    // Win32::ThrowOutOfMemory (ours)
S3RE_CODE_CONSTANT std::uintptr_t kOperatorNew = S3RE_CODE(0x0061efb9, Crt_OperatorNew);         // the game's operator new
constexpr std::uintptr_t kRtTypeid = 0x0061f911;            // __RTtypeid (CRT)
constexpr std::uintptr_t kTypeInfoEqual = 0x0061f00c;       // type_info::operator== (CRT)

constexpr std::uint32_t kBltColourFill = 0x400;  // DDBLT_COLORFILL

constexpr std::uint32_t kTooltipFont = 12;       // Dialog::Font index for measuring
constexpr std::uint32_t kTooltipTextFont = 0x20;  // the CStaticText's font argument
constexpr std::uint32_t kTooltipStyle = 0xc;
constexpr std::int32_t kTooltipPadding = 5;      // added to the text width
constexpr std::int32_t kTooltipBelowMouse = 30;  // the box starts this far below the mouse
constexpr std::uint32_t kStaticTextBytes = sizeof(ui::CStaticText);  // 0x44
constexpr std::int32_t kTooltipLine = 0x42d;     // dialog.cpp line of the out-of-memory check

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

// 0x423368..0x4233fc: an RGB dword (R in the low byte) as a 16-bit pixel.
std::uint32_t PackColour(std::uint32_t rgb, bool rgb565) {
    const std::uint32_t r = rgb & 0xff, g = (rgb >> 8) & 0xff, b = (rgb >> 16) & 0xff;
    if (rgb565) {
        return (r & 0xf8) << 8 | (g & 0xfc) << 3 | b >> 3;
    }
    return (r & 0xf8) << 7 | (g & 0xf8) << 2 | b >> 3;
}

}  // namespace

// Purpose: Draws a static image control: blits its surface to the screen
// surface at the control's position.
std::uint32_t __fastcall CStaticSurface_Draw(ui::CStaticSurface* self, void*, framework::CSurface* surface, const PixelRect* /*rectA*/,
                                             const PixelRect* /*rectB*/) {
    ui::CScreenElement* const element = self;
    const std::uint32_t y =
        element->Rect()->top;
    const std::uint32_t x =
        element->Rect()->left;
    return surface
        ->DDBltFast(x, y, self->surface, nullptr, 0);
}

// Purpose: Fills a text view's background in its colour (nothing for a
// transparent one), after its children's group.
std::uint32_t __fastcall CTextView_FillBackground(ui::ElementThis<ui::CTextView>* self, void*, framework::CSurface* surface, const PixelRect* rect) {
    auto* const view = ui::ObjectFromElement<ui::CTextView>(self);
    if (view->Element()->flag1f != 0) {
        // (EAX left over: mov eax, vbptr; mov al, flag)
        return msvc6::ByteOverLeftover(ui::Vbtable(view), view->Element()->flag1f);
    }
    PixelRect area;
    Intersect(&area, *rect, view->client);
    view->CScreenGroup::FillBackground(surface, rect);
    return ColourFill(surface, &area, view->background_colour);
}

// Purpose: Fills a list box's background in its colour; a transparent list
// box is filled anyway when it is a dropdown's list.
std::uint32_t __fastcall CListBox_FillBackground(ui::ElementThis<ui::CListBox>* self, void*, framework::CSurface* surface, const PixelRect* rect) {
    auto* const list = ui::ObjectFromElement<ui::CListBox>(self);
    const ui::CScreenElement* const element = list->Element();
    bool inDropdown = false;
    if (element->parent != 0) {
        inDropdown = typeid(*element->parent) == typeid(CDropdown);
    }
    if (!inDropdown && element->flag1f != 0) {
        return static_cast<std::uint32_t>(ui::Vbtable(list)[1]);  // (EAX left over)
    }
    PixelRect area;
    Intersect(&area, *rect, list->text_rect);
    list->CScreenGroup::FillBackground(surface, rect);
    return ColourFill(surface, &area, list->background_colour);
}

// Purpose: Draws a progress bar: the background, the filled part for the
// current value, then its children.
std::uint32_t __fastcall CProgressBar_Draw(ui::ElementThis<ui::CProgressBar>* self, void*, framework::CSurface* surface, const PixelRect* clip,
                                           const PixelRect* b) {
    auto* const progress = ui::ObjectFromElement<ui::CProgressBar>(self);
    PixelRect box = progress->Element()->rect;
    ScreenPixelFormat format;
    S3RE_CALL(kPixelFormat, Dialog_PixelFormat)(&format);
    const bool rgb565 = format.red_mask == kRed565 && format.green_mask == kGreen565 && format.blue_mask == kBlue565;
    const std::uint32_t background = PackColour(progress->back_colour, rgb565);
    const std::uint32_t bar = PackColour(progress->bar_colour, rgb565);

    BltFx fx;  // shared by both fills, as in the original
    box.left += 2;
    box.top += 1;
    box.right -= 2;
    box.bottom -= 1;
    Intersect(&box, box, *clip);
    if (box.right - box.left > 0) {
        fx.size = sizeof(BltFx);
        fx.fill_colour = background;
        surface
            ->DDBlt(&box, nullptr, nullptr, kBltColourFill, &fx);
    }
    box.left += 1;
    box.top += 1;
    box.right -= 1;
    box.bottom -= 1;
    const std::int32_t maximum = static_cast<std::int32_t>(progress->maximum);
    if (maximum != 0) {
        // imul (32 bits, wrapping) then idiv, as the original.
        const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(box.right - box.left) *
                                                      progress->value);
        box.right = box.left + scaled / maximum;
    }
    Intersect(&box, box, *clip);
    if (box.right - box.left > 0) {
        fx.size = sizeof(BltFx);
        fx.fill_colour = bar;
        surface
            ->DDBlt(&box, nullptr, nullptr, kBltColourFill, &fx);
    }
    return progress->CScreenGroup::Draw(surface, clip, b);
}

namespace {

}  // namespace

// Purpose: Opens a control's tooltip: a text box below the mouse, sized to
// the text and kept on the screen, added to the root screen.
void __fastcall CControl_ShowTooltip(ui::CControl* self, void*) {
    if (self->tooltip != nullptr) {
        return;
    }
    const char* empty = texts::kEmpty;
    const std::int32_t differs = self->tooltip_text.CompareChars(0, self->tooltip_text.len, empty,
                                                                 static_cast<std::uint32_t>(std::strlen(empty)));
    if (differs == 0) {
        return;
    }
    auto* const screen = self->Element()->GetScreen();
    const PixelRect screenRect = *screen->Element()->Rect();

    // Measure the text on the screen surface's DC.
    framework::CSurface* surface = S3RE_CALL(kDialogSurface, Dialog_Surface)();
    ddraw::DeviceContext dc = nullptr;
    ddraw::GetDCChecked(surface, &dc);
    UseForDrawing(dc, S3RE_CALL(kDialogFont, Dialog_Font)(kTooltipFont));
    const char* text = self->tooltip_text.ptr != nullptr ? self->tooltip_text.ptr : g_stringNullBuffer.get();
    PixelSize size;
    MeasureText(dc, text, static_cast<std::int32_t>(self->tooltip_text.len), &size);
    ddraw::ReleaseDCChecked(S3RE_CALL(kDialogSurface, Dialog_Surface)(), dc);

    // The box below the mouse, kept inside the screen.
    const auto mouseX = static_cast<std::int32_t>(self->mouse_x);
    const auto mouseY = static_cast<std::int32_t>(self->mouse_y);
    self->tooltip_x = self->mouse_x;
    self->tooltip_y = self->mouse_y;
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

    void* block = S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kStaticTextBytes);
    self->tooltip = block != nullptr
                        ? static_cast<ui::CStaticText*>(block)->Construct(&box, &self->tooltip_text, kTooltipTextFont)
                        : nullptr;
    if (self->tooltip == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kTooltipExpression, texts::kDialogFile,
                                                             kTooltipLine);
    }
    self->tooltip->SetFontType(kTooltipStyle);
    auto* const root = self->Element()->GetScreen();
    root->AddChild(self->tooltip);
}

using FillBackgroundFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, framework::CSurface* surface,
                                                    const PixelRect* rect);
using ShowTooltipFn = std::uint32_t(__fastcall*)(ui::CControl* self, void* edx);

using StaticSurfaceDrawFn = decltype(&CStaticSurface_Draw);
S3RE_HOOK(0x0041df40, CStaticSurface_Draw, StaticSurfaceDrawFn, Original_CStaticSurface_Draw, CStaticSurface_Draw);
S3RE_HOOK(0x00421a20, CTextView_FillBackground, decltype(&CTextView_FillBackground), Original_CTextView_FillBackground,
          CTextView_FillBackground);
S3RE_HOOK(0x00420340, CListBox_FillBackground, decltype(&CListBox_FillBackground), Original_CListBox_FillBackground,
          CListBox_FillBackground);
using ProgressDrawFn = decltype(&CProgressBar_Draw);
S3RE_HOOK(0x004232f0, CProgressBar_Draw, ProgressDrawFn, Original_CProgressBar_Draw, CProgressBar_Draw);
S3RE_HOOK(0x00418550, CControl_ShowTooltip, decltype(&CControl_ShowTooltip), Original_CControl_ShowTooltip, CControl_ShowTooltip);

}  // namespace s3re::game
