// CLogonDialog::OnPoll (0x00439c20; Dirk\LobbyDialogs.cpp; a start Ghidra
// missed, wip/b1-part3: re/extra_functions.tsv). thiscall (a) ret 4: the
// logon dialog's poll functor (+0x578, the action slot +0x378): handles the
// requests the dialog's other handlers left in two flags.
//
// - +0xcc set: the question 0x9010d (TextAddress 0x5faaa0 on +0xc4 (id,
//   -1)) in a message box (ShowMessageBox 0x496d50 on +0xc8, (&message,
//   3)), built and destroyed inline (inline_message_kit.h; the allocator
//   bytes are an uninitialized frame byte, ours 0); answer 1: LogOn
//   0x43a130 with the element of the button +0x2dc (vbptr +0x2e0, null
//   check on the control's address);
// - +0xcd set:
//   - with the shared data's (+0xc0) flag +0x15c, under its lock (GetLock
//     0x4672d0, CLock 0x60da00 / 0x60da20): its string +0x13c =
//     the text of the edit control +0x1bc (embedded; CEditControl::GetText
//     0x418a10, assign_substr 0x401d60(x, 0, npos)), the text erased
//     (erase(0, npos) inlined: the same steps as 0x407b10) and freed; the
//     dialog's element (vbptr +4) gets PostCommand 0x416140 (2, 0);
//   - otherwise LogOn with the dialog's element (null check on the dialog).
// Then both flags cleared (not on unwinding: the EH map has no state for
// them). EAX: ~CLock's or LogOn's when +0xcd was set; otherwise its low
// byte is 0 and the rest is left over (ours 0).
// Unwinding (funcinfo 0x66f910): the message as in the kit, the lock, the
// text (~string 0x401b60 while live, _Tidy_free 0x401d20 while erased).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// ui/lobby_logon.cpp
void __fastcall CLogonDialog_LogOn(CLogonDialog* self, void*, ui::CScreenElement* sender);
// ui/ui_group_children.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kLogOn = 0x0043a130;          // CLogonDialog::LogOn

constexpr std::uint32_t kTextAskLogOn = 0x9010d;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kMessageBoxQuestion = 3;
constexpr std::uint32_t kAnswerYes = 1;
constexpr std::uint32_t kCommandNameChanged = 2;  // PostCommand's command

void AskLogOn(CLogonDialog* self) {
    std::uint32_t answer = 0;
    ui::message::MessageForm form;
    form.mode = kMessageBoxQuestion;
    form.answer = &answer;
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, kTextAskLogOn, kAnyRace, 0, form);
    if (answer == kAnswerYes) {
        self->LogOn(self->log_on_button.Element());
    }
}

// Under the lock (0x439df7..0x439ed1).
void StoreName(CLogonDialog* self) {
    String text;
    self->name_edit.GetText(&text);
    S3RE_TRY {
        msvc6::String_AssignSubstr(&self->shared->player_name, nullptr, &text, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            text.Destroy();
        }
    } S3RE_END;
    S3RE_TRY {
        msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            ui::message::TidyFree(&text);
        }
    } S3RE_END;
    text.Tidy(1u);
    self->Element()->PostCommand(kCommandNameChanged, 0u);
}

void LogOnNow(CLogonDialog* self) {
    if (self->shared->online == 0) {
        ui::CScreenElement* const element = self != nullptr ? self->Element() : nullptr;
        self->LogOn(element);
        return;
    }
    framework::CLock lock{};  // a Win32::CLock
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        StoreName(self);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

}  // namespace

void __fastcall CLogonDialog_OnPoll(CLogonDialog* self, void* edx, std::uintptr_t a);
using OnPollFn = decltype(&CLogonDialog_OnPoll);

S3RE_HOOK(0x00439c20, CLogonDialog_OnPoll, decltype(&CLogonDialog_OnPoll), Original_CLogonDialog_OnPoll, CLogonDialog_OnPoll);

// Purpose: The logon dialog's regular poll: asks whether to log on when a
// handler asked for that, and logs on (or, when already logged on, stores
// the new player name) when one was requested.
void __fastcall CLogonDialog_OnPoll(CLogonDialog* self, void*, std::uintptr_t) {
    if (self->unk_cc != 0) {
        AskLogOn(self);
    }
    if (self->prefill != 0) {
        LogOnNow(self);
    }
    *&self->prefill = 0;
    *&self->unk_cc = 0;
}

}  // namespace s3re::game
