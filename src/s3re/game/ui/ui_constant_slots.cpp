// Virtual functions of the UI classes that only return a constant or
// nothing (final round s3, 2026-12-09). Each body is 1..8 bytes followed by
// nop padding, which Detours uses (CLAUDE.md "Detours and tiny functions").
// All thiscall, the stack arguments popped by `ret N`. A bool result is in
// AL; the originals leave the rest of EAX as it was, and some callers pass
// those bits on (CGroupControl::OnTimer 0x429f10 returns slot 5's EAX, whose
// upper bytes are the vbtable address it loaded last). So the bodies are
// the originals' instructions, written naked (fix wip/l3, 2026-12-09: the
// C++ bodies of round s3 cleared all of EAX), and the tests compare all of
// EAX, ECX, EDX and the flags.
//
// CScreenElement::OnLButtonDown (0x00415c80; slot 12, message type 0x10,
//   re/ui_classes.md; was CScreenElement::vf12): xor al, al; ret 14h: the
//   20-byte message by value, not handled.
// CScreenElement::OnFocusChanged (0x00415c90; slot 25, KillFocus calls it;
//   was CScreenElement::vf25): xor al, al; ret 4.
// CScreenElement::AcceptsFocus (0x00416180; slot 5: CDialog's Tab handler
//   skips children whose slot 5 returns 0; was CScreenElement::vf05):
//   xor al, al; ret.
// CControl::AcceptsFocus (0x00418800; CControl's slot 5, reached by tail
//   jumps from 7 thunks 0x429db3.. 0x42ad56; was UI_sub_418800): mov al, 1;
//   ret.
// NoOp_ret8 (0x0045c380): ret 8: an empty virtual function with two
//   arguments, shared by 66 vtable slots through identical code folding.
// CSiedlerMainWindow::vf25 (0x0045c390): mov eax, 1; ret 10h.
// Menus::CDrawThread::vf24 (0x00495fa0; the result handler of menu state 8,
//   re/ui_classes.md): mov al, 1; ret 14h: the event by value, handled.

#include "common/word_size.h"
#include "game/class_types.h"
#include "game/ui/ui_message.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>

namespace s3re::game {

// Purpose: A screen element's handler for a mouse button press: plain
// elements don't handle it (AL = 0; the 20-byte message by value).
std::uint32_t __fastcall CScreenElement_OnLButtonDown(ui::CScreenElement* /*self*/, void* /*edx*/,
                                                                       ui::Message /*message*/) {
    return 0;
}

// Purpose: A screen element's reaction to gaining or losing the focus:
// plain elements have none (AL = 0).
std::uint32_t __fastcall CScreenElement_OnFocusChanged(ui::CScreenElement* /*self*/, void* /*edx*/,
                                                                        std::uint32_t /*focused*/) {
    return 0;
}

// Purpose: Whether a screen element takes the keyboard focus (Tab skips the
// ones that don't): plain elements don't (AL = 0).
std::uint32_t __fastcall CScreenElement_AcceptsFocus(ui::CScreenElement* /*self*/, void* /*edx*/) {
    return 0;
}

// Purpose: Whether a control takes the keyboard focus: controls do (AL = 1).
void CControl_AcceptsFocus() {
    msvc6::NotIn64Bit("CControl_AcceptsFocus");
}

// Purpose: The empty virtual function with two arguments that many classes
// share (they do nothing in that slot).
void NoOp_ret8() {}

// Purpose: A slot of the game's main window that always answers 1 (meaning
// not known yet).
void CSiedlerMainWindow_vf25() {
    msvc6::NotIn64Bit("CSiedlerMainWindow_vf25");
}

// Purpose: The menu thread's result handler for menu state 8 (a state
// without a dialog of its own, probably unused): the event (20 bytes by
// value) counts as handled (AL = 1).
void CDrawThread_vf24() {
    msvc6::NotIn64Bit("CDrawThread_vf24");
}

using NakedFn = void (*)();

S3RE_HOOK_NAKED(0x00415c80, CScreenElement_OnLButtonDown, decltype(&CScreenElement_OnLButtonDown),
                Original_CScreenElement_OnLButtonDown,
                CScreenElement_OnLButtonDown);
S3RE_HOOK_NAKED(0x00415c90, CScreenElement_OnFocusChanged, decltype(&CScreenElement_OnFocusChanged),
                Original_CScreenElement_OnFocusChanged,
                CScreenElement_OnFocusChanged);
S3RE_HOOK_NAKED(0x00416180, CScreenElement_AcceptsFocus, decltype(&CScreenElement_AcceptsFocus),
                Original_CScreenElement_AcceptsFocus,
                CScreenElement_AcceptsFocus);
S3RE_HOOK_NAKED(0x00418800, CControl_AcceptsFocus, NakedFn, Original_CControl_AcceptsFocus, CControl_AcceptsFocus);
S3RE_HOOK_NAKED(0x0045c380, NoOp_ret8, NakedFn, Original_NoOp_ret8, NoOp_ret8);
S3RE_HOOK_NAKED(0x0045c390, CSiedlerMainWindow_vf25, NakedFn, Original_CSiedlerMainWindow_vf25,
                CSiedlerMainWindow_vf25);
S3RE_HOOK_NAKED(0x00495fa0, CDrawThread_vf24, NakedFn, Original_CDrawThread_vf24, CDrawThread_vf24);

}  // namespace s3re::game
