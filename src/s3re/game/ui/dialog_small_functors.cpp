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

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_dialog_members.cpp
std::uint32_t __fastcall CLogonStatusDialog_Close(std::uintptr_t self, void*, std::uint32_t command);
}  // namespace s3re::game::ui

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword10(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_ClosePrivateChat(lobby::LobbyClient* self, void*, std::uint32_t a0);
// net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructWithId(void* self, void*, std::uint32_t id);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void*);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_Flag54(DirkPlayer* self, void*);
std::uint32_t __fastcall DirkPlayer_SetFlag54(DirkPlayer* self, void*, std::uint32_t flag);
// ui/game_launch_player_row.cpp
std::int32_t __fastcall GameLaunchDialog_PlayerIdForRow(std::uintptr_t, void*, std::uint32_t row);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);
// ui/lobby_serial_prompt.cpp
std::uint32_t __fastcall Lobby_ForgetLogin(std::uintptr_t self, void*, std::uint32_t close);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetDefaultButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CListBox_GetSelection(std::uintptr_t self, void*);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void*, std::uint32_t show, std::uint32_t child);

namespace {

constexpr std::uintptr_t kForgetLogin = 0x004399d0;         // Lobby_ForgetLogin (ours)
constexpr std::uintptr_t kStatusClose = 0x0043aa30;         // CLogonStatusDialog::Close (ours)
constexpr std::uintptr_t kShowChild = 0x00417090;           // CScreenGroup::ShowChild (ours)
constexpr std::uintptr_t kGuiImagePointer = 0x005fac70;     // CGraphicsData::GuiImagePointer (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;    // CDialog::SetDefaultButton (ours)
constexpr std::uintptr_t kGetSelection = 0x0041f3a0;        // CListBox::GetSelection (ours)
constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;             // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kPlayerIdForRow = 0x004916d0;      // CGameLaunchDialog::PlayerIdForRow (ours)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;         // GameSettings::PlayerSetup (ours)
constexpr std::uintptr_t kSetupMember10 = 0x0049f4d0;       // GetMemberDword10 (the setup's player id)
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;       // GameSettings::LocalPlayerId (ours)
constexpr std::uintptr_t kReadyFlag = 0x0049f600;           // Dirk::CPlayer::Flag54 (ours)
constexpr std::uintptr_t kSetReadyFlag = 0x0049f610;        // Dirk::CPlayer::SetFlag54 (ours)
constexpr std::uintptr_t kPrivateChatConstruct = 0x005dc5f0;  // LobbyClient::CPrivateChat(id) (ours)
constexpr std::uintptr_t kPrivateChatDestroy = 0x005dc6f0;    // LobbyClient::CPrivateChat::~CPrivateChat (ours)
constexpr std::uintptr_t kClosePrivateChat = 0x005dd6d0;      // LobbyClient::CLobbyClient::ClosePrivateChat (ours)
constexpr std::uintptr_t kThrowAssert = 0x006119b0;           // Win32::ThrowAssertmentFailed

constexpr std::uint32_t kResultBack = 1;  // PostCommand: the dialog's Cancel result
constexpr std::uint32_t kResultOk = 2;    // PostCommand: the dialog's OK result
constexpr std::uint32_t kExpandedImage = 0x2001b;  // the create-group dialog's background after the third button
constexpr std::uint32_t kNoSelection = 0xFFFFFFFFu;
constexpr std::uint32_t kNoPlayer = 0xFFFFFFFFu;
constexpr std::uint32_t kNoPartner = 0xFFFFFFFFu;  // a private chat slot without a partner
constexpr std::int32_t kInvalidSenderLine = 1645;   // LobbyDialogs.cpp
constexpr std::size_t kPrivateChatBytes = 0x17c;   // sizeof (LobbyClient::CPrivateChat)
constexpr std::int32_t kSharedStateHosting = 4;  // CMenuSharedData +8 states that allow the ready toggle (probably
constexpr std::int32_t kSharedStateInGame = 5;   // the session's open / joined states)

// Field offsets of the dialogs (thiscall `this`).
constexpr std::uintptr_t kElementVbPtr = 0x04;
constexpr std::uintptr_t kGroupPart = 0x38;
constexpr std::uintptr_t kGraphicsData = 0xc4;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

#pragma pack(push, 1)
struct CreateGroupFields {
    std::uint8_t unk000[0xb4];
    std::uint32_t background;  // +0xb4 the GUI image drawn behind the dialog
};
static_assert(offsetof(CreateGroupFields, background) == 0xb4);

struct LobbyDialogFields {
    std::uint8_t unk0000[0xc8];
    std::uint32_t shared_data;  // +0xc8 CMenuSharedData*
    std::uint8_t unk00cc[0x5e70 - 0xcc];
    std::uint32_t chat_partners[3];  // +0x5e70 the private chats' partner ids (-1: none)
    std::uint8_t unk5e7c[0x5ea0 - 0x5e7c];
    std::uint32_t default_button;  // +0x5ea0 the send button of the active edit
    std::uint8_t leaving;          // +0x5ea4 set when the lobby is left (button or lost connection)
};
static_assert(offsetof(LobbyDialogFields, shared_data) == 0xc8);
static_assert(offsetof(LobbyDialogFields, chat_partners) == 0x5e70);
static_assert(offsetof(LobbyDialogFields, default_button) == 0x5ea0);
static_assert(offsetof(LobbyDialogFields, leaving) == 0x5ea4);

struct MapSelectFields {
    std::uint8_t unk0000[0x4d8];
    std::uint8_t map_list[0x2618 - 0x4d8];  // +0x4d8 CListBox
    std::int32_t tab;                       // +0x2618 0 random, 1 single, 2 multi, 3 user, 4 saved multi
    std::uint8_t unk261c[0x262c - 0x261c];
    std::uint8_t map_name_allocator;  // +0x262c std::string (MSVC 6)
    std::uint8_t map_name_padding[3];
    const char* map_name;             // +0x2630
    std::uint32_t map_name_length;    // +0x2634
    std::uint8_t unk2638[0x2690 - 0x2638];
    std::uint8_t keep_previous_map;  // +0x2690 set by Cancel: hand back the map the dialog started with
};
static_assert(offsetof(MapSelectFields, tab) == 0x2618);
static_assert(offsetof(MapSelectFields, map_name) == 0x2630);
static_assert(offsetof(MapSelectFields, map_name_length) == 0x2634);
static_assert(offsetof(MapSelectFields, keep_previous_map) == 0x2690);

struct GameLaunchFields {
    std::uint8_t unk000[0xc4];
    std::uint32_t shared_data;  // +0xc4 CMenuSharedData*
    std::uint8_t unk0c8[0xcd - 0xc8];
    std::uint8_t hovering;  // +0xcd set while the mouse is over a button (probably)
};
static_assert(offsetof(GameLaunchFields, shared_data) == 0xc4);
static_assert(offsetof(GameLaunchFields, hovering) == 0xcd);

struct MenuSharedStateField {
    std::uint8_t unk000[8];
    std::int32_t state;  // +8
    std::uint8_t unk00c[0x160 - 0xc];
    std::uint32_t lobby_client;  // +0x160 LobbyClient::CLobbyClient*
};
static_assert(offsetof(MenuSharedStateField, lobby_client) == 0x160);
#pragma pack(pop)

template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}

// The virtual base reached through the vbptr at `vbptr`.
std::uintptr_t VirtualBase(std::uintptr_t vbptr) {
    const auto* vbtable = *As<const std::int32_t* const>(vbptr);
    return vbptr + vbtable[1];
}

// The CScreenElement of the member at `member` (its vbptr 4 bytes in); 0
// for a null member.
std::uintptr_t ElementOf(std::uintptr_t member) {
    return member == 0 ? 0 : VirtualBase(member + 4);
}

std::uint32_t PostResult(std::uintptr_t self, std::uint32_t result) {
    return Call2(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), VirtualBase(self + kElementVbPtr), result, 0);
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
std::uint32_t __fastcall CLogonDialog_OnCancel(std::uintptr_t self, void*, std::uint32_t) {
    return Call1(S3RE_CALL(kForgetLogin, Lobby_ForgetLogin), self, 1);
}

// Purpose: The Cancel button of the "logging on" status dialog.
std::uint32_t __fastcall CLogonStatusDialog_OnCancel(std::uintptr_t self, void*, std::uint32_t) {
    return Call1(S3RE_CALL(kStatusClose, game::ui::CLogonStatusDialog_Close), self, 1);
}

// Purpose: The create-group dialog's third button: shows the extra fields,
// hides the button and switches to the larger background (probably the
// "more options" view).
std::uint32_t __fastcall CCreateGroupDialog_OnThirdButton(std::uintptr_t self, void*, std::uint32_t) {
    constexpr std::uintptr_t kExtraControl = 0x1e8;  // shown through its element
    constexpr std::uintptr_t kExtraText = 0x300;     // shown directly
    constexpr std::uintptr_t kThirdButton = 0x46c;   // hidden
    const std::uintptr_t group = self + kGroupPart;
    Call2(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), group, 1,
          static_cast<std::uint32_t>(ElementOf(self + kExtraControl)));
    Call2(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), group, 1, static_cast<std::uint32_t>(self + kExtraText));
    Call2(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), group, 0,
          static_cast<std::uint32_t>(ElementOf(self + kThirdButton)));
    std::uint32_t image;  // GuiImagePointer's output (an uninitialized local in the original)
    const std::uint32_t got = Call2(
        S3RE_CALL(kGuiImagePointer, CGraphicsData_GuiImagePointer), *As<const std::uint32_t>(self + kGraphicsData),
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&image)), kExpandedImage);
    As<CreateGroupFields>(self)->background = *reinterpret_cast<const std::uint32_t*>(got);
    return got;
}

// Purpose: The lobby's exit button (the side menu's last): marks the lobby as left and closes it.
std::uint32_t __fastcall CLobbyDialog_OnExitButton(std::uintptr_t self, void*, std::uint32_t) {
    As<LobbyDialogFields>(self)->leaving = 1;
    return PostResult(self, kResultBack);
}

// Purpose: When one of the lobby's text fields becomes active, its send
// button becomes the default (Enter) button.
std::uint32_t __fastcall CLobbyDialog_OnEditActivated(std::uintptr_t self, void*, std::uint32_t sender) {
    static constexpr struct {
        std::uintptr_t edit;
        std::uintptr_t send;
    } kEdits[] = {{0x2a5c, 0x2aec}, {0x4204, 0x43b4}, {0x4294, 0x4434}, {0x4324, 0x44b4}};
    std::uint32_t element = 0;
    for (const auto& pair : kEdits) {
        element = static_cast<std::uint32_t>(ElementOf(self + pair.edit));
        if (sender == element) {
            const std::uint32_t button = static_cast<std::uint32_t>(self + pair.send);
            As<LobbyDialogFields>(self)->default_button = button;
            return Call1(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, button);
        }
    }
    return element;
}

// Purpose: One of the lobby's private chat windows is closed (its button):
// the lobby client ends the chat with that partner.
std::uint32_t __fastcall CLobbyDialog_OnClosePrivateChat(std::uintptr_t self, void*, std::uint32_t sender) {
    static constexpr std::uintptr_t kButtons[] = {0x43b4, 0x4434, 0x44b4};
    LobbyDialogFields* const dialog = As<LobbyDialogFields>(self);
    std::uint32_t element = 0;
    std::uint32_t partner = kNoPartner;
    bool found = false;
    for (std::size_t k = 0; k < std::size(kButtons) && !found; ++k) {
        element = static_cast<std::uint32_t>(ElementOf(self + kButtons[k]));
        if (sender == element) {
            partner = dialog->chat_partners[k];
            found = true;
        }
    }
    if (!found) {
        S3RE_CALL(kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidSender, texts::kLobbyDialogsFile,
                                                             kInvalidSenderLine);
        return 0;  // not reached: the assert throws
    }
    if (partner == kNoPartner) {
        return element;
    }
    std::uint32_t lock;  // the local Win32::CLock (one pointer)
    const std::uint32_t lockAddress = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&lock));
    Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), lockAddress,
          Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), dialog->shared_data));
    __try {
        alignas(4) std::uint8_t chat[kPrivateChatBytes];
        const std::uint32_t chatAddress = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(chat));
        Call1(S3RE_CALL(kPrivateChatConstruct, LobbyClient_CPrivateChat_ConstructWithId), chatAddress, partner);
        __try {
            Call1(S3RE_CALL(kClosePrivateChat, LobbyClient_CLobbyClient_ClosePrivateChat),
                  As<const MenuSharedStateField>(dialog->shared_data)->lobby_client, chatAddress);
        } __finally {
            Call0(S3RE_CALL(kPrivateChatDestroy, LobbyClient_CPrivateChat_Destroy), chatAddress);
        }
    } __finally {
        if (AbnormalTermination()) {
            Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lockAddress);
        }
    }
    return Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lockAddress);
}

// Purpose: The map choice's Cancel button: keeps the map chosen before.
std::uint32_t __fastcall CMapSelectDialog_OnCancel(std::uintptr_t self, void*, std::uint32_t) {
    As<MapSelectFields>(self)->keep_previous_map = 1;
    return PostResult(self, kResultBack);
}

// Purpose: The map choice's OK button: accepts a chosen map (or the random
// map tab).
std::uint32_t __fastcall CMapSelectDialog_OnOk(std::uintptr_t self, void*, std::uint32_t) {
    MapSelectFields* const dialog = As<MapSelectFields>(self);
    bool accept = false;
    if (Call0(S3RE_CALL(kGetSelection, CListBox_GetSelection), reinterpret_cast<std::uintptr_t>(dialog->map_list)) !=
        kNoSelection) {
        accept = DiffersFrom(dialog->map_name, dialog->map_name_length, texts::kEmpty.c_str());
    }
    if (!accept && dialog->tab != 0) {
        return static_cast<std::uint32_t>(dialog->tab);
    }
    dialog->keep_previous_map = 0;
    return PostResult(self, kResultOk);
}

// Purpose: The free-game setup's Cancel button.
std::uint32_t __fastcall CGameSetupDialog_OnCancel(std::uintptr_t self, void*, std::uint32_t) {
    return PostResult(self, kResultBack);
}

// Purpose: The launch screen notes that the mouse is over one of its
// buttons (probably for the idle handler).
std::uint32_t __fastcall CGameLaunchDialog_OnHoverOn(std::uintptr_t self, void*, std::uint32_t) {
    As<GameLaunchFields>(self)->hovering = 1;
    return static_cast<std::uint32_t>(self);  // the caller's EAX in the original
}

// Purpose: The launch screen notes that the mouse left its buttons.
std::uint32_t __fastcall CGameLaunchDialog_OnHoverOff(std::uintptr_t self, void*, std::uint32_t) {
    As<GameLaunchFields>(self)->hovering = 0;
    return static_cast<std::uint32_t>(self);  // the caller's EAX in the original
}

// Purpose: A click into the launch screen's Ready column: the host toggles
// its own ready flag while the session is open.
std::uint32_t __fastcall CGameLaunchDialog_OnReadyCell(std::uintptr_t self, void*, std::uint32_t, std::uint32_t row,
                                                       std::uint32_t) {
    const std::uintptr_t settings = g_gameSettings.address();
    const std::uint32_t hosts = Call0(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty), settings);
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return hosts;
    }
    const std::uint32_t sharedData = As<GameLaunchFields>(self)->shared_data;
    std::uint32_t lock;  // the local Win32::CLock (one pointer)
    const std::uint32_t lockAddress = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&lock));
    Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), lockAddress,
          Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), sharedData));
    const std::int32_t state = As<const MenuSharedStateField>(sharedData)->state;
    const std::uint32_t unlocked = Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), lockAddress);
    if (state != kSharedStateHosting && state != kSharedStateInGame) {
        return unlocked;
    }
    const std::uint32_t player = Call1(S3RE_CALL(kPlayerIdForRow, GameLaunchDialog_PlayerIdForRow), self, row);
    if (player == kNoPlayer) {
        return player;
    }
    const std::uint32_t owner = Call0(S3RE_CALL(kSetupMember10, GetMemberDword10),
                                      Call1(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), settings, player));
    const std::uint32_t local = Call0(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId), settings);
    if (owner != local) {
        return local;
    }
    const bool ready = static_cast<std::uint8_t>(
                           Call0(S3RE_CALL(kReadyFlag, DirkPlayer_Flag54),
                                 Call1(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), settings, player))) != 0;
    return Call1(S3RE_CALL(kSetReadyFlag, DirkPlayer_SetFlag54),
                 Call1(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), settings, player), ready ? 0u : 1u);
}

S3RE_HOOK(0x00439f30, CLogonDialog_OnCancel, Member1, Original_CLogonDialog_OnCancel, CLogonDialog_OnCancel);
S3RE_HOOK(0x0043ada0, CLogonStatusDialog_OnCancel, Member1, Original_CLogonStatusDialog_OnCancel,
          CLogonStatusDialog_OnCancel);
S3RE_HOOK(0x0043e770, CCreateGroupDialog_OnThirdButton, Member1, Original_CCreateGroupDialog_OnThirdButton,
          CCreateGroupDialog_OnThirdButton);
S3RE_HOOK(0x004427c0, CLobbyDialog_OnExitButton, Member1, Original_CLobbyDialog_OnExitButton,
          CLobbyDialog_OnExitButton);
S3RE_HOOK(0x00443d10, CLobbyDialog_OnEditActivated, Member1, Original_CLobbyDialog_OnEditActivated,
          CLobbyDialog_OnEditActivated);
S3RE_HOOK(0x00445bf0, CLobbyDialog_OnClosePrivateChat, Member1, Original_CLobbyDialog_OnClosePrivateChat,
          CLobbyDialog_OnClosePrivateChat);
S3RE_HOOK(0x00482c10, CMapSelectDialog_OnCancel, Member1, Original_CMapSelectDialog_OnCancel,
          CMapSelectDialog_OnCancel);
S3RE_HOOK(0x00482c30, CMapSelectDialog_OnOk, Member1, Original_CMapSelectDialog_OnOk, CMapSelectDialog_OnOk);
S3RE_HOOK(0x004882e0, CGameSetupDialog_OnCancel, Member1, Original_CGameSetupDialog_OnCancel,
          CGameSetupDialog_OnCancel);
S3RE_HOOK(0x0048c530, CGameLaunchDialog_OnHoverOn, Member1, Original_CGameLaunchDialog_OnHoverOn,
          CGameLaunchDialog_OnHoverOn);
S3RE_HOOK(0x0048c540, CGameLaunchDialog_OnHoverOff, Member1, Original_CGameLaunchDialog_OnHoverOff,
          CGameLaunchDialog_OnHoverOff);
S3RE_HOOK(0x0048d930, CGameLaunchDialog_OnReadyCell, Member3, Original_CGameLaunchDialog_OnReadyCell,
          CGameLaunchDialog_OnReadyCell);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the dialog in a random buffer, its
// vbptrs leading to fake objects in it, every callee a recording stub.
// The lobby dialog's fields lie past the kit's buffer: its `this` is a
// static block (filled alike for both runs and compared after them) whose
// vbptrs lead into the buffer. Compared: EAX (masked where the original
// leaves the caller's bytes), the calls, the buffer (and the block).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kSmallThis = 0x100;  // dialogs with fields up to +0x3300
constexpr std::size_t kShared = 0x3800;    // the CMenuSharedData (+8 read)
constexpr std::size_t kTexts = 0x3a00;     // a map name
constexpr std::size_t kFlags = 0x3b00;     // the stubs' choices

constexpr std::size_t kLobbyBytes = 0x6000;
std::uint8_t g_lobby[kLobbyBytes];
std::uint8_t g_lobbyAfterOriginal[kLobbyBytes];
bool g_lobbySame = true;

std::uint32_t Flag(int bit) {
    return (*reinterpret_cast<const std::uint8_t*>(kit::Current().base + kFlags) >> bit) & 1;
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    const std::uint32_t hash = call.callee * 2654435761u + call.args[0] * 31 + call.self;
    switch (call.callee) {
    case kFirstSetupHasParty:
        return (hash & 0xffffff00u) | (Flag(0) | Flag(1));
    case kReadyFlag:
        return (hash & 0xffffff00u) | Flag(2) * (1 + (hash >> 8 & 0x7f));
    case kGetSelection:
        return Flag(3) != 0 ? kNoSelection : hash & 0xff;
    case kPlayerIdForRow:
        return Flag(4) != 0 && Flag(5) != 0 ? kNoPlayer : (hash & 0xf);
    case kSetupMember10:
    case kLocalPlayerId:
        return Flag(6) != 0 ? 3u : (call.callee == kLocalPlayerId ? 3u : 4u);
    case kGuiImagePointer:
        // A pointer into the buffer (the "image" read through it).
        return static_cast<std::uint32_t>(kit::Current().base + 0x3900 + (hash & 0x3c));
    default:
        return hash ^ (hash >> 13);
    }
}

// SetFlag54 records the low byte of its argument only (see the header).
std::uint32_t __fastcall SetReadyStub(std::uint32_t self, void*, std::uint32_t ready) {
    const std::uint32_t values[1] = {ready & 0xffu};
    return kit::Record(static_cast<std::uint32_t>(kSetReadyFlag), self, values, 1);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kThis + 4, 0x200, 0);
    kit::VbPtr(b, kSmallThis + 4, 0x40, 1);
    // CCreateGroupDialog at kThis: its members' vbptrs (+0x1ec, +0x470).
    kit::VbPtr(b, kThis + 0x1ec, -0x100, 2);
    kit::VbPtr(b, kThis + 0x470, 0x80, 3);
    // CGameLaunchDialog at kThis: the shared data and its state.
    kit::Link(b, kThis + 0xc4, kShared);
    kit::Put(b, kShared + 8, r.Chance(2, 3) ? 4 + r.Below(2) : r.Below(8));
    // CMapSelectDialog at kSmallThis: the tab and the map name.
    kit::Put(b, kSmallThis + 0x2618, r.Chance(1, 2) ? 0 : r.Below(5));
    const std::uint32_t length = r.Chance(1, 3) ? 0 : r.Below(12);
    kit::Put(b, kSmallThis + 0x2630, r.Chance(1, 8) && length == 0 ? 0 : static_cast<std::uint32_t>(
                                                                          reinterpret_cast<std::uintptr_t>(b + kTexts)));
    kit::Put(b, kSmallThis + 0x2634, length);
    b[kFlags] = static_cast<std::uint8_t>(r.Next32());
}

// The lobby dialog's block: random, with the five vbptrs (+4 and the four
// edits) leading to tables in the buffer whose displacements put the
// elements into it.
void SetupLobby(std::uintptr_t base, test::Rng& r) {
    for (std::size_t i = 0; i < kLobbyBytes; ++i) {
        g_lobby[i] = static_cast<std::uint8_t>(r.Next32());
    }
    const std::uintptr_t self = reinterpret_cast<std::uintptr_t>(g_lobby);
    static constexpr std::uintptr_t kVbPtrs[] = {0x4, 0x2a60, 0x4208, 0x4298, 0x4328, 0x43b8, 0x4438, 0x44b8};
    for (std::size_t k = 0; k < std::size(kVbPtrs); ++k) {
        const std::uintptr_t table = base + kit::kVbTables + 0x40 + 8 * k;
        const std::uintptr_t element = base + 0x400 + 0x40 * k;
        *reinterpret_cast<std::uint32_t*>(self + kVbPtrs[k]) = static_cast<std::uint32_t>(table);
        *reinterpret_cast<std::int32_t*>(table + 4) =
            static_cast<std::int32_t>(static_cast<std::intptr_t>(element) - static_cast<std::intptr_t>(self + kVbPtrs[k]));
    }
}

// The sender: one of the four edits' elements, or random.
std::uint32_t LobbySender(std::uintptr_t base, test::Rng& r) {
    const std::uint32_t pick = r.Below(6);
    return pick < 5 && pick > 0 ? static_cast<std::uint32_t>(base + 0x400 + 0x40 * pick) : r.Next32();
}

// The close functor's sender: one of the three chat buttons' elements
// (another sender throws through the assert); the shared data at kShared,
// the partner ids -1 now and then.
std::uint32_t CloseChatSender(std::uintptr_t base, test::Rng& r) {
    auto* const dialog = reinterpret_cast<LobbyDialogFields*>(g_lobby);
    dialog->shared_data = static_cast<std::uint32_t>(base + kShared);
    for (std::uint32_t& partner : dialog->chat_partners) {
        partner = r.Chance(1, 4) ? kNoPartner : r.Below(100);
    }
    return static_cast<std::uint32_t>(base + 0x400 + 0x40 * (5 + r.Below(3)));
}

struct Functions {
    Member1 onLogonCancel = &CLogonDialog_OnCancel;
    Member1 onStatusCancel = &CLogonStatusDialog_OnCancel;
    Member1 onThirdButton = &CCreateGroupDialog_OnThirdButton;
    Member1 onLeave = &CLobbyDialog_OnExitButton;
    Member1 onEditActivated = &CLobbyDialog_OnEditActivated;
    Member1 onCloseChat = &CLobbyDialog_OnClosePrivateChat;
    Member1 onMapCancel = &CMapSelectDialog_OnCancel;
    Member1 onMapOk = &CMapSelectDialog_OnOk;
    Member1 onSetupCancel = &CGameSetupDialog_OnCancel;
    Member1 onHoverOn = &CGameLaunchDialog_OnHoverOn;
    Member1 onHoverOff = &CGameLaunchDialog_OnHoverOff;
    Member3 onReadyCell = &CGameLaunchDialog_OnReadyCell;
};

template <typename Fn, typename CallFn>
void Pair(test::Context& ctx, const char* name, int cases, Fn original, Fn ours, CallFn call,
          std::uint32_t mask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, &Effect);
}

// A lobby member: the block set up from the argument stream before each
// run, compared after the second.
void PairLobby(test::Context& ctx, const char* name, int cases, Member1 original, Member1 ours,
               std::uint32_t (*sender_for)(std::uintptr_t, test::Rng&) = &LobbySender) {
    g_lobbySame = true;
    int run = 0;
    auto call = [&](Member1 fn, std::uintptr_t base, test::Rng& r) {
        SetupLobby(base, r);
        const std::uint32_t sender = sender_for(base, r);
        const std::uint32_t eax = fn(reinterpret_cast<std::uintptr_t>(g_lobby), nullptr, sender);
        if (run++ % 2 == 0) {
            std::memcpy(g_lobbyAfterOriginal, g_lobby, kLobbyBytes);
        } else if (std::memcmp(g_lobbyAfterOriginal, g_lobby, kLobbyBytes) != 0) {
            g_lobbySame = false;
        }
        return eax;
    };
    kit::Compare(
        ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, 0xffffffffu, &Effect);
    if (!g_lobbySame) {
        ctx.Fail(__FILE__, __LINE__, "  %s: the lobby dialog's block differs", name);
    }
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kForgetLogin, 1>()
        .This<kStatusClose, 1>()
        .This<kShowChild, 2>()
        .ThisOut<kGuiImagePointer, 2>()
        .This<kPostCommand, 2>()
        .This<kSetDefaultButton, 1>()
        .This<kGetSelection, 0>()
        .This<kFirstSetupHasParty, 0>()
        .This<kGetLock, 0>()
        .ThisOut<kLockConstruct, 1>()
        .ThisOut<kLockDestroy, 0>()
        .This<kPlayerIdForRow, 1>()
        .This<kPlayerSetup, 1>()
        .This<kSetupMember10, 0>()
        .This<kLocalPlayerId, 0>()
        .This<kReadyFlag, 0>()
        .ThisOut<kPrivateChatConstruct, 1>()
        .ThisOut<kPrivateChatDestroy, 0>()
        .ThisOut<kClosePrivateChat, 1>();
    test::ScopedJump setReady(kSetReadyFlag, reinterpret_cast<const void*>(&SetReadyStub));
    const auto at = [](std::size_t offset) {
        return [offset](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + offset, nullptr, r.Next32()); };
    };
    Pair(ctx, "CLogonDialog::OnCancel", cases, Original_CLogonDialog_OnCancel, f.onLogonCancel, at(kThis));
    Pair(ctx, "CLogonStatusDialog::OnCancel", cases, Original_CLogonStatusDialog_OnCancel, f.onStatusCancel,
         at(kThis));
    // The member null checks: `this` = 0 can't be run; covered by the emulator spec.
    Pair(ctx, "CCreateGroupDialog::OnThirdButton", cases, Original_CCreateGroupDialog_OnThirdButton, f.onThirdButton,
         at(kThis));
    PairLobby(ctx, "CLobbyDialog::OnExitButton", cases, Original_CLobbyDialog_OnExitButton, f.onLeave);
    PairLobby(ctx, "CLobbyDialog::OnEditActivated", cases, Original_CLobbyDialog_OnEditActivated, f.onEditActivated);
    PairLobby(ctx, "CLobbyDialog::OnClosePrivateChat", cases, Original_CLobbyDialog_OnClosePrivateChat, f.onCloseChat,
              &CloseChatSender);
    Pair(ctx, "CMapSelectDialog::OnCancel", cases, Original_CMapSelectDialog_OnCancel, f.onMapCancel,
         at(kSmallThis));
    Pair(ctx, "CMapSelectDialog::OnOk", cases, Original_CMapSelectDialog_OnOk, f.onMapOk, at(kSmallThis));
    Pair(ctx, "CGameSetupDialog::OnCancel", cases, Original_CGameSetupDialog_OnCancel, f.onSetupCancel,
         at(kSmallThis));
    Pair(ctx, "CGameLaunchDialog::OnHoverOn", cases, Original_CGameLaunchDialog_OnHoverOn, f.onHoverOn, at(kThis),
         0);
    Pair(ctx, "CGameLaunchDialog::OnHoverOff", cases, Original_CGameLaunchDialog_OnHoverOff, f.onHoverOff,
         at(kThis), 0);
    Pair(ctx, "CGameLaunchDialog::OnReadyCell", cases, Original_CGameLaunchDialog_OnReadyCell, f.onReadyCell,
         [](Member3 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t a = r.Next32(), b = r.Next32(), c = r.Next32();
             return fn(base + kThis, nullptr, a, b, c);
         });
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongLogonCancel(std::uintptr_t self, void*, std::uint32_t) {
    return Call1(kForgetLogin, self, 0);
}
std::uint32_t __fastcall WrongStatusCancel(std::uintptr_t self, void*, std::uint32_t) {
    return Call1(kStatusClose, self, 0);
}
std::uint32_t __fastcall WrongThirdButton(std::uintptr_t self, void* edx, std::uint32_t a) {
    const std::uint32_t eax = CCreateGroupDialog_OnThirdButton(self, edx, a);
    As<CreateGroupFields>(self)->background ^= 1;
    return eax;
}
std::uint32_t __fastcall WrongLeave(std::uintptr_t self, void*, std::uint32_t) {
    return PostResult(self, kResultBack);  // the flag not set
}
std::uint32_t __fastcall WrongEditActivated(std::uintptr_t self, void*, std::uint32_t sender) {
    const std::uint32_t element = static_cast<std::uint32_t>(ElementOf(self + 0x2a5c));
    if (sender == element) {
        return Call1(kSetDefaultButton, self, static_cast<std::uint32_t>(self + 0x2aec));  // +0x5ea0 not stored
    }
    return CLobbyDialog_OnEditActivated(self, nullptr, sender);
}
std::uint32_t __fastcall WrongCloseChat(std::uintptr_t self, void*, std::uint32_t sender) {
    auto* const dialog = As<LobbyDialogFields>(self);
    if (sender == ElementOf(self + 0x4434)) {
        dialog->chat_partners[1] = dialog->chat_partners[0];  // the first chat closed instead
        const std::uint32_t eax = CLobbyDialog_OnClosePrivateChat(self, nullptr, static_cast<std::uint32_t>(ElementOf(self + 0x43b4)));
        return eax;
    }
    return CLobbyDialog_OnClosePrivateChat(self, nullptr, sender);
}
std::uint32_t __fastcall WrongMapCancel(std::uintptr_t self, void*, std::uint32_t) {
    return PostResult(self, kResultBack);
}
std::uint32_t __fastcall WrongMapOk(std::uintptr_t self, void*, std::uint32_t) {
    MapSelectFields* const dialog = As<MapSelectFields>(self);
    if (Call0(kGetSelection, reinterpret_cast<std::uintptr_t>(dialog->map_list)) == kNoSelection &&
        dialog->tab != 0) {  // the empty name accepted
        return static_cast<std::uint32_t>(dialog->tab);
    }
    dialog->keep_previous_map = 0;
    return PostResult(self, kResultOk);
}
std::uint32_t __fastcall WrongSetupCancel(std::uintptr_t self, void*, std::uint32_t) {
    return PostResult(self, kResultOk);
}
std::uint32_t __fastcall WrongHoverOn(std::uintptr_t self, void*, std::uint32_t) {
    As<GameLaunchFields>(self)->hovering = 2;
    return 0;
}
std::uint32_t __fastcall WrongHoverOff(std::uintptr_t self, void*, std::uint32_t) {
    As<GameLaunchFields>(self)->hovering = 1;
    return 0;
}
std::uint32_t __fastcall WrongReadyCell(std::uintptr_t self, void*, std::uint32_t, std::uint32_t row, std::uint32_t) {
    const std::uintptr_t settings = g_gameSettings.address();
    const std::uint32_t player = Call1(kPlayerIdForRow, self, row);  // no host / state checks
    if (player == kNoPlayer) {
        return player;
    }
    const bool ready = static_cast<std::uint8_t>(Call0(kReadyFlag, Call1(kPlayerSetup, settings, player))) != 0;
    return Call1(kSetReadyFlag, Call1(kPlayerSetup, settings, player), ready ? 0u : 1u);
}

}  // namespace

S3RE_TEST(DialogSmallFunctors_MatchOriginal) {
    CompareAll(ctx, Functions{}, 400);
}

S3RE_TEST(DialogSmallFunctors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 12; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.onLogonCancel = &WrongLogonCancel; break;
        case 1: wrong.onStatusCancel = &WrongStatusCancel; break;
        case 2: wrong.onThirdButton = &WrongThirdButton; break;
        case 3: wrong.onLeave = &WrongLeave; break;
        case 4: wrong.onEditActivated = &WrongEditActivated; break;
        case 5: wrong.onMapCancel = &WrongMapCancel; break;
        case 6: wrong.onMapOk = &WrongMapOk; break;
        case 7: wrong.onSetupCancel = &WrongSetupCancel; break;
        case 8: wrong.onHoverOn = &WrongHoverOn; break;
        case 9: wrong.onHoverOff = &WrongHoverOff; break;
        case 10: wrong.onReadyCell = &WrongReadyCell; break;
        default: wrong.onCloseChat = &WrongCloseChat; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
