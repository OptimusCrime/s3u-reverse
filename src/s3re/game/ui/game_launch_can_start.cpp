// Menus::priv::CGameLaunchDialog::CanStartGame (0x004912d0; Dirk\netdialogs.cpp,
// b3-part7). thiscall, no arguments; AL = the game can start, the rest of
// EAX from the local vector's destructor. Only caller OnStartGame 0x48c590.
//
//   Locals: a WCValSortedVector<int> (0x4376b0 (10, 5), vtable 0x655a0c;
//   never used otherwise; EH unwinding: ~WCValSortedVector 0x4143b0) and a
//   Dirk::CPlayer (0x49e8f0; EH state 1: ~CPlayer 0x49ec80).
//   ok = GameSettings::FirstSetupHasParty 0x431900 (AL). Unless a lobby
//   game (byte +0xcc) or !ok: for each player i (the count, folded getter
//   0x49f540 on GameSettings, re-read each pass) while ok: the local
//   assigned GameSettings::PlayerSetup(i) (0x4351e0, CPlayer::operator=
//   0x49edf0); then the first failing check shows its text in a message
//   box and clears ok:
//     Value58 0x49f4e0 != 0 (EAX)  -> 0x900af (not synchronized),
//     Flag54 0x49f600 == 0 (AL)    -> 0x900ae (not ready),
//     +0x5c 0x49f350 == 0 (EAX)    -> 0x900b0 (a slot not filled).
//   The message (inline_message_kit.h ShowTextMessage: TextAddress (id, -1)
//   on +0xc8, ShowMessageBox (&message, 1) on +0xc0, erase and _Tidy(true)):
//   for 0x900af the text's temporary is assigned (_Tidy(false),
//   assign 0x4021c0), for the other two constructed (0x407a50); the copy
//   is constructed (0x4078a0) in all three.
//   End: ~CPlayer, the vector's vtable 0x6559f8 and ~WCBareVectorBase
//   0x414590 (EAX: its, AL replaced by ok).
// The strings' allocator byte is an uninitialized frame byte of the
// original; ours 0.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_helpers.cpp
// framework/framework_small.cpp
watcom::IntVector* __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
// net/net_player_setup.cpp
// ui/game_settings_access.cpp

namespace {

using namespace ui::dialog;
namespace msg = ui::message;
using watcom::VectorBase;

constexpr std::uint32_t kTextNotSynchronized = 0x900af;  // raw-ok: text ids
constexpr std::uint32_t kTextNotReady = 0x900ae;         // raw-ok
constexpr std::uint32_t kTextSlotsOpen = 0x900b0;        // raw-ok

GameSettings& Settings() { return g_gameSettings.get(); }

void ShowText(CGameLaunchDialog* self, std::uint32_t textId, msg::HeldBy held) {
    msg::MessageForm form;
    form.held = held;
    form.copy = msg::CopyBy::kConstruct;
    msg::ShowTextMessage(self->graphics, self->draw_thread, textId, msg::kAnyRace, 0, form);
}

// The checks on every player (see the header); false after a message.
bool CheckPlayers(CGameLaunchDialog* self, DirkPlayer& player) {
    bool ok = true;
    std::int32_t i = 0;
    do {
        if (i >= static_cast<std::int32_t>(Settings().PlayerCount())) {
            break;
        }
        player.Assign(Settings().PlayerSetup(i));
        if (player.Value58() != 0) {
            ShowText(self, kTextNotSynchronized, msg::HeldBy::kAssign);
            ok = false;
        } else if ((player.Flag54() & 0xff) == 0) {
            ShowText(self, kTextNotReady, msg::HeldBy::kConstruct);
            ok = false;
        } else if (player.Type() == 0) {
            ShowText(self, kTextSlotsOpen, msg::HeldBy::kConstruct);
            ok = false;
        }
        ++i;
    } while (ok);
    return ok;
}

bool PlayersAreReady(CGameLaunchDialog* self) {
    bool ok = true;
    DirkPlayer player;
    player.Construct();
    S3RE_TRY {
        if ((Settings().FirstSetupHasParty() & 0xff) == 0) {
            ok = false;
        }
        if (self->in_lobby == 0 && ok) {
            ok = CheckPlayers(self, player);
        }
    } S3RE_FINALLY {
        player.Destruct();
    } S3RE_END;
    return ok;
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_CanStartGame(CGameLaunchDialog* self, void* edx);
using CanStartGameFn = decltype(&CGameLaunchDialog_CanStartGame);

S3RE_HOOK(0x004912d0, CGameLaunchDialog_CanStartGame, CanStartGameFn,
          Original_CGameLaunchDialog_CanStartGame, CGameLaunchDialog_CanStartGame);

// Purpose: Before a multiplayer game starts, checks that every player is
// synchronized, ready and that all slots are filled; tells the host what is
// missing in a message box.
std::uint32_t __fastcall CGameLaunchDialog_CanStartGame(CGameLaunchDialog* self, void*) {
    watcom::WCValSortedVector<int> unused;
    return PlayersAreReady(self) ? 1u : 0u;
}

}  // namespace s3re::game
