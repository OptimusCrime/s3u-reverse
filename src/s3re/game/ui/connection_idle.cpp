// What the connection dialog does while it is open. The network thread works on the shared menu data; this shows what
// it found.

#include "game/ui/ui_static_text.h"
#include "game/ui/controls_layout.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/simulation_version.h"
#include "system/program.h"
#include "system/threads.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;
using framework::NetworkError;

constexpr std::uint32_t kTextOtherBuild = 0x9016b;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kScrollTo = 0;
constexpr std::uint32_t kSelect = 1;

// 0x47e2fc: the connection error, then the flag cleared and the thread woken.
void ReportError(CConnectionDialog* self, NetworkError error) {
    if (error != NetworkError::kCancelled && error != NetworkError::kSessionLost) {
        const std::string message = texts::kDirectPlayErrorPrefix.c_str() + framework::NameOf(error);
        self->draw_thread->ShowMessageBox(&message, kButtonsOk);
    }
    const GameLock locked(self->shared->GetLock());
    self->shared->error_flag = 0;
    self->shared->requested_state = self->shared->net_state;
    self->shared->net_to_event->Pulse();
}

// The place of `value` in a list, or kNone (-1).
template <typename Vector, typename Value>
std::uint32_t Find(const Vector& list, const Value& value) {
    return static_cast<std::uint32_t>(list.IndexOf(value));
}

// 0x47e4b3: an empty connection list filled.
void FillConnections(CConnectionDialog* self) {
    MenuSharedData* const shared = self->shared;
    for (const std::string& connection : shared->connections) {
        self->provider_list->AddItem(&connection, kScrollTo);
    }
    if (shared->address) {
        // 0x47e524: the address controls, then the first connection.
        self->AddChild(ElementOf(self->address_edit.get()));
        self->AddChild(self->address_label.get());
        self->provider_list->SetSelection(kNone, kSelect);
        if (!shared->connections.empty()) {
            self->provider_list->SetSelection(0, kSelect);
        }
    } else {
        self->provider_list->SetSelection(kNone, kSelect);
    }
}

// What the game list shows for a session: its name, for an Amazons game of
// the same build a note, for another build its version " (1.60)".
std::string GameLine(CConnectionDialog* self, framework::CRunningSession& session) {
    std::string line = session.name;
    if (net::SameNetworkBuild(session.build)) {
        if ((session.options & 1) != 0) {
            line += texts::kSpace.c_str();
            line += self->graphics->TextAddress(kTextOtherBuild, kAnyVariant);
        }
        return line;
    }
    line += texts::kOpenParenthesis.c_str();
    line += std::to_string(session.version / 100);
    line += texts::kFullStop.c_str();
    line += std::to_string(session.version % 100);
    line += texts::kCloseParenthesis.c_str();
    return line;
}

// 0x47e5f4: the session copy and the game list.
void FillGames(CConnectionDialog* self) {
    self->sessions = self->shared->sessions;
    self->game_list->Clear();
    for (framework::CRunningSession& session : self->sessions) {
        const std::string line = GameLine(self, session);
        self->game_list->AddItem(&line, kScrollTo);
    }
    self->game_list->SetSelection(Find(self->sessions, self->shared->session), kSelect);
}

// 0x47eafb: the players and the status text.
void FillPlayers(CConnectionDialog* self) {
    self->player_list->Clear();
    for (std::uint32_t i = 0; i < self->shared->players.size(); ++i) {
        self->player_list->AddItem(self->shared->players.At(i)->GetName(), kScrollTo);
    }
    const char* const text = self->graphics->TextAddress(self->shared->status_text, kAnyVariant);
    CStaticText_SetText(self->status_text.get(), text != nullptr ? std::string(text) : std::string());
}

}  // namespace

S3RE_METHOD(0x0047e270, CConnectionDialog::OnIdle);

// Keeps the network connection dialog up to date while it is open: reports a network error, fills the list of
// connection types once, and refreshes the lists of running games and players and the status line from what the network
// thread found.
std::uint32_t CConnectionDialog::OnIdle(ui::CScreenElement*) {
    bool failed = false;
    NetworkError error = NetworkError::kNone;
    {
        const GameLock locked(shared->GetLock());
        failed = shared->error_flag != 0;
        error = shared->last_error;
    }
    if (failed) {
        ReportError(this, error);
    }
    const GameLock locked(shared->GetLock());
    if (provider_list->GetItems().empty() && shared->net_state >= static_cast<std::int32_t>(MenuNetState::kIdle)) {
        FillConnections(this);
    }
    FillGames(this);
    FillPlayers(this);
    return 0;
}

}  // namespace s3re::game
