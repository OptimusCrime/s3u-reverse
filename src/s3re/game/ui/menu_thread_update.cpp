// The menu thread's per-frame update, in steps: the `-map` startup map, the start with CD check and intro video,
// waiting (6 ticks at most), the events, the timer, a lobby game that starts, drawing.

#include "game/framework/wait_times.h"
#include "game/ui/ui_dialog_globals.h"
#include "containers/vector.h"
#include "game/framework/critical_section.h"
#include "game/logic/logic_thread_layout.h"
#include "game/call.h"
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
using namespace ui::dialog;

// Menu states (+0x104), as in menu_thread_screens.cpp.
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateAfterNoCD = 1,  // no CD chosen: the menus end (ExitMenus(2))
    kStateStartGame = 4,
    kStateLobbyGame = 5,  // a lobby game is starting
    kStateVideo = 10,
    kStateStartup = 13,      // the constructor's default: the intro video
    kStateMenusDone = 0x13,  // not waited in, always drawn
    kStateStartupMap = 0x14,
};

constexpr std::uint32_t kExitStart = 1;  // ExitMenus codes
constexpr std::uint32_t kExitCancel = 2;

constexpr std::uint32_t kSpecialChunk = 0x40;  // a map with this chunk starts as mission 0x61
constexpr std::int32_t kSpecialMission = 0x61;
constexpr std::int32_t kNoMission = -1;
constexpr std::uint32_t kStartMapCD = 14;             // PromptForCD's CD for the startup map
constexpr std::uint32_t kIntroCD = 1;                 // and for the intro video
constexpr std::uint32_t kGoodsObjectiveMinutes = 60;  // NewGame's last argument
constexpr std::uint32_t kIntroVideoDirectory = 0;     // GetCDVideoDirectory's argument
constexpr std::uint32_t kVideoErrorText = 0x900da;    // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kWaitKindMenu = 6;        // App::WaitTime's kind
constexpr std::uint8_t kEventCodeIgnored = 0x10;  // dropped when GameConfig::Byte58
constexpr std::uint8_t kEventCodeTick = 0x30;     // sent on the timer / shared data's event
constexpr std::uint32_t kNetStateGameStarts = 6;

using Event = ui::Message;  // a menu event / message (its code: `type`)

// CWin32WaitableBag::WaitFor(ms, throw): the signalled object, null on a timeout.

ui::CScreen* ScreenPart(CDrawThread* self) { return self; }

ui::CScreenElement* ScreenElement(CDrawThread* self) { return self->Element(); }

void ExitMenus(CDrawThread* self, std::uint32_t code) { self->ExitMenus(code); }

void ClearStartMap() { g_config.get().ClearStartMap(); }

// Whether a CD path was chosen.
bool PromptForCD(CDrawThread* self, std::uint32_t cd) { return !self->PromptForCD(cd, 1).empty(); }

using IntVector = containers::Vector<int>;

// 0x4938ee..0x493bfb with the vectors built.
void StartStartupMapWith(CDrawThread* self, IntVector& players, IntVector& computers) {
    auto mapFile = std::make_unique<fileformats::CMapFile>(0);
    mapFile->Open(&g_config->StartMap(), 1);
    std::uint8_t hasComputer = 0;
    mapFile->ReadPartySetup(0, players, computers, &hasComputer);
    // (The original asks for this chunk after NewGame.)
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
        self->unk144 = kSpecialMission;
        self->menuState = kStateStartGame;
        ExitMenus(self, kExitStart);
        g_installedCdCopy0 = -1;
        g_installedCdCopy1 = -1;
        g_installedCd = -1;
        g_installedCdCopy3 = -1;
        g_installedCdCopy4 = -1;
        ClearStartMap();
    } else if (PromptForCD(self, kStartMapCD)) {
        self->unk144 = kNoMission;
        self->menuState = kStateStartGame;
        ExitMenus(self, kExitStart);
        ClearStartMap();
    } else {
        self->menuState = kStateAfterNoCD;
        ExitMenus(self, kExitCancel);
    }
    ExitMenus(self, kExitStart);
    ClearStartMap();
}

// The `-map` startup map.
void StartStartupMap(CDrawThread* self) {
    IntVector players;
    IntVector computers;
    StartStartupMapWith(self, players, computers);
}

// 0x493d46..0x493f99: the intro video; an error code in a message box.
void PlayIntroVideo(CDrawThread* self) {
    self->menuState = kStateVideo;
    self->unk108 = 0;
    Dialog_Shutdown(self->Element());
    const std::string file = g_config.get().GetCDVideoDirectory(kIntroVideoDirectory) + texts::kIntroVideoFile.c_str();
    const std::uint32_t code = dynamic_cast<menus::CDrawer*>(self->drawer.get())->PlayVideo(&file);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    self->OnVideoFinished();
    char text[0x800];
    msvc6::Sprintf(text, texts::kVideoErrorFormat.c_str(), self->graphics->TextAddress(kVideoErrorText, kAnyVariant),
                   code);
    const std::string message(text);
    self->ShowMessageBox(&message, 1);
}

// The start (state 13): the CD check and the intro video.
void StartupVideo(CDrawThread* self) {
    const auto present = [self](std::uint32_t cd) { return static_cast<std::uint8_t>(self->IsCDPresent(cd)) != 0; };
    if (!present(0) && (present(1) || present(2) || present(3))) {
        self->menuState = kStateMainMenu;
        return;
    }
    if (PromptForCD(self, kIntroCD)) {
        PlayIntroVideo(self);
    } else {
        self->menuState = kStateAfterNoCD;
        ExitMenus(self, kExitCancel);
    }
}

std::int32_t QueuedEvents(CDrawThread* self) { return self->event_queue->count; }

bool ScreenHasMessages(CDrawThread* self) {
    return static_cast<std::uint8_t>(ScreenPart(self)->HasQueuedMessages()) != 0;
}

void SendToScreen(CDrawThread* self, const Event& event) { ScreenElement(self)->OnMessage(event); }

// The screen's queued messages and the menu events.
void DispatchEvents(CDrawThread* self, Event& event) {
    for (;;) {
        if (QueuedEvents(self) == 0 && !ScreenHasMessages(self)) {
            return;
        }
        while (ScreenHasMessages(self)) {
            ScreenPart(self)->ProcessQueuedMessage();
        }
        if (QueuedEvents(self) == 0) {
            continue;
        }
        Event popped;
        event = *self->PopEvent(&popped);
        if (static_cast<std::uint8_t>(g_config.get().Byte58()) != 0 && event.type == kEventCodeIgnored) {
            continue;
        }
        SendToScreen(self, event);
    }
}

// A lobby game that starts.
void FollowLobbyGame(CDrawThread* self) {
    MenuSharedData* const shared = self->shared;
    const GameLock locked(shared->GetLock());
    if (shared->net_state == kNetStateGameStarts) {
        const std::uint32_t cd = static_cast<std::uint32_t>(g_installedCdCopy3.get() | g_installedCdCopy0.get());
        if (static_cast<std::uint8_t>(self->IsCDPresent(cd)) != 0) {
            if (self->menuState != kStateLobbyGame) {
                ExitMenus(self, kExitStart);
                if (shared->online != 0) {
                    shared->UnlinkFromLobbyGame();
                }
                self->menuState = kStateLobbyGame;
            }
        } else {
            ExitMenus(self, kExitCancel);
        }
    }
}

}  // namespace

bool StartGameFromStartMap(menus::CDrawThread* self) {
    if (static_cast<std::uint8_t>(self->IsCDPresent(kStartMapCD)) == 0) {
        return false;  // (the prompt for it needs the screen)
    }
    StartStartupMap(self);
    return self->menuState == kStateStartGame;
}

bool IsStartupMapNewGameCall() { return g_inStartupMapNewGame; }

std::uint32_t menus::CDrawThread::Draw(std::uint32_t fullRedraw) {
    return MenuDrawThread_UpdateWithTooling(this, fullRedraw);
}

std::uint32_t MenuDrawThread_Update(CDrawThread* self, std::uint32_t redraw) {
    if (self->menuState == kStateStartupMap && self->unk134 == 0) {
        StartStartupMap(self);
    }
    if (self->menuState == kStateStartup && self->unk134 == 0) {
        StartupVideo(self);
    }

    const void* signalled = nullptr;
    if (self->menuState != kStateMenusDone && self->menuState != kStateStartGame &&
        self->menuState != kStateLobbyGame) {
        const std::uint32_t timeout = App_WaitTime(kWaitKindMenu);
        signalled = Win32_CWin32WaitableBag_WaitFor(&self->waits, timeout, 0);
    }

    Event event{};
    DispatchEvents(self, event);

    if (signalled == &self->timer || signalled == self->shared->net_from_event) {
        event.type = kEventCodeTick;
        SendToScreen(self, event);
    }

    FollowLobbyGame(self);

    std::uint32_t result = ScreenElement(self)->NeedsRedraw();
    if (static_cast<std::uint8_t>(result) == 0) {
        result = redraw;
        if (redraw == 0 && self->menuState != kStateMenusDone) {
            return result;
        }
    }
    if (self->menuState == kStateVideo) {
        return result;
    }
    return static_cast<menus::CDrawer*>(self->drawer.get())
        ->DrawAndFlip(ScreenElement(self));  // (the element looked up again)
}

}  // namespace s3re::game
