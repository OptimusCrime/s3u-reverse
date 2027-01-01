// Small members of the credits, game launch and game setup dialogs.

#include "game/framework/critical_section.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/credits_text.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

// The credits music's CD tracks.
constexpr std::uint32_t kCreditsTrack = 12;
constexpr std::uint32_t kCreditsTrackGroup61 = 10;

constexpr std::uint32_t kResultBack = 1;  // the result the Cancel button posts

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);
using Member2 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// The CMenuSharedData field OnWarp reads.
struct MenuSharedDataFields {
    std::uint8_t unk000[0x164];
    CLobbyManager* lobby_manager;  // +0x164
};

}  // namespace

// Starts the credits music when the credits screen opens (CD track 12, or 10 with the configuration's graphics group 61
// flag; probably the edition's own credits track).
std::uint32_t CCreditsDialog::OnMessage20(ui::Message) {
    const std::uint32_t track =
        static_cast<std::uint8_t>(g_config.get().GfxGroup61()) == 0 ? kCreditsTrack : kCreditsTrackGroup61;
    const std::uint32_t played = g_cdAudio.Play(track, track);
    return (played & 0xffffff00u) | 1;
}

// Draws the credits screen and its scrolling text, and asks to be drawn again.
std::uint32_t CCreditsDialog::Draw(framework::CSurface* surface, const PixelRect& a, const PixelRect& b) {
    CScreenGroup::Draw(surface, a, b);
    view.Draw();
    return Element()->Invalidate();
}

// The launch screen's Cancel button: leaves the network session (or resets the lobby game's settings) and closes the
// screen.
void CGameLaunchDialog::OnCancel(ui::CScreenElement*) {
    const CGameLaunchDialog* const dialog = this;
    if (dialog->in_lobby == 0) {
        dialog->shared->RequestLeaveSession();
    } else {
        g_gameSettings.get().Reset();
    }
    Element()->PostCommand(kResultBack, 0);
}

// The launch screen's "Warp" button: the host tells the lobby manager the game's team layout (probably to advertise the
// game).
void CGameLaunchDialog::OnWarp(ui::CScreenElement*) {
    const std::uint32_t hosts = g_gameSettings.get().FirstSetupHasParty();
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return;
    }
    const GameLock locked(shared->GetLock());
    shared->lobby_manager->StartGame(g_gameSettings.get().TeamLayoutKind());
}

// When the game setup screen is shown, opens its map choice.
std::uint32_t CGameSetupDialog::OnParentChanged(std::uint32_t shown) {
    if (static_cast<std::uint8_t>(shown) == 0) {
        return 0;
    }
    const ui::CScreenElement* const sender = this == nullptr ? nullptr : Element();
    return OnChooseMap(sender);
}

// The team list changed: reads the controls and refreshes the allowed game settings (not while the screen fills them
// itself).
std::uint32_t CGameSetupDialog::OnTeamListChanged(ui::CScreenElement*, std::uint32_t, std::uint32_t) {
    const std::uint8_t updating = this->updating;
    if (updating != 0) {
        return updating;
    }
    ReadControls();
    UpdateGameTypeOptions();
    return UpdateControls();
}

// The team list's row of a team (the identity).
std::uint32_t CGameSetupDialog::TeamRow(std::uint32_t team) { return team; }

S3RE_METHOD(0x00492750, CCreditsDialog::OnMessage20);
S3RE_METHOD(0x00492790, CCreditsDialog::Draw);
S3RE_METHOD(0x0048c550, CGameLaunchDialog::OnCancel);
S3RE_METHOD(0x0048c820, CGameLaunchDialog::OnWarp);
S3RE_METHOD(0x00486e60, CGameSetupDialog::OnParentChanged);
S3RE_METHOD(0x004882b0, CGameSetupDialog::OnTeamListChanged);
S3RE_METHOD(0x00488ab0, CGameSetupDialog::TeamRow);

}  // namespace s3re::game
