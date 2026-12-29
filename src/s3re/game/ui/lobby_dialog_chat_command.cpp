// CLobbyDialog::OnChatCommandButton (0x00446270, Dirk\LobbyDialogs.cpp;
// r20-part2). thiscall (sender) ret 4; EAX is what the final _Tidy left
// (a handler slot, no direct callers; not compared).
//   string text (_Tidy(false));
//   the sender (the element through the button's vbptr) is
//   - the /help button (+0x3340): text = "/help", and it is sent;
//   - the /whisper button (+0x33d4): text = "/whisper ";
//   - the /ignore button (+0x3468): text = "/ignore";
//   (each assigned through one temporary: _Tidy, assign(chars, strlen)
//   0x4021c0, text.assign(temporary, 0, npos), _Tidy(true));
//   the chat edit (+0x2a5c) gets the text (CEditControl::SetText 0x418b40),
//   the players list (+0x2b70) loses its selection (SelectLine(-1, 1)
//   0x425090), the edit's virtual base gets virtual slot 3 (0) (probably
//   the focus); for /help: OnSendChat 0x443de0 (the dialog's element);
//   text destroyed (erase, _Tidy(true)).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0).
// Unwinding (EH map 0x671410, handler 0x636078, 5 states): the text
// destroyed (~string, state 0) while complete; a temporary's _Tidy_free
// (states 1..3) during its assign; the text's _Tidy_free (state 4) during
// the final erase; ours: framework::UndoOnUnwind per state (c5).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace cc {
constexpr Dword kNoLine = 0xffffffffu;
}  // namespace cc

void AssignText(String* text, const char* chars) {
    String held;
    StartEmpty(&held);
    msvc6::String_AssignChars(&held, nullptr, chars, static_cast<std::uint32_t>(std::strlen(chars)));
    framework::UndoOnUnwind(  // states 1..3
        [&] { msvc6::String_AssignSubstr(text, nullptr, &held, 0, msvc6::detail::Npos()); },
        [&] { msvc6::String_TidyFree(&held, nullptr); });
    msvc6::String_Tidy(&held, nullptr, 1);
}

}  // namespace

namespace {
void ChatCommandBody(CLobbyDialog* self, const ui::CScreenElement* sender, String* text);
}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatCommandButton(CLobbyDialog* self, void* edx, ui::CScreenElement* sender);
using OnChatCommandFn = decltype(&CLobbyDialog_OnChatCommandButton);

S3RE_HOOK(0x00446270, CLobbyDialog_OnChatCommandButton, OnChatCommandFn, Original_CLobbyDialog_OnChatCommandButton,
          CLobbyDialog_OnChatCommandButton);

// Purpose: Puts a chat command (/help, /whisper, /ignore) into the lobby's
// chat line when its button is pressed; /help is sent right away.
std::uint32_t __fastcall CLobbyDialog_OnChatCommandButton(CLobbyDialog* self, void*, ui::CScreenElement* sender) {
    String text;
    StartEmpty(&text);
    framework::UndoOnUnwind([&] { ChatCommandBody(self, sender, &text); },  // state 0
                            [&] { Destroy(&text); });
    framework::UndoOnUnwind([&] { msvc6::String_Erase(&text, nullptr, 0, msvc6::detail::Npos()); },  // state 4
                            [&] { msvc6::String_TidyFree(&text, nullptr); });
    msvc6::String_Tidy(&text, nullptr, 1);
    return 0;
}

namespace {

// The body under state 0: the text chosen and put into the chat edit.
void ChatCommandBody(CLobbyDialog* self, const ui::CScreenElement* sender, String* textPtr) {
    String& text = *textPtr;
    bool send = false;
    if (self->help_button.Element() == sender) {
        AssignText(&text, texts::kChatHelp.c_str());
        send = true;
    } else if (self->whisper_button.Element() == sender) {
        AssignText(&text, texts::kChatWhisper.c_str());
    } else if (self->ignore_button.Element() == sender) {
        AssignText(&text, texts::kChatIgnore.c_str());
    }
    self->chat_edit.SetText(&text);
    self->player_list.SelectLine(cc::kNoLine, 1);
    self->chat_edit.Element()->SetFocus(nullptr);
    if (send) {
        self->OnSendChat(self->Element());
    }
}

}  // namespace

}  // namespace s3re::game::ui
