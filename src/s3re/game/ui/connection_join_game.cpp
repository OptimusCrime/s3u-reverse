#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/simulation_version.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "game/framework/running_session.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;
using framework::CRunningSession;

// The local CRunningSession.
constexpr std::uint32_t kFlagAmazons = 1;

constexpr std::uint32_t kTextBusy = 0x900b3;        // raw-ok: a text id
constexpr std::uint32_t kTextNoGame = 0x90019;      // raw-ok: a text id
constexpr std::uint32_t kTextOtherBuild = 0x9001a;  // raw-ok: a text id
constexpr std::uint32_t kTextNoAmazons = 0x9015d;   // raw-ok: a text id
constexpr std::uint32_t kTextNoName = 0x90070;      // raw-ok: a text id
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::uint32_t kCdNormal = 8;  // PromptForCD's CD argument
constexpr std::uint32_t kCdAmazons = 9;
constexpr std::int32_t kRequestJoin = 4;   // the requested net state: join a game
constexpr std::uint32_t kCommandJoin = 9;  // PostCommand's command (probably "continue to the game launch")

void ShowText(CConnectionDialog* self, std::uint32_t textId) {
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, textId);
}

// The name edit's text.
std::string Name(CConnectionDialog* self) {
    std::string text = self->name_edit->GetText();
    return text;
}

bool AmazonsGame(const CRunningSession& session) { return (session.options & kFlagAmazons) != 0; }

// The local session = the shared data's (0x47f5f7..0x47f630), the player name stored.
void TakeSession(CConnectionDialog* self, CRunningSession& session) {
    session = self->shared->session;
    self->shared->player_name = Name(self);
}

bool CdPresent(CConnectionDialog* self, const CRunningSession& session) {
    return !self->draw_thread->PromptForCD(AmazonsGame(session) ? kCdAmazons : kCdNormal, 0u).empty();
}

// The join request (0x47fb6c..0x47fc16), under the lock.
void RequestJoin(CConnectionDialog* self, const CRunningSession& session) {
    MenuSharedData& shared = *self->shared;
    shared.requested_state = kRequestJoin;
    shared.game_name = session.name;
    shared.net_to_event->Pulse();
    self->Element()->PostCommand(kCommandJoin, 0u);
}

// Everything between the session's construction and its destruction.
void JoinGame(CConnectionDialog* self, CRunningSession& session) {
    const std::string name = Name(self);
    g_config->SetPlayerName(&name);
    if (self->shared->busy != 0) {
        ShowText(self, kTextBusy);
        return;
    }
    {
        const GameLock locked(self->shared->GetLock());
        TakeSession(self, session);
    }
    const std::uint32_t selection = self->game_list->GetSelection();
    if (selection == kNoSelection) {
        ShowText(self, kTextNoGame);
        return;
    }
    if (g_debugSwitch.get() == 0 && !net::SameNetworkBuild(session.build)) {
        ShowText(self, kTextOtherBuild);
        return;
    }
    if (AmazonsGame(session) && (g_config.get().HasAmazons() & 0xff) == 0) {
        ShowText(self, kTextNoAmazons);
        return;
    }
    if (Name(self) == texts::kEmpty.c_str()) {
        ShowText(self, kTextNoName);
        return;
    }
    if (!CdPresent(self, session)) {
        return;
    }
    const GameLock locked(self->shared->GetLock());
    RequestJoin(self, session);
}

}  // namespace

// The connection dialog's "Join Game" button: stores the player name, takes the selected game's session and, if the
// game can be joined (same build, the Amazons if the game uses them, a player name, the CD), asks the menu's net thread
// to join it.
void CConnectionDialog::OnJoinGame(ui::CScreenElement* /*sender*/) {
    CRunningSession session;
    JoinGame(this, session);
}

S3RE_METHOD(0x0047f480, CConnectionDialog::OnJoinGame);

}  // namespace s3re::game
