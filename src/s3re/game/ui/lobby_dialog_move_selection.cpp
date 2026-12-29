// CLobbyDialog::OnMoveSelectionButton (0x00445f90, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (sender) ret 4: the functor of three buttons of the lobby dialog.
//
// The sender is compared with the elements (virtual bases, a null check
// on the control's address as everywhere) of the buttons +0x5c20 (mask 1),
// +0x5b8c (2) and +0x5cb4 (4); another sender: ThrowAssertmentFailed
// 0x6119b0 ("Invalid sender", LobbyDialogs.cpp, 1675).
// - The mask allowed in +0x5e34: under the shared data's (+0xc8) lock
//   (GetLock 0x4672d0, CLock 0x60da00) the manager's (shared +0x164)
//   CLobbyManager::MoveSelection 0x457330 (mask); ~CLock 0x60da20, EAX =
//   its.
// - Otherwise the text 0x9008b (CGraphicsData::TextAddress 0x5faaa0 on
//   +0xc4, (id, -1)) in a message box: message = string(string(text), 0,
//   -1) inline (the strings' allocator bytes: the sender's low byte, the
//   argument slot; _Tidy(false) 0x402170, assign_cstr_n 0x4021c0 with
//   strlen, assign_substr 0x401d60 (x, 0, -1) into the copy and (x, 0,
//   npos) into the message, the copy _Tidy(true), the text's temporary
//   released inline); ShowMessageBox 0x496d50 on +0xc0 (&message, 1); the
//   message erased inline (_Split inlined, memmove, _Grow) and released
//   inline: EAX = 0 without a buffer, the decremented reference count in
//   the buffer address's low byte (a shared buffer), or operator delete's.
// Unwinding (funcinfo 0x6713c0): the lock (state 0); the message
// (_Tidy_free 0x401d20 while built, ~string 0x401b60 around the message
// box, _Tidy_free while destroyed), the temporaries (_Tidy_free; the text's
// from its copy's start on, the copy from the message's assignment on).

#include "game/net/menu_shared_lock.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/allocator_byte.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// framework/win32_locks.cpp
// net/menu_shared_data.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kThrowAssert = 0x006119b0;     // Win32::ThrowAssertmentFailed

constexpr std::int32_t kInvalidSenderLine = 1675;
constexpr std::uint32_t kTextCantMove = 0x9008b;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;   // TextAddress's second argument

void ShowCantMove(CLobbyDialog* self, std::uint8_t allocator) {
    ui::message::MessageForm form;
    form.end = ui::message::End::kRelease;
    ui::message::ShowTextMessage(self->graphics, self->menu_thread, kTextCantMove, kAnyRace, allocator, form);
}

}  // namespace

void __fastcall CLobbyDialog_OnMoveSelectionButton(CLobbyDialog* self, void* edx, ui::CScreenElement* sender);
using OnMoveSelectionFn = decltype(&CLobbyDialog_OnMoveSelectionButton);

S3RE_HOOK(0x00445f90, CLobbyDialog_OnMoveSelectionButton, decltype(&CLobbyDialog_OnMoveSelectionButton),
          Original_CLobbyDialog_OnMoveSelectionButton, CLobbyDialog_OnMoveSelectionButton);

// Purpose: One of the three buttons of the lobby dialog that move a
// selection (probably the player or group list's) was pressed: the lobby
// manager makes the move when it is allowed, otherwise a message says it
// can't be done.
void __fastcall CLobbyDialog_OnMoveSelectionButton(CLobbyDialog* self, void*, ui::CScreenElement* sender) {
    const std::uint32_t mask = sender == self->previous_button.Element() ? 1u
                         : sender == self->next_button.Element()   ? 2u
                         : sender == self->last_button.Element()   ? 4u
                                                                   : 0u;
    if (mask == 0) {
        S3RE_CALL(kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidSender.c_str(),
                                                             texts::kLobbyDialogsFile.c_str(), kInvalidSenderLine);
        return;  // not reached: the assert throws
    }
    if ((self->selection_position & mask) != 0) {
        WithSharedLock(self->shared, [&] { self->shared->lobby_manager->MoveSelection(mask); });
        return;
    }
    ShowCantMove(self, msvc6::AllocatorByteFrom(sender));
}

}  // namespace s3re::game
