// The menu thread's per-frame update, in steps: the `-map` startup map, the start with CD check and intro video,
// waiting (6 ticks at most), the events, the timer, a lobby game that starts, drawing.

#include "game/framework/wait_times.h"
#include "game/ui/ui_dialog_globals.h"
#include "containers/vector.h"
#include "game/framework/critical_section.h"
#include "game/logic/logic_thread_layout.h"
#include "game/debug_log.h"
#include "game/fileformats/file_check.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_new_game.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/menu_thread_update.h"

#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_states.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/format.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>
#include <utility>

namespace s3re::game {

namespace {

// See IsStartupMapNewGameCall (menu_thread_update.h).
bool g_inStartupMapNewGame = false;

using menus::CDrawThread;
using namespace menus;  // NOLINT: the menu states
using namespace ui::dialog;

constexpr std::uint32_t kExitStart = 1;  // ExitMenus codes
constexpr std::uint32_t kExitCancel = 2;

constexpr std::uint32_t kSpecialChunk = 0x40;  // a map with this chunk starts as mission 0x61
constexpr std::int32_t kSpecialMission = 0x61;
constexpr std::int32_t kNoMission = -1;
constexpr std::uint32_t kStartMapCD = 14;             // PromptForCD's CD for the startup map
constexpr std::uint32_t kIntroCD = 1;                 // and for the intro video
constexpr std::uint32_t kGoodsObjectiveMinutes = 60;  // NewGame's last argument
constexpr std::uint32_t kIntroVideoDirectory = 0;     // GetCDVideoDirectory's argument
constexpr std::uint32_t kWaitKindMenu = 6;            // App::WaitTime's kind
constexpr std::uint8_t kEventCodeIgnored = 0x10;      // dropped when GameConfig::IsFairVersion
constexpr std::uint8_t kEventCodeTick = 0x30;         // sent on the timer / shared data's event
constexpr std::uint32_t kNetStateGameStarts = 6;

using Event = ui::Message;  // a menu event / message (its code: `type`)

// Whether a CD path was chosen.
bool PromptForCD(CDrawThread* self, std::uint32_t cd) { return !self->PromptForCD(cd, 1).empty(); }

using IntVector = containers::Vector<int>;

// Starts the `-map` map (0x4938ee).
void StartStartupMap(CDrawThread* self) {
    IntVector players;
    IntVector computers;
    auto mapFile = std::make_unique<fileformats::CMapFile>(0);
    mapFile->Open(&g_config->StartMap(), 1);
    if (!fileformats::IsWholeMission(*mapFile)) {
        DebugLog("-map: the map can't be read");
        g_config->ClearStartMap();
        self->menuState = kStateQuit;
        self->ExitMenus(kExitCancel);
        return;
    }
    std::uint8_t hasComputer = 0;
    mapFile->ReadPartySetup(0, players, computers, &hasComputer);
    const bool special = mapFile->GetChunk(kSpecialChunk, 0) != nullptr;
    if (special) {
        mapFile->ReleaseChunk(kSpecialChunk, 0);
    }

    // Every player is a computer but the human in party 0.
    computers.At(0) = players.At(0) - 1;
    for (std::uint32_t party = 1; party < players.size(); ++party) {
        computers.At(static_cast<std::int32_t>(party)) = players[party];
    }

    const std::string* const mapName = &g_config->StartMap();
    const std::uint32_t amazons = g_config.get().HasAmazons();
    g_inStartupMapNewGame = true;  // tooling only (IsStartupMapNewGameCall)
    tooling::GameSettings_NewGameWithTooling(&g_gameSettings.get(), 0, 0, 0, players, computers, std::move(mapFile),
                                             mapName, 0, 0, 0, amazons, 0, kGoodsObjectiveMinutes);
    g_inStartupMapNewGame = false;

    if (special) {
        self->campaign_mission = kSpecialMission;
        self->menuState = kStateStartGame;
        self->ExitMenus(kExitStart);
        g_installedCdCopy0 = -1;
        g_installedCdCopy1 = -1;
        g_installedCd = -1;
        g_installedCdCopy3 = -1;
        g_installedCdCopy4 = -1;
        g_config->ClearStartMap();
    } else if (PromptForCD(self, kStartMapCD)) {
        self->campaign_mission = kNoMission;
        self->menuState = kStateStartGame;
        self->ExitMenus(kExitStart);
        g_config->ClearStartMap();
    } else {
        self->menuState = kStateQuit;
        self->ExitMenus(kExitCancel);
    }
    self->ExitMenus(kExitStart);
    g_config->ClearStartMap();
}

// The start (state 13): the CD check and the intro video.
void StartupVideo(CDrawThread* self) {
    const auto present = [self](std::uint32_t cd) { return self->IsCDPresent(cd); };
    if (!present(0) && (present(1) || present(2) || present(3))) {
        self->menuState = kStateMainMenu;
        return;
    }
    if (PromptForCD(self, kIntroCD)) {
        self->PlayCDVideo(kIntroVideoDirectory, texts::kIntroVideoFile.c_str(), kStateMainMenu);
    } else {
        self->menuState = kStateQuit;
        self->ExitMenus(kExitCancel);
    }
}

// The screen's queued messages and the menu events.
void DispatchEvents(CDrawThread* self, Event& event) {
    for (;;) {
        if (self->event_queue->count == 0 && !self->HasQueuedMessages()) {
            return;
        }
        while (self->HasQueuedMessages()) {
            self->ProcessQueuedMessage();
        }
        if (self->event_queue->count == 0) {
            continue;
        }
        event = self->PopEvent();
        if (static_cast<std::uint8_t>(g_config.get().IsFairVersion()) != 0 && event.type == kEventCodeIgnored) {
            continue;
        }
        self->Element()->OnMessage(event);
    }
}

// A lobby game that starts.
void FollowLobbyGame(CDrawThread* self) {
    MenuSharedData* const shared = self->shared;
    const GameLock locked(shared->GetLock());
    if (shared->net_state == kNetStateGameStarts) {
        const std::uint32_t cd = static_cast<std::uint32_t>(g_installedCdCopy3.get() | g_installedCdCopy0.get());
        if (self->IsCDPresent(cd)) {
            if (self->menuState != kStateLobbyGame) {
                self->ExitMenus(kExitStart);
                if (shared->online != 0) {
                    shared->UnlinkFromLobbyGame();
                }
                self->menuState = kStateLobbyGame;
            }
        } else {
            self->ExitMenus(kExitCancel);
        }
    }
}

}  // namespace

bool StartGameFromStartMap(menus::CDrawThread* self) {
    if (!self->IsCDPresent(kStartMapCD)) {
        return false;  // (the prompt for it needs the screen)
    }
    StartStartupMap(self);
    return self->menuState == kStateStartGame;
}

bool IsStartupMapNewGameCall() { return g_inStartupMapNewGame; }

std::uint32_t menus::CDrawThread::Draw(std::uint32_t fullRedraw) {
    MenuDrawThread_UpdateWithTooling(this, fullRedraw);
    return 0;
}

void MenuDrawThread_Update(CDrawThread* self, std::uint32_t redraw) {
    if (self->menuState == kStateStartupMap && self->message_box_shown == 0) {
        StartStartupMap(self);
    }
    if (self->menuState == kStateStartup && self->message_box_shown == 0) {
        StartupVideo(self);
    }

    const framework::CWin32Waitable* signalled = nullptr;
    if (self->menuState != kStateCredits && self->menuState != kStateStartGame && self->menuState != kStateLobbyGame) {
        const std::uint32_t timeout = App_WaitTime(kWaitKindMenu);
        signalled = self->waits.WaitFor(timeout, false);
    }

    Event event{};
    DispatchEvents(self, event);

    if (signalled == &self->timer || signalled == self->shared->net_from_event.get()) {
        event.type = kEventCodeTick;
        self->Element()->OnMessage(event);
    }

    FollowLobbyGame(self);

    if (!self->Element()->NeedsRedraw() && redraw == 0 && self->menuState != kStateCredits) {
        return;
    }
    if (self->menuState != kStateVideo) {
        static_cast<menus::CDrawer*>(self->drawer.get())->DrawAndFlip(self->Element());
    }
}

}  // namespace s3re::game
