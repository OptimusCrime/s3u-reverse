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
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// debug_log.cpp
void __cdecl Hooked_DebugLog(const char*, ...);
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword64(void* self, void*);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_RequestedRace(DirkPlayer* self, void*);
// ui/game_launch_can_start.cpp
std::uint32_t __fastcall CGameLaunchDialog_CanStartGame(std::uintptr_t self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kCanStartGame = 0x004912d0;   // CGameLaunchDialog::CanStartGame
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;  // GameSettings::IsMultiplayer (ours)
constexpr std::uintptr_t kPlayerCount = 0x0049f540;    // folded getter (Dirk::CPlayer::RequestedRace's code)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;    // GameSettings::PlayerSetup (ours)
constexpr std::uintptr_t kSetupRace = 0x0049f510;      // GetMemberDword64 (ours): the setup's race
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;     // GameConfig::HasAmazons (ours)
constexpr std::uintptr_t kDebugLog = 0x00428720;       // DebugLog (passthrough)
S3RE_CODE_CONSTANT std::uintptr_t kPromptForCD = S3RE_CODE(0x00497040, CDrawThread_PromptForCD);    // Menus::CDrawThread::PromptForCD (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;        // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;  // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;    // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;    // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20; // std::string::_Tidy_free (ours)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kShared = 0xc4;
constexpr std::size_t kLobbyGame = 0xcc;        // byte: a lobby game
constexpr std::size_t kSharedNetState = 0x0c;   // CMenuSharedData: the requested net state

constexpr std::uint32_t kCdGame = 10;           // the Settlers III CD
constexpr std::uint32_t kCdMultiplayer = 11;
constexpr std::uint32_t kCdAmazons = 13;        // the Amazons add-on's CD
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kPromptRetry = 1;       // PromptForCD's third argument
constexpr std::uint32_t kCommandStartGame = 10;
constexpr std::uint32_t kNetStateStartGame = 6;

using DebugLogFn = void(__cdecl*)(const char* format, ...);

// The CD to ask for (see the header).
std::uint32_t RequiredCd() {
    if ((CallThis(S3RE_CALL(kIsMultiplayer, GameSettings_IsMultiplayer), g_gameSettings.address()) & 0xff) != 0) {
        return kCdMultiplayer;
    }
    bool amazons = false;
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(CallThis(S3RE_CALL(kPlayerCount, DirkPlayer_RequestedRace),
                                                                    g_gameSettings.address()));
         ++i) {
        if (CallThis(S3RE_CALL(kSetupRace, GetMemberDword64),
                     CallThis(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), g_gameSettings.address(), i)) ==
            static_cast<std::uint32_t>(Race::Amazon)) {
            amazons = true;
        } else if (CallThis(S3RE_CALL(kSetupRace, GetMemberDword64),
                            CallThis(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), g_gameSettings.address(), i)) ==
                       kRandomRace &&
                   (CallThis(S3RE_CALL(kHasAmazons, GameConfig_HasAmazons), g_config.address()) & 0xff) != 0) {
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

std::uint32_t __fastcall CGameLaunchDialog_OnStartGame(std::uintptr_t self, void* edx, std::uint32_t sender);
using StartGameFn = decltype(&CGameLaunchDialog_OnStartGame);

S3RE_HOOK(0x0048c590, CGameLaunchDialog_OnStartGame, StartGameFn, Original_CGameLaunchDialog_OnStartGame,
          CGameLaunchDialog_OnStartGame);

// Purpose: The game launch dialog's start button: when every player is
// ready, asks for the CD the game needs (the Amazons add-on's when an
// Amazon may play) and starts the game unless the player cancels.
std::uint32_t __fastcall CGameLaunchDialog_OnStartGame(std::uintptr_t self, void*, std::uint32_t) {
    const std::uint32_t canStart = CallThis(S3RE_CALL(kCanStartGame, CGameLaunchDialog_CanStartGame), self);
    if ((canStart & 0xff) == 0) {
        return canStart;
    }
    const std::uint32_t cd = RequiredCd();
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kRequiringCdLog.c_str(), cd);
    String answer;
    const auto* prompted = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(CallThis(
        S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), Field(self, kDrawThread), &answer, cd, kPromptRetry)));
    const bool go = DiffersFrom(*prompted, texts::kEmpty.c_str());
    __try {
        msvc6::String_Erase(&answer, nullptr, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &answer);
        }
    }
    const std::uint32_t released = ui::message::ReleaseInline(&answer);
    if (!go) {
        return released;
    }
    if (Byte(self, kLobbyGame) != 0) {
        return CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementAt(self + kElementVbPtr),
                        kCommandStartGame, 0u);
    }
    std::uint32_t lock = 0;  // a Win32::CLock
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kShared)));
    Field(Field(self, kShared), kSharedNetState) = kNetStateStartGame;
    return CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog and its
// shared data in the scene. Recording stubs: CanStartGame (false now and
// then), IsMultiplayer, the player count (-1..5), PlayerSetup, the race
// getter (3, 0xff or another), HasAmazons, PromptForCD (writes an answer:
// empty, or letters in a scene buffer with reference count 0, 1..3 or
// frozen), the lock, PostCommand; any stub may throw a game exception. The
// string code runs (erase). DebugLog is recorded by the scene.
// Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::uint32_t kAccessViolation = 0xc0000005;
constexpr std::size_t kThis = 0x100;
constexpr std::size_t kSharedAt = 0x800;
constexpr std::size_t kVbTable = 0x3800;
constexpr std::size_t kElement = 0x3900;
constexpr std::size_t kAnswerBuffers = 0x3d00;  // four 32-byte buffers

void Compare(test::Context& ctx, StartGameFn ours, StartGameFn original, int cases) {
    dt::Stubs stubs;
    stubs.This<kCanStartGame, 0>().This<kIsMultiplayer, 0>().This<kPlayerCount, 0>().This<kPlayerSetup, 1>();
    stubs.This<kSetupRace, 0>().This<kHasAmazons, 0>().This<kPromptForCD, 3>();
    stubs.This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>().This<kPostCommand, 2>();
    dt::Ctl().outputArgs[kPromptForCD] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kCanStartGame) {
            *eax = rng.Chance(1, 5) ? (rng.Next32() & 0xffffff00u) : 0x100u | (1 + rng.Below(255));
        } else if (id == kIsMultiplayer || id == kHasAmazons) {
            *eax = rng.Chance(1, 2) ? (rng.Next32() & 0xffffff00u) : 1;
        } else if (id == kPlayerCount) {
            *eax = static_cast<std::uint32_t>(static_cast<std::int32_t>(rng.Below(7)) - 1);
        } else if (id == kSetupRace) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 3 : pick == 1 ? kRandomRace : rng.Below(3);
        } else if (id == kPromptForCD) {
            auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
            std::memset(s, 0, sizeof(String));
            const std::uint32_t length = rng.Chance(1, 3) ? 0 : 1 + rng.Below(11);
            if (length != 0) {
                std::uint8_t* buffer = scene::ScenePtr(kAnswerBuffers + 0x20 * rng.Below(4));
                buffer[0] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
                for (std::uint32_t k = 0; k < length; ++k) {
                    buffer[1 + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
                }
                buffer[1 + length] = 0;
                s->ptr = reinterpret_cast<char*>(buffer + 1);
                s->len = length;
                s->res = length + rng.Below(3);
            }
            *eax = args[0];
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kShared, scene::SceneAt(kSharedAt));
        s[kThis + kLobbyGame] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        scene::Put32(kThis + kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, static_cast<std::uint32_t>(kElement - (kThis + kElementVbPtr)));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(3)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(14)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] { return original(self, nullptr, sender); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        if (options.failAllocation >= 0 &&
            (r1.caught.code == kAccessViolation || r2.caught.code == kAccessViolation)) {
            continue;  // a failed fake allocation inside the MSVC 6 string code (see connection_search_new_game.cpp)
        }
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "OnStartGame", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: a random race never needs the Amazons CD.
std::uint32_t __fastcall WrongOnStartGame(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if ((CallThis(kCanStartGame, self) & 0xff) != 0 && (CallThis(kIsMultiplayer, g_gameSettings.address()) & 0xff) == 0) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kRequiringCdLog.c_str(), kCdGame);
        return 0;
    }
    return CGameLaunchDialog_OnStartGame(self, edx, sender);
}

}  // namespace

S3RE_TEST(GameLaunchStartGame_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_OnStartGame, Original_CGameLaunchDialog_OnStartGame, 1500);
}

S3RE_TEST(GameLaunchStartGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnStartGame, Original_CGameLaunchDialog_OnStartGame, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
