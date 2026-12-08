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

#include <excpt.h>  // AbnormalTermination, used by ui/inline_message_kit.h

#include "game/globals.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using namespace ui::dialog;
namespace msg = ui::message;
using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow) (ours)
constexpr std::uintptr_t kSortedVectorDestroy = 0x004143b0; // ~WCValSortedVector<int> (ours)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int> (ours)
constexpr std::uintptr_t kPlayerConstruct = 0x0049e8f0;     // Dirk::CPlayer::CPlayer (ours)
constexpr std::uintptr_t kPlayerDestruct = 0x0049ec80;      // Dirk::CPlayer::~CPlayer (ours)
constexpr std::uintptr_t kPlayerAssign = 0x0049edf0;        // Dirk::CPlayer::operator= (ours)
constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty (ours)
constexpr std::uintptr_t kPlayerCount = 0x0049f540;         // folded getter (Dirk::CPlayer::RequestedRace's code)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;         // GameSettings::PlayerSetup (ours)
constexpr std::uintptr_t kPlayerValue58 = 0x0049f4e0;       // Dirk::CPlayer::Value58 (ours): not synchronized
constexpr std::uintptr_t kPlayerFlag54 = 0x0049f600;        // Dirk::CPlayer::Flag54 (ours): ready
constexpr std::uintptr_t kPlayerDword5C = 0x0049f350;       // GetMemberDword5C (ours): the slot is filled

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kLobbyGame = 0xcc;  // byte: a lobby game

constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kPlayerBytes = 0xcc;  // sizeof(Dirk::CPlayer)

constexpr std::uint32_t kTextNotSynchronized = 0x900af;  // raw-ok: text ids
constexpr std::uint32_t kTextNotReady = 0x900ae;         // raw-ok
constexpr std::uint32_t kTextSlotsOpen = 0x900b0;        // raw-ok

std::uintptr_t Settings() { return g_gameSettings.address(); }

void ShowText(std::uintptr_t self, std::uint32_t textId, msg::HeldBy held) {
    msg::MessageForm form;
    form.held = held;
    form.copy = msg::CopyBy::kConstruct;
    msg::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), textId, msg::kAnyRace, 0, form);
}

// The checks on every player (see the header); false after a message.
bool CheckPlayers(std::uintptr_t self, std::uintptr_t player) {
    bool ok = true;
    std::int32_t i = 0;
    do {
        if (i >= static_cast<std::int32_t>(CallThis(kPlayerCount, Settings()))) {
            break;
        }
        CallThis(kPlayerAssign, player, CallThis(kPlayerSetup, Settings(), i));
        if (CallThis(kPlayerValue58, player) != 0) {
            ShowText(self, kTextNotSynchronized, msg::HeldBy::kAssign);
            ok = false;
        } else if ((CallThis(kPlayerFlag54, player) & 0xff) == 0) {
            ShowText(self, kTextNotReady, msg::HeldBy::kConstruct);
            ok = false;
        } else if (CallThis(kPlayerDword5C, player) == 0) {
            ShowText(self, kTextSlotsOpen, msg::HeldBy::kConstruct);
            ok = false;
        }
        ++i;
    } while (ok);
    return ok;
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_CanStartGame(std::uintptr_t self, void* edx);
using CanStartGameFn = decltype(&CGameLaunchDialog_CanStartGame);

S3RE_HOOK_UNVERIFIED(0x004912d0, CGameLaunchDialog_CanStartGame, CanStartGameFn,
                     Original_CGameLaunchDialog_CanStartGame, CGameLaunchDialog_CanStartGame);

// Purpose: Before a multiplayer game starts, checks that every player is
// synchronized, ready and that all slots are filled; tells the host what is
// missing in a message box.
std::uint32_t __fastcall CGameLaunchDialog_CanStartGame(std::uintptr_t self, void*) {
    VectorBase unused;
    CallThis(kIntVectorConstruct, &unused, kVectorCapacity, kVectorGrow);
    unused.vtable = vtables::kWCValSortedVector_int;
    bool ok = true;
    __try {
        alignas(4) std::uint8_t player[kPlayerBytes];
        const std::uintptr_t playerAt = reinterpret_cast<std::uintptr_t>(player);
        CallThis(kPlayerConstruct, playerAt);
        __try {
            if ((CallThis(kFirstSetupHasParty, Settings()) & 0xff) == 0) {
                ok = false;
            }
            if (Byte(self, kLobbyGame) == 0 && ok) {
                ok = CheckPlayers(self, playerAt);
            }
        } __finally {
            CallThis(kPlayerDestruct, playerAt);
        }
    } __finally {
        if (AbnormalTermination()) {
            CallThis(kSortedVectorDestroy, &unused);
        }
    }
    unused.vtable = vtables::kWCVectorBase_int;
    const std::uint32_t eax = CallThis(kIntVectorDestroy, &unused);
    return (eax & 0xffffff00u) | (ok ? 1u : 0u);
}

}  // namespace s3re::game
