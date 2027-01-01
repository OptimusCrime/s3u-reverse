// The log-on dialog's periodic step, a small state machine: logging on, asking for the servers, connecting.

#include "game/framework/wait_times.h"
#include "game/ui/lobby_dialog_members.h"
#include "game/ui/ui_static_text.h"
#include "game/strings.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menus_layout.h"
#include "system/clock.h"
#include "game/ui/dialog_builder.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

namespace {

namespace poll {
// CLogonStatusDialog::state.
enum State : std::int32_t { kLoggingOn = 1, kListingServers = 2, kConnecting = 3, kConnected = 4 };

constexpr std::uint32_t kWaitKind = 8;  // App::WaitTime(8): the log-on timeout
constexpr std::uint32_t kBoxOk = 1;     // ShowMessageBox kinds
constexpr std::uint32_t kBoxYesNo = 3;
constexpr std::uint32_t kAnswerYes = 1;
constexpr std::uint32_t kCloseCommand = 1;
constexpr std::uint32_t kConnectedCommand = 2;
constexpr std::uint32_t kAllChars = 0xffffffffu;
// Text ids (CGraphicsData::TextAddress).
constexpr std::uint32_t kTextTimeout = 0x90062;        // raw-ok: a text id
constexpr std::uint32_t kTextLoggedOn = 0x90061;       // raw-ok: a text id
constexpr std::uint32_t kTextDownload = 0x90064;       // raw-ok: a text id
constexpr std::uint32_t kTextError10 = 0x90065;        // raw-ok: a text id
constexpr std::uint32_t kTextError6 = 0x90066;         // raw-ok: a text id
constexpr std::uint32_t kTextError7 = 0x900b2;         // raw-ok: a text id
constexpr std::uint32_t kTextServersListed = 0x90063;  // raw-ok: a text id
constexpr std::uint32_t kTextConnected = 0x90068;      // raw-ok: a text id
constexpr std::uint32_t kTextRefusedNew = 0x9009f;     // raw-ok: a text id
constexpr std::uint32_t kTextRefused = 0x90069;        // raw-ok: a text id
constexpr std::uint32_t kTextResult8 = 0x90017;        // raw-ok: a text id
constexpr std::uint32_t kTextResult7 = 0x9009d;        // raw-ok: a text id
constexpr std::uint32_t kTextResult9 = 0x9009e;        // raw-ok: a text id
constexpr std::uint32_t kTextResult10 = 0x900ee;       // raw-ok: a text id
constexpr std::uint32_t kTextResult11 = 0x900f3;       // raw-ok: a text id
constexpr std::uint32_t kTextResult12 = 0x90139;       // raw-ok: a text id
constexpr std::uint32_t kTextOtherResult = 0x9006a;    // raw-ok: a text id
// CLobbyClientError codes the catch blocks handle.
constexpr std::uint32_t kErrorCode10 = 10;
constexpr std::uint32_t kErrorCode6 = 6;
constexpr std::uint32_t kErrorCode7 = 7;
constexpr std::uint32_t kErrorCodeServerList = 0x1e;
}  // namespace poll

lobby::LobbyClient* Client(CLogonStatusDialog* self) { return self->shared->lobby_client; }

const char* Text(CLogonStatusDialog* self, std::uint32_t id) {
    return self->graphics->TextAddress(id, poll::kAllChars);
}

// A message box with text `id`. Returns the answer.
std::uint32_t ShowMessage(CLogonStatusDialog* self, std::uint32_t id, std::uint32_t kind) {
    const std::string message = OrEmpty(Text(self, id));
    return self->draw_thread->ShowMessageBox(&message, kind);
}

// The status text shows text `id` (a string by value).
void SetStatusText(CLogonStatusDialog* self, std::uint32_t id) {
    CStaticText_SetText(&self->status_text, OrEmpty(Text(self, id)));
}

std::int32_t State(const CLogonStatusDialog* self) { return static_cast<std::int32_t>(self->state); }

void Close(CLogonStatusDialog* self) { self->Close(poll::kCloseCommand); }

// --- the catch blocks ---

std::uint32_t ErrorCode(framework::CException* error) { return error->GetCode(); }

// The codes state 1 handles; an error with another one goes on.
bool IsLogonCode(std::uint32_t code) {
    return code == poll::kErrorCode10 || code == poll::kErrorCode6 || code == poll::kErrorCode7;
}

// --- the states ---

// 0x43ae41..0x43af55: the log-on timed out.
void CheckTimeout(CLogonStatusDialog* self) {
    const std::int32_t state = State(self);
    if (state != poll::kListingServers && state != poll::kConnecting && state != poll::kLoggingOn) {
        return;
    }
    const std::uint32_t elapsed = Milliseconds() - self->state_time;
    if (elapsed <= App_WaitTime(poll::kWaitKind)) {
        return;
    }
    ShowMessage(self, poll::kTextTimeout, poll::kBoxOk);
    if (State(self) == poll::kConnecting) {
        Client(self)->Logout();
    }
    Close(self);
}

// 0x43b128..0x43b1bf: the download the lobby offered was accepted.
void AcceptDownload(CLogonStatusDialog* self, const lobby::PatchInfos& infos) {
    MenuSharedData* const shared = self->shared;
    shared->patch_servers.Clear();
    for (const std::string& server : infos.servers) {
        shared->patch_servers.Append(server);
    }
    shared->patch_files = infos.files;
    shared->patch_versions = infos.versions;
    shared->patch_offered = infos.offered;
    self->RunDownloadDialog();
}

// 0x43af6c..0x43b1cd: the try block of state 1.
void LogOn(CLogonStatusDialog* self, lobby::PatchInfos& infos) {
    const lobby::GameVersion version{static_cast<std::uint32_t>(g_versionNumber.get()), g_gfxGroupSet.get(),
                                     g_config.get().Dword28()};
    if (!Client(self)->GetPatchInfos(version, &infos)) {
        return;
    }
    if (infos.offered == 0) {
        self->state = poll::kListingServers;
        SetStatusText(self, poll::kTextLoggedOn);
        return;
    }
    if (ShowMessage(self, poll::kTextDownload, poll::kBoxYesNo) == poll::kAnswerYes) {
        AcceptDownload(self, infos);
    } else {
        Close(self);
    }
}

// 0x43b1d2..0x43b484: state 1's catch block.
void LogOnFailed(CLogonStatusDialog* self, std::uint32_t code) {
    const std::uint32_t id = code == poll::kErrorCode10  ? poll::kTextError10
                             : code == poll::kErrorCode6 ? poll::kTextError6
                                                         : poll::kTextError7;
    ShowMessage(self, id, poll::kBoxOk);
    Close(self);
}

void TryLogOn(CLogonStatusDialog* self, lobby::PatchInfos& infos) {
    try {
        LogOn(self, infos);
    } catch (lobby::CLobbyClientError* error) {
        const std::uint32_t code = ErrorCode(error);
        if (!IsLogonCode(code)) {
            throw;
        }
        const std::unique_ptr<lobby::CLobbyClientError> owned(error);
        LogOnFailed(self, code);
    }
}

// 0x43b49c..0x43b5f2: the try block of state 2.
void ListServers(CLogonStatusDialog* self) {
    self->servers = Client(self)->GetLobbyServerNames();
    if (self->servers.empty()) {
        return;
    }
    self->state = poll::kConnecting;
    Client(self)->SetTexts(&g_config->SerialNumber(), &self->name, &self->password);
    SetStatusText(self, poll::kTextServersListed);
}

void TryListServers(CLogonStatusDialog* self) {
    try {
        ListServers(self);
    } catch (lobby::CLobbyClientError* error) {
        // 0x43b600..0x43b6e8: only this code says something, the others are swallowed.
        const bool timedOut = ErrorCode(error) == poll::kErrorCodeServerList;
        const std::unique_ptr<lobby::CLobbyClientError> owned(error);  // (the original frees only the first kind)
        if (timedOut) {
            ShowMessage(self, poll::kTextTimeout, poll::kBoxOk);
            Close(self);
        }
    }
}

// 0x43b700..0x43be7d: state 3, connecting to the first server.
void Connect(CLogonStatusDialog* self) {
    const std::string* const server = &self->servers.At(0);
    const std::uint8_t newPlayer = self->new_player;
    const std::uint32_t result = Client(self)->LogonToServer(server, newPlayer, self->remember);
    std::uint32_t id = 0;
    switch (result) {
    case 0: {
        self->state = poll::kConnected;
        self->Element()->PostCommand(poll::kConnectedCommand, 0u);
        SetStatusText(self, poll::kTextConnected);
        return;
    }
    case 3: return;
    case 4:
    case 5: id = newPlayer != 0 ? poll::kTextRefusedNew : poll::kTextRefused; break;
    case 8:
        ShowMessage(self, poll::kTextResult8, poll::kBoxOk);
        Lobby_ClearSerial(self);
        Close(self);
        return;
    case 7: id = poll::kTextResult7; break;
    case 9: id = poll::kTextResult9; break;
    case 10: id = poll::kTextResult10; break;
    case 11: id = poll::kTextResult11; break;
    case 12: id = poll::kTextResult12; break;
    default: {
        DebugLog(texts::kLogonResult, result);
        ShowMessage(self, poll::kTextOtherResult, poll::kBoxOk);
        Close(self);
        return;
    }
    }
    ShowMessage(self, id, poll::kBoxOk);
    Close(self);
}

void PollStates(CLogonStatusDialog* self, lobby::PatchInfos& infos) {
    CheckTimeout(self);
    if (State(self) == poll::kLoggingOn) {
        TryLogOn(self, infos);
    }
    if (State(self) == poll::kListingServers) {
        TryListServers(self);
    }
    if (State(self) == poll::kConnecting) {
        Connect(self);
    }
}

}  // namespace

// Advances the lobby log-on dialog: logs on (offering a download when the lobby has one), fetches the server list,
// connects to the first server, and shows a message and closes the dialog on errors or when it takes too long.
std::uint32_t CLogonStatusDialog::OnPoll(ui::CScreenElement* /*unused*/) {
    lobby::PatchInfos infos;
    const GameLock locked(shared->GetLock());
    PollStates(this, infos);
    return 0;
}

S3RE_METHOD(0x0043adb0, CLogonStatusDialog::OnPoll);

}  // namespace s3re::game
