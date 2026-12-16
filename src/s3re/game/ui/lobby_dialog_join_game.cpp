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
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace jg {
constexpr std::uint32_t kElementVbPtr = 0x4;
constexpr std::uint32_t kMenuThread = 0xc0;
constexpr std::uint32_t kGraphics = 0xc4;
constexpr std::uint32_t kSharedData = 0xc8;
constexpr std::uint32_t kSharedBusy = 0x14;     // byte
constexpr std::uint32_t kSharedClient = 0x160;  // CLobbyClient*
constexpr std::uint32_t kGames = 0x5dc4;        // WCValOrderedVector<CGroup>
constexpr std::uint32_t kGamesData = 0x5dcc;
constexpr std::uint32_t kGamesLength = 0x5dd8;
constexpr Dword kNoIndex = 0xffffffffu;
constexpr std::uint32_t kPlayerBytes = 0x60;    // a CPlayer, generously
}  // namespace jg

namespace fn4 {
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kFixIndex = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);      // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uint32_t kVersion = S3RE_CODE(0x00413b60, GameConfig_LobbyValue68);       // folded getter +0x68
S3RE_CODE_CONSTANT std::uint32_t kRevision = S3RE_CODE(0x0049f540, DirkPlayer_RequestedRace);      // folded getter +0x6c
S3RE_CODE_CONSTANT std::uint32_t kGameFlags = S3RE_CODE(0x0049dec0, GetMemberDword70);     // folded getter +0x70
S3RE_CODE_CONSTANT std::uint32_t kAmazonsInstalled = S3RE_CODE(0x00413bd0, GameConfig_HasAmazons);  // GameConfig::HasAmazons
S3RE_CODE_CONSTANT std::uint32_t kGroupFlag80 = S3RE_CODE(0x005db520, LobbyClient_CGroup_GetFlag80);   // CGroup::GetFlag80
S3RE_CODE_CONSTANT std::uint32_t kStartGoods = S3RE_CODE(0x00412300, GameSettings_StartGoods);    // folded getter +0x74
S3RE_CODE_CONSTANT std::uint32_t kGetOwnPlayer = S3RE_CODE(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer);  // CLobbyClient::GetOwnPlayer
S3RE_CODE_CONSTANT std::uint32_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);
S3RE_CODE_CONSTANT std::uint32_t kPromptForCD = S3RE_CODE(0x00497040, MenuDrawThread_PromptForCD);   // Menus::CDrawThread::PromptForCD
S3RE_CODE_CONSTANT std::uint32_t kCompareText = S3RE_CODE(0x0040a0e0, String_CompareText);   // std::string::compare(const char*)
S3RE_CODE_CONSTANT std::uint32_t kRequestJoin = S3RE_CODE(0x00467e00, CMenuSharedData_RequestJoinLobbyGame);   // CMenuSharedData::RequestJoinLobbyGame
S3RE_CODE_CONSTANT std::uint32_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);
}  // namespace fn4

// Text ids (CGraphicsData::TextAddress).
constexpr Dword kTextNeedsAmazons = 0x9015d;  // raw-ok: a text id
constexpr Dword kTextGameFull = 0x900a6;  // raw-ok: a text id (probably: the game is full; its flag +0x80)
constexpr Dword kTextNeedsPlayerId = 0x90139;  // raw-ok: a text id
constexpr Dword kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr Dword kTextWrongVersion = 0x9001a;  // raw-ok: a text id
constexpr Dword kAnyLanguage = 0xffffffffu;
constexpr Dword kAmazonsGame = 1;          // bit 0 of the game's +0x70
constexpr Dword kStartGoodsNeedingId = 2;
constexpr Dword kCdNormal = 0xf;
constexpr Dword kCdAmazons = 0x10;
constexpr Dword kCommandJoined = 9;        // PostCommand(9, 0)

void ShowTextMessage(std::uintptr_t self, Dword id) {
    const Dword text =
        reinterpret_cast<gfx::CGraphicsData*>(Field<Dword>(self, jg::kGraphics))->TextAddress(id, kAnyLanguage);
    String message;
    BuildText(&message, reinterpret_cast<const char*>(static_cast<std::uintptr_t>(text)), EmptyStart::kTidy,
              TextTemp::kConstruct);
    reinterpret_cast<menus::CDrawThread*>(Field<Dword>(self, jg::kMenuThread))->ShowMessageBox(Addr(&message), 1);
    EraseAndTidy(&message);
}

bool OwnPlayerHasNoId(std::uintptr_t self) {
    alignas(4) std::uint8_t player[jg::kPlayerBytes];
    const std::uintptr_t shared = Field<Dword>(self, jg::kSharedData);
    const Dword made = CallThis(fn4::kGetOwnPlayer, Field<Dword>(shared, jg::kSharedClient), Addr(player));
    const bool none = CallThis(fn::kGetMember8, made) == 0;
    CallThis(fn4::kPlayerDestroy, Addr(player));
    return none;
}

void Join(std::uintptr_t self, std::uintptr_t game) {
    const Dword cd = (CallThis(fn4::kGameFlags, game) & kAmazonsGame) != 0 ? kCdAmazons : kCdNormal;
    String answer;
    const Dword got = CallThis(fn4::kPromptForCD, Field<Dword>(self, jg::kMenuThread), Addr(&answer), cd, 1);
    const bool given = CallThis(fn4::kCompareText, got, texts::kEmpty.address()) != 0;
    EraseAndTidy(&answer);
    if (!given) {
        return;
    }
    String text;
    BuildText(&text, texts::kEmpty.c_str(), EmptyStart::kDefault, TextTemp::kConstruct);
    reinterpret_cast<MenuSharedData*>(Field<Dword>(self, jg::kSharedData))->RequestJoinLobbyGame(game, &text);
    EraseAndTidy(&text);
    const std::uintptr_t vbptr = self + jg::kElementVbPtr;
    reinterpret_cast<ui::CScreenElement*>(vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4))
        ->PostCommand(kCommandJoined, 0);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnJoinGame(CLobbyDialog* self, void* edx, Dword unused, Dword index);
using OnJoinGameFn = decltype(&CLobbyDialog_OnJoinGame);

S3RE_HOOK(0x004435f0, CLobbyDialog_OnJoinGame, OnJoinGameFn, Original_CLobbyDialog_OnJoinGame,
          CLobbyDialog_OnJoinGame);

// Purpose: Joins the lobby game the player picked in the game list, after
// checking the version, the Amazons add-on, the game's state and the CD;
// otherwise explains in a message box why it cannot be joined.
std::uint32_t __fastcall CLobbyDialog_OnJoinGame(CLobbyDialog* self, void*, Dword, Dword index) {
    alignas(4) std::uint8_t game[kGroupBytes];
    CallThis(fn::kGroupDefault, Addr(game));
    if (index != jg::kNoIndex && self->games.length != 0) {
        alignas(4) std::uint8_t lock[0x10];
        const std::uintptr_t shared = self->shared;
        CallThis(fn4::kLockConstruct, Addr(lock), CallThis(fn4::kGetLock, shared));
        bool busy = false;
        __try {
            const Dword at = CallThis(fn4::kFixIndex, reinterpret_cast<std::uintptr_t>(self) + jg::kGames, index);
            CallThis(fn::kGroupAssign, Addr(game), Field<Dword>(reinterpret_cast<std::uintptr_t>(self), jg::kGamesData) + at * kGroupBytes);
            busy = Field<std::uint8_t>(self->shared, jg::kSharedBusy) != 0;
        } __finally {
            if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 1
                reinterpret_cast<framework::CLock*>(lock)->Unlock();
            }
        }
        reinterpret_cast<framework::CLock*>(lock)->Unlock();
        const std::uintptr_t g = Addr(game);
        if (reinterpret_cast<const GameConfig*>(static_cast<std::uintptr_t>(g))->LobbyValue68() ==
                g_buildInfo.get()[0] &&
            reinterpret_cast<DirkPlayer*>(static_cast<std::uintptr_t>(g))->RequestedRace() == g_buildInfo.get()[1]) {
            if ((CallThis(fn4::kGameFlags, g) & kAmazonsGame) != 0 &&
                (g_config.get().HasAmazons() & 0xff) == 0) {
                ShowTextMessage(reinterpret_cast<std::uintptr_t>(self), kTextNeedsAmazons);
            } else if ((CallThis(fn4::kGroupFlag80, g) & 0xff) != 0) {
                ShowTextMessage(reinterpret_cast<std::uintptr_t>(self), kTextGameFull);
            } else if (reinterpret_cast<const GameSettings*>(static_cast<std::uintptr_t>(g))->StartGoods() ==
                           kStartGoodsNeedingId &&
                       OwnPlayerHasNoId(reinterpret_cast<std::uintptr_t>(self))) {
                ShowTextMessage(reinterpret_cast<std::uintptr_t>(self), kTextNeedsPlayerId);
            } else if (busy) {
                ShowTextMessage(reinterpret_cast<std::uintptr_t>(self), kTextBusy);
            } else {
                Join(reinterpret_cast<std::uintptr_t>(self), g);
            }
        } else {
            ShowTextMessage(reinterpret_cast<std::uintptr_t>(self), kTextWrongVersion);
        }
    }
    return CallThis(fn::kGroupDestroy, Addr(game));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (game list of 0..3
// fake groups in the buffer: only their +0x68..+0x80 matter, the build's
// version or not, flags random), the shared data at scene +0x100 (busy
// byte random). Faked: the lock, CGroup::operator= (copies +0x68..+0x80
// and records the source), GetOwnPlayer (a real CPlayer(id), id 0 or not),
// TextAddress (a text or null), ShowMessageBox and RequestJoinLobbyGame
// (texts by contents), PromptForCD ("" or "x"), PostCommand. The Amazons
// flag of g_config is set per case and restored. Compared: scene, heap,
// calls and EAX.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5e00;
constexpr std::size_t kShared = 0x100;
constexpr std::size_t kVbTable = 0x5df0;
constexpr std::size_t kList = 0x100;  // the game list in the dialog buffer
constexpr std::uint32_t kAmazonsByte = 0x158;  // g_config's
constexpr char kSomeText[] = "Hinweis";

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

Dword DialogOffset(std::uintptr_t p) { return static_cast<Dword>(p - Addr(g_dialog)); }

void LogText(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

Dword __fastcall FakeGetLock(std::uintptr_t self, void*) {
    scene::Log({0x4672d0u, scene::Norm(static_cast<Dword>(self))});
    return 0x1234;
}
Dword __fastcall FakeLock(std::uintptr_t, void*, Dword section) {
    scene::Log({0x60da00u, section});
    return 0;
}
Dword __fastcall FakeUnlock(std::uintptr_t, void*) {
    scene::Log({0x60da20u});
    return 0x77;
}
Dword __fastcall FakeAssign(std::uintptr_t self, void*, Dword source) {
    scene::Log({0x5db590u, DialogOffset(source)});
    std::memcpy(reinterpret_cast<void*>(self + 0x68), reinterpret_cast<const void*>(source + 0x68), 0x1c);
    return static_cast<Dword>(self);
}
Dword __fastcall FakeOwnPlayer(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x5dd3b0u, scene::Norm(static_cast<Dword>(self))});
    const Dword id = scene::Current().rng.Chance(1, 2) ? 0 : 5;
    CallThis(0x005d9ec0, result, id);  // CPlayer(id)
    return result;
}
Dword __fastcall FakeTextAddress(std::uintptr_t self, void*, Dword id, Dword language) {
    scene::Log({0x5faaa0u, scene::Norm(static_cast<Dword>(self)), id, language});
    return scene::Current().rng.Chance(1, 4) ? 0 : Addr(kSomeText);
}
Dword __fastcall FakeShow(std::uintptr_t self, void*, Dword text, Dword ok) {
    scene::Log({0x496d50u, scene::Norm(static_cast<Dword>(self)), ok});
    LogText(text);
    return 0;
}
Dword __fastcall FakePrompt(std::uintptr_t self, void*, Dword result, Dword cd, Dword one) {
    scene::Log({0x497040u, scene::Norm(static_cast<Dword>(self)), cd, one});
    const bool given = scene::Current().rng.Chance(2, 3);
    msvc6::String_FromChars(reinterpret_cast<String*>(static_cast<std::uintptr_t>(result)), nullptr,
                            given ? "x" : "", given ? 1 : 0);
    return result;
}
Dword __fastcall FakeRequestJoin(std::uintptr_t self, void*, Dword game, Dword text) {
    scene::Log({0x467e00u, scene::Norm(static_cast<Dword>(self))});
    const auto* words = reinterpret_cast<const Dword*>(static_cast<std::uintptr_t>(game + 0x68));
    scene::Log({words[0], words[1], words[2], words[3], words[6]});
    LogText(text);
    return 0;
}
Dword __fastcall FakePostCommand(std::uintptr_t self, void*, Dword a, Dword b) {
    scene::Log({0x416140u, DialogOffset(self), a, b});
    return 0;
}

int Compare(test::Context& ctx, OnJoinGameFn ours, int cases) {
    test::ScopedJump j1(fn4::kGetLock, reinterpret_cast<const void*>(&FakeGetLock));
    test::ScopedJump j2(fn4::kLockConstruct, reinterpret_cast<const void*>(&FakeLock));
    test::ScopedJump j3(fn4::kLockDestroy, reinterpret_cast<const void*>(&FakeUnlock));
    test::ScopedJump j4(fn::kGroupAssign, reinterpret_cast<const void*>(&FakeAssign));
    test::ScopedJump j5(fn4::kGetOwnPlayer, reinterpret_cast<const void*>(&FakeOwnPlayer));
    test::ScopedJump j6(fn4::kTextAddress, reinterpret_cast<const void*>(&FakeTextAddress));
    test::ScopedJump j7(fn4::kShowMessageBox, reinterpret_cast<const void*>(&FakeShow));
    test::ScopedJump j8(fn4::kPromptForCD, reinterpret_cast<const void*>(&FakePrompt));
    test::ScopedJump j9(fn4::kRequestJoin, reinterpret_cast<const void*>(&FakeRequestJoin));
    test::ScopedJump j10(fn4::kPostCommand, reinterpret_cast<const void*>(&FakePostCommand));
    auto* const amazons = reinterpret_cast<std::uint8_t*>(g_config.address() + kAmazonsByte);
    const std::uint8_t savedAmazons = *amazons;
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        put(jg::kSharedData, scene::SceneAt(kShared));
        put(jg::kElementVbPtr, Addr(g_dialog + kVbTable));
        put(kVbTable + 4, 0x40);
        const Dword length = fill.Below(4);
        put(jg::kGamesData, Addr(g_dialog + kList));
        put(jg::kGamesLength, length);
        put(jg::kGames + 0xc, length);  // capacity
        for (Dword g = 0; g < 3; ++g) {
            const std::size_t at = kList + g * kGroupBytes;
            if (fill.Chance(4, 5)) {
                put(at + 0x68, g_buildInfo.get()[0]);
                put(at + 0x6c, g_buildInfo.get()[1]);
            }
            put(at + 0x70, fill.Below(4));
            put(at + 0x74, fill.Chance(1, 2) ? 2 : fill.Below(4));
            put(at + 0x80, fill.Chance(2, 3) ? 0 : fill.Below(4));
        }
        initial[kShared + jg::kSharedBusy] = fill.Chance(1, 3) ? 1 : 0;
        *amazons = fill.Chance(1, 2) ? 1 : 0;
        const Dword index = fill.Chance(1, 6) ? jg::kNoIndex : fill.Below(4);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnJoinGameFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, 7, index);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CLobbyDialog_OnJoinGame);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "OnJoinGame", i)) {
            ++failures;
        }
    }
    *amazons = savedAmazons;
    return failures;
}

}  // namespace

// Wrong: the busy check is skipped.
std::uint32_t __fastcall WrongOnJoinGame(std::uintptr_t self, void* edx, Dword unused, Dword index) {
    auto& busy = Field<std::uint8_t>(Field<Dword>(self, jg::kSharedData), jg::kSharedBusy);
    const std::uint8_t saved = busy;
    busy = 0;
    const std::uint32_t result = CLobbyDialog_OnJoinGame(reinterpret_cast<CLobbyDialog*>(self), edx, unused, index);
    busy = saved;
    return result;
}

S3RE_TEST(LobbyOnJoinGame_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnJoinGame, 2000), 0); }

S3RE_TEST(LobbyOnJoinGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnJoinGameFn>(&WrongOnJoinGame), 600) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
