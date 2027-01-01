#include "game/framework/win32_errors.h"
#include "game/ui/lobby_serial_prompt.h"
#include "game/framework/critical_section.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {

namespace {

constexpr std::uint32_t kResultBack = 1;           // PostCommand: the dialog's Cancel result
constexpr std::uint32_t kResultOk = 2;             // PostCommand: the dialog's OK result
constexpr std::uint32_t kExpandedImage = 0x2001b;  // the create-group dialog's background after the third button
constexpr std::uint32_t kNoSelection = 0xFFFFFFFFu;
constexpr std::uint32_t kNoPlayer = 0xFFFFFFFFu;
constexpr std::uint32_t kNoPartner = 0xFFFFFFFFu;  // a private chat slot without a partner
constexpr std::int32_t kInvalidSenderLine = 1645;  // LobbyDialogs.cpp
constexpr std::int32_t kSharedStateHosting = 4;    // CMenuSharedData +8 states that allow the ready toggle (probably
constexpr std::int32_t kSharedStateInGame = 5;     // the session's open / joined states)

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);
using Member3 = std::uint32_t (*)(CGameLaunchDialog*, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t PostResult(const ui::CDialog* self, std::uint32_t result) {
    return self->Element()->PostCommand(result, 0);
}

}  // namespace

// The logon dialog's Cancel button: closes it without logging on (and probably forgets the half-entered login).
void CLogonDialog::OnCancel(ui::CScreenElement*) { Lobby_ForgetLogin(this, 1); }

// The Cancel button of the "logging on" status dialog.
void CLogonStatusDialog::OnCancel(ui::CScreenElement*) { Close(1); }

// The create-group dialog's third button: shows the extra fields, hides the button and switches to the larger
// background (probably the "more options" view).
const gfx::GfxDword* CCreateGroupDialog::OnThirdButton(ui::CScreenElement*) {
    ShowChild(1, password_edit.Element());
    ShowChild(1, &password_caption);
    ShowChild(0, third_button.Element());
    gfx::GfxDword image;
    const gfx::GfxDword* const got = graphics->GuiImagePointer(&image, kExpandedImage);
    background = *got;
    return got;
}

// The lobby's exit button (the side menu's last): marks the lobby as left and closes it.
std::uint32_t CLobbyDialog::OnExitButton(ui::CScreenElement*) {
    leaving = 1;
    return PostResult(this, kResultBack);
}

// When one of the lobby's text fields becomes active, its send button becomes the default (Enter) button.
const void* CLobbyDialog::OnEditActivated(ui::CScreenElement* sender) {
    const struct {
        const ui::CEditControl* edit;
        ui::CImageButton* send;
    } kEdits[] = {{&chat_edit, &chat_send_button},
                  {&private_edits[0], &private_send_buttons[0]},
                  {&private_edits[1], &private_send_buttons[1]},
                  {&private_edits[2], &private_send_buttons[2]}};
    const ui::CScreenElement* element = nullptr;  // nobody reads the result
    for (const auto& pair : kEdits) {
        element = pair.edit->Element();
        if (sender == element) {
            default_send_button = pair.send;
            return SetDefaultButton(pair.send);
        }
    }
    return element;
}

// One of the lobby's private chat windows is closed (its button): the lobby client ends the chat with that partner.
void CLobbyDialog::OnClosePrivateChat(s3re::game::ui::CScreenElement* sender) {
    ui::CScreenElement* element = nullptr;
    std::uint32_t partner = kNoPartner;
    bool found = false;
    for (std::size_t k = 0; k < std::size(private_send_buttons) && !found; ++k) {
        element = private_send_buttons[k].Element();
        if (sender == element) {
            partner = slot_ids[k];
            found = true;
        }
    }
    if (!found) {
        Win32_ThrowAssertmentFailed(texts::kInvalidSender, texts::kLobbyDialogsFile, kInvalidSenderLine);
        return;  // not reached: the assert throws
    }
    if (partner == kNoPartner) {
        return;
    }
    const GameLock locked(shared->GetLock());
    lobby::PrivateChat chat(partner);
    shared->lobby_client->ClosePrivateChat(&chat);
}

// The map choice's Cancel button: keeps the map chosen before.
void CMapSelectDialog::OnCancel(ui::CScreenElement*) {
    use_map2654 = 1;
    PostResult(this, kResultBack);
}

// The map choice's OK button: accepts a chosen map (or the random map tab).
void CMapSelectDialog::OnOk(ui::CScreenElement*) {
    bool accept = false;
    if (map_list.GetSelection() != kNoSelection) {
        accept = !map_name.empty();
    }
    if (!accept && map_type != 0) {
        return;
    }
    use_map2654 = 0;
    PostResult(this, kResultOk);
}

// The free-game setup's Cancel button.
void CGameSetupDialog::OnCancel(ui::CScreenElement*) { PostResult(this, kResultBack); }

// The launch screen notes that the mouse is over one of its buttons (probably for the idle handler).
s3re::game::CGameLaunchDialog* CGameLaunchDialog::OnHoverOn(ui::CScreenElement*) {
    hover = 1;
    return this;
}

// The launch screen notes that the mouse left its buttons.
s3re::game::CGameLaunchDialog* CGameLaunchDialog::OnHoverOff(ui::CScreenElement*) {
    hover = 0;
    return this;
}

// A click into the launch screen's Ready column: the host toggles its own ready flag while the session is open.
void CGameLaunchDialog::OnReadyCell(ui::CScreenElement*, std::uint32_t row, std::uint32_t) {
    auto* settings = &g_gameSettings;
    const std::uint32_t hosts = settings->FirstSetupHasParty();
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return;
    }
    MenuSharedData* const shared = this->shared;
    framework::CLock lock{};  // the local Win32::CLock (one pointer)
    lock.Lock(shared->GetLock());
    const std::int32_t state = shared->net_state;
    lock.Unlock();
    if (state != kSharedStateHosting && state != kSharedStateInGame) {
        return;
    }
    const std::uint32_t player = static_cast<std::uint32_t>(PlayerIdForRow(row));
    if (player == kNoPlayer) {
        return;
    }
    const std::uint32_t owner = settings->PlayerSetup(player)->PlayerId();
    const std::uint32_t local = settings->LocalPlayerId();
    if (owner != local) {
        return;
    }
    const bool ready = static_cast<std::uint8_t>(settings->PlayerSetup(player)->Flag54()) != 0;
    settings->PlayerSetup(player)->SetFlag54(ready ? 0u : 1u);
}

S3RE_METHOD(0x00439f30, CLogonDialog::OnCancel);
S3RE_METHOD(0x0043ada0, CLogonStatusDialog::OnCancel);
S3RE_METHOD(0x0043e770, CCreateGroupDialog::OnThirdButton);
S3RE_METHOD(0x004427c0, CLobbyDialog::OnExitButton);
S3RE_METHOD(0x00443d10, CLobbyDialog::OnEditActivated);
S3RE_METHOD(0x00445bf0, CLobbyDialog::OnClosePrivateChat);
S3RE_METHOD(0x00482c10, CMapSelectDialog::OnCancel);
S3RE_METHOD(0x00482c30, CMapSelectDialog::OnOk);
S3RE_METHOD(0x004882e0, CGameSetupDialog::OnCancel);
S3RE_METHOD(0x0048c530, CGameLaunchDialog::OnHoverOn);
S3RE_METHOD(0x0048c540, CGameLaunchDialog::OnHoverOff);
S3RE_METHOD(0x0048d930, CGameLaunchDialog::OnReadyCell);

}  // namespace s3re::game
