// The OK button of the menu message box (Dirk\netdialogs.cpp;
// netdialogs-r17).
//
// Menus::priv::CMessageBox::OnOk (0x00492d40): (sender) ret 4, thiscall,
//   the functor of the OK button. With an input field (+0xd0, a
//   CEditControl): its text (CEditControl::GetText 0x418a10 into a
//   temporary) is assigned to the caller's string (+0xc0) by the inlined
//   assign(x, 0, npos) (the same steps as 0x401d60: share the buffer when
//   its count allows, otherwise copy), then the temporary is destroyed
//   (its inlined _Split, erase(0, npos) and _Tidy(true)). The original's
//   path for "the caller's string is the temporary" is dead. Then the
//   dialog's CScreenElement part (vbptr +4) ends the dialog with result 1
//   (0x416140(1, 0)). EAX = that call's.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using msvc6::String;

constexpr std::uintptr_t kEditGetText = 0x00418a10;  // CEditControl::GetText (ours)
constexpr std::uintptr_t kEndDialog = 0x00416140;    // CScreenElement member (result, 0): ends the dialog (ours)
constexpr std::uint32_t kResultOk = 1;

}  // namespace

// Purpose: Closes the menu message box with "OK", handing the text typed
// into its input field (if it has one) back to the caller.
void __fastcall CMessageBox_OnOk(CMessageBox* self, void*, std::uintptr_t) {
    if (self->input_field != nullptr) {
        String text;
        self->input_field->GetText(&text);
        msvc6::String_AssignSubstr(self->text, nullptr, &text, 0, msvc6::detail::Npos());
        msvc6::String_Destroy(&text, nullptr);
    }
    self->Element()->PostCommand(kResultOk, 0);
}

using OnOkFn = std::uint32_t(__fastcall*)(CMessageBox* self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00492d40, CMessageBox_OnOk,decltype(&CMessageBox_OnOk), Original_CMessageBox_OnOk, CMessageBox_OnOk);

}  // namespace s3re::game
