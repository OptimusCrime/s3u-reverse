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

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_Flag54(std::uintptr_t self, void*);
std::uint32_t __fastcall DirkPlayer_RequestedRace(std::uintptr_t self, void*);
std::uint32_t __fastcall DirkPlayer_Value58(std::uintptr_t self, void*);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_Assign(DirkPlayer* self, void*, const DirkPlayer* from);
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);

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
        if (i >= static_cast<std::int32_t>(CallThis(S3RE_CALL(kPlayerCount, DirkPlayer_RequestedRace), Settings()))) {
            break;
        }
        CallThis(S3RE_CALL(kPlayerAssign, DirkPlayer_Assign), player,
                 CallThis(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), Settings(), i));
        if (CallThis(S3RE_CALL(kPlayerValue58, DirkPlayer_Value58), player) != 0) {
            ShowText(self, kTextNotSynchronized, msg::HeldBy::kAssign);
            ok = false;
        } else if ((CallThis(S3RE_CALL(kPlayerFlag54, DirkPlayer_Flag54), player) & 0xff) == 0) {
            ShowText(self, kTextNotReady, msg::HeldBy::kConstruct);
            ok = false;
        } else if (CallThis(S3RE_CALL(kPlayerDword5C, GetMemberDword5C), player) == 0) {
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

S3RE_HOOK(0x004912d0, CGameLaunchDialog_CanStartGame, CanStartGameFn,
          Original_CGameLaunchDialog_CanStartGame, CGameLaunchDialog_CanStartGame);

// Purpose: Before a multiplayer game starts, checks that every player is
// synchronized, ready and that all slots are filled; tells the host what is
// missing in a message box.
std::uint32_t __fastcall CGameLaunchDialog_CanStartGame(std::uintptr_t self, void*) {
    VectorBase unused;
    CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct), &unused, kVectorCapacity, kVectorGrow);
    unused.vtable = vtables::kWCValSortedVector_int;
    bool ok = true;
    __try {
        alignas(4) std::uint8_t player[kPlayerBytes];
        const std::uintptr_t playerAt = reinterpret_cast<std::uintptr_t>(player);
        CallThis(S3RE_CALL(kPlayerConstruct, DirkPlayer_Construct), playerAt);
        __try {
            if ((CallThis(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty), Settings()) & 0xff) == 0) {
                ok = false;
            }
            if (Byte(self, kLobbyGame) == 0 && ok) {
                ok = CheckPlayers(self, playerAt);
            }
        } __finally {
            CallThis(S3RE_CALL(kPlayerDestruct, DirkPlayer_Destruct), playerAt);
        }
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kSortedVectorDestroy, watcom::VectorDestructor_4143b0), &unused);
        }
    }
    unused.vtable = vtables::kWCVectorBase_int;
    const std::uint32_t eax = CallThis(S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy), &unused);
    return (eax & 0xffffff00u) | (ok ? 1u : 0u);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene. Recording stubs for every callee (the locals' constructors and
// destructors, the settings' and the setups' getters, TextAddress (a scene
// text or null), ShowMessageBox (its string by contents)); any stub may
// throw a game exception. The string code runs. Compared: EAX, the scene,
// the heap and the calls. Written in b3, run in t5.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kText = 0x3c00;

void Compare(test::Context& ctx, CanStartGameFn ours, CanStartGameFn original, int cases) {
    dt::Stubs stubs;
    stubs.This<kIntVectorConstruct, 2>().This<kSortedVectorDestroy, 0>().This<kIntVectorDestroy, 0>();
    stubs.This<kPlayerConstruct, 0>().This<kPlayerDestruct, 0>().This<kPlayerAssign, 1>();
    stubs.This<kFirstSetupHasParty, 0>().This<kPlayerCount, 0>().This<kPlayerSetup, 1>();
    stubs.This<kPlayerValue58, 0>().This<kPlayerFlag54, 0>().This<kPlayerDword5C, 0>();
    stubs.This<msg::kTextAddress, 2>().This<msg::kShowMessageBox, 2>();
    dt::Ctl().stringArgs[msg::kShowMessageBox] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t*, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kFirstSetupHasParty || id == kPlayerFlag54) {
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(4, 5) ? 1u : 0u);
        } else if (id == kPlayerCount) {
            *eax = rng.Chance(1, 10) ? rng.Next32() | 0x80000000u : rng.Below(6);
        } else if (id == kPlayerSetup) {
            *eax = scene::SceneAt(0x2000 + 0xcc * rng.Below(4));
        } else if (id == kPlayerValue58) {
            *eax = rng.Chance(1, 6) ? rng.Next32() | 1u : 0u;
        } else if (id == kPlayerDword5C) {
            *eax = rng.Chance(1, 6) ? 0u : rng.Next32() | 1u;
        } else if (id == msg::kTextAddress) {
            *eax = rng.Chance(1, 5) ? 0u : scene::SceneAt(kText);
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kLobbyGame] = fill.Chance(1, 5) ? static_cast<std::uint8_t>(fill.Next32() | 1u) : 0;
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(40)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] { return original(self, nullptr); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "CanStartGame", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: AL inverted.
std::uint32_t __fastcall WrongCanStartGame(std::uintptr_t self, void* edx) {
    return CGameLaunchDialog_CanStartGame(self, edx) ^ 1u;
}

}  // namespace

S3RE_TEST(GameLaunchCanStart_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_CanStartGame, Original_CGameLaunchDialog_CanStartGame, 800);
}

S3RE_TEST(GameLaunchCanStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongCanStartGame, Original_CGameLaunchDialog_CanStartGame, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
