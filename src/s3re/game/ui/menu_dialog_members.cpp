// Small members of the menu dialogs (Dirk\netdialogs.cpp; wip/netdialogs-r15):
// CCreditsDialog, CGameLaunchDialog, CGameSetupDialog. thiscall.
//
// CCreditsDialog::OnMessage20 (0x00492750, CScreenElement slot 20 through the
//   thunk 0x49a5b0; the message by value, ret 0x14): starts the credits
//   music on the CD player g_cdAudio: Play(12, 12), or Play(10, 10) when
//   GameConfig::GfxGroup61 (0x413be0) is set. AL = 1 (the rest of EAX is
//   Play's). `this` is not used.
// CCreditsDialog::Draw (0x00492790, slot 10 through the thunk 0x49a560;
//   (a, b, c) ret 0xc; ECX = the dialog's group part + 0xf0):
//   CScreenGroup::Draw(a, b, c) on this - 0xf0, Credits::CreditsView::Draw
//   on its view (this - 0xe8), then slot 7 (invalidate) of the dialog's
//   element (vbptr at this - 0x1a4) so the text keeps scrolling. EAX = slot
//   7's.
// CGameLaunchDialog::OnCancel (0x0048c550, the Cancel button's functor; (a)
//   ret 4): a lobby game (+0xcc set): GameSettings::Reset; otherwise
//   CMenuSharedData::RequestLeaveSession on +0xc4. Then
//   CScreenElement::PostCommand(1, 0) on the element (vbptr at +4): result 1.
//   EAX = PostCommand's.
// CGameLaunchDialog::OnWarp (0x0048c820, the "Warp" button's functor; (a)
//   ret 4): when GameSettings::FirstSetupHasParty (AL; this machine hosts):
//   under the shared data's lock (CMenuSharedData::GetLock, a local
//   Win32::CLock, released also when an exception passes), the lobby manager
//   (+0x164 of the shared data) gets GameSettings::TeamLayoutKind through
//   Lobby_sub_455340. EAX: FirstSetupHasParty's when it is clear, else
//   ~CLock's.
// CGameSetupDialog::OnParentChanged (0x00486e60, slot 26 through the thunk
//   0x49ac90; ECX = the dialog + 0x32e4; (bool) ret 4): when true,
//   OnChooseMap (0x4878b0) on the dialog with its element as the sender (0
//   for no dialog); EAX = its. When false, AL = 0 (the rest of EAX is the
//   caller's).
// CGameSetupDialog::OnTeamListChanged (0x004882b0, the team list view's
//   functor; (a, b, c) ret 0xc): unless updating (+0x3250): ReadControls,
//   UpdateGameTypeOptions, UpdateControls (EAX = its); while updating AL =
//   the flag (the rest of EAX is the caller's).
// CGameSetupDialog::TeamRow (0x00488ab0; (team) ret 4): returns its argument
//   (the team list's row of a team: the identity).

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
#include "hooks.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
// Our replacements called here.
// ui/lobby_manager_start_game.cpp
}  // namespace s3re::game::ui

namespace s3re::game::credits {
// Our replacements called here.
// ui/credits_view.cpp
void __fastcall Credits_CreditsView_Draw(CreditsView* self, void*);
}  // namespace s3re::game::credits

namespace s3re::game {

// Our replacements called here.
// framework/game_config.cpp
// framework/win32_cdaudio.cpp
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// ui/game_settings_access.cpp
// ui/game_settings_counts.cpp
// ui/game_settings_lifetime.cpp
// ui/game_setup_choose_map.cpp
// ui/game_setup_read_controls.cpp
// ui/game_setup_type_options.cpp
// ui/game_setup_update_controls.cpp
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenGroup_Draw(ui::ElementThis<ui::CScreenGroup>* self, void*, framework::CSurface* surface, const PixelRect* rectA,
                                           const PixelRect* rectB);
// ui/ui_group_children.cpp

namespace {

// The credits music's CD tracks.
constexpr std::uint32_t kCreditsTrack = 12;
constexpr std::uint32_t kCreditsTrackGroup61 = 10;

// CCreditsDialog's parts, relative to the `this` of its slot 10 (its group
// part + 0xf0).

// CGameSetupDialog's `this` in its slot 26 (the dialog + 0x32e4).

constexpr std::uint32_t kResultBack = 1;  // the result the Cancel button posts

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

// The CMenuSharedData field OnWarp reads.
struct MenuSharedDataFields {
    std::uint8_t unk000[0x164];
    CLobbyManager* lobby_manager;  // +0x164
};
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedDataFields, lobby_manager) == 0x164);

}  // namespace

// Purpose: Starts the credits music when the credits screen opens (CD track
// 12, or 10 with the configuration's graphics group 61 flag; probably the
// edition's own credits track).
std::uint32_t __fastcall CCreditsDialog_OnMessage20(ui::ElementThis<CCreditsDialog>*, void*, ui::Message) {
    const std::uint32_t track =
        static_cast<std::uint8_t>(g_config.get().GfxGroup61()) == 0
            ? kCreditsTrack
            : kCreditsTrackGroup61;
    const std::uint32_t played = g_cdAudio.get().Play(track, track);
    return (played & 0xffffff00u) | 1;
}

// Purpose: Draws the credits screen and its scrolling text, and asks to be
// drawn again.
std::uint32_t __fastcall CCreditsDialog_Draw(ui::ElementThis<CCreditsDialog>* self, void*, framework::CSurface* surface, const PixelRect* a,
                                            const PixelRect* b) {
    auto* const dialog = ui::ObjectFromElement<CCreditsDialog>(self);
    dialog->CScreenGroup::Draw(surface, a, b);
    game::credits::Credits_CreditsView_Draw(
        &dialog->view, nullptr);
    return dialog->Element()->Invalidate();
}

// Purpose: The launch screen's Cancel button: leaves the network session (or
// resets the lobby game's settings) and closes the screen.
void __fastcall CGameLaunchDialog_OnCancel(CGameLaunchDialog* self, void*, ui::CScreenElement*) {
    const CGameLaunchDialog* const dialog = self;
    if (dialog->in_lobby == 0) {
        dialog->shared->RequestLeaveSession();
    } else {
        g_gameSettings.get().Reset();
    }
    self->Element()->PostCommand(kResultBack, 0);
}

// Purpose: The launch screen's "Warp" button: the host tells the lobby
// manager the game's team layout (probably to advertise the game).
void __fastcall CGameLaunchDialog_OnWarp(CGameLaunchDialog* self, void*, std::uintptr_t) {
    const std::uint32_t hosts =
        g_gameSettings.get().FirstSetupHasParty();
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return;
    }
    MenuSharedData* const sharedData = self->shared;
    framework::CLock lock{};  // the local Win32::CLock (one pointer)
    lock.Lock(sharedData->GetLock());
    S3RE_TRY {
        const std::uint32_t kind =
            g_gameSettings.get().TeamLayoutKind();
        sharedData->lobby_manager->StartGame(kind);
    } S3RE_FINALLY {
        lock.Unlock();
    } S3RE_END;
}

// Purpose: When the game setup screen is shown, opens its map choice.
std::uint32_t __fastcall CGameSetupDialog_OnParentChanged(ui::ElementThis<CGameSetupDialog>* self, void*, std::uint32_t shown) {
    if (static_cast<std::uint8_t>(shown) == 0) {
        return 0;  // AL = 0; the rest of EAX is the caller's in the original
    }
    CGameSetupDialog* const dialog = ui::ObjectFromElement(self);
    // (the null check is the compiler's, from the conversion to the base)
    const ui::CScreenElement* const sender = dialog == nullptr ? nullptr : dialog->Element();
    return dialog->OnChooseMap(sender);
}

// Purpose: The team list changed: reads the controls and refreshes the
// allowed game settings (not while the screen fills them itself).
std::uint32_t __fastcall CGameSetupDialog_OnTeamListChanged(CGameSetupDialog* self, void*, std::uintptr_t, std::uint32_t,
                                                           std::uint32_t) {
    const std::uint8_t updating = self->updating;
    if (updating != 0) {
        return updating;  // AL; the rest of EAX is the caller's in the original
    }
    self->ReadControls();
    self->UpdateGameTypeOptions();
    return self->UpdateControls();
}

// Purpose: The team list's row of a team (the identity).
std::uint32_t __fastcall CGameSetupDialog_TeamRow(CGameSetupDialog*, void*, std::uint32_t team) {
    return team;
}

using MessageFn = decltype(&CCreditsDialog_OnMessage20);
S3RE_HOOK(0x00492750, CCreditsDialog_OnMessage20, MessageFn, Original_CCreditsDialog_OnMessage20,
          CCreditsDialog_OnMessage20);
S3RE_HOOK(0x00492790, CCreditsDialog_Draw, decltype(&CCreditsDialog_Draw), Original_CCreditsDialog_Draw, CCreditsDialog_Draw);
S3RE_HOOK(0x0048c550, CGameLaunchDialog_OnCancel,decltype(&CGameLaunchDialog_OnCancel), Original_CGameLaunchDialog_OnCancel,
          CGameLaunchDialog_OnCancel);
S3RE_HOOK(0x0048c820, CGameLaunchDialog_OnWarp,decltype(&CGameLaunchDialog_OnWarp), Original_CGameLaunchDialog_OnWarp, CGameLaunchDialog_OnWarp);
S3RE_HOOK(0x00486e60, CGameSetupDialog_OnParentChanged, decltype(&CGameSetupDialog_OnParentChanged), Original_CGameSetupDialog_OnParentChanged,
          CGameSetupDialog_OnParentChanged);
S3RE_HOOK(0x004882b0, CGameSetupDialog_OnTeamListChanged, decltype(&CGameSetupDialog_OnTeamListChanged), Original_CGameSetupDialog_OnTeamListChanged,
          CGameSetupDialog_OnTeamListChanged);
S3RE_HOOK(0x00488ab0, CGameSetupDialog_TeamRow, decltype(&CGameSetupDialog_TeamRow), Original_CGameSetupDialog_TeamRow, CGameSetupDialog_TeamRow);

}  // namespace s3re::game
