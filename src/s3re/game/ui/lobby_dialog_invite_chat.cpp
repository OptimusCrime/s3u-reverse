// CLobbyDialog::OnPrivateChatButton (0x00444f50, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_444f50). thiscall (unused) ret 4; EAX is
// ~CPlayer's (a handler slot, no direct callers).
//   CPlayer own (0x5d9e20); under the shared data's lock (+0xc8): own =
//   the lobby client's (+0x160) own player (GetOwnPlayer 0x5dd3b0 into a
//   temporary, operator= 0x5da500, the temporary destroyed 0x5da200);
//   selected = +0x5e48 (the player picked in the player list):
//   - -1: message box (1) "Zuerst muß ein Spieler für den Chat ausgewählt
//     werden";
//   - the own player (EqualField4 0x606ac0 against CPlayer(selected)
//     0x5d9ec0, destroyed): message box (2) "Willst Du wirklich mit dir
//     selber quatschen?";
//   - otherwise, unless a private chat slot already has that partner
//     (+0x5e70, +0x5e74, +0x5e78) or the last slot is empty (+0x5e78 ==
//     -1; sic, as the original tests it): under the lock again: the client's OpenPrivateChat 0x5dd650
//     (the manager's (+0x164) state group (GetStateGroup 0x452390 (&group,
//     0)), &CPlayer(selected), 0); the group and the player destroyed;
//     then CLobbyDialog_OpenPrivateChat 0x44aba0 (selected, 0).
//   ~own.
// The message box texts are built inline (_Tidy, then a temporary assigned
// the text with strlen and copied: (x, 0, -1) by assign 0x401d60 for the
// first, by the copy constructor 0x4078a0 for the second) and destroyed
// inline (_Split, erase, _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635e0b), but
// for ~CLock of the shared data's lock (struct Lock's destructor).

#include "game/framework/framework_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace pc {
constexpr int kSlots = 3;
constexpr Dword kNone = 0xffffffffu;
S3RE_CODE_CONSTANT std::uintptr_t kAddChatSlot = S3RE_CODE(0x0044aba0, CLobbyDialog_OpenPrivateChat);      // CLobbyDialog_OpenPrivateChat
constexpr Dword kBoxOk = 1;
constexpr Dword kBoxQuestion = 2;  // probably a yes/no box
}  // namespace pc

void ShowBox(CLobbyDialog* self, const char* text, TextTemp temp, Dword kind) {
    String message;
    BuildText(&message, text, EmptyStart::kTidy, temp);
    self->menu_thread->ShowMessageBox(&message, kind);
    EraseAndTidy(&message);
}

bool IsOwnPlayer(const Player& own, Dword selected) {
    msvc6::ObjectBytes<Player> player;
    player->ConstructWithId(selected);
    const bool same = own.IsSame(player.get());
    player->Destroy();
    return same;
}

void StartChat(CLobbyDialog* self) {
    WithSharedLock(self->shared, [&] {
        msvc6::ObjectBytes<Player> player;
        player->ConstructWithId(self->selected);
        msvc6::ObjectBytes<Group> group;
        const Group* const got = self->shared->lobby_manager->GetStateGroup(group.get(), 0);
        self->shared->lobby_client->OpenPrivateChat(got, player.get(), 0);
        group->Destroy();
        player->Destroy();
        self->OpenPrivateChat(self->selected, 0);
    });
}

}  // namespace

void __fastcall CLobbyDialog_OnPrivateChatButton(CLobbyDialog* self, void* edx, std::uintptr_t unused);
using OnPrivateChatFn = decltype(&CLobbyDialog_OnPrivateChatButton);

S3RE_HOOK(0x00444f50, CLobbyDialog_OnPrivateChatButton, decltype(&CLobbyDialog_OnPrivateChatButton), Original_CLobbyDialog_OnPrivateChatButton,
          CLobbyDialog_OnPrivateChatButton);

// Purpose: Starts a private chat with the player selected in the lobby's
// player list (in a free chat slot), or tells the player to pick someone
// else first.
void __fastcall CLobbyDialog_OnPrivateChatButton(CLobbyDialog* self, void*, std::uintptr_t) {
    msvc6::ObjectBytes<Player> own;
    own->Construct();
    WithSharedLock(self->shared, [&] {
        msvc6::ObjectBytes<Player> mine;
        own->Assign(self->shared->lobby_client->GetOwnPlayer(mine.get()));
        mine->Destroy();
    });
    const Dword selected = self->selected;
    if (selected == pc::kNone) {
        ShowBox(self, texts::kLobbyPickChatPartner.c_str(), TextTemp::kAssignCopy, pc::kBoxOk);
    } else if (IsOwnPlayer(*own.get(), selected)) {
        ShowBox(self, texts::kLobbyChatWithYourself.c_str(), TextTemp::kAssign, pc::kBoxQuestion);
    } else {
        bool open = false;
        for (int k = 0; k < pc::kSlots; ++k) {
            open |= self->slot_ids[k] == selected;
            if (open) {
                break;
            }
        }
        if (!open && self->slot_ids[pc::kSlots - 1] != pc::kNone) {
            StartChat(self);
        }
    }
    own->Destroy();
}

}  // namespace s3re::game::ui
