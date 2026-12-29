// CLobbyDialog::OnJoinGame (0x004435f0, Dirk\LobbyDialogs.cpp; r20-part2;
// was Lobby_sub_4435f0). thiscall (unused, index) ret 8 -> EAX: ~CGroup's
// (not used by the handler slot it sits in; no direct callers).
// Joins the game at `index` of the dialog's game list (the
// WCValOrderedVector<CGroup> at +0x5dc4: data +0x5dcc, length +0x5dd8,
// elements 0x11c bytes):
//   CGroup game (0x5da750);
//   if index != -1 and the list has elements:
//     under the shared data's lock (+0xc8, GetLock 0x4672d0, CLock): game =
//     list[FixIndex 0x44d600 (index)] (operator= 0x5db590); busy = the
//     shared data's byte +0x14;
//     if the game's +0x68 / +0x6c (0x413b60, 0x49f540) are the build's
//     (g_buildInfo 0x7a8000 / 0x7a8004):
//       - its +0x70 bit 0 (0x49dec0: an Amazons game) and the Amazons not
//         installed (GameConfig::HasAmazons 0x413bd0): message
//         0x9015d;
//       - else its flag +0x80 (GetFlag80 0x5db520): message 0x900a6;
//       - else its +0x74 (0x412300) is 2 and the own player's id
//         (CLobbyClient::GetOwnPlayer 0x5dd3b0 on shared +0x160, its
//         Folded_GetMember8, the player destroyed 0x5da200) is 0: message
//         0x90139;
//       - else busy: message 0x900b3;
//       - else the menu thread (+0xc0) PromptForCD 0x497040 (CD 0xf, or
//         0x10 for an Amazons game, 1); when the answer is not "" (compare
//         0x40a0e0): text = string(string(""), 0, -1) (string(allocator)
//         start), CMenuSharedData::RequestJoinLobbyGame 0x467e00 (&game,
//         &text), then PostCommand(9, 0) to the dialog's element; the
//         answer and the text destroyed inline;
//     else: message 0x9001a (wrong version).
//   ~game (0x5dac50).
// The messages: TextAddress 0x5faaa0 (gfx +0xc4, id, -1), a string built
// inline from it (string(text), copy, assign; empty for a null text),
// ShowMessageBox 0x496d50 (&text, 1), erase and _Tidy(true).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x635afe) of
// the group and the strings (only out-of-memory could throw); the lock's
// ~CLock is (EH state 1).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace jg {
constexpr Dword kNoIndex = 0xffffffffu;
}  // namespace jg

namespace fn4 {
S3RE_CODE_CONSTANT std::uintptr_t kCompareText = S3RE_CODE(0x0040a0e0, String_CompareText);   // std::string::compare(const char*)
}  // namespace fn4

// Text ids (CGraphicsData::TextAddress).
constexpr Dword kTextNeedsAmazons = 0x9015d;  // raw-ok: a text id
constexpr Dword kTextGameFull = 0x900a6;  // raw-ok: a text id (probably: the game is full; its flag +0x80)
constexpr Dword kTextNeedsPlayerId = 0x90139;  // raw-ok: a text id
constexpr Dword kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr Dword kTextWrongVersion = 0x9001a;  // raw-ok: a text id
constexpr Dword kAnyLanguage = 0xffffffffu;
constexpr Dword kAmazonsGame = 1;          // bit 0 of the game's flags
constexpr Dword kLeagueNeedingId = 2;
constexpr Dword kCdNormal = 0xf;
constexpr Dword kCdAmazons = 0x10;
constexpr Dword kCommandJoined = 9;        // PostCommand(9, 0)

void ShowTextMessage(CLobbyDialog* self, Dword id) {
    const char* const text =
        self->graphics->TextAddress(id, kAnyLanguage);
    String message;
    BuildText(&message, text, EmptyStart::kTidy,
              TextTemp::kConstruct);
    self->menu_thread->ShowMessageBox(&message, 1);
    EraseAndTidy(&message);
}

bool OwnPlayerHasNoId(CLobbyDialog* self) {
    msvc6::ObjectBytes<Player> player;
    const Player* const own = self->shared->lobby_client->GetOwnPlayer(player.get());
    const bool none = own->GetClan() == 0;
    player->Destroy();
    return none;
}

void Join(CLobbyDialog* self, const Group& game) {
    const Dword cd = (game.entry.flags & kAmazonsGame) != 0 ? kCdAmazons : kCdNormal;
    String answer;
    const String* const got = self->menu_thread->PromptForCD(&answer, cd, 1);
    const bool given = static_cast<std::uint32_t>(S3RE_CALL(fn4::kCompareText, msvc6::String_CompareText)(got, nullptr, texts::kEmpty.c_str())) != 0;
    EraseAndTidy(&answer);
    if (!given) {
        return;
    }
    String text;
    BuildText(&text, texts::kEmpty.c_str(), EmptyStart::kDefault, TextTemp::kConstruct);
    self->shared->RequestJoinLobbyGame(const_cast<Group*>(&game), &text);
    EraseAndTidy(&text);
    self->Element()->PostCommand(kCommandJoined, 0);
}

}  // namespace

void __fastcall CLobbyDialog_OnJoinGame(CLobbyDialog* self, void* edx, std::uintptr_t unused, Dword index);
using OnJoinGameFn = decltype(&CLobbyDialog_OnJoinGame);

S3RE_HOOK(0x004435f0, CLobbyDialog_OnJoinGame, decltype(&CLobbyDialog_OnJoinGame), Original_CLobbyDialog_OnJoinGame,
          CLobbyDialog_OnJoinGame);

// Purpose: Joins the lobby game the player picked in the game list, after
// checking the version, the Amazons add-on, the game's state and the CD;
// otherwise explains in a message box why it cannot be joined.
void __fastcall CLobbyDialog_OnJoinGame(CLobbyDialog* self, void*, std::uintptr_t, Dword index) {
    msvc6::ObjectBytes<Group> game;
    game->Construct();
    if (index != jg::kNoIndex && self->games.length != 0) {
        bool busy = false;
        WithSharedLock(self->shared, [&] {
            const Dword at = ListOf(self->games).FixIndex(index);
            game->Assign(self->games.Elements() + at);
            busy = self->shared->busy != 0;
        });
        if (game->entry.build[0] == g_buildInfo.get()[0] && game->entry.build[1] == g_buildInfo.get()[1]) {
            if ((game->entry.flags & kAmazonsGame) != 0 && (g_config.get().HasAmazons() & 0xff) == 0) {
                ShowTextMessage(self, kTextNeedsAmazons);
            } else if ((game->GetFlag80() & 0xff) != 0) {
                ShowTextMessage(self, kTextGameFull);
            } else if (game->entry.league == kLeagueNeedingId && OwnPlayerHasNoId(self)) {
                ShowTextMessage(self, kTextNeedsPlayerId);
            } else if (busy) {
                ShowTextMessage(self, kTextBusy);
            } else {
                Join(self, *game.get());
            }
        } else {
            ShowTextMessage(self, kTextWrongVersion);
        }
    }
    game->Destroy();
}

}  // namespace s3re::game::ui
