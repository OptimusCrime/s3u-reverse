// Destructors of the bigger menu dialogs: what they do besides freeing their controls.

#include "game/ui/briefing_audio.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

using namespace ui;

namespace {

constexpr std::int32_t kFirstCampaignMissions = 24;  // missions 0..23 and 48..71 have briefing audio
constexpr std::int32_t kSecondCampaignStart = 48;

}  // namespace

// 0x4797e0
CCampaignDialog::~CCampaignDialog() noexcept(false) {
    if (mission >= 0 && mission < kFirstCampaignMissions) {
        Menus_StopBriefingAudio(draw_thread);
    }
    if (mission >= kSecondCampaignStart && mission < kSecondCampaignStart + kFirstCampaignMissions) {
        Menus_StopBriefingAudio(draw_thread);
    }
}

// 0x4816f0
CMapSelectDialog::~CMapSelectDialog() noexcept(false) = default;

// 0x486950
CGameSetupDialog::~CGameSetupDialog() noexcept(false) = default;

// 0x49a7e0
CMainMenu::~CMainMenu() noexcept(false) = default;

// 0x49ad10
CNationSelectDialog::~CNationSelectDialog() noexcept(false) = default;

// 0x49bcf0
CGameLaunchDialog::~CGameLaunchDialog() noexcept(false) = default;

// Under the shared data's lock: a dialog closed before joining or hosting
// sends the net thread back to idle, then wakes it.
CConnectionDialog::NetThreadRelease::~NetThreadRelease() {
    const GameLock lock(shared->GetLock());
    if (shared->net_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected) &&
        shared->requested_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    }
    shared->net_to_event->Pulse();
}

// 0x47d7a0
CConnectionDialog::~CConnectionDialog() noexcept(false) = default;

}  // namespace s3re::game
