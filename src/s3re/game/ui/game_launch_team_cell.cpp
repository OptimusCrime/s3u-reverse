// CGameLaunchDialog::OnTeamCell (0x0048d9e0; Dirk\netdialogs.cpp;
// wip/b1-part3, a start Ghidra missed: re/extra_functions.tsv). thiscall,
// (column, row, c) ret 0xc: the functor of the team column of the launch
// dialog's player list (its constructor 0x48b8d0 stores it at +0xc98).
//
// Only when GameSettings::FirstSetupHasParty 0x431900 (on g_gameSettings
// 0x7a7a18; AL; else EAX = its): the shared data's (+0xc4) state +8 read
// under its lock (CMenuSharedData::GetLock 0x4672d0, a Win32::CLock
// 0x60da00 / ~CLock 0x60da20 around the read); state 4 or 5 only (else EAX
// = ~CLock's). Then:
// - the host (GameSettings::IsHost 0x4318a0), a savegame (IsSavegame
//   0x4373c0) or GameSettings::Option2A 0x435aa0 set: the text 0x900b1,
//   0x9012a or 0x90144 (CGraphicsData::TextAddress 0x5faaa0 on +0xc8, (id,
//   -1)) in a message box: a string `message` (allocator byte: the row's
//   low byte, the original's argument slot; _Tidy(false) 0x402170); for a
//   non-null text s1 = text (allocator the same, _Tidy(false), assign(text,
//   strlen) 0x4021c0), a copy string(s1, 0, -1, &row) 0x4078a0, message =
//   assign(copy, 0, npos) 0x401d60, the copy and s1 _Tidy(true);
//   ShowMessageBox 0x496d50 on +0xc0 (&message, 1), erase(0, npos)
//   0x407b10, _Tidy(true). EAX: _Tidy's.
// - otherwise: id = PlayerIdForRow(row) 0x4916d0 (-1: EAX = -1); local =
//   GameSettings::LocalPlayerId 0x434cb0; team = GetMemberDword14 0x49f590
//   of GameSettings::PlayerSetup(id) 0x4351e0; when the local player's
//   (PlayerSetupById(local) 0x435390) team differs, its SetFlag54(0)
//   0x49f610 (not ready any more); then its RequestParty(team) 0x49f5a0.
//   EAX: RequestParty's.
// Unwinding: only the stubbed-out callees could throw; ours destroys the
// live strings like the original's states (~string 0x401b60).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword14(void* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_RequestParty(std::uintptr_t self, void*, std::uint32_t party);
std::uint32_t __fastcall DirkPlayer_SetFlag54(std::uintptr_t self, void*, std::uint32_t flag);
// ui/game_launch_player_row.cpp
std::int32_t __fastcall GameLaunchDialog_PlayerIdForRow(std::uintptr_t, void*, std::uint32_t row);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);
DirkPlayer* __fastcall GameSettings_PlayerSetupById(GameSettings* self, void*, std::uint32_t id);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);

namespace {

using msvc6::String;

constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kGetLock = 0x004672d0;             // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kIsHost = S3RE_CODE(0x004318a0, GameSettings_IsHost);              // GameSettings::IsHost
S3RE_CODE_CONSTANT std::uintptr_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);          // GameSettings::IsSavegame
S3RE_CODE_CONSTANT std::uintptr_t kOption2A = S3RE_CODE(0x00435aa0, GameSettings_Option2A);            // GameSettings::Option2A
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;      // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kPlayerIdForRow = 0x004916d0;      // CGameLaunchDialog::PlayerIdForRow
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;       // GameSettings::LocalPlayerId
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;         // GameSettings::PlayerSetup(index)
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;     // GameSettings::PlayerSetupById
constexpr std::uintptr_t kTeamOf = 0x0049f590;              // GetMemberDword14 (the setup's party)
constexpr std::uintptr_t kSetReady = 0x0049f610;            // Dirk::CPlayer::SetFlag54
constexpr std::uintptr_t kRequestParty = 0x0049f5a0;        // Dirk::CPlayer::RequestParty
constexpr std::uintptr_t kTidy = 0x00402170;                // string::_Tidy(built)
constexpr std::uintptr_t kDestroy = 0x00401b60;             // ~string (unwinding)
constexpr std::uintptr_t kAssignChars = 0x004021c0;         // string::assign(text, n)
constexpr std::uintptr_t kFromSubstr = 0x004078a0;          // string(x, pos, n, allocator)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;        // string::assign(x, pos, n)
constexpr std::uintptr_t kErase = 0x00407b10;               // string::erase(pos, n)

constexpr std::uint32_t kStateSetup = 4;  // the shared data's states in which teams can change
constexpr std::uint32_t kStateSetupToo = 5;
constexpr std::uint32_t kTextHost = 0x900b1;      // raw-ok: a text id
constexpr std::uint32_t kTextSavegame = 0x9012a;  // raw-ok: a text id
constexpr std::uint32_t kTextOption2A = 0x90144;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;   // TextAddress's second argument
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;     // a literal length, not npos
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint32_t kNoPlayer = 0xFFFFFFFFu;  // PlayerIdForRow: no player in the row
constexpr std::uint32_t kNotReady = 0;

#pragma pack(push, 1)
struct LaunchDialogTeam {
    std::uint8_t unk000[0xc0];
    std::uint32_t drawThread;    // 0xc0
    std::uint32_t sharedData;    // 0xc4 CMenuSharedData (state at +8)
    std::uint32_t graphicsData;  // 0xc8
};
struct SharedState {
    std::uint8_t unk00[8];
    std::uint32_t state;  // +8
};
#pragma pack(pop)
static_assert(offsetof(LaunchDialogTeam, graphicsData) == 0xc8);

using Fn0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using TidyFn = std::uint32_t(__fastcall*)(String* self, void* edx, std::uint32_t built);

std::uintptr_t Settings() { return g_gameSettings.address(); }
template <typename F>
std::uint32_t Call0(F fn, std::uintptr_t self) {
    return reinterpret_cast<Fn0>(fn)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F fn, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
bool SettingsFlag(std::uintptr_t fn) { return (Call0(fn, Settings()) & 0xff) != 0; }
std::uint32_t Tidy(String* s, std::uint32_t built) {
    return S3RE_CALL_AS(kTidy, msvc6::String_Tidy, TidyFn)(s, nullptr, built);
}

// The text in a message box (0x48da56..0x48db37 and its two copies).
std::uint32_t ShowText(const LaunchDialogTeam* dialog, std::uint32_t textId, const std::uint32_t* rowSlot) {
    const char* text = reinterpret_cast<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress)(
        reinterpret_cast<void*>(dialog->graphicsData), nullptr, textId, kAnyRace));
    const auto* allocator = reinterpret_cast<const std::uint8_t*>(rowSlot);
    String message;
    message.allocator = *allocator;
    Tidy(&message, 0);
    __try {
        if (text != nullptr) {
            String first;
            first.allocator = *allocator;
            Tidy(&first, 0);
            __try {
                S3RE_CALL(kAssignChars, msvc6::String_AssignChars)(&first, nullptr, text,
                                                                   static_cast<std::uint32_t>(std::strlen(text)));
                String copy;
                S3RE_CALL(kFromSubstr, msvc6::String_FromSubstr)(&copy, nullptr, &first, 0, kWhole, allocator);
                __try {
                    S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&message, nullptr, &copy, 0,
                                                                         g_stringNpos.get());
                } __finally {
                    if (AbnormalTermination()) {
                        S3RE_CALL(kDestroy, msvc6::String_Destroy)(&copy, nullptr);
                    }
                }
                Tidy(&copy, 1);
            } __finally {
                if (AbnormalTermination()) {
                    S3RE_CALL(kDestroy, msvc6::String_Destroy)(&first, nullptr);
                }
            }
            Tidy(&first, 1);
        }
        S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox)(
            dialog->drawThread, nullptr, reinterpret_cast<std::uint32_t>(&message), kMessageBoxOk);
        S3RE_CALL(kErase, msvc6::String_Erase)(&message, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kDestroy, msvc6::String_Destroy)(&message, nullptr);
        }
    }
    return Tidy(&message, 1);
}

// The local player joins the row's player's team (leaving "ready" when the
// team changes).
std::uint32_t JoinTeamOfRow(std::uintptr_t self, std::uint32_t row) {
    const std::uint32_t id = Call1(S3RE_CALL(kPlayerIdForRow, GameLaunchDialog_PlayerIdForRow), self, row);
    if (id == kNoPlayer) {
        return id;
    }
    const std::uint32_t local = Call0(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId), Settings());
    const std::uint32_t team = Call0(S3RE_CALL(kTeamOf, GetMemberDword14),
                                     Call1(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), Settings(), id));
    if (Call0(S3RE_CALL(kTeamOf, GetMemberDword14),
              Call1(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById), Settings(), local)) != team) {
        Call1(S3RE_CALL(kSetReady, DirkPlayer_SetFlag54),
              Call1(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById), Settings(), local), kNotReady);
    }
    return Call1(S3RE_CALL(kRequestParty, DirkPlayer_RequestParty),
                 Call1(S3RE_CALL(kPlayerSetupById, GameSettings_PlayerSetupById), Settings(), local), team);
}

}  // namespace

// Purpose: A click on a player's team cell in the game launch dialog: the
// local player asks to join that player's team, unless the game's settings
// don't allow team changes (host, savegame, fixed teams: then a message
// says so).
std::uint32_t __fastcall CGameLaunchDialog_OnTeamCell(std::uintptr_t self, void* /*edx*/, std::uint32_t /*column*/,
                                                      std::uint32_t row, std::uint32_t /*c*/) {
    const std::uint32_t party = Call0(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty), Settings());
    if ((party & 0xff) == 0) {
        return party;
    }
    const auto* dialog = reinterpret_cast<const LaunchDialogTeam*>(self);
    std::uint8_t lock[4];  // a Win32::CLock (one pointer)
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(lock)), nullptr,
        reinterpret_cast<void*>(Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), dialog->sharedData)));
    const std::uint32_t state = reinterpret_cast<const SharedState*>(dialog->sharedData)->state;
    const std::uint32_t unlocked =
        Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), reinterpret_cast<std::uintptr_t>(lock));
    if (state != kStateSetup && state != kStateSetupToo) {
        return unlocked;
    }
    const std::uint32_t rowSlot = row;
    if (SettingsFlag(kIsHost)) {
        return ShowText(dialog, kTextHost, &rowSlot);
    }
    if (SettingsFlag(kIsSavegame)) {
        return ShowText(dialog, kTextSavegame, &rowSlot);
    }
    if (SettingsFlag(kOption2A)) {
        return ShowText(dialog, kTextOption2A, &rowSlot);
    }
    return JoinTeamOfRow(self, row);
}

using OnTeamCellFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t column,
                                                std::uint32_t row, std::uint32_t c);
S3RE_HOOK(0x0048d9e0, CGameLaunchDialog_OnTeamCell, OnTeamCellFn, Original_CGameLaunchDialog_OnTeamCell,
          CGameLaunchDialog_OnTeamCell);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in the scene, its shared data in the
// scene with the state 4, 5 or random; the row random. Recording stubs for
// every callee but the string functions (the real ones over the scene's
// heap): the flags random (AL), TextAddress a scene text or null,
// ShowMessageBox logs the string, PlayerIdForRow -1 now and then, the
// teams 0 or 1, the setups scene addresses. Compared: EAX, the scene, the
// heap and all calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kShared = 0x40;
constexpr std::size_t kTexts = 0x100;

std::uint32_t LogString(const std::uint32_t* args) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
    scene::Log({0x5751u, s->allocator, s->len, scene::Norm(scene::Address(s->ptr)), args[1]});
    for (std::uint32_t i = 0; s->ptr != nullptr && i <= s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return scene::Current().rng.Next32();
}

void Compare(test::Context& ctx, OnTeamCellFn ours, int cases) {
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0xc4, scene::SceneAt(kShared));
        const std::uint32_t states[] = {kStateSetup, kStateSetupToo, kStateSetup, fill.Below(8)};
        scene::Put32(kShared + 8, states[fill.Below(4)]);
        const std::uint32_t length = fill.Below(40);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kTexts + k] = static_cast<std::uint8_t>(0x20 + fill.Below(0x5f));
        }
        s[kTexts + length] = 0;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t column = fill.Next32();
        const std::uint32_t row = fill.Next32();
        const std::uint32_t c = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](OnTeamCellFn f) {
            test::CalleeStubs stubs;
            auto flag = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 3) ? 0x701u : 0x700u;
            };
            auto party = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 6) ? 0x700u : 0x701u;
            };
            auto text = [](game::CGameData* world, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 5) ? 0u
                                                         : scene::Address(world) + static_cast<std::uint32_t>(kTexts);
            };
            auto show = [](game::CGameData*, std::uint32_t, const std::uint32_t* args) -> std::uint32_t {
                return LogString(args);
            };
            auto playerId = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Chance(1, 6) ? kNoPlayer : scene::Current().rng.Below(8);
            };
            auto team = [](game::CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Current().rng.Below(2);
            };
            auto setup = [](game::CGameData* world, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return scene::Address(world) + 0x2000 + 4 * scene::Current().rng.Below(16);
            };
            stubs.Install<0, kFirstSetupHasParty>(party);
            stubs.Install<0, kGetLock>();
            stubs.Install<1, kLockConstruct>();
            stubs.Install<0, kLockDestroy>();
            stubs.Install<0, kIsHost>(flag);
            stubs.Install<0, kIsSavegame>(flag);
            stubs.Install<0, kOption2A>(flag);
            stubs.Install<2, kTextAddress>(text);
            stubs.Install<2, kShowMessageBox>(show);
            stubs.Install<1, kPlayerIdForRow>(playerId);
            stubs.Install<0, kLocalPlayerId>();
            stubs.Install<1, kPlayerSetup>(setup);
            stubs.Install<1, kPlayerSetupById>(setup);
            stubs.Install<0, kTeamOf>(team);
            stubs.Install<1, kSetReady>();
            stubs.Install<1, kRequestParty>();
            return scene::Run(
                initial, options, [&] { return scene::Norm(f(self, nullptr, column, row, c)); }, &stubs);
        };
        const scene::Result a = run(Original_CGameLaunchDialog_OnTeamCell);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CGameLaunchDialog_OnTeamCell", i)) {
            break;
        }
    }
}

// Wrong: the ready flag is cleared even when the team stays the same.
std::uint32_t __fastcall WrongOnTeamCell(std::uintptr_t self, void*, std::uint32_t column, std::uint32_t row,
                                         std::uint32_t c) {
    const std::uint32_t party = Call0(kFirstSetupHasParty, Settings());
    const auto* dialog = reinterpret_cast<const LaunchDialogTeam*>(self);
    if ((party & 0xff) == 0 || reinterpret_cast<const SharedState*>(dialog->sharedData)->state != kStateSetup ||
        SettingsFlag(kIsHost)) {
        // Replay the right version from the start (the stubs' random answers are drawn again).
        return CGameLaunchDialog_OnTeamCell(self, nullptr, column, row, c);
    }
    std::uint8_t lock[4];
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        lock, nullptr, reinterpret_cast<void*>(static_cast<std::uintptr_t>(Call0(kGetLock, dialog->sharedData))));
    Call0(kLockDestroy, reinterpret_cast<std::uintptr_t>(lock));
    const std::uint32_t id = Call1(kPlayerIdForRow, self, row);
    if (id == kNoPlayer) {
        return id;
    }
    const std::uint32_t local = Call0(kLocalPlayerId, Settings());
    const std::uint32_t team = Call0(kTeamOf, Call1(kPlayerSetup, Settings(), id));
    Call0(kTeamOf, Call1(kPlayerSetupById, Settings(), local));
    Call1(kSetReady, Call1(kPlayerSetupById, Settings(), local), kNotReady);
    return Call1(kRequestParty, Call1(kPlayerSetupById, Settings(), local), team);
}

}  // namespace

S3RE_TEST(GameLaunchTeamCell_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_OnTeamCell, 1500);
}

S3RE_TEST(GameLaunchTeamCell_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnTeamCell, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
