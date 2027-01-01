#include "game/framework/win32_errors.h"
#include "game/debug_log.h"
#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "registration.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

// The dialog.

// The shared data (CMenuSharedData).

constexpr std::int32_t kStateSetup = 4;  // requested states below this end the launch screen
constexpr std::uint32_t kInvalidGoodsLine = 4508;

// Text ids.
constexpr std::uint32_t kTextHostLeft = 0x9001b;        // raw-ok: a text id
constexpr std::uint32_t kTextConnectionLost = 0x900a9;  // raw-ok: a text id
constexpr std::uint32_t kTextKicked = 0x90027;          // raw-ok: a text id
constexpr std::uint32_t kTextError6 = 0x900ad;          // raw-ok: a text id
constexpr std::uint32_t kTextError4 = 0x9009c;          // raw-ok: a text id
constexpr std::uint32_t kTextError8 = 0x9012e;          // raw-ok: a text id
constexpr std::uint32_t kTextTimeout = 0x900a8;         // raw-ok: a text id
constexpr std::uint32_t kTextGameFull = 0x900a6;        // raw-ok: a text id
constexpr std::uint32_t kTextMap = 0x90032;             // raw-ok: a text id
constexpr std::uint32_t kTextGoods = 0x90039;           // raw-ok: a text id
constexpr std::uint32_t kGoodsTexts[] = {0x90043, 0x90044, 0x90045, 0x90046};
constexpr std::uint32_t kTextObjective = 0x90169;       // raw-ok: a text id
constexpr std::uint32_t kTextByClan = 0x90140;          // raw-ok: a text id
constexpr std::uint32_t kTextOption2A = 0x9013f;        // raw-ok: a text id
constexpr std::uint32_t kTextGoodsObjective = 0x90162;  // raw-ok: a text id
constexpr std::uint32_t kTextOtherObjective = 0x9013e;  // raw-ok: a text id

constexpr std::size_t kLabelBufferSize = 2048;  // the original's frame buffer (esp+0x168) is about as large
constexpr std::size_t kNumberBufferSize = 112;

// --- 0x48e212: the net status under the lock ----------------------------

using framework::NetworkError;

struct NetStatus {
    std::int32_t state;
    std::uint8_t errorFlag;
    NetworkError error;
};

// The host of a lobby game sees the game flag toggle and the start button
// only while the lobby manager allows them.
void ShowHostButtons(CGameLaunchDialog* self) {
    if (!g_gameSettings->IsHost() || self->shared->online == 0) {
        return;
    }
    self->ShowChild(self->shared->lobby_manager->CanToggleGameFlag(), self->start_button.Element());
    self->ShowChild(self->shared->lobby_manager->CanStartGame(), self->warp_button.Element());
}

NetStatus ShowNetStatus(CGameLaunchDialog* self) {
    const GameLock locked(self->shared->GetLock());
    ShowHostButtons(self);
    const MenuSharedData& shared = *self->shared;
    const NetStatus status{shared.net_state, shared.error_flag, shared.last_error};
    self->status_text.SetText(self->graphics->Text(shared.status_text));
    return status;
}

// --- 0x48e39d: the error message ----------------------------------------

// The message text of an error code; 0 for one that is shown by its name.
std::uint32_t ErrorTextId(NetworkError error) {
    switch (error) {
    case NetworkError::kSessionLost: return kTextHostLeft;
    case NetworkError::kThrownOut: return kTextConnectionLost;
    case NetworkError::kKicked: return kTextKicked;
    case NetworkError::kPlayersDiffer: return kTextError6;
    case NetworkError::kSetupRefused: return kTextError4;
    case NetworkError::kSavegameRefused: return kTextError8;
    case NetworkError::kTimeout: return kTextTimeout;
    case NetworkError::kClosedToNewPlayers: return kTextConnectionLost;
    case NetworkError::kSessionFull: return kTextGameFull;
    default: return 0;
    }
}

void ReportError(CGameLaunchDialog* self, NetworkError error) {
    if (error == NetworkError::kCancelled) {
        return;
    }
    const std::uint32_t id = ErrorTextId(error);
    if (id != 0) {
        self->draw_thread->ShowText(id);
        return;
    }
    // 0x48eb87: "DirectPlay error: " + the code's name.
    self->draw_thread->ShowMessageBox(texts::kDirectPlayErrorPrefix.c_str() + framework::NameOf(error));
}

// 0x48ec27: under the lock the error is acknowledged: the flag cleared, the
// net state set to the requested one (the screen closed below state 4) and
// the shared event pulsed.
void AcknowledgeError(CGameLaunchDialog* self) {
    const GameLock locked(self->shared->GetLock());
    MenuSharedData& shared = *self->shared;
    shared.error_flag = 0;
    DebugLog(texts::kDlgErrorLog.c_str(), shared.requested_state, shared.net_state);
    shared.requested_state = shared.net_state;
    if (shared.net_state < kStateSetup) {
        self->OnCancel(self->Element());
    }
    shared.net_to_event->Pulse();
}

// --- 0x48ed37: the labels -----------------------------------------------

// 0x48edc2: "<map text> <name>_<size>_<symmetry>".
void ShowRandomMapLabel(CGameLaunchDialog* self) {
    const char* chars = g_gameSettings->MapName().c_str();
    const std::uint32_t symmetry = g_gameSettings->RandomMapSymmetry();
    const char* symmetryText = self->graphics->TextAddress((&g_randomMapSymmetryTexts.get()[0])[symmetry]);
    const std::uint32_t size = g_gameSettings->RandomMapSize();
    const char* title = self->graphics->TextAddress(kTextMap);
    char buffer[kLabelBufferSize];
    msvc6::Sprintf(buffer, texts::kRandomMapLabelFormat.c_str(), title, chars, size, symmetryText);
    self->map_text.SetText(buffer);
}

// 0x48eeff: "<map text> <map name>".
void ShowNamedMapLabel(CGameLaunchDialog* self) {
    std::string map = g_gameSettings->MapName();
    self->map_text.SetText(self->graphics->Text(kTextMap) + texts::kSpace.c_str() + map);
}

void ShowMapLabel(CGameLaunchDialog* self) {
    const bool random = g_gameSettings->MapName() == texts::kRandomMapPath.c_str();
    if (random) {
        ShowRandomMapLabel(self);
    } else {
        ShowNamedMapLabel(self);
    }
}

// "<title> <value>" on a label.
void ShowTitledLabel(CGameLaunchDialog* self, ui::CStaticText& label, std::uint32_t titleId, std::uint32_t valueId) {
    label.SetText(self->graphics->Text(titleId) + texts::kSpace.c_str() + self->graphics->TextAddress(valueId));
}

// 0x48f02a: the start goods.
void ShowGoodsLabel(CGameLaunchDialog* self) {
    const std::uint32_t goods = g_gameSettings->StartGoods();
    if (goods >= sizeof(kGoodsTexts) / sizeof(kGoodsTexts[0])) {
        Win32_ThrowAssertmentFailed(texts::kInvalidResourceType.c_str(), texts::kNetdialogsFile.c_str(),
                                    kInvalidGoodsLine);
        return;
    }
    ShowTitledLabel(self, self->goods_text, kTextGoods, kGoodsTexts[goods]);
}

// 0x48f6be: "<objective> <goods objective> (<minutes> min)".
void ShowTimedObjectiveLabel(CGameLaunchDialog* self) {
    char minutes[kNumberBufferSize];
    msvc6::Sprintf(minutes, texts::kIntFormat.c_str(), g_gameSettings->NgoTimeout());
    self->objective_text.SetText(self->graphics->Text(kTextObjective) + texts::kSpace.c_str() +
                                 self->graphics->TextAddress(kTextGoodsObjective) + texts::kOpenParenthesis.c_str() +
                                 minutes + texts::kMinutesClose.c_str());
}

// 0x48f487: the game's objective.
void ShowObjectiveLabel(CGameLaunchDialog* self) {
    if (g_gameSettings->ByClan()) {
        ShowTitledLabel(self, self->objective_text, kTextObjective, kTextByClan);
    } else if (g_gameSettings->Option2A()) {
        ShowTitledLabel(self, self->objective_text, kTextObjective, kTextOption2A);
    } else if (g_gameSettings->GoodsObjective() != 0) {
        ShowTimedObjectiveLabel(self);
    } else {
        ShowTitledLabel(self, self->objective_text, kTextObjective, kTextOtherObjective);
    }
}

}  // namespace

S3RE_METHOD(0x0048e180, CGameLaunchDialog::OnIdle);

// The game launch screen's idle step: shows the net status and reports net errors (closing the screen when the
// connection is gone), shows which options the host may change, and refreshes the map, start goods and objective labels
// and the player list.
void CGameLaunchDialog::OnIdle(ui::CScreenElement*) {
    CheckLobbyConnection();
    ShowChild(g_gameSettings->RandomRaceAmazons(), race_button4.Element());

    bool refresh = true;
    if (in_lobby == 0) {
        const NetStatus status = ShowNetStatus(this);
        if (status.errorFlag != 0) {
            ReportError(this, status.error);
            AcknowledgeError(this);
            refresh = false;
        } else if (status.state < kStateSetup) {
            refresh = false;
        }
    }
    if (refresh) {
        ShowMapLabel(this);
        ShowGoodsLabel(this);
        ShowObjectiveLabel(this);
        UpdatePlayerList();
    }
}

}  // namespace s3re::game
