// The menu thread: what follows when a dialog closes, events, modal dialogs and message boxes, videos; and its drawer.
// A result handler gets the dialog's result code and value and returns whether it handled them; on the whole they lead
// to another screen (SetActualScreen), or end the menus (ExitMenus) with the game to start in the game settings.

#include "game/framework/win32_timer.h"
#include "game/logic/message_queue.h"
#include "game/ui/ui_constant_slots.h"
#include "game/ui/ui_dialog_globals.h"
#include "game/sound/sound_layout.h"
#include "system/windowing.h"
#include "game/ui/new_screen.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/framework/app_thread.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/framework/game_new.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>
#include <utility>

namespace s3re::game {

namespace {

using menus::CDrawer;
using menus::CDrawThread;

constexpr std::uint32_t kEventDwords = 5;
constexpr std::uint32_t kMessageExitMenus = 0x801;  // to the application's message thread
constexpr std::uint32_t kMessageReleaseSurfaces = 0x803;
constexpr std::uint32_t kMessageSetDisplayMode = 0x804;
constexpr std::uint32_t kKeyMenu = 0x12;  // VK_MENU (Alt) does not end a video
constexpr std::int32_t kMenuWidthFixed = 640;
constexpr std::int32_t kMenuHeightFixed = 480;
constexpr std::uint32_t kNoMission = 0xffffffffu;

// Menu states (+0x104) and screens (SetActualScreen's first argument).
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateQuit = 1,
    kStateConnection = 2,
    kStateGameLaunch = 3,
    kStateStartGame = 4,
    kStateLobby = 7,
    kStateGameSetup = 9,
    kStateVideo = 10,
    kStateCampaign = 16,
    kStateNationSelect = 17,
};

// Result codes of the dialogs (message +0xc).
constexpr std::uint32_t kResultBack = 1;
constexpr std::uint32_t kResultNext = 2;
constexpr std::uint32_t kResultLoad = 3;
constexpr std::uint32_t kResultLaunch = 9;
constexpr std::uint32_t kResultStartMission = 10;
constexpr std::uint32_t kResultQuit = 11;
constexpr std::uint32_t kResultSetup = 12;
constexpr std::uint32_t kResultFirstRace = 14;  // OnCampaignSelectResult: 14..21 the races' campaigns

constexpr std::uint32_t kOriginNone = 0;
constexpr std::uint32_t kOriginConnection = 2;
constexpr std::uint32_t kOriginLobby = 7;

// The first mission of each race's campaign (OnCampaignSelectResult, codes
// 14..21).
constexpr std::int32_t kFirstMission[8] = {0, 8, 16, 24, 32, 40, 48, 60};

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);
using Member2 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using Member5 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                                  std::uint32_t e);

// The main menu (state 0).
void ShowMainMenu(CDrawThread* self) {
    self->SetActualScreen(kStateMainMenu, NewScreen<CMainMenu>(self->graphics.get(), self));
}

// A dialog over the shared data with a flag (the game setup and launch).
template <typename Dialog>
void ShowSetupDialog(CDrawThread* self, std::uint32_t state, std::uint32_t flag) {
    self->SetActualScreen(state, NewScreen<Dialog>(self->graphics.get(), self, self->shared, flag));
}

// A dialog over the shared data (the connection and lobby dialogs).
template <typename Dialog>
void ShowSessionDialog(CDrawThread* self, std::uint32_t state) {
    self->SetActualScreen(state, NewScreen<Dialog>(self->graphics.get(), self, self->shared));
}

// Starts the chosen game when its CD is in the drive.
void StartGameIfCD(CDrawThread* self, std::uint32_t cd) {
    if (static_cast<std::uint8_t>(self->IsCDPresent(cd)) != 0) {
        self->menuState = kStateStartGame;
        self->ExitMenus(1);
    }
}

}  // namespace

// ---- Menus::CDrawThread: lifetime ----

// The menu thread's cleanup when it ends: closes the current screen and the menu resources, and remembers the chosen
// campaign mission.
void menus::CDrawThread::OnExit() {
    waits.Clear();
    Win32_CTimer_Stop(&timer);
    RemoveChild(ui::ElementOrNull(current_screen.get()));
    current_screen.reset();
    Dialog_Shutdown(Element());
    framework::CGameDrawThread::OnExit();
    sound.reset();
    graphics.reset();
    g_campaignMission = unk144 + 1;
}

// Creates the menus' drawer.
framework::CGameDrawer* menus::CDrawThread::CreateDrawer() {
    drawer = std::make_unique<menus::CDrawer>(direct_draw, graphics.get(), sound.get());
    return drawer.get();
}

// ---- Messages and results ----

// Ends a playing video on message 0x10 (probably a mouse click); other messages go to the screen.
std::uint32_t menus::CDrawThread::OnSkipVideoMessage(ui::Message message) {
    if (menuState == kStateVideo) {
        return (OnVideoFinished() & 0xffffff00u) | 1;
    }
    return CScreenElement_OnLButtonDown(Element(), message);
}

// (One function in the original, for both slots.)
std::uint32_t menus::CDrawThread::OnLButtonDown(ui::Message message) { return OnSkipVideoMessage(message); }
std::uint32_t menus::CDrawThread::OnMessage20(ui::Message message) { return OnSkipVideoMessage(message); }

// Ends a playing video on a key press (not Alt); other keys go to the screen.
std::uint32_t menus::CDrawThread::OnKeyDown(ui::Message message) {
    if (message.key != kKeyMenu && menuState == kStateVideo) {
        return (OnVideoFinished() & 0xffffff00u) | 1;
    }
    return CScreenElement_OnLButtonDown(Element(), message);
}

// A message box closed: its buttons 1 and 2 end the thread with that result.
std::uint32_t menus::CDrawThread::OnMessageBoxResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                     std::uint32_t) {
    if (code < 1 || code > 2) {
        return 0;
    }
    RequestStop(code);
    return 1;
}

// A modal dialog closed: results 1, 2 and 11 end the thread with that result.
std::uint32_t menus::CDrawThread::OnModalDialogResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                      std::uint32_t) {
    if (code < 1 || (code > 2 && code != kResultQuit)) {
        return 0;
    }
    RequestStop(code);
    return 1;
}

// The credits closed: back to the main screen.
std::uint32_t menus::CDrawThread::OnCreditsResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                  std::uint32_t) {
    if (code != kResultBack) {
        return 0;
    }
    SetActualScreen(kStateMainMenu, nullptr);
    return 1;
}

// The end-of-campaign screen closed: back to the main screen.
std::uint32_t menus::CDrawThread::OnCampaignEndResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                      std::uint32_t) {
    if (code != kResultNext) {
        return 0;
    }
    SetActualScreen(kStateMainMenu, nullptr);
    return 1;
}

// The load-game dialog closed: back, open a campaign, or start the chosen game.
std::uint32_t menus::CDrawThread::OnLoadGameResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                   std::uint32_t value) {
    switch (code) {
    case kResultBack: SetActualScreen(kStateMainMenu, nullptr); return 1;
    case kResultLoad:
        unk144 = static_cast<std::int32_t>(value);
        SetActualScreen(kStateCampaign, nullptr);
        return 1;
    case kResultStartMission:
        StartGameIfCD(this, static_cast<std::uint32_t>(g_installedCd & g_installedCdCopy4));
        return 1;
    default: return 0;
    }
}

// The race chosen for a campaign (or back to the main screen).
std::uint32_t menus::CDrawThread::OnCampaignSelectResult(std::uint32_t, std::uint32_t, std::uint32_t,
                                                         std::uint32_t code, std::uint32_t) {
    unk144 = -1;
    if (code == kResultBack) {
        unk144 = -1;
        SetActualScreen(kStateMainMenu, nullptr);
    } else if (code >= kResultFirstRace && code < kResultFirstRace + 8) {
        unk144 = kFirstMission[code - kResultFirstRace];
    } else {
        return 0;
    }
    if (static_cast<std::uint32_t>(unk144) != kNoMission) {
        SetActualScreen(kStateCampaign, nullptr);
    }
    return 1;
}

// The campaign screen closed: the main menu, or start the mission.
std::uint32_t menus::CDrawThread::OnCampaignResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                   std::uint32_t) {
    if (code == kResultBack) {
        ShowMainMenu(this);
        return 1;
    }
    if (code == kResultNext) {
        StartGameIfCD(this, static_cast<std::uint32_t>(g_installedCd));
        return 1;
    }
    return 0;
}

// The mission briefing closed: the main menu (settings reset), or start the mission.
std::uint32_t menus::CDrawThread::OnBriefingResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                   std::uint32_t) {
    if (code == kResultBack) {
        g_gameSettings.get().Reset();
        ShowMainMenu(this);
        return 1;
    }
    if (code == kResultNext) {
        StartGameIfCD(this, static_cast<std::uint32_t>(g_installedCd));
        return 1;
    }
    return 0;
}

namespace {

// OnConnectionResult / OnLobbyResult.
std::uint32_t OnSessionChosen(CDrawThread* self, std::uint32_t code, std::uint32_t origin) {
    switch (code) {
    case kResultBack: ShowMainMenu(self); return 1;
    case kResultSetup:
        self->lobby_origin = origin;
        ShowSetupDialog<CGameSetupDialog>(self, kStateGameSetup, 0);
        return 1;
    case kResultLaunch:
        self->lobby_origin = origin;
        ShowSetupDialog<CGameLaunchDialog>(self, kStateGameLaunch, 0);
        return 1;
    default: return 0;
    }
}

}  // namespace

// The connection dialog closed: the main menu, a new game's setup or the launch screen of a joined game.
std::uint32_t menus::CDrawThread::OnConnectionResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                     std::uint32_t) {
    return OnSessionChosen(this, code, kOriginConnection);
}

// The lobby closed: the same choices as the connection dialog.
std::uint32_t menus::CDrawThread::OnLobbyResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                std::uint32_t) {
    return OnSessionChosen(this, code, kOriginLobby);
}

// The lobby logon closed: the main menu, the lobby, or quit.
std::uint32_t menus::CDrawThread::OnLogonResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                std::uint32_t) {
    switch (code) {
    case kResultBack: ShowMainMenu(this); return 1;
    case kResultNext: ShowSessionDialog<CLobbyDialog>(this, kStateLobby); return 1;
    case kResultQuit:
        menuState = kStateQuit;
        ExitMenus(2);
        return 1;
    default: return 0;
    }
}

// The game setup closed: the launch screen, or back to where the setup was opened from.
std::uint32_t menus::CDrawThread::OnGameSetupResult(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t code,
                                                    std::uint32_t) {
    if (code == kResultNext) {
        const std::uint32_t single = (g_gameSettings->IsMultiplayer() & 0xff) == 0 ? 1 : 0;
        SetActualScreen(kStateGameLaunch, std::make_unique<CGameLaunchDialog>(graphics.get(), this, shared, single));
        return 1;
    }
    if (code != kResultBack) {
        return 0;
    }
    if (lobby_origin == kOriginNone) {
        ShowMainMenu(this);
    } else if (lobby_origin == kOriginConnection) {
        ShowSessionDialog<CConnectionDialog>(this, kStateConnection);
    } else {
        ShowSessionDialog<CLobbyDialog>(this, kStateLobby);
    }
    return 1;
}

// ---- Events, modal dialogs, message boxes ----

// Takes the next menu event (5 dwords) from the event queue.
ui::Message* menus::CDrawThread::PopEvent(ui::Message* out) {
    std::uint32_t event[kEventDwords];
    for (std::uint32_t& dword : event) {
        dword = *MessageQueue_Pop(event_queue);
    }
    std::memcpy(out, event, sizeof(event));
    return out;
}

// Tells the application (once) that the menus are done, with the way they ended.
void menus::CDrawThread::ExitMenus(std::uint32_t code) {
    if (exiting != 0) {
        return;
    }
    framework::AppMessagedThread()->Post(kMessageExitMenus, code, 0);
    exiting = 1;
}

// Shows a dialog modally: runs the thread's message loop until it closes.
std::uint32_t menus::CDrawThread::RunModalDialog(s3re::game::ui::CDialog* dialog) {
    ++modal_depth;
    current_screen->PushModal(ui::ElementOrNull(dialog));
    const std::uint32_t result = Main();
    current_screen->PopModal(ui::ElementOrNull(dialog));
    --modal_depth;
    return result;
}

namespace {

// ShowMessageBox / ShowMessageBox3 after the box was made.
std::uint32_t RunMessageBox(CDrawThread* self, std::unique_ptr<CMessageBox> box) {
    self->message_box = box.get();
    self->current_screen->PushModal(ui::ElementOrNull(box.get()));
    const std::uint32_t result = self->Main();
    self->unk134 = 0;
    self->current_screen->PopModal(ui::ElementOrNull(self->message_box));
    if (self->message_box == nullptr) {
        // Another box was shown and closed meanwhile: this one stays on the screen, as in the original.
        static_cast<void>(box.release());
    }
    self->message_box = nullptr;
    return result;
}

}  // namespace

// Shows a message box with two texts and waits for it.
std::uint32_t menus::CDrawThread::ShowMessageBox3(const std::string* a, std::string* b, std::uint32_t c) {
    unk134 = 1;
    return RunMessageBox(this, NewScreen<CMessageBox>(graphics.get(), a, b, c));
}

// Shows a message box with one text and waits for it.
std::uint32_t menus::CDrawThread::ShowMessageBox(const std::string* a, std::uint32_t c) {
    std::string empty;
    unk134 = 1;
    return RunMessageBox(this, NewScreen<CMessageBox>(graphics.get(), a, &empty, c));
}

// Whether the CD with the given value is in a drive.
std::uint32_t menus::CDrawThread::IsCDPresent(std::uint32_t value) { return g_config.get().FindCDByValue(value); }

namespace {

menus::CDrawer* MenuDrawer(CDrawThread* self) { return dynamic_cast<menus::CDrawer*>(self->drawer.get()); }

}  // namespace

// After an intro video: stops it, sets up the dialogs again and shows the screen the video was started from.
std::uint32_t menus::CDrawThread::OnVideoFinished() {
    MenuDrawer(this)->StopVideo();
    framework::CSurface* const surface = static_cast<menus::CDrawer*>(drawer.get())->GetBackSurface();
    InitDialogs(surface, graphics.get());
    std::unique_ptr<ui::CDialog> dialog;
    if (unk108 == kStateNationSelect) {
        dialog = NewScreen<CNationSelectDialog>(graphics.get(), this, 2u);
    }
    SetActualScreen(unk108, std::move(dialog));
    return Element()->Invalidate();
}

// Sets the menus' mouse cursor.
std::uint32_t menus::CDrawThread::SetCursor(std::uint32_t cursor) { return MenuDrawer(this)->SetCursor(cursor); }

// ---- Menus::priv::CDrawer ----

// Constructor of the menus' drawer: the menu resolution from the configuration (640 x 480 when the config asks for it).
CDrawer::CDrawer(const framework::CDirectDraw* other, gfx::CGraphicsData* menuGraphics, sound::CSoundData* menuSound)
    : CGameDrawer(other) {
    const GameConfig* const config = &g_config.get();
    width = static_cast<std::int32_t>(g_config.get().GetDisplayWidth());
    height = static_cast<std::int32_t>(g_config.get().GetDisplayHeight());
    depth = config->ColorBits();
    graphics = menuGraphics;
    primary = nullptr;
    back = nullptr;
    mouse_surface = nullptr;
    sound = menuSound;
    cursor = 0;
    if (static_cast<std::uint8_t>(config->Byte58()) != 0) {
        width = kMenuWidthFixed;
        height = kMenuHeightFixed;
    }
}

// Draws a screen element into the back surface and copies it to the primary surface.
std::uint32_t menus::CDrawer::DrawAndFlip(s3re::game::ui::CScreenElement* element) {
    CDrawer* const drawer = this;
    PixelRect clip{0, 0, drawer->width, drawer->height};
    PixelRect source{0, 0, drawer->width, drawer->height};
    element->DrawClipped(drawer->back, &clip);
    framework::CSurface* const primary = drawer->primary;
    return primary->DDBltFast(0, 0, drawer->back, &source, 0);
}

std::uint32_t CDrawer::SetConfiguredDisplayMode() {
    return static_cast<std::uint32_t>(SendToWindow(window, kMessageSetDisplayMode, 1, 0));
}

void CDrawer::ReleaseSurfaces(std::uint32_t keepGraphics) {
    PostToWindow(window, kMessageReleaseSurfaces, 0, 0);
    graphics->Close();
    framework::CGameDrawer::ReleaseSurfaces(keepGraphics);
    primary = nullptr;
    back = nullptr;
    mouse_surface = nullptr;
}

std::uint32_t CDrawer::RestoreSurfaces() {
    framework::CGameDrawer::RestoreSurfaces();
    return SetCursor(cursor);
}

S3RE_METHOD(0x00493750, menus::CDrawThread::OnExit);
S3RE_METHOD(0x00493800, menus::CDrawThread::CreateDrawer);
S3RE_METHOD(0x004941c0, menus::CDrawThread::OnSkipVideoMessage);
S3RE_METHOD(0x00494210, menus::CDrawThread::OnKeyDown);
S3RE_METHOD(0x00495ce0, menus::CDrawThread::OnMessageBoxResult);
S3RE_METHOD(0x00495d00, menus::CDrawThread::OnModalDialogResult);
S3RE_METHOD(0x00496170, menus::CDrawThread::OnCreditsResult);
S3RE_METHOD(0x00496c30, menus::CDrawThread::OnCampaignEndResult);
S3RE_METHOD(0x004953d0, menus::CDrawThread::OnLoadGameResult);
S3RE_METHOD(0x00495130, menus::CDrawThread::OnCampaignSelectResult);
S3RE_METHOD(0x00495230, menus::CDrawThread::OnCampaignResult);
S3RE_METHOD(0x00495300, menus::CDrawThread::OnBriefingResult);
S3RE_METHOD(0x00495450, menus::CDrawThread::OnConnectionResult);
S3RE_METHOD(0x00495e40, menus::CDrawThread::OnLobbyResult);
S3RE_METHOD(0x00495d30, menus::CDrawThread::OnLogonResult);
S3RE_METHOD(0x00495fb0, menus::CDrawThread::OnGameSetupResult);
S3RE_METHOD(0x00496c50, menus::CDrawThread::PopEvent);
S3RE_METHOD(0x00496c90, menus::CDrawThread::ExitMenus);
S3RE_METHOD(0x00496cd0, menus::CDrawThread::RunModalDialog);
S3RE_METHOD(0x00496f20, menus::CDrawThread::ShowMessageBox3);
S3RE_METHOD(0x00496d50, menus::CDrawThread::ShowMessageBox);
S3RE_METHOD(0x00497020, menus::CDrawThread::IsCDPresent);
S3RE_METHOD(0x00497c40, menus::CDrawThread::OnVideoFinished);
S3RE_METHOD(0x00497d20, menus::CDrawThread::SetCursor);
S3RE_METHOD(0x00497d50, menus::CDrawer::CDrawer);
S3RE_METHOD(0x00497e50, menus::CDrawer::DrawAndFlip);

}  // namespace s3re::game
