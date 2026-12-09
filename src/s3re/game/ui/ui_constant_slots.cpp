// Virtual functions of the UI classes that only return a constant or
// nothing (final round s3, 2026-12-09). Each body is 1..8 bytes followed by
// nop padding, which Detours uses (CLAUDE.md "Detours and tiny functions").
// All thiscall, the stack arguments popped by `ret N`. A bool result is in
// AL; the originals leave the rest of EAX as it was, and their callers use
// only AL (bool results by the MSVC 6 convention), so EAX is compared in AL.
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

#include "hooks.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// The 20-byte UI message the slots get by value (5 dwords).
struct UiMessageWords {
    std::uint32_t words[5];
};

// Purpose: A screen element's handler for a mouse button press: plain
// elements don't handle it.
bool __fastcall CScreenElement_OnLButtonDown(void* /*self*/, void* /*edx*/, UiMessageWords /*message*/) {
    return false;
}

// Purpose: A screen element's reaction to gaining or losing the focus:
// plain elements have none (returns false).
bool __fastcall CScreenElement_OnFocusChanged(void* /*self*/, void* /*edx*/, std::uint32_t /*focused*/) {
    return false;
}

// Purpose: Whether a screen element takes the keyboard focus (Tab skips the
// ones that don't): plain elements don't.
bool __fastcall CScreenElement_AcceptsFocus(void* /*self*/, void* /*edx*/) {
    return false;
}

// Purpose: Whether a control takes the keyboard focus: controls do.
bool __fastcall CControl_AcceptsFocus(void* /*self*/, void* /*edx*/) {
    return true;
}

// Purpose: The empty virtual function with two arguments that many classes
// share (they do nothing in that slot).
void __fastcall NoOp_ret8(void* /*self*/, void* /*edx*/, std::uint32_t /*a*/, std::uint32_t /*b*/) {}

// Purpose: A slot of the game's main window that always answers 1 (meaning
// not known yet).
std::uint32_t __fastcall CSiedlerMainWindow_vf25(void* /*self*/, void* /*edx*/, std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t) {
    return 1;
}

// Purpose: The menu thread's result handler for menu state 8 (a state
// without a dialog of its own, probably unused): the event counts as handled.
bool __fastcall CDrawThread_vf24(void* /*self*/, void* /*edx*/, UiMessageWords /*event*/) {
    return true;
}

using MessageSlotFn = bool(__fastcall*)(void* self, void* edx, UiMessageWords message);
using FlagSlotFn = bool(__fastcall*)(void* self, void* edx, std::uint32_t focused);
using BoolSlotFn = bool(__fastcall*)(void* self, void* edx);
using NoOp2Fn = void(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Constant4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t, std::uint32_t, std::uint32_t,
                                               std::uint32_t);

S3RE_HOOK(0x00415c80, CScreenElement_OnLButtonDown, MessageSlotFn, Original_CScreenElement_OnLButtonDown,
          CScreenElement_OnLButtonDown);
S3RE_HOOK(0x00415c90, CScreenElement_OnFocusChanged, FlagSlotFn, Original_CScreenElement_OnFocusChanged,
          CScreenElement_OnFocusChanged);
S3RE_HOOK(0x00416180, CScreenElement_AcceptsFocus, BoolSlotFn, Original_CScreenElement_AcceptsFocus,
          CScreenElement_AcceptsFocus);
S3RE_HOOK(0x00418800, CControl_AcceptsFocus, BoolSlotFn, Original_CControl_AcceptsFocus, CControl_AcceptsFocus);
S3RE_HOOK(0x0045c380, NoOp_ret8, NoOp2Fn, Original_NoOp_ret8, NoOp_ret8);
S3RE_HOOK(0x0045c390, CSiedlerMainWindow_vf25, Constant4Fn, Original_CSiedlerMainWindow_vf25,
          CSiedlerMainWindow_vf25);
S3RE_HOOK(0x00495fa0, CDrawThread_vf24, MessageSlotFn, Original_CDrawThread_vf24, CDrawThread_vf24);

// ---------------------------------------------------------------------------
// Tests (test/raw_call.h): random ECX, EDX, EAX and stack arguments; the
// masked EAX and the bytes popped compared.
// ---------------------------------------------------------------------------

namespace {

template <typename Fn>
const void* const* OriginalOf(Fn* original) {
    return reinterpret_cast<const void* const*>(original);
}

template <typename Fn>
const void* Ours(Fn function) {
    return reinterpret_cast<const void*>(function);
}

}  // namespace

S3RE_TEST(UiConstantSlots_MatchOriginal) {
    const test::TinyFunction functions[] = {
        {"CScreenElement_OnLButtonDown", OriginalOf(&Original_CScreenElement_OnLButtonDown),
         Ours(&CScreenElement_OnLButtonDown), 5, 0xFF},
        {"CScreenElement_OnFocusChanged", OriginalOf(&Original_CScreenElement_OnFocusChanged),
         Ours(&CScreenElement_OnFocusChanged), 1, 0xFF},
        {"CScreenElement_AcceptsFocus", OriginalOf(&Original_CScreenElement_AcceptsFocus),
         Ours(&CScreenElement_AcceptsFocus), 0, 0xFF},
        {"CControl_AcceptsFocus", OriginalOf(&Original_CControl_AcceptsFocus), Ours(&CControl_AcceptsFocus), 0, 0xFF},
        {"NoOp_ret8", OriginalOf(&Original_NoOp_ret8), Ours(&NoOp_ret8), 2, 0},
        {"CSiedlerMainWindow_vf25", OriginalOf(&Original_CSiedlerMainWindow_vf25), Ours(&CSiedlerMainWindow_vf25), 4,
         0xFFFFFFFFu},
        {"CDrawThread_vf24", OriginalOf(&Original_CDrawThread_vf24), Ours(&CDrawThread_vf24), 5, 0xFF},
    };
    test::CompareTinyFunctions(ctx, functions);
}

S3RE_TEST(UiConstantSlots_ComparisonDetectsWrongImplementation) {
    // A wrong constant (true for false) and a wrong `ret N` (5 arguments
    // for 1, the same constant).
    const test::TinyFunction wrongs[][1] = {
        {{"constant", OriginalOf(&Original_CScreenElement_AcceptsFocus), Ours(&CControl_AcceptsFocus), 0, 0xFF}},
        {{"ret N", OriginalOf(&Original_CScreenElement_OnFocusChanged), Ours(&CScreenElement_OnLButtonDown), 1,
          0xFF}},
    };
    for (const auto& wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        test::CompareTinyFunctions(probe, wrong);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

}  // namespace s3re::game
