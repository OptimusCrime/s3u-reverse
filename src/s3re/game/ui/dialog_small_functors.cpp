// Small button and list functors of the menu dialogs whose starts Ghidra
// missed (wip/b1-part3; re/extra_functions.tsv, kind manual). thiscall,
// stored as member functors by the dialogs' constructors.
//
// CLogonDialog::OnCancel (0x00439f30; (a) ret 4): Lobby_ForgetLogin(1)
//   (0x4399d0) on the dialog; EAX = its.
// CLogonStatusDialog::OnCancel (0x0043ada0; (a) ret 4): Close(1) (0x43aa30);
//   EAX = its.
// CCreateGroupDialog::OnThirdButton (0x0043e770; (a) ret 4): on the group
//   part +0x38, CScreenGroup::ShowChild 0x417090 (1, the element of +0x1e8
//   (vbptr +0x1ec; 0 for a null member)), (1, +0x300 itself), (0, the
//   element of the button +0x46c (vbptr +0x470)); then +0xb4 = *GuiImagePointer
//   (0x5fac70 on +0xc4; (a local, 0x2001b)). EAX = GuiImagePointer's.
// CLobbyDialog::OnExitButton (0x004427c0; (a) ret 4): +0x5ea4 = 1 (the
//   flag the connection-lost path sets too), PostCommand(1, 0) (0x416140) on
//   the element (vbptr +4). EAX = PostCommand's.
// CLobbyDialog::OnEditActivated (0x00443d10; (sender) ret 4): the sender
//   compared with the elements of the chat edit +0x2a5c (vbptr +0x2a60) and
//   the private chat edits +0x4204 / +0x4294 / +0x4324 (vbptr + 4; 0 for a
//   null member); on the first match its send button (+0x2aec, +0x43b4,
//   +0x4434, +0x44b4) is stored at +0x5ea0 and made the default button
//   (CDialog::SetDefaultButton 0x427920; EAX = its). No match: EAX = the
//   last element compared.
// CLobbyDialog::OnClosePrivateChat (0x00445bf0; (sender) ret 4): the
//   sender compared with the elements of the private chats' buttons
//   +0x43b4 / +0x4434 / +0x44b4 (vbptr + 4; 0 for a null member): the
//   chat's partner id +0x5e70 / +0x5e74 / +0x5e78; none: Win32::
//   ThrowAssertmentFailed 0x6119b0 ("Invalid sender", LobbyDialogs.cpp,
//   1645), which throws. Id -1: nothing (EAX = the matching element).
//   Otherwise under the shared data's (+0xc8) lock (GetLock 0x4672d0,
//   CLock 0x60da00): a local LobbyClient::CPrivateChat(id) (0x5dc5f0, 0x17c
//   bytes) handed to CLobbyClient::ClosePrivateChat 0x5dd6d0 on the shared
//   data's client (+0x160), destroyed (0x5dc6f0); ~CLock 0x60da20 (EAX =
//   its). Unwinding: the chat, then the lock.
// CMapSelectDialog::OnCancel (0x00482c10; (a) ret 4): +0x2690 = 1 (hand back
//   the map the dialog started with), PostCommand(1, 0).
// CMapSelectDialog::OnOk (0x00482c30; (a) ret 4): when the map list +0x4d8
//   has a selection (CListBox::GetSelection 0x41f3a0 != -1) and the map name
//   (string +0x262c) differs from "" (an inlined compare(const char*): the
//   common prefix, then the lengths), or else when the tab +0x2618 is 0
//   (random map): +0x2690 = 0, PostCommand(2, 0) (EAX = its). Otherwise EAX
//   = the tab.
// CGameSetupDialog::OnCancel (0x004882e0; (a) ret 4): PostCommand(1, 0).
// CGameLaunchDialog::OnHoverOn / OnHoverOff (0x0048c530 / 0x0048c540; (a)
//   ret 4): +0xcd = 1 / 0 (the buttons' +0x3c / +0x40 functors). EAX is the
//   caller's in the original (ours returns `this`; functor callers don't
//   use it).
// CGameLaunchDialog::OnReadyCell (0x0048d930; (column, row, c) ret 0xc):
//   unless GameSettings::FirstSetupHasParty (AL; EAX = its): the shared
//   data's (+0xc4) state +8 read under its lock (a Win32::CLock built and
//   destroyed around the read); state 4 or 5 only (else EAX = ~CLock's);
//   the row's player id (PlayerIdForRow 0x4916d0; -1: EAX = -1); when its
//   setup's +0x10 (GetMemberDword10 0x49f4d0) is the local player id
//   (0x434cb0; else EAX = that id) its ready flag is toggled:
//   SetFlag54(!Flag54) (0x49f610 / 0x49f600 on GameSettings::PlayerSetup
//   0x4351e0, called for each). EAX = SetFlag54's. The original passes the
//   bool as `sete dl` with the rest of EDX left from Flag54; SetFlag54 reads
//   the low byte only.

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
#include "hooks.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_dialog_members.cpp
}  // namespace s3re::game::ui

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// framework/framework_small.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// framework/win32_locks.cpp
// net/lobby_client.cpp
// net/lobby_private_chat.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_launch_player_row.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp
// ui/lobby_serial_prompt.cpp
void __fastcall Lobby_ForgetLogin(CLogonDialog* self, void*, std::uint32_t close);
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp
// ui/ui_group_members.cpp

namespace {

constexpr std::uintptr_t kForgetLogin = 0x004399d0;         // Lobby_ForgetLogin (ours)
constexpr std::uintptr_t kClosePrivateChat = 0x005dd6d0;      // LobbyClient::CLobbyClient::ClosePrivateChat (ours)
constexpr std::uintptr_t kThrowAssert = 0x006119b0;           // Win32::ThrowAssertmentFailed

constexpr std::uint32_t kResultBack = 1;  // PostCommand: the dialog's Cancel result
constexpr std::uint32_t kResultOk = 2;    // PostCommand: the dialog's OK result
constexpr std::uint32_t kExpandedImage = 0x2001b;  // the create-group dialog's background after the third button
constexpr std::uint32_t kNoSelection = 0xFFFFFFFFu;
constexpr std::uint32_t kNoPlayer = 0xFFFFFFFFu;
constexpr std::uint32_t kNoPartner = 0xFFFFFFFFu;  // a private chat slot without a partner
constexpr std::int32_t kInvalidSenderLine = 1645;   // LobbyDialogs.cpp
constexpr std::int32_t kSharedStateHosting = 4;  // CMenuSharedData +8 states that allow the ready toggle (probably
constexpr std::int32_t kSharedStateInGame = 5;   // the session's open / joined states)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(CGameLaunchDialog* self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t PostResult(const ui::CDialog* self, std::uint32_t result) {
    return self->Element()->PostCommand(result, 0);
}

// The inlined std::string::compare(const char*) != 0.
bool DiffersFrom(const char* text, std::uint32_t length, const char* other) {
    const std::uint32_t otherLength = static_cast<std::uint32_t>(std::strlen(other));
    const std::uint32_t common = length < otherLength ? length : otherLength;
    if (common != 0 && std::memcmp(text, other, common) != 0) {
        return true;
    }
    return length != otherLength;
}

}  // namespace

// Purpose: The logon dialog's Cancel button: closes it without logging on
// (and probably forgets the half-entered login).
void __fastcall CLogonDialog_OnCancel(CLogonDialog* self, void*, std::uintptr_t) {
    S3RE_CALL(kForgetLogin, Lobby_ForgetLogin)(self, nullptr, 1);
}

// Purpose: The Cancel button of the "logging on" status dialog.
void __fastcall CLogonStatusDialog_OnCancel(CLogonStatusDialog* self, void*, std::uintptr_t) {
    self->Close(1);
}

// Purpose: The create-group dialog's third button: shows the extra fields,
// hides the button and switches to the larger background (probably the
// "more options" view).
const gfx::GfxDword* __fastcall CCreateGroupDialog_OnThirdButton(CCreateGroupDialog* self, void*, std::uintptr_t) {
    self->ShowChild(1, self->password_edit.Element());
    self->ShowChild(1, &self->password_caption);
    self->ShowChild(0, self->third_button.Element());
    gfx::GfxDword image;  // GuiImagePointer's output (an uninitialized local in the original)
    const gfx::GfxDword* const got = self->graphics->GuiImagePointer(&image, kExpandedImage);
    self->background = *got;
    return got;
}

// Purpose: The lobby's exit button (the side menu's last): marks the lobby as left and closes it.
std::uint32_t __fastcall CLobbyDialog_OnExitButton(CLobbyDialog* self, void*, std::uintptr_t) {
    self->leaving = 1;
    return PostResult(self, kResultBack);
}

// Purpose: When one of the lobby's text fields becomes active, its send
// button becomes the default (Enter) button.
const void* __fastcall CLobbyDialog_OnEditActivated(CLobbyDialog* self, void*, ui::CScreenElement* sender) {
    const struct {
        const ui::CEditControl* edit;
        ui::CImageButton* send;
    } kEdits[] = {{&self->chat_edit, &self->chat_send_button},
                  {&self->private_edits[0], &self->private_send_buttons[0]},
                  {&self->private_edits[1], &self->private_send_buttons[1]},
                  {&self->private_edits[2], &self->private_send_buttons[2]}};
    const ui::CScreenElement* element = nullptr;  // (the callers ignore the result: what EAX held)
    for (const auto& pair : kEdits) {
        element = pair.edit->Element();
        if (sender == element) {
            self->default_send_button = pair.send;
            return self->SetDefaultButton(pair.send);
        }
    }
    return element;
}

// Purpose: One of the lobby's private chat windows is closed (its button):
// the lobby client ends the chat with that partner.
void __fastcall CLobbyDialog_OnClosePrivateChat(CLobbyDialog* self, void*, s3re::game::ui::CScreenElement* sender) {
    ui::CScreenElement* element = 0;
    std::uint32_t partner = kNoPartner;
    bool found = false;
    for (std::size_t k = 0; k < std::size(self->private_send_buttons) && !found; ++k) {
        element = self->private_send_buttons[k].Element();
        if (sender == element) {
            partner = self->slot_ids[k];
            found = true;
        }
    }
    if (!found) {
        S3RE_CALL(kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidSender, texts::kLobbyDialogsFile,
                                                             kInvalidSenderLine);
        return;  // not reached: the assert throws
    }
    if (partner == kNoPartner) {
        return;
    }
    framework::CLock lock{};  // the local Win32::CLock (one pointer)
    lock.Lock(self->shared->GetLock());
    S3RE_TRY {
        msvc6::ObjectBytes<lobby::PrivateChat> chat;
        lobby::PrivateChat* const chatAddress = chat.get();
        chatAddress->ConstructWithId(partner);
        S3RE_TRY {
            self->shared->lobby_client->ClosePrivateChat(chatAddress);
        } S3RE_FINALLY {
            chatAddress->Destroy();
        } S3RE_END;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// Purpose: The map choice's Cancel button: keeps the map chosen before.
void __fastcall CMapSelectDialog_OnCancel(CMapSelectDialog* self, void*, std::uintptr_t) {
    self->use_map2654 = 1;
    PostResult(self, kResultBack);
}

// Purpose: The map choice's OK button: accepts a chosen map (or the random
// map tab).
void __fastcall CMapSelectDialog_OnOk(CMapSelectDialog* self, void*, std::uintptr_t) {
    bool accept = false;
    if (self->map_list.GetSelection() != kNoSelection) {
        accept = DiffersFrom(self->map_name.ptr, self->map_name.len, texts::kEmpty.c_str());
    }
    if (!accept && self->map_type != 0) {
        return;
    }
    self->use_map2654 = 0;
    PostResult(self, kResultOk);
}

// Purpose: The free-game setup's Cancel button.
void __fastcall CGameSetupDialog_OnCancel(CGameSetupDialog* self, void*, std::uintptr_t) {
    PostResult(self, kResultBack);
}

// Purpose: The launch screen notes that the mouse is over one of its
// buttons (probably for the idle handler).
s3re::game::CGameLaunchDialog* __fastcall CGameLaunchDialog_OnHoverOn(CGameLaunchDialog* self, void*, std::uintptr_t) {
    self->hover = 1;
    return self;  // the caller's EAX in the original
}

// Purpose: The launch screen notes that the mouse left its buttons.
s3re::game::CGameLaunchDialog* __fastcall CGameLaunchDialog_OnHoverOff(CGameLaunchDialog* self, void*, std::uintptr_t) {
    self->hover = 0;
    return self;  // the caller's EAX in the original
}

// Purpose: A click into the launch screen's Ready column: the host toggles
// its own ready flag while the session is open.
void __fastcall CGameLaunchDialog_OnReadyCell(CGameLaunchDialog* self, void*, std::uintptr_t, std::uint32_t row,
                                                       std::uint32_t) {
    auto* settings = &g_gameSettings;
    const std::uint32_t hosts = settings->FirstSetupHasParty();
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return;
    }
    MenuSharedData* const shared = self->shared;
    framework::CLock lock{};  // the local Win32::CLock (one pointer)
    lock.Lock(shared->GetLock());
    const std::int32_t state = shared->net_state;
    lock.Unlock();
    if (state != kSharedStateHosting && state != kSharedStateInGame) {
        return;
    }
    const std::uint32_t player = static_cast<std::uint32_t>(self->PlayerIdForRow(row));
    if (player == kNoPlayer) {
        return;
    }
    const std::uint32_t owner =
        settings->PlayerSetup(player)->PlayerId();
    const std::uint32_t local = settings->LocalPlayerId();
    if (owner != local) {
        return;
    }
    const bool ready =
        static_cast<std::uint8_t>(
            settings->PlayerSetup(player)
                ->Flag54()) != 0;
    settings->PlayerSetup(player)
        ->SetFlag54(ready ? 0u : 1u);
}

S3RE_HOOK(0x00439f30, CLogonDialog_OnCancel,decltype(&CLogonDialog_OnCancel), Original_CLogonDialog_OnCancel, CLogonDialog_OnCancel);
S3RE_HOOK(0x0043ada0, CLogonStatusDialog_OnCancel,decltype(&CLogonStatusDialog_OnCancel), Original_CLogonStatusDialog_OnCancel,
          CLogonStatusDialog_OnCancel);
S3RE_HOOK(0x0043e770, CCreateGroupDialog_OnThirdButton, decltype(&CCreateGroupDialog_OnThirdButton), Original_CCreateGroupDialog_OnThirdButton,
          CCreateGroupDialog_OnThirdButton);
S3RE_HOOK(0x004427c0, CLobbyDialog_OnExitButton, decltype(&CLobbyDialog_OnExitButton), Original_CLobbyDialog_OnExitButton,
          CLobbyDialog_OnExitButton);
S3RE_HOOK(0x00443d10, CLobbyDialog_OnEditActivated, decltype(&CLobbyDialog_OnEditActivated), Original_CLobbyDialog_OnEditActivated,
          CLobbyDialog_OnEditActivated);
S3RE_HOOK(0x00445bf0, CLobbyDialog_OnClosePrivateChat,decltype(&CLobbyDialog_OnClosePrivateChat), Original_CLobbyDialog_OnClosePrivateChat,
          CLobbyDialog_OnClosePrivateChat);
S3RE_HOOK(0x00482c10, CMapSelectDialog_OnCancel,decltype(&CMapSelectDialog_OnCancel), Original_CMapSelectDialog_OnCancel,
          CMapSelectDialog_OnCancel);
S3RE_HOOK(0x00482c30, CMapSelectDialog_OnOk,decltype(&CMapSelectDialog_OnOk), Original_CMapSelectDialog_OnOk, CMapSelectDialog_OnOk);
S3RE_HOOK(0x004882e0, CGameSetupDialog_OnCancel,decltype(&CGameSetupDialog_OnCancel), Original_CGameSetupDialog_OnCancel,
          CGameSetupDialog_OnCancel);
S3RE_HOOK(0x0048c530, CGameLaunchDialog_OnHoverOn, decltype(&CGameLaunchDialog_OnHoverOn), Original_CGameLaunchDialog_OnHoverOn,
          CGameLaunchDialog_OnHoverOn);
S3RE_HOOK(0x0048c540, CGameLaunchDialog_OnHoverOff, decltype(&CGameLaunchDialog_OnHoverOff), Original_CGameLaunchDialog_OnHoverOff,
          CGameLaunchDialog_OnHoverOff);
S3RE_HOOK(0x0048d930, CGameLaunchDialog_OnReadyCell,decltype(&CGameLaunchDialog_OnReadyCell), Original_CGameLaunchDialog_OnReadyCell,
          CGameLaunchDialog_OnReadyCell);

}  // namespace s3re::game
