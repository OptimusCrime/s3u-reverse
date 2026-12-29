// CLobbyDialog::OnPrivateChatSend (0x00445700, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_445700). thiscall (sender) ret 4; EAX is what
// the final _Tidy left (a handler slot, no direct callers; not compared).
//   string text (_Tidy(false));
//   the private chat slot k whose send button (+0x43b4, +0x4434, +0x44b4;
//   the element through the button's vbptr) is `sender` (else
//   Win32::ThrowAssertmentFailed 0x6119b0 ("Invalid sender",
//   LobbyDialogs.cpp, 1625), which throws): partner = the slot's id
//   (+0x5e70 + 4k); text = the slot's edit control's (+0x4204, +0x4294,
//   +0x4324) text (GetText 0x418a10 into a temporary, assign(x, 0, npos),
//   the temporary destroyed inline); the edit control gets an empty text
//   (built inline from "") (SetText 0x418b40);
//   when text is not "" (compare 0x40a0e0): under the shared data's lock
//   (+0xc8): the lobby client's (+0x160) SendPrivateChatMessage 0x5dd6b0
//   (&CPrivateChat(partner) 0x5dc5f0, &text), the chat destroyed 0x5dc6f0;
//   text destroyed inline (erase, _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635fa3), but
// for ~CLock of the shared data's lock (EH state 22); the assert's throw
// leaves only the empty text behind (no allocation).

#include "game/framework/framework_layout.h"
#include "game/ui/controls_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace cs {
constexpr std::int32_t kInvalidSenderLine = 1625;
S3RE_CODE_CONSTANT std::uintptr_t kCompareText = S3RE_CODE(0x0040a0e0, String_CompareText);
constexpr std::uint32_t kThrowAssert = 0x006119b0;      // Win32::ThrowAssertmentFailed
}  // namespace cs

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnPrivateChatSend(CLobbyDialog* self, void* edx, ui::CScreenElement* sender);
using OnChatSendFn = decltype(&CLobbyDialog_OnPrivateChatSend);

S3RE_HOOK(0x00445700, CLobbyDialog_OnPrivateChatSend, OnChatSendFn, Original_CLobbyDialog_OnPrivateChatSend,
          CLobbyDialog_OnPrivateChatSend);

// Purpose: Sends the line typed into one of the three private chat windows
// to that chat's partner and empties the line.
std::uint32_t __fastcall CLobbyDialog_OnPrivateChatSend(CLobbyDialog* self, void*, ui::CScreenElement* sender) {
    String text;
    StartEmpty(&text);
    int slot = 0;
    while (slot < 3 && self->private_send_buttons[slot].Element() != sender) {
        ++slot;
    }
    if (slot == 3) {
        S3RE_CALL(cs::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidSender, texts::kLobbyDialogsFile,
                                                                 cs::kInvalidSenderLine);
        return 0;  // not reached: the assert throws
    }
    const Dword partner = self->slot_ids[slot];
    ui::CEditControl& edit = self->private_edits[slot];
    String typed;
    text.AssignSubstr(edit.GetText(&typed), 0, msvc6::detail::Npos());
    EraseAndTidy(&typed);
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    edit.SetText(&empty);
    EraseAndTidy(&empty);
    if (static_cast<std::uint32_t>(S3RE_CALL(cs::kCompareText, msvc6::String_CompareText)(&text, nullptr, texts::kEmpty.c_str())) != 0) {
        WithSharedLock(self->shared, [&] {
            msvc6::ObjectBytes<PrivateChat> chat;
            chat->ConstructWithId(partner);
            self->shared->lobby_client->SendPrivateChatMessage(chat.get(), &text);
            chat->Destroy();
        });
    }
    EraseAndTidy(&text);
    return 0;
}

}  // namespace s3re::game::ui
