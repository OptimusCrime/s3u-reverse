// Menus::priv::CGameLaunchDialog::OnStartGame (0x0048c590; Dirk\netdialogs.cpp,
// b3-part2). thiscall (sender) ret 4: the functor of the launch dialog's
// start button (+0xa34, text 0x90051).
//
//   Unless CanStartGame 0x4912d0 (EAX: its): the CD the game needs:
//   multiplayer (GameSettings::IsMultiplayer 0x4318d0) -> 11; otherwise
//   13 (the Amazons add-on) if any player's race (GameSettings::PlayerSetup
//   0x4351e0 (i), its folded getter +0x64 0x49f510) is Amazon (3), or random
//   (0xff) while the configuration has the Amazons (GameConfig::HasAmazons
//   0x413bd0 on 0x7a7af0; asked only for random races); else 10. The
//   player count (folded getter 0x49f540 on GameSettings) is re-read on
//   every pass and the loop never stops early.
//   DebugLog("DLG: Requiring CD %i", cd) 0x428720;
//   answer = CDrawThread::PromptForCD(&answer, cd, 1) 0x497040 (on +0xc0);
//   go = answer.compare("") != 0 (inlined, against the shared empty text
//   0x7a7868); the answer erased (erase(0, npos), inlined like 0x407b10)
//   and released inline (EH state 1: _Tidy_free 0x401d20 on a throw).
//   Without an answer EAX is that release's. Otherwise: a lobby game
//   (byte +0xcc) -> the element (vbptr +4) PostCommand(10, 0) 0x416140
//   (EAX: its); else under the shared data's lock (+0xc4, GetLock 0x4672d0,
//   CLock 0x60da00) its net state +0xc = 6, ~CLock 0x60da20 (EAX: its; the
//   lock has no EH state).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/enums/races.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/debug_log.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// debug_log.cpp
void __cdecl Hooked_DebugLog(const char*, ...);
// framework/game_config.cpp
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_launch_can_start.cpp
// ui/game_settings_load.cpp
// ui/game_settings_players.cpp
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall MenuDrawThread_PromptForCD(menus::CDrawThread* self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uint32_t kCdGame = 10;           // the Settlers III CD
constexpr std::uint32_t kCdMultiplayer = 11;
constexpr std::uint32_t kCdAmazons = 13;        // the Amazons add-on's CD
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kPromptRetry = 1;       // PromptForCD's third argument
constexpr std::uint32_t kCommandStartGame = 10;
constexpr std::int32_t kNetStateStartGame = 6;

// The CD to ask for (see the header).
std::uint32_t RequiredCd() {
    if ((g_gameSettings.get().IsMultiplayer() & 0xff) != 0) {
        return kCdMultiplayer;
    }
    bool amazons = false;
    for (std::int32_t i = 0;
         i < static_cast<std::int32_t>(g_gameSettings.get().PlayerCount()); ++i) {
        if (g_gameSettings.get().PlayerSetup(i)->Race() == static_cast<std::uint32_t>(Race::Amazon)) {
            amazons = true;
        } else if (g_gameSettings.get().PlayerSetup(i)->Race() == kRandomRace &&
                   (g_config.get().HasAmazons() & 0xff) != 0) {
            amazons = true;
        }
    }
    return amazons ? kCdAmazons : kCdGame;
}

// The inlined compare(const char*) of the answer with `text`: the common
// prefix byte by byte (unsigned), then the lengths.
bool DiffersFrom(const String& s, const char* text) {
    const std::uint32_t length = msvc6::detail::Length(text);
    const std::uint32_t n = s.len < length ? s.len : length;
    for (std::uint32_t i = 0; i < n; ++i) {
        if (s.ptr[i] != text[i]) {
            return true;
        }
    }
    return s.len != length;
}

}  // namespace

void __fastcall CGameLaunchDialog_OnStartGame(CGameLaunchDialog* self, void* edx, std::uintptr_t sender);
using StartGameFn = decltype(&CGameLaunchDialog_OnStartGame);

S3RE_HOOK(0x0048c590, CGameLaunchDialog_OnStartGame, decltype(&CGameLaunchDialog_OnStartGame), Original_CGameLaunchDialog_OnStartGame,
          CGameLaunchDialog_OnStartGame);

// Purpose: The game launch dialog's start button: when every player is
// ready, asks for the CD the game needs (the Amazons add-on's when an
// Amazon may play) and starts the game unless the player cancels.
void __fastcall CGameLaunchDialog_OnStartGame(CGameLaunchDialog* self, void*, std::uintptr_t) {
    const std::uint32_t canStart = self->CanStartGame();
    if ((canStart & 0xff) == 0) {
        return;
    }
    const std::uint32_t cd = RequiredCd();
    GameDebugLog(texts::kRequiringCdLog, cd);
    String answer;
    const String* const prompted = self->draw_thread->PromptForCD(&answer, cd, kPromptRetry);
    const bool go = DiffersFrom(*prompted, texts::kEmpty.c_str());
    S3RE_TRY {
        msvc6::String_Erase(&answer, nullptr, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            answer.TidyFree();
        }
    } S3RE_END;
    ui::message::ReleaseInline(&answer);
    if (!go) {
        return;
    }
    if (self->in_lobby != 0) {
        self->Element()->PostCommand(kCommandStartGame, 0u);
        return;
    }
    framework::CLock lock{};  // a Win32::CLock
    lock.Lock(self->shared->GetLock());
    self->shared->requested_state = kNetStateStartGame;
    lock.Unlock();
}

}  // namespace s3re::game
