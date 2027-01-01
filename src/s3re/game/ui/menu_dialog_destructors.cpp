// Destructors of menu dialogs.

#include "game/framework/win32_cdaudio_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/credits_text.h"
#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/globals.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace s3re::game {

using namespace ui;

// 0x492c50
CMessageBox::~CMessageBox() noexcept(false) {}

// 0x492620
CCreditsDialog::~CCreditsDialog() noexcept(false) { g_cdAudio.Stop(); }

// 0x492270
CGameStatsDialog::~CGameStatsDialog() noexcept(false) = default;

// 0x49a1d0
CCampaignEndDialog::~CCampaignEndDialog() noexcept(false) = default;

// 0x49b1c0
CBriefingDialog::~CBriefingDialog() noexcept(false) = default;

// 0x49b650
CLoadGameDialog::~CLoadGameDialog() noexcept(false) = default;

}  // namespace s3re::game
