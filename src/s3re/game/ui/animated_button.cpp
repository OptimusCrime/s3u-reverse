// CAnimatedButton's construction (Dirk\dialog.cpp; layouts in
// re/ui_classes.md and controls_layout.h).
// All thiscall; the class derives virtually from CScreenElement: how its
// constructor and destructor get at it is in control_building.h.
//
// CAnimatedButton::CAnimatedButton (0x0041b0a0): (const RECT*, toggle, a,
//   b, c, d, most derived) ret 0x1c: most derived: vbptr = 0x656038 and
//   CScreenElement() on +0x68; CButton(*rect, toggle, 0); current sequence
//   (+0x4c) = 0, frame (+0x50) = 0; vtables 0x656034 / 0x655fb0, vtordisp
//   vbtable[1] - 0x64; the sequences +0x54.. = a, b, d, c (the original
//   stores the last two arguments swapped); the frame = the first
//   sequence's frame count (CGraphicsData::SequenceFrameCount 0x5fad20, its
//   low 16 bits) - 1, or -1 for sequence -1. EAX = this.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: the
// CButton part (~CButton) around GraphicsData / SequenceFrameCount.

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/graphics/gfx_layout.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();

namespace {

constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::uintptr_t kGraphicsData = 0x004168c0;          // Dialog::GraphicsData (ours, no arguments)

}  // namespace

// Purpose: Builds an animated button (GFX sequences for its states),
// showing the first sequence's last frame.
s3re::game::ui::CAnimatedButton* __fastcall CAnimatedButton_Construct(ui::CAnimatedButton* button, void*, const RECT* rect,
                                                    std::uint32_t toggle, std::uint32_t a, std::uint32_t b,
                                                    std::uint32_t c, std::uint32_t d, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        PlaceElement(button, vbtables::kCAnimatedButton)->Construct();
    }
    framework::UndoOnUnwind([&] { button->CButton::Construct(*rect, toggle, 0); },
                            [&] { DestroyBuiltElement(button, mostDerived); });  // state 0
    button->state = 0;
    button->frame = 0;
    StoreVtables(button, vtables::kCAnimatedButton, vtables::kCAnimatedButton_element);
    button->sequences[0] = a;
    button->sequences[1] = b;
    button->sequences[2] = d;  // (swapped in the original)
    button->sequences[3] = c;
    const std::uint32_t sequence = button->sequences[button->state];
    if (sequence == kNoFrame) {
        button->frame = kNoFrame;
        return button;
    }
    std::uint32_t frames = 0;
    framework::UndoOnUnwind(
        [&] {
            framework::UndoOnUnwind(
                [&] {
                    auto* graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
                    frames = (graphics)->SequenceFrameCount(sequence);
                },
                [&] {
                    button->CButton::Destroy();
                });  // state 1
        },
        [&] { DestroyBuiltElement(button, mostDerived); });  // state 0
    button->frame = (frames & 0xffff) - 1;
    return button;
}

using AnimatedButtonConstructFn = decltype(&CAnimatedButton_Construct);
S3RE_HOOK(0x0041b0a0, CAnimatedButton_Construct, AnimatedButtonConstructFn, Original_CAnimatedButton_Construct,
          CAnimatedButton_Construct);

}  // namespace s3re::game
