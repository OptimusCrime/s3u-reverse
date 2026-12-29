// CLobbyDialog::OnChatPlayerSelection (0x004449a0, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: the action functor +0x2c2c of the chat player list.
//
// The dialog's player vector +0x5dfc (a WCValVector<LobbyClient::CPlayer>,
// entries of 0x54 bytes; data +8, length +0x14):
// - empty: +0x5e50 = 0, +0x5e4c = +0x5e48 = -1; EAX = -1;
// - otherwise the index is checked as the library does it inline: out of
//   range (signed) it becomes 0 (negative) or length - 1, after the error
//   hook NoOp 0x59f200 (the empty-vector branch of that check, 0x4449ed, is
//   dead: the length is not 0 here); +0x5e4c = that entry's id
//   (Folded_GetMember4 0x618250);
// - when the selected player +0x5e48 is -1: EAX = -1; otherwise a
//   CPlayer(+0x5e48) 0x5d9ec0 on the stack is looked up in the vector (its
//   virtual slot 0xc (&player, 1, &found), only when the length is not 0;
//   not found: -1), the player destroyed (~CPlayer 0x5da200; EAX = its) and
//   +0x5e50 = found - index (the unchecked argument), 0 when not found.
// Unwinding (funcinfo 0x635d18): state 0 destroys the player.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "msvc6/try_finally.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
void __cdecl NoOp();  // 0x59f200
}  // namespace s3re::game

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace cs {
constexpr Dword kNone = 0xffffffffu;
S3RE_CODE_CONSTANT std::uintptr_t kVectorError = S3RE_CODE(0x0059f200, NoOp);  // NoOp (the library's error hook)
}  // namespace cs

// The inlined index check (0x4449cc).
std::int32_t CheckedIndex(CLobbyDialog* self, std::int32_t index) {
    PlayerVector& players = ListOf(self->players);
    const std::int32_t last = static_cast<std::int32_t>(players.length) - 1;
    if (index >= 0 && index <= last) {
        return index;
    }
    const std::int32_t checked = index < 0 ? 0 : last;
    watcom::ErrorHook(&players);
    return checked;
}

// The selected player's position in the vector (-1: not found).
std::int32_t FindSelected(CLobbyDialog* self) {
    msvc6::ObjectBytes<Player> player;
    player->ConstructWithId(self->selected);
    std::int32_t position = -1;
    S3RE_TRY {
        PlayerVector& players = ListOf(self->players);
        Dword found = 0;
        if (players.length != 0 && players.Virtual().Find(player.get(), 1, &found) != 0) {
            position = static_cast<std::int32_t>(found);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            player->Destroy();
        }
    } S3RE_END;
    player->Destroy();
    return position;
}

}  // namespace

void __fastcall CLobbyDialog_OnChatPlayerSelection(CLobbyDialog* self, void* edx, std::uintptr_t a, Dword index);
using OnChatPlayerSelectionFn = decltype(&CLobbyDialog_OnChatPlayerSelection);

S3RE_HOOK(0x004449a0, CLobbyDialog_OnChatPlayerSelection, decltype(&CLobbyDialog_OnChatPlayerSelection),
          Original_CLobbyDialog_OnChatPlayerSelection, CLobbyDialog_OnChatPlayerSelection);

// Purpose: The chat player list's selection moved: remembers the id of the
// player at the new position and where the selected chat partner is
// relative to it (probably to keep the selection on screen).
void __fastcall CLobbyDialog_OnChatPlayerSelection(CLobbyDialog* self, void*, std::uintptr_t, Dword index) {
    if (self->players.length == 0) {
        self->shown_offset = 0;
        self->first_shown = cs::kNone;
        self->selected = cs::kNone;
        return;
    }
    const std::int32_t at = CheckedIndex(self, static_cast<std::int32_t>(index));
    self->first_shown = self->players.Elements()[at].GetId();
    if (self->selected == cs::kNone) {
        return;
    }
    const std::int32_t position = FindSelected(self);
    self->shown_offset = position == -1 ? 0 : static_cast<Dword>(position) - index;
}

}  // namespace s3re::game::ui
