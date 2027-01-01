#include "game/strings.h"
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
#include "registration.h"

#include <cstring>

namespace s3re::game {
// 0x5dc810
}  // namespace s3re::game
namespace s3re::game::lobby {
struct StatusMessage;
}  // namespace s3re::game::lobby
namespace s3re::game {
using namespace ui;

namespace {

using namespace ui::lobby;

namespace dlg {
constexpr int kSlots = 3;
}  // namespace dlg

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

void ShowMessage(CLobbyDialog* self, const char* text) {
    const std::string message = OrEmpty(text);
    self->menu_thread->ShowMessageBox(&message, kMessageBoxOk);
}

bool TakeMessage(CLobbyDialog* self, StatusMessage* message) {
    Dword taken = 0;
    WithSharedLock(self->shared, [&] { taken = self->shared->lobby_manager->TakeStatusMessage(message); });
    return (taken & 0xff) != 0;
}

}  // namespace

S3RE_METHOD(0x004482d0, CLobbyDialog::ProcessStatusMessages);

// Handles the lobby's pending status messages in the lobby dialog: tells the player about refused passwords, group
// changes and private chats, collects chat messages and leaves the lobby when the connection is lost.
std::uint32_t CLobbyDialog::ProcessStatusMessages() {
    StatusMessage message;
    std::uint8_t result = 1;
    while (TakeMessage(this, &message)) {
        const Dword kind = message.GetKind();
        if (kind == kKindGroupRequest) {
            const Dword value = message.GetValue();
            if (value == kValueWrongPassword) {
                ShowMessage(this, texts::kLobbyWrongPassword.c_str());
            } else if (message.GetValue() != 0) {
                ShowMessage(this, texts::kLobbyGroupChangeFailed.c_str());
            }
        } else if (kind == kKindMessage) {
            if (message.GetValue() == 0) {
                messages.Append(message);
            }
        } else if (kind == kKindPrivateChat) {
            const Dword value = message.GetValue();
            if (value == kValueChatRefused) {
                ShowMessage(this, texts::kLobbyChatRefused.c_str());
            } else if (message.GetValue() != 0) {
                ShowMessage(this, texts::kLobbyChatFailed.c_str());
            } else {
                for (int k = 0; k < dlg::kSlots; ++k) {
                    if (message.GetId() == slot_ids[k]) {
                        slot_flags[k] = 0;
                        break;
                    }
                }
            }
        } else if (kind == kKindDisconnected) {
            if (message.GetValue() != 0) {
                const char* const text = graphics->TextAddress(kConnectionLostText, kAnyLanguage);
                ShowMessage(this, text);
                leaving = 1;
                result = 0;
                Element()->PostCommand(kCommandLeave, 0);
            }
        }
    }
    return result;
}

}  // namespace s3re::game
