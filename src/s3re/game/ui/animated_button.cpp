// CAnimatedButton's construction (Dirk\dialog.cpp; layouts in
// re/ui_classes.md and controls_layout.h).
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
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

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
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

// Shows the first sequence's last frame.
ui::CAnimatedButton::CAnimatedButton(const RECT* place, std::uint32_t isToggle, std::uint32_t a, std::uint32_t b,
                                     std::uint32_t c, std::uint32_t d)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCAnimatedButton)), CButton(*place, isToggle) {
    S3RE_PART_FUNCTION(CAnimatedButton_ConstructPart, 36);
    S3RE_ORIGINAL_VTABLE(this, kCAnimatedButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCAnimatedButton_element);
    state = 0;
    frame = 0;
    sequences[0] = a;
    sequences[1] = b;
    sequences[2] = d;  // (swapped in the original)
    sequences[3] = c;
    const std::uint32_t sequence = sequences[state];
    if (sequence == kNoFrame) {
        frame = kNoFrame;
        return;
    }
    auto* const graphics = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)();
    frame = graphics->SequenceFrameCount(sequence) - 1;
}

extern "C" ui::CAnimatedButton* __fastcall CAnimatedButton_ConstructPart(
    ui::CAnimatedButton* self, S3RE_PART_EDX(void* edx) const RECT* place, std::uint32_t isToggle, std::uint32_t a, std::uint32_t b,
    std::uint32_t c, std::uint32_t d, std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds an animated button (GFX sequences for its states),
// showing the first sequence's last frame.
s3re::game::ui::CAnimatedButton* __fastcall CAnimatedButton_Construct(ui::CAnimatedButton* button, void*, const RECT* rect,
                                                    std::uint32_t toggle, std::uint32_t a, std::uint32_t b,
                                                    std::uint32_t c, std::uint32_t d, std::uint32_t mostDerived) {
    return CAnimatedButton_ConstructPart(button, S3RE_PART_EDX(nullptr) rect, toggle, a, b, c, d, mostDerived);
}

using AnimatedButtonConstructFn = decltype(&CAnimatedButton_Construct);
S3RE_HOOK(0x0041b0a0, CAnimatedButton_Construct, AnimatedButtonConstructFn, Original_CAnimatedButton_Construct,
          CAnimatedButton_Construct);

}  // namespace s3re::game
