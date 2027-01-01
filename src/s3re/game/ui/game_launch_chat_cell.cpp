#include "game/framework/critical_section.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kNetStateLaunch = 4;
constexpr std::uint32_t kNetStateLaunchReady = 5;
constexpr std::uint32_t kKeyClear = 0;
constexpr std::uint32_t kKeyBackspace = 8;

DirkPlayer* LocalSetup() {
    const std::uint32_t id = g_gameSettings.get().LocalPlayerId();
    return g_gameSettings.get().PlayerSetupById(id);
}

void TypeKey(std::uint32_t key) {
    auto* setup = LocalSetup();
    setup->TypeChatKey(key);
}

}  // namespace

S3RE_METHOD(0x0048d620, CGameLaunchDialog::OnChatCell);

// The player typed into the chat cell of the game launch list: sends the new characters (or a backspace, or a clear) as
// chat keys of the local player and puts the resulting chat line back into the cell.
std::uint32_t CGameLaunchDialog::OnChatCell(ui::CScreenElement*, std::uint32_t row, std::uint32_t cell) {
    if (static_cast<std::uint8_t>(g_gameSettings->FirstSetupHasParty()) == 0) {
        return 0;
    }
    std::uint32_t netState = 0;
    {
        const GameLock locked(shared->GetLock());
        netState = static_cast<std::uint32_t>(shared->net_state);
    }
    if (netState != kNetStateLaunch && netState != kNetStateLaunchReady) {
        return 0;
    }
    auto* const edit = player_list.GetCellEdit(row, cell);
    std::u16string typed = edit->GetTextW();
    std::u16string line = LocalSetup()->ChatLine();
    if (line == typed) {
        return 0;
    }
    if (typed == &g_setupWideText.get()[0]) {
        TypeKey(kKeyClear);
    } else if (typed.size() > line.size()) {
        for (std::size_t i = line.size(); i < typed.size(); ++i) {
            TypeKey(typed[i]);
        }
    } else {
        TypeKey(kKeyBackspace);
    }
    line = LocalSetup()->ChatLine();
    edit->SetTextW(&line);
    return 0;
}

}  // namespace s3re::game
