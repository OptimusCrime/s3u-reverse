// CLobbyDialog::OnSendChat (0x00443de0, Dirk\LobbyDialogs.cpp; r20-part2;
// was Lobby_sub_443de0). thiscall (unused) ret 4; EAX is what the final
// _Tidy left (not used: a handler slot, no direct callers).
//   string text (_Tidy(false));
//   under the menu shared data's lock (+0xc8: GetLock 0x4672d0, CLock):
//     when the lobby manager's (+0xc8 -> +0x164) state group
//     (GetStateGroup 0x452390 (&group, 0), destroyed 0x5dac50 right away)
//     has its byte +0x28 set (folded getter 0x4373c0):
//       text = the chat edit control's (+0x2a5c) text (GetText 0x418a10
//       into a temporary, assign(x, 0, npos), the temporary destroyed
//       inline); when text is not empty (compare(0, len, "", 0)
//       0x40a140): manager->SendGroupChat(&text) 0x454140;
//       the edit control gets an empty text (built inline from "":
//       _Tidy, assign("", 0), copy, assign) (SetText 0x418b40);
//   text destroyed inline (_Split, erase(0, npos), _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635b89) of
// the group and the strings (only out-of-memory could throw); the lock's
// ~CLock is (EH state 1).

#include "game/framework/framework_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_manager_layout.h"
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

namespace sc {
S3RE_CODE_CONSTANT std::uintptr_t kComparePosChars = S3RE_CODE(0x0040a140, String_CompareChars);  // compare(pos, n, const char*, count)
}  // namespace sc

}  // namespace

void __fastcall CLobbyDialog_OnSendChat(CLobbyDialog* self, void* edx, ui::CScreenElement* unused);
using OnSendChatFn = decltype(&CLobbyDialog_OnSendChat);

S3RE_HOOK(0x00443de0, CLobbyDialog_OnSendChat, decltype(&CLobbyDialog_OnSendChat), Original_CLobbyDialog_OnSendChat, CLobbyDialog_OnSendChat);

// Purpose: Sends the text typed into the lobby's chat line to the current
// group (when the lobby is in a group) and empties the chat line.
void __fastcall CLobbyDialog_OnSendChat(CLobbyDialog* self, void*, ui::CScreenElement*) {
    String text;
    StartEmpty(&text);
    WithSharedLock(self->shared, [&] {
        msvc6::ObjectBytes<Group> group;
        const bool inGroup = self->shared->lobby_manager->GetStateGroup(group.get(), 0)->joined != 0;
        group->Destroy();
        if (!inGroup) {
            return;
        }
        String typed;
        text.AssignSubstr(self->chat_edit.GetText(&typed), 0, msvc6::detail::Npos());
        EraseAndTidy(&typed);
        if (static_cast<std::uint32_t>(S3RE_CALL(sc::kComparePosChars, msvc6::String_CompareChars)(&text, nullptr, 0, text.len, texts::kEmpty.c_str(), 0)) != 0) {
            self->shared->lobby_manager->SendGroupChat(&text);
        }
        String empty;
        BuildText(&empty, texts::kEmpty.c_str(), EmptyStart::kTidy, TextTemp::kAssign);
        self->chat_edit.SetText(&empty);
        EraseAndTidy(&empty);
    });
    EraseAndTidy(&text);
}

}  // namespace s3re::game::ui
