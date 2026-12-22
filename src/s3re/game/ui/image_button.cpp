// CImageButton's construction (Dirk\dialog.cpp; layouts in re/ui_classes.md
// and controls_layout.h). Its drawing: ui_image_draws.cpp.
// All thiscall; the class derives virtually from CScreenElement: how its
// constructor and destructor get at it is in control_building.h.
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

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Purpose: Builds a button drawn with GFX frames (normal, pressed, hover).
s3re::game::ui::CImageButton* __fastcall CImageButton_Construct(ui::CImageButton* button, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        PlaceElement(button, vbtables::kCImageButton)->Construct();
    }
    framework::UndoOnUnwind([&] { button->CButton::Construct(*rect, toggle, 0); },
                            [&] { DestroyBuiltElement(button, mostDerived); });
    button->file = file;
    button->normal = normal;
    button->pressed = pressed;
    button->hover = hover;
    StoreVtables(button, vtables::kCImageButton, vtables::kCImageButton_element);
    return button;
}

using ImageButtonConstructFn = decltype(&CImageButton_Construct);
S3RE_HOOK(0x0041abe0, CImageButton_Construct, ImageButtonConstructFn, Original_CImageButton_Construct,
          CImageButton_Construct);

}  // namespace s3re::game
