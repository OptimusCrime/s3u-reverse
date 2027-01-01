#include "game/framework/critical_section.h"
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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kTextAskLogOn = 0x9010d;  // raw-ok: a text id
constexpr std::uint32_t kMessageBoxQuestion = 3;
constexpr std::uint32_t kAnswerYes = 1;
constexpr std::uint32_t kCommandNameChanged = 2;  // PostCommand's command

void AskLogOn(CLogonDialog* self) {
    const std::uint32_t answer =
        ui::message::ShowTextMessage(self->graphics, self->draw_thread, kTextAskLogOn, kMessageBoxQuestion);
    if (answer == kAnswerYes) {
        self->LogOn(self->log_on_button.Element());
    }
}

// Under the lock (0x439df7..0x439ed1).
void StoreName(CLogonDialog* self) {
    std::string text = self->name_edit.GetText();
    self->shared->player_name = text;
    self->Element()->PostCommand(kCommandNameChanged, 0u);
}

void LogOnNow(CLogonDialog* self) {
    if (self->shared->online == 0) {
        ui::CScreenElement* const element = self != nullptr ? self->Element() : nullptr;
        self->LogOn(element);
        return;
    }
    const GameLock locked(self->shared->GetLock());
    StoreName(self);
}

}  // namespace

S3RE_METHOD(0x00439c20, CLogonDialog::OnPoll);

// The logon dialog's regular poll: asks whether to log on when a handler asked for that, and logs on (or, when already
// logged on, stores the new player name) when one was requested.
void CLogonDialog::OnPoll(ui::CScreenElement*) {
    if (unk_cc != 0) {
        AskLogOn(this);
    }
    if (prefill != 0) {
        LogOnNow(this);
    }
    *&prefill = 0;
    *&unk_cc = 0;
}

}  // namespace s3re::game
