#include "game/framework/critical_section.h"
#include "game/ui/controls_layout.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menus_layout.h"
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
    const std::uint32_t answer = self->draw_thread->ShowText(kTextAskLogOn, kMessageBoxQuestion);
    if (answer == kAnswerYes) {
        self->LogOn(self->log_on_button.Element());
    }
}

// Under the lock.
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

// The logon dialog's regular poll: asks once whether this is the first log-on if the dialog was made for that, and logs on (or, when
// already logged on, stores the new player name) if it was filled in.
void CLogonDialog::OnPoll(ui::CScreenElement*) {
    if (ask_first_logon != 0) {
        AskLogOn(this);
    }
    if (prefill != 0) {
        LogOnNow(this);
    }
    prefill = 0;
    ask_first_logon = 0;
}

}  // namespace s3re::game
