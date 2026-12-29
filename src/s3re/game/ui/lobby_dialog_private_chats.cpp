// CLobbyDialog::UpdatePrivateChatSlots (0x0044a590, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_44a590). thiscall () -> void (EAX not set on
// purpose). The lobby dialog shows up to three private chats; slot k has
// the partner's id (+0x5e70 + 4k, -1 = empty), a text view (+0x3500,
// +0x3958, +0x3db0: CTextView), an edit control (+0x4204, +0x4294, +0x4324)
// and a flag byte (+0x5e7c + k). The private chats are the dialog's
// WCValOrderedVector<CPrivateChat> at +0x5e18 (elements 0x17c bytes).
// For each slot, in order:
//   key = CPrivateChat(id) (0x5dc5f0); index = the vector's find(key, 1,
//   &index) (slot 3) when it has elements, else -1; ~key (0x5dc6f0);
//   - slots 0 and 1, not found: the next slot moves up: id[k] = id[k+1];
//     view[k].SetText(view[k+1].GetText()) (0x420890 / 0x420760), edit[k].
//     SetText(edit[k+1].GetText()) (0x418b40 / 0x418a10), each temporary
//     destroyed inline (erase 0x407b10, _Tidy(true)); id[k+1] = -1;
//   - found (any slot): when the element (data + FixIndex 0x44db00 (index)
//     * 0x17c) has its byte +0x174 set (IsFlag174 0x5dc750) and flag[k]
//     is set: flag[k] = 0, view[k].SetText(an empty string).
// The empty strings are built inline from "" through temporaries without
// allocations (slots 0 and 1: string(const char*) 0x407a50 and a copy
// 0x4078a0; slot 2: _Tidy + assign("", 0) 0x4021c0 and the copy); their
// allocator bytes are uninitialized frame bytes in the original, ours 0.
// Not mirrored: the unwinding (funcinfo of 0x636b3e, 26 states) of the
// temporaries and the key; only operator new failing inside the text
// copies could throw (as in the other lobby dialog members).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace chats {
constexpr int kSlots = 3;
constexpr Dword kNoChat = 0xffffffffu;
constexpr auto kFindMode = static_cast<watcom::FindMode>(1);
}  // namespace chats

// The text views of the three slots.
ui::CTextView& View(CLobbyDialog* self, int k) {
    return k == 0 ? self->private_view0 : k == 1 ? self->private_view1 : self->private_view2;
}

// The chat's index in the vector, or -1.
std::int32_t FindChat(CLobbyDialog* self, Dword id) {
    msvc6::ObjectBytes<PrivateChat> key;
    key->ConstructWithId(id);
    std::int32_t index = 0;
    std::int32_t found = -1;
    if (self->private_chats.length != 0 &&
        self->private_chats.Find(key.get(), chats::kFindMode, &index) != 0) {
        found = index;
    }
    key->Destroy();
    return found;
}

// The next slot's texts, taken over.
void CopyTexts(CLobbyDialog* self, int from, int to) {
    String text;
    View(self, to).SetText(View(self, from).GetText(&text));
    EraseAndTidy(&text);
    String line;
    self->private_edits[to].SetText(self->private_edits[from].GetText(&line));
    EraseAndTidy(&line);
}

void ClearIfFlagged(CLobbyDialog* self, int k, std::int32_t index) {
    const Dword fixed = ListOf(self->private_chats).FixIndex(static_cast<Dword>(index));
    if ((self->private_chats.Elements()[fixed].IsFlag174() & 0xff) == 0 || self->slot_flags[k] == 0) {
        return;
    }
    self->slot_flags[k] = 0;
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    View(self, k).SetText(&empty);
    EraseAndTidy(&empty);
}

}  // namespace

void __fastcall CLobbyDialog_UpdatePrivateChatSlots(CLobbyDialog* self, void* edx);
using UpdateSlotsFn = decltype(&CLobbyDialog_UpdatePrivateChatSlots);

S3RE_HOOK(0x0044a590, CLobbyDialog_UpdatePrivateChatSlots, UpdateSlotsFn,
          Original_CLobbyDialog_UpdatePrivateChatSlots, CLobbyDialog_UpdatePrivateChatSlots);

// Purpose: Keeps the lobby dialog's three private chat slots in step with
// the open private chats: a slot whose chat is gone takes the next slot's
// chat, and a slot whose chat was flagged (probably closed by the partner)
// has its text cleared once.
void __fastcall CLobbyDialog_UpdatePrivateChatSlots(CLobbyDialog* self, void*) {
    for (int k = 0; k < chats::kSlots; ++k) {
        const std::int32_t index = FindChat(self, self->slot_ids[k]);
        if (index == -1) {
            if (k + 1 < chats::kSlots) {
                self->slot_ids[k] = self->slot_ids[k + 1];
                CopyTexts(self, k + 1, k);
                self->slot_ids[k + 1] = chats::kNoChat;
            }
            continue;
        }
        ClearIfFlagged(self, k, index);
    }
}

}  // namespace s3re::game::ui
