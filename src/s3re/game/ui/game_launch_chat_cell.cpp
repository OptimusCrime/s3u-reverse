// Menus::priv::CGameLaunchDialog::OnChatCell (0x0048d620; Dirk\netdialogs.cpp,
// r20-part4): the CListViewFunctor of the player list's chat column
// (+0xc50). thiscall (column, row, cell) ret 0xc; EAX unused
// (CListViewFunctor::Invoke 0x499120 drops it; ours 0).
//
//   two wide strings `typed` and `line` (allocator byte: the third
//     argument's low byte; _Tidy 0x4286d0; EH states 0, 1);
//   unless GameSettings::FirstSetupHasParty 0x431900: both freed (_Tidy
//     (true)), nothing more;
//   the net state (+8 of the shared data +0xc4) read under its lock
//     (CMenuSharedData::GetLock 0x4672d0, CLock 0x60da00 / ~ 0x60da20);
//   only in net states 4 and 5:
//     the cell's edit control (CListView::GetCellEdit 0x424eb0 on +0xd0,
//       (row, cell)); typed = its text (CEditControl::GetTextW 0x418bc0, a
//       temporary, state 2; assign 0x428400; _Tidy(true));
//     line = the local player's chat line (GameSettings::PlayerSetupById
//       0x435390 (LocalPlayerId 0x434cb0), Dirk::CPlayer::ChatLine
//       0x49f620; state 3);
//     when they differ (compare 0x429980 (0, line.len, typed, typed.len)):
//       typed equal to g_setupWideText (wcslen 0x61fe1b; compare): TypeChatKey
//       0x49f750 (0); else typed longer than line: TypeChatKey of each
//       character of typed from line.len on (typed made unshared first: the
//       inlined begin(), _Grow 0x4288a0 (len, false) for a shared buffer,
//       then frozen, count byte 0xff); else TypeChatKey(8) (a backspace);
//       each TypeChatKey on the local player's setup (looked up each time);
//       then the edit control gets the chat line again (SetTextW 0x418d40;
//       a temporary, state 4, released inline);
//   line and typed released inline (line's fields cleared).
// The characters are pushed as the low word of EDX (its high word is left
// over in the original; TypeChatKey reads the word); ours zero-extended.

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
#include "msvc6/wstring.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

// Our replacements called here.
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/net_player_setup_chat.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp
// ui/ui_edit_setters.cpp
// ui/ui_list_selection.cpp
// ui/ui_text_getters.cpp

namespace {

using msvc6::WString;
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

bool SameText(const WString& a, const WString& b) {
    return a.len == b.len && std::char_traits<char16_t>::compare(a.ptr, b.ptr, a.len) == 0;
}

}  // namespace

S3RE_METHOD(0x0048d620, CGameLaunchDialog::OnChatCell);

// Purpose: The player typed into the chat cell of the game launch list:
// sends the new characters (or a backspace, or a clear) as chat keys of
// the local player and puts the resulting chat line back into the cell.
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
    WString typed;
    edit->GetTextW(&typed);
    WString line;
    LocalSetup()->ChatLine(&line);
    if (SameText(line, typed)) {
        return 0;
    }
    if (SameText(typed, WString(&g_setupWideText.get()[0]))) {
        TypeKey(kKeyClear);
    } else if (typed.len > line.len) {
        for (std::uint32_t i = line.len; i < typed.len; ++i) {
            TypeKey(typed.ptr[i]);
        }
    } else {
        TypeKey(kKeyBackspace);
    }
    LocalSetup()->ChatLine(&line);
    edit->SetTextW(&line);
    return 0;
}

}  // namespace s3re::game
