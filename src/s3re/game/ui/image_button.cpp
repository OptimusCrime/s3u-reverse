// CImageButton's construction (Dirk\dialog.cpp; layouts in re/ui_classes.md
// and controls_layout.h). Its drawing: ui_image_draws.cpp.
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
//
// CImageButton::CImageButton (0x0041abe0): (const RECT*, toggle, GFX file,
//   normal, pressed and hover frames, most derived) ret 0x1c: most derived:
//   vbptr = 0x655f98 and CScreenElement() on +0x60; CButton(*rect, toggle,
//   0); the four values at +0x4c..+0x58; vtables 0x655f94 / 0x655f10,
//   vtordisp vbtable[1] - 0x5c. EAX = this.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: only
// the base.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

ui::CImageButton::CImageButton(const RECT* place, std::uint32_t isToggle, std::uint32_t gfxFile,
                               std::uint32_t normalFrame, std::uint32_t pressedFrame, std::uint32_t hoverFrame)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCImageButton)), CButton(*place, isToggle) {
    S3RE_PART_FUNCTION(CImageButton_ConstructPart, 36);
    S3RE_ORIGINAL_VTABLE(this, kCImageButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCImageButton_element);
    file = gfxFile;
    normal = normalFrame;
    pressed = pressedFrame;
    hover = hoverFrame;
}

extern "C" ui::CImageButton* __fastcall CImageButton_ConstructPart(
    ui::CImageButton* self, S3RE_PART_EDX(void* edx) const RECT* place, std::uint32_t isToggle, std::uint32_t gfxFile,
    std::uint32_t normalFrame, std::uint32_t pressedFrame, std::uint32_t hoverFrame,
    std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a button drawn with GFX frames (normal, pressed, hover).
s3re::game::ui::CImageButton* __fastcall CImageButton_Construct(ui::CImageButton* button, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived) {
    return CImageButton_ConstructPart(button, S3RE_PART_EDX(nullptr) rect, toggle, file, normal, pressed, hover, mostDerived);
}

using ImageButtonConstructFn = decltype(&CImageButton_Construct);
S3RE_HOOK(0x0041abe0, CImageButton_Construct, ImageButtonConstructFn, Original_CImageButton_Construct,
          CImageButton_Construct);

}  // namespace s3re::game
