// CLobbyDialog::ProcessStatusMessages (0x004482d0, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_4482d0). thiscall () -> AL: 0 when the lobby
// connection was lost (kind 6), else 1. Called from the lobby dialog's
// update.
// A loop over the lobby manager's status messages: a message {kind, value,
// id} (LobbyClient::CStatusMessage::CStatusMessage_empty), then under the menu shared data's
// lock (+0xc8: GetLock 0x4672d0, CLock 0x60da00 / 0x60da20)
// CLobbyManager::TakeStatusMessage 0x452510 on the manager (+0xc8 ->
// +0x164); ends when it returns false. By kind (NetPlayer 0x49fbb0) and
// value (Folded_GetMember4 0x618250), id (Folded_GetMember8 0x451100):
//   2: value 6: message box "Das Passwort stimmte nicht"; other value != 0:
//      "Der Wechsel in die Gruppe hat nicht geklappt";
//   3: value 0: the message appended to the dialog's vector +0x5e80
//      (WCValOrderedVector_LobbyClient_CStatusMessage::insertAt 0x44e080 (length +0x5e94,
//      &message));
//   4: value 3: "Der angewählte Spieler wollte nicht quatschen"; other value
//      != 0: "Es gab Probleme mit dem Aufbau des PrivateChat"; value 0: the
//      first private chat slot whose id (+0x5e70 + 4k) is the message's id
//      gets its flag (+0x5e7c + k) cleared;
//   6: value != 0: message box with text 0x900a7 (CGraphicsData::
//      TextAddress 0x5faaa0 on +0xc4, language -1; empty when null), +0x5ea4
//      = 1, the result 0, PostCommand(1, 0) (0x416140) to the dialog's
//      element (the virtual base through the vbptr at +4);
//   5, others: nothing.
// The message boxes: the menu thread (+0xc0) ShowMessageBox 0x496d50
// (&text, 1); the text built inline as string(string(text), 0, -1) (the
// temporaries per message as in the original: constructed from the text,
// or assigned with strlen for "wollte nicht quatschen" and the 0x900a7
// text) and destroyed by erase(0, npos) 0x407b10 and _Tidy(true).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x636539, 26
// states) of the strings; only an out-of-memory could throw. The lock's
// ~CLock is (EH state 0).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

// The functions called here.
namespace s3re::game {
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void*);  // 0x5dc810
}  // namespace s3re::game
namespace s3re::game::lobby {
struct StatusMessage;
}  // namespace s3re::game::lobby
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall LobbyStatusMessageVector_InsertAt(s3re::watcom::VectorBase* self, void*, std::uint32_t indexArg, const s3re::game::lobby::StatusMessage* value);  // 0x44e080
}  // namespace s3re::watcom

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace dlg {
constexpr int kSlots = 3;
}  // namespace dlg

namespace fn3 {
S3RE_CODE_CONSTANT std::uintptr_t kMessageConstruct = S3RE_CODE(0x005dc810, LobbyClient_CStatusMessage_ConstructEmpty);  // LobbyClient::CStatusMessage::CStatusMessage_empty
S3RE_CODE_CONSTANT std::uintptr_t kInsertAt = S3RE_CODE(0x0044e080, LobbyStatusMessageVector_InsertAt);           // WCValOrderedVector_LobbyClient_CStatusMessage::insertAt
}  // namespace fn3

// Status message kinds.
constexpr Dword kKindGroupRequest = 2;
constexpr Dword kKindMessage = 3;
constexpr Dword kKindPrivateChat = 4;
constexpr Dword kKindDisconnected = 6;
constexpr Dword kValueWrongPassword = 6;
constexpr Dword kValueChatRefused = 3;
constexpr Dword kConnectionLostText = 0x900a7;  // raw-ok: a text id
constexpr Dword kAnyLanguage = 0xffffffffu;
constexpr Dword kMessageBoxOk = 1;
constexpr Dword kCommandLeave = 1;  // PostCommand(1, 0)

void ShowMessage(CLobbyDialog* self, const char* text, TextTemp temp) {
    String message;
    BuildText(&message, text, EmptyStart::kTidy, temp);
    self->menu_thread
        ->ShowMessageBox(&message, kMessageBoxOk);
    EraseAndTidy(&message);
}

bool TakeMessage(CLobbyDialog* self, StatusMessage* message) {
    Dword taken = 0;
    WithSharedLock(self->shared, [&] { taken = self->shared->lobby_manager->TakeStatusMessage(message); });
    return (taken & 0xff) != 0;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_ProcessStatusMessages(CLobbyDialog* self, void* edx);
using ProcessStatusFn = decltype(&CLobbyDialog_ProcessStatusMessages);

S3RE_HOOK(0x004482d0, CLobbyDialog_ProcessStatusMessages, ProcessStatusFn,
          Original_CLobbyDialog_ProcessStatusMessages, CLobbyDialog_ProcessStatusMessages);

// Purpose: Handles the lobby's pending status messages in the lobby
// dialog: tells the player about refused passwords, group changes and
// private chats, collects chat messages and leaves the lobby when the
// connection is lost.
std::uint32_t __fastcall CLobbyDialog_ProcessStatusMessages(CLobbyDialog* self, void*) {
    StatusMessage message;
    S3RE_CALL(fn3::kMessageConstruct, LobbyClient_CStatusMessage_ConstructEmpty)(&message, nullptr);
    std::uint8_t result = 1;
    while (TakeMessage(self, &message)) {
        const Dword kind = message.GetKind();
        if (kind == kKindGroupRequest) {
            const Dword value = message.GetValue();
            if (value == kValueWrongPassword) {
                ShowMessage(self, texts::kLobbyWrongPassword.c_str(), TextTemp::kConstruct);
            } else if (message.GetValue() != 0) {
                ShowMessage(self, texts::kLobbyGroupChangeFailed.c_str(), TextTemp::kConstruct);
            }
        } else if (kind == kKindMessage) {
            if (message.GetValue() == 0) {
                S3RE_CALL(fn3::kInsertAt, watcom::LobbyStatusMessageVector_InsertAt)(self->messages.Plain(), nullptr,
                                                                                     self->messages.length, &message);
            }
        } else if (kind == kKindPrivateChat) {
            const Dword value = message.GetValue();
            if (value == kValueChatRefused) {
                ShowMessage(self, texts::kLobbyChatRefused.c_str(), TextTemp::kAssign);
            } else if (message.GetValue() != 0) {
                ShowMessage(self, texts::kLobbyChatFailed.c_str(), TextTemp::kConstruct);
            } else {
                for (int k = 0; k < dlg::kSlots; ++k) {
                    if (message.GetId() == self->slot_ids[k]) {
                        self->slot_flags[k] = 0;
                        break;
                    }
                }
            }
        } else if (kind == kKindDisconnected) {
            if (message.GetValue() != 0) {
                const char* const text = self->graphics
                                       ->TextAddress(kConnectionLostText, kAnyLanguage);
                ShowMessage(self, text, TextTemp::kAssign);
                self->leaving = 1;
                result = 0;
                self->Element()->PostCommand(kCommandLeave, 0);
            }
        }
    }
    return result;
}

}  // namespace s3re::game::ui
