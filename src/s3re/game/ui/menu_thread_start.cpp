// The menu thread's start-up.

#include "game/framework/win32_errors.h"
#include "msvc6/dates.h"
#include "msvc6/random.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/sound/sound_layout.h"
#include "game/ui/new_screen.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_timer.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/framework/game_new.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

namespace s3re::game {

namespace {

using menus::CDrawThread;

constexpr std::uint32_t kLineActualScreen = 5130;
constexpr std::uint32_t kTimerPeriod = 500;  // ms
constexpr std::int32_t kDefaultCursor = 0;

// Menu states (+0x104), as in menu_thread_screens.cpp.
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateStartupCheck = 13,  // the constructor's default: the startup map is checked here
    kStateGameEnded = 14,
    kStateGameEndedAlt = 15,
    kStateLoadGame = 18,
    kStateStartupMap = 0x14,  // Update 0x493880 starts the `-map` map
};

void VerifyThere(bool there, const GameText& name, std::uint32_t line) {
    if (!there) {
        Win32_ThrowOutOfMemory(name.c_str(), texts::kNetdialogsFile.c_str(), line);
    }
}

// 0x493420..0x493517: state 13 with a configured startup map: state 0x14.
bool HasStartupMap() { return !g_config->StartMap().empty(); }

// 0x4933c3..0x4935bf: the first screen by the menu state.
std::unique_ptr<ui::CDialog> FirstScreen(CDrawThread* thread) {
    gfx::CGraphicsData* const graphics = thread->graphics.get();
    switch (thread->menuState) {
    case kStateGameEnded:
    case kStateGameEndedAlt: return NewScreen<CGameStatsDialog>(graphics);
    case kStateLoadGame: return NewScreen<CLoadGameDialog>(graphics, thread);
    default: break;
    }
    if (thread->menuState == kStateStartupCheck && HasStartupMap()) {
        thread->menuState = kStateStartupMap;
    }
    std::unique_ptr<ui::CDialog> screen = NewScreen<CMainMenu>(graphics, thread);
    if (thread->menuState == kStateStartupCheck && static_cast<std::uint8_t>(g_config.get().GetByte60()) == 0) {
        thread->menuState = kStateMainMenu;
    }
    return screen;
}

// 0x493622..0x49370d: the timer, the event queue and the net event go into the
// list of objects the thread waits on.
void AddWaitables(CDrawThread* thread) {
    thread->waits.Append(&thread->timer);
    thread->waits.Append(thread->event_queue);
    thread->waits.Append(thread->shared->net_from_event);
}

}  // namespace

// Start-up of the menu thread: loads the graphics and sound data, creates the first menu screen (main menu, load game,
// or the statistics after a game), starts the update timer and shows the mouse cursor.
void menus::CDrawThread::OnStart() {
    msvc6::SeedRand(msvc6::SecondsNow());
    graphics = std::make_unique<gfx::CGraphicsData>();
    sound = std::make_unique<sound::CSoundData>();
    framework::CGameDrawThread::OnStart();
    InitDialogs(static_cast<menus::CDrawer*>(this->drawer.get())->GetBackSurface(), graphics.get());

    current_screen = FirstScreen(this);
    VerifyThere(current_screen != nullptr, texts::kActualScreenPtr, kLineActualScreen);
    AddChild(ui::ElementOrNull(current_screen.get()));

    Win32_CTimer_Create(&timer, nullptr, 0, nullptr);
    Win32_CTimer_StartPeriodic(&timer, kTimerPeriod);
    AddWaitables(this);

    auto* drawer = dynamic_cast<menus::CDrawer*>(this->drawer.get());
    drawer->SetCursor(static_cast<std::uint32_t>(kDefaultCursor));
    DebugLog(texts::kMenuDrawInitDone);
}

S3RE_METHOD(0x004932e0, menus::CDrawThread::OnStart);

}  // namespace s3re::game
