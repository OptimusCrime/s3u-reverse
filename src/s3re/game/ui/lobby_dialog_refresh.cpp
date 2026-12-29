// CLobbyDialog::Refresh (0x00449b40, Dirk\LobbyDialogs.cpp; r20-part2; was
// Lobby_sub_449b40). thiscall (WCValOrderedVector<CChatMessage>* messages)
// ret 4; EAX = the messages' count (the loop's last read). Called once, by
// the lobby dialog's update, with the chat messages that came in.
//   selected = +0x5e48, firstShown = +0x5e4c, shownOffset = +0x5e50 (read
//   before anything else); LayoutChatZone 0x44bb50;
//   the title (+0x32b4, CStaticText::SetText 0x41c810 with a string by
//   value): text 0x900f4 + " " + the group name (+0x5e38);
//   the players list (+0x2b70): RemoveAllLines; for every player i (the
//   CPlayer vector +0x5dfc, 0x54 bytes a player; count +0x5e10): AddLine,
//   cell (i, 0) the name (0x5da3b0), cell (i, 1) the string +0x1c
//   (0x613910); when bit 0 of +0x50 (0x5da4f0): both cells coloured
//   0xff00, and 0xff3300 when the string +0x1c is "BB";
//   the selection: the line of player `selected` (the vector's find,
//   vtable slot 3, on CPlayer(id)), or -1; the top line: 0 when all fit,
//   else the line of `firstShown`, or max(0, selection - shownOffset),
//   at most players - visible lines (unsigned); ScrollTo, SelectLine(sel,
//   1);
//   FillGameList(+0x1fb8) 0x44aeb0; UpdatePrivateChatSlots 0x44a590; the
//   button +0x322c checked when +0x5e94 != 0 (SetChecked 0x41aa20: the
//   flag in the low byte, the upper bytes those of +0x5e94, as setne
//   leaves them);
//   every message (0x20 bytes, index check 0x44ddb0) into the chat view
//   (+0x2608, AppendLine(line, 1)): sender (+8) 0: "[Server]: " + text;
//   a sender in the players list: name + " [whispered]: " + text when bit
//   0 of +0x1c, else name + ": " + text; other senders: nothing.
// Every temporary string is destroyed as erase(0, npos) + _Tidy(true) (the
// original inlines some of them).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x636a0c).

#include "game/net/lobby_client_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"

#include <cstring>

// The functions called here.
namespace s3re::game {
s3re::msvc6::String* __fastcall LobbyPlayer_GetText1c(const lobby::Player* self, void*, s3re::msvc6::String* result);  // 0x613910
}  // namespace s3re::game
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace rf {
constexpr auto kFindExact = static_cast<watcom::FindMode>(1);
constexpr Dword kTitleText = 0x900f4;  // raw-ok: a text id
constexpr Dword kHighlight = 0xff00;  // raw-ok: a colour
constexpr Dword kBbHighlight = 0xff3300;  // raw-ok: a colour
constexpr Dword kNone = 0xffffffffu;

S3RE_CODE_CONSTANT std::uintptr_t kLayoutChatZone = S3RE_CODE(0x0044bb50, CLobbyDialog_LayoutChatZone);
S3RE_CODE_CONSTANT std::uintptr_t kAppendLine = S3RE_CODE(0x00420a40, CTextView_AppendLine);  // CTextView::AppendLine
S3RE_CODE_CONSTANT std::uintptr_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);
constexpr std::uint32_t kSetStaticText = 0x0041c810;
S3RE_CODE_CONSTANT std::uintptr_t kRemoveAllLines = S3RE_CODE(0x00423a70, CListView_RemoveAllLines);
S3RE_CODE_CONSTANT std::uintptr_t kAddLine = S3RE_CODE(0x004240f0, CListView_AddLine);
S3RE_CODE_CONSTANT std::uintptr_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);
S3RE_CODE_CONSTANT std::uintptr_t kSetCellTextColor = S3RE_CODE(0x00424780, CListView_SetCellTextColor);
S3RE_CODE_CONSTANT std::uintptr_t kVisibleLines = S3RE_CODE(0x00424570, CListView_GetFullyVisibleLineCount);
S3RE_CODE_CONSTANT std::uintptr_t kScrollTo = S3RE_CODE(0x00425110, CListView_ScrollTo);
S3RE_CODE_CONSTANT std::uintptr_t kSelectLine = S3RE_CODE(0x00425090, CListView_SelectLine);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerIndex = S3RE_CODE(0x0044d200, LobbyPlayerVector_FixIndex);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerName = S3RE_CODE(0x005da3b0, LobbyClient_CPlayer_GetName);     // also the messages' text
S3RE_CODE_CONSTANT std::uintptr_t kPlayerString1c = S3RE_CODE(0x00613910, GetMemberString1c);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerFlags = S3RE_CODE(0x005da4f0, LobbyClient_CPlayer_GetUnk50);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerWithId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kCompareText = S3RE_CODE(0x0040a0e0, String_CompareText);
S3RE_CODE_CONSTANT std::uintptr_t kFillGameList = S3RE_CODE(0x0044aeb0, CLobbyDialog_FillGameList);
S3RE_CODE_CONSTANT std::uintptr_t kUpdatePrivateChats = S3RE_CODE(0x0044a590, CLobbyDialog_UpdatePrivateChatSlots);
S3RE_CODE_CONSTANT std::uintptr_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);
S3RE_CODE_CONSTANT std::uintptr_t kMessageIndex = S3RE_CODE(0x0044ddb0, LobbyChatMessageVector_FixIndex);
S3RE_CODE_CONSTANT std::uintptr_t kMessageSender = S3RE_CODE(0x00451100, Folded_GetMember8);
S3RE_CODE_CONSTANT std::uintptr_t kMessageFlags = S3RE_CODE(0x005dc4d0, LobbyClient_CChatMessage_GetUnk1c);
}  // namespace rf

game::lobby::Player* PlayerAt(CLobbyDialog* self, Dword i) {
    const Dword index = ListOf(self->players).FixIndex(i);
    return self->players.Elements() + index;
}

// The players-list line of player `id` (the vector's find), or -1.
Dword FindPlayer(CLobbyDialog* self, Dword id) {
    msvc6::ObjectBytes<game::lobby::Player> player;
    player->ConstructWithId(id);
    std::int32_t line = 0;
    Dword result = rf::kNone;
    if (self->players.length != 0 && self->players.Find(player.get(), rf::kFindExact, &line) != 0) {
        result = line;
    }
    player->Destroy();
    return result;
}

void SetTitle(CLobbyDialog* self) {
    const char* const text = self->graphics->TextAddress(rf::kTitleText, kAllChars);
    String label;
    label.FromChars(text, kAllChars);
    String spaced;
    msvc6::String_ConcatChars(&spaced, &label, texts::kSpace.c_str());
    String title;
    msvc6::String_ConcatString(&title, &spaced, &self->group_name);
    // The argument by value: a copy (title, 0, -1), destroyed by the callee.
    String argument;
    const std::uint8_t allocator = 0;
    msvc6::String_FromSubstr(&argument, nullptr, &title, 0, kAllChars, &allocator);
    S3RE_CALL(rf::kSetStaticText, CStaticText_SetText)(&self->title, nullptr, argument);
    EraseAndTidy(&title);
    EraseAndTidy(&spaced);
    EraseAndTidy(&label);
}

// A copy of a chat message's text: the same code as CPlayer::GetName (both
// strings are at +0x0c), folded by the linker.
String* __fastcall ChatMessage_GetText(const ChatMessage* self, void*, String* result) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    result->Tidy(0);
    result->AssignSubstr(&self->text, 0, msvc6::detail::Npos());
    return result;
}
S3RE_FOLDED(0x005da3b0, LobbyClient_CPlayer_GetName, ChatMessage_GetText);

void FillPlayers(CLobbyDialog* self) {
    ui::CListView& list = self->player_list;
    list.RemoveAllLines();
    for (Dword i = 0; i < self->players.length; ++i) {
        list.AddLine(rf::kNone, 0);
        {
            String name;
            list.SetCellText(i, 0, PlayerAt(self, i)->GetName(&name));
            EraseAndTidy(&name);
        }
        {
            String extra;
            list.SetCellText(i, 1, S3RE_CALL(rf::kPlayerString1c, LobbyPlayer_GetText1c)(PlayerAt(self, i), nullptr, &extra));
            EraseAndTidy(&extra);
        }
        if ((PlayerAt(self, i)->GetUnk50() & 1) != 0) {
            list.SetCellTextColor(i, 0, rf::kHighlight);
            list.SetCellTextColor(i, 1, rf::kHighlight);
        }
        if ((PlayerAt(self, i)->GetUnk50() & 1) != 0) {
            String extra;
            const String* const got = S3RE_CALL(rf::kPlayerString1c, LobbyPlayer_GetText1c)(PlayerAt(self, i), nullptr, &extra);
            const bool bb = S3RE_CALL(rf::kCompareText, msvc6::String_CompareText)(got, nullptr, texts::kBb.c_str()) == 0;
            EraseAndTidy(&extra);
            if (bb) {
                list.SetCellTextColor(i, 0, rf::kBbHighlight);
                list.SetCellTextColor(i, 1, rf::kBbHighlight);
            }
        }
    }
}

void PlaceSelection(CLobbyDialog* self, Dword selected, Dword firstShown, Dword shownOffset) {
    ui::CListView* const list = &self->player_list;
    const Dword selection = FindPlayer(self, selected);
    Dword top = 0;
    if (self->players.length >= list->GetFullyVisibleLineCount()) {
        top = FindPlayer(self, firstShown);
        if (top == rf::kNone) {
            const auto back = static_cast<std::int32_t>(selection - shownOffset);
            top = back < 0 ? 0 : static_cast<Dword>(back);
        }
        const Dword count = self->players.length;
        if (top >= count - list->GetFullyVisibleLineCount()) {
            const Dword countAgain = self->players.length;
            top = countAgain - list->GetFullyVisibleLineCount();
        }
    }
    list->ScrollTo(top);
    list->SelectLine(selection, 1);
}

void AppendMessage(CLobbyDialog* self, ChatMessageVector* messages, Dword k) {
    const auto message = [&] {
        ChatMessage* const elements = messages->Elements();
        return elements + messages->FixIndex(k);
    };
    ui::CTextView* const view = &self->chat_view;
    if (message()->GetMember8() == 0) {
        String text;
        const String* const got = S3RE_CALL(0x005da3b0, ChatMessage_GetText)(message(), nullptr, &text);
        String line;
        msvc6::String_ConcatCharsLeft(&line, texts::kServerPrefix.c_str(), got);
        view->AppendLine(&line, 1);
        EraseAndTidy(&line);
        EraseAndTidy(&text);
        return;
    }
    const Dword line = FindPlayer(self, message()->GetMember8());
    if (static_cast<std::int32_t>(line) < 0) {
        return;
    }
    const bool whispered = (message()->GetUnk1c() & 1) != 0;
    String text;
    const String* const got = S3RE_CALL(0x005da3b0, ChatMessage_GetText)(message(), nullptr, &text);
    String who;
    const String* const name = PlayerAt(self, line)->GetName(&who);
    String prefix;
    msvc6::String_ConcatChars(&prefix, name, whispered ? texts::kWhispered.c_str() : texts::kColonSpace.c_str());
    String full;
    msvc6::String_ConcatString(&full, &prefix, got);
    view->AppendLine(&full, 1);
    EraseAndTidy(&full);
    EraseAndTidy(&prefix);
    EraseAndTidy(&who);
    EraseAndTidy(&text);
}

}  // namespace

void __fastcall CLobbyDialog_Refresh(CLobbyDialog* self, void* edx, ChatMessageVector* messages);
using RefreshFn = decltype(&CLobbyDialog_Refresh);

S3RE_HOOK(0x00449b40, CLobbyDialog_Refresh, decltype(&CLobbyDialog_Refresh), Original_CLobbyDialog_Refresh, CLobbyDialog_Refresh);

// Purpose: Redraws the lobby dialog after news from the lobby server: the
// title, the players list (keeping selection and scroll position), the
// games list, the private chat slots, and appends the new chat messages.
void __fastcall CLobbyDialog_Refresh(CLobbyDialog* self, void*, ChatMessageVector* messages) {
    const Dword selected = self->selected;
    const Dword firstShown = self->first_shown;
    const Dword shownOffset = self->shown_offset;
    self->LayoutChatZone();
    SetTitle(self);
    FillPlayers(self);
    PlaceSelection(self, selected, firstShown, shownOffset);
    self->FillGameList(&self->room_game_list);
    self->UpdatePrivateChatSlots();
    const Dword chats = self->messages.length;
    self->private_button.SetChecked((chats & 0xffffff00u) | (chats != 0 ? 1u : 0u));
    Dword k = 0;
    for (; k < messages->length; ++k) {
        AppendMessage(self, messages, k);
    }
}

}  // namespace s3re::game::ui
