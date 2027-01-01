#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStopTimeout = 5000;

void EmptyLists(CLobbyDialog* dialog) {
    for (auto* const groups : {&dialog->zones, &dialog->channels, &dialog->games, &dialog->groups}) {
        groups->Clear();
    }
    dialog->players.Clear();
    dialog->private_chats.Clear();
}

// 0x441bc0..0x441c04
void CloseTransfer(CLobbyDialog* dialog) {
    if (dialog->download == nullptr) {
        return;
    }
    dialog->download->CloseConnection();
    dialog->download->Stop(kStopTimeout, 1);
    if (dialog->download != nullptr) {
        dialog->download->Delete();
    }
    dialog->download = nullptr;
}

}  // namespace

BannerImage::~BannerImage() = default;

// 0x441850
CLobbyDialog::~CLobbyDialog() noexcept(false) {
    EmptyLists(this);
    for (ui::CScreenGroup* const page : {&status_page, &menu_page, &room_page, &chat_page, &game_page, &private_page}) {
        ShowChild(false, page->Element());
    }
    if (leaving != 0) {
        WithSharedLock(shared, [this] {
            shared->DisconnectFromLobby();
            std::string password;
            std::string name;
            g_config.get().SetLobbyLogin(0, &name, &password, 0);
        });
    }
    CloseTransfer(this);
}

}  // namespace s3re::game
