#include "game/net/lobby_client_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::game {
using namespace ui;

namespace {

constexpr std::uint32_t kStopTimeout = 5000;

}  // namespace

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;  // (the helpers above)

// 0x44ec50
CCreatePlayerDialog::~CCreatePlayerDialog() noexcept(false) = default;

// 0x44efc0
CCreateGroupDialog::~CCreateGroupDialog() noexcept(false) = default;

// 0x44f340
CLogonDialog::~CLogonDialog() noexcept(false) = default;

// 0x44f780
CLogonStatusDialog::~CLogonStatusDialog() noexcept(false) = default;

// 0x43d090
CDownloadDialog::~CDownloadDialog() noexcept(false) {
    thread->Stop(kStopTimeout, 1);
    if (thread != nullptr) {
        thread->Delete();
    }
}

}  // namespace s3re::game
