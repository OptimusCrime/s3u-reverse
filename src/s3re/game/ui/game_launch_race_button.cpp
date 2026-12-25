// CGameLaunchDialog::OnRaceButton (0x0048ddf0; Dirk\netdialogs.cpp; a
// start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (sender) ret 4: the functor of the race buttons of the game launch
// dialog.
//
// Only when GameSettings::FirstSetupHasParty 0x431900 (on g_gameSettings;
// else EAX = its). Unless +0xcc is set, the shared data's (+0xc4) state
// +8 is read under its lock (GetLock 0x4672d0, CLock 0x60da00 / ~CLock
// 0x60da20; no unwinding state). With +0xcc set or the state 4 or 5, the
// sender is compared with the race buttons' elements (control +0x68c: 0xff
// (random), +0x70c: 0, +0x78c: 1, +0x80c: 2, +0x88c: 3; null checks on the
// controls' addresses); otherwise, or for another sender, the "race" is the
// sender value itself. Then FirstSetupHasParty again (false: EAX = its);
// the local player's setup (LocalPlayerId 0x434cb0, PlayerSetupById
// 0x435390):
// - its byte +0x68 clear (GetMemberByte68 0x49f580; probably "ready" or
//   "fixed"): SetRequestedRace 0x49f550 (race); EAX = its;
// - otherwise the text 0x900ac (TextAddress 0x5faaa0 on +0xc8, (id, -1))
//   in a message box (ShowMessageBox 0x496d50 on +0xc0, (&message, 1)),
//   the message built and destroyed inline (allocator bytes: the sender's
//   low byte, its argument slot); then GetMemberDword64 0x49f510 of the
//   setup: EAX = its.
// Unwinding (funcinfo 0x6799b0): the message (_Tidy_free 0x401d20 while
// built or destroyed, ~string 0x401b60 around the message box), the
// temporaries (_Tidy_free).

#include "game/enums/races.h"
#include "game/call.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;


constexpr std::int32_t kStateSetup = 4;  // the shared data's states in which races can change
constexpr std::int32_t kStateSetupToo = 5;
constexpr std::uint32_t kTextRaceLocked = 0x900ac;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;     // TextAddress's second argument
constexpr std::uint32_t kRandomRace = 0xff;

// The dialog's race buttons and the race each one chooses.
struct RaceButton {
    ui::CImageButton* button;
    std::uint32_t race;
};
std::array<RaceButton, 5> RaceButtons(CGameLaunchDialog* self) {
    return {{
        {&self->race_button0, kRandomRace},
        {&self->race_button1, static_cast<std::uint32_t>(Race::Roman)},
        {&self->race_button2, static_cast<std::uint32_t>(Race::Egyptian)},
        {&self->race_button3, static_cast<std::uint32_t>(Race::Asian)},
        {&self->race_button4, static_cast<std::uint32_t>(Race::Amazon)},
    }};
}

GameSettings* Settings() { return &g_gameSettings.get(); }

std::uint32_t RaceOf(CGameLaunchDialog* self, std::uintptr_t sender) {
    std::int32_t state = 0;
    if (self->in_lobby == 0) {
        framework::CLock lock{};  // a Win32::CLock
        lock.Lock(self->shared->GetLock());
        state = self->shared->net_state;
        lock.Unlock();
    }
    if (self->in_lobby == 0 && state != kStateSetup && state != kStateSetupToo) {
        return static_cast<std::uint32_t>(sender);  // x64-ok: a number, no address
    }
    for (const RaceButton& button : RaceButtons(self)) {
        if (sender == static_cast<std::uintptr_t>(framework::MessageParameterOf(button.button->Element()))) {
            return button.race;
        }
    }
    return static_cast<std::uint32_t>(sender);  // x64-ok: a number, no address
}

// The message 0x900ac (0x48df94..0x48e148).
void ShowRaceLocked(CGameLaunchDialog* self, std::uint8_t allocator) {
    ui::message::MessageForm form;
    form.end = ui::message::End::kRelease;
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, kTextRaceLocked, kAnyRace, allocator, form);
}

}  // namespace

void __fastcall CGameLaunchDialog_OnRaceButton(CGameLaunchDialog* self, void* edx, std::uintptr_t sender);
using OnRaceButtonFn = decltype(&CGameLaunchDialog_OnRaceButton);

S3RE_HOOK(0x0048ddf0, CGameLaunchDialog_OnRaceButton, decltype(&CGameLaunchDialog_OnRaceButton), Original_CGameLaunchDialog_OnRaceButton,
          CGameLaunchDialog_OnRaceButton);

// Purpose: A race button of the game launch dialog: the local player asks
// for that race (or a random one), unless the player's choice is locked;
// then a message says so.
void __fastcall CGameLaunchDialog_OnRaceButton(CGameLaunchDialog* self, void*, std::uintptr_t sender) {
    const std::uint32_t party = Settings()->FirstSetupHasParty();
    if ((party & 0xff) == 0) {
        return;
    }
    const std::uint32_t race = RaceOf(self, sender);
    const std::uint32_t again = Settings()->FirstSetupHasParty();
    if ((again & 0xff) == 0) {
        return;
    }
    const std::uint32_t local = Settings()->LocalPlayerId();
    if ((Settings()->PlayerSetupById(local)->RaceLocked() & 0xff) == 0) {
        Settings()->PlayerSetupById(local)->SetRequestedRace(race);
        return;
    }
    ShowRaceLocked(self, static_cast<std::uint8_t>(sender));
    Settings()->PlayerSetupById(local)->Race();
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (+0xcc random), its shared data in the scene (state 4, 5 or
// random), the five race buttons' vbptrs leading to scene elements (the
// sender one of them or random). Recording stubs for every callee but the
// string code: the settings flags (AL random), the lock, the setups (scene
// addresses), TextAddress (null, "" or a scene text), ShowMessageBox (by
// contents; marks the buffer shared now and then); any stub may throw a
// game exception. Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

// The dialog's race buttons, in RaceButtons' order.
constexpr std::size_t kTestButtons[] = {offsetof(CGameLaunchDialog, race_button0), offsetof(CGameLaunchDialog, race_button1),
                                        offsetof(CGameLaunchDialog, race_button2), offsetof(CGameLaunchDialog, race_button3),
                                        offsetof(CGameLaunchDialog, race_button4)};

constexpr std::size_t kSharedState = 8;

constexpr std::uintptr_t kRaceLocked = 0x0049f580;          // GetMemberByte68

constexpr std::size_t kNoStateCheck = 0xcc;  // set: the race buttons work in any state

constexpr std::size_t kSharedData = 0xc4;

S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);      // Menus::CDrawThread::ShowMessageBox

constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress

constexpr std::uintptr_t kGetDword64 = 0x0049f510;          // GetMemberDword64

constexpr std::uintptr_t kSetRequestedRace = 0x0049f550;    // Dirk::CPlayer::SetRequestedRace

constexpr std::uintptr_t kPlayerSetupById = 0x00435390;     // GameSettings::PlayerSetupById

constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;       // GameSettings::LocalPlayerId

constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock

constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock

constexpr std::uintptr_t kGetLock = 0x004672d0;             // CMenuSharedData::GetLock

constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kShared = 0x40;
constexpr std::size_t kVbTables = 0x3800;
constexpr std::size_t kElements = 0x3900;
constexpr std::size_t kText = 0x3c00;

void Compare(test::Context& ctx, OnRaceButtonFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kFirstSetupHasParty, 0>().This<kGetLock, 0>().This<kLockConstruct, 1>().This<kLockDestroy, 0>();
    stubs.This<kLocalPlayerId, 0>().This<kPlayerSetupById, 1>().This<kRaceLocked, 0>();
    stubs.This<kSetRequestedRace, 1>().This<kGetDword64, 0>().This<kTextAddress, 2>().This<kShowMessageBox, 2>();
    dt::Ctl().stringArgs[kShowMessageBox] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kFirstSetupHasParty) {
            *eax = (*eax & 0xffffff00u) | (rng.Chance(1, 6) ? 0u : 1u);
        } else if (id == kRaceLocked) {
            *eax = (*eax & 0xffffff00u) | (rng.Chance(1, 2) ? 0u : 1u);
        } else if (id == kPlayerSetupById) {
            *eax = scene::SceneAt(0x2000 + 4 * rng.Below(8));
        } else if (id == kTextAddress) {
            const std::uint32_t pick = rng.Below(4);
            *eax = pick == 0 ? 0 : pick == 1 ? texts::kEmpty.address() : scene::SceneAt(kText);
        } else if (id == kShowMessageBox) {
            const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0]));
            if (s->ptr != nullptr && rng.Chance(1, 3)) {
                s->ptr[-1] = static_cast<char>(rng.Chance(1, 4) ? 0xff : 1 + rng.Below(3));
            }
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kNoStateCheck] = fill.Chance(2, 3) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        scene::Put32(kThis + kSharedData, scene::SceneAt(kShared));
        const std::uint32_t states[] = {kStateSetup, kStateSetupToo, kStateSetup, fill.Below(8)};
        scene::Put32(kShared + kSharedState, states[fill.Below(4)]);
        const std::uint32_t length = fill.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            s[kText + k] = static_cast<std::uint8_t>('a' + fill.Below(26));
        }
        s[kText + length] = 0;
        std::uint32_t elements[5];
        for (int k = 0; k < 5; ++k) {
            const std::size_t table = kVbTables + 8 * k;
            const std::size_t vbptr = kThis + kTestButtons[k] + 4;
            scene::Put32(vbptr, scene::SceneAt(table));
            scene::Put32(table + 4, static_cast<std::uint32_t>(kElements + 0x40 * k - vbptr));
            elements[k] = scene::SceneAt(kElements + 0x40 * k);
        }
        std::memcpy(initial, s, sizeof(initial));
        auto* self = reinterpret_cast<CGameLaunchDialog*>(scene::SceneAt(kThis));
        const std::uint32_t sender = fill.Chance(1, 8) ? fill.Next32() : elements[fill.Below(5)];
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(3)) : -1;
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(10)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameLaunchDialog_OnRaceButton(self, nullptr, sender);
        });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, sender); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "OnRaceButton", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the random-race button asks for race 0.
std::uint32_t __fastcall WrongOnRaceButton(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if (sender == static_cast<std::uint32_t>(ElementOf(self, offsetof(CGameLaunchDialog, race_button0)))) {
        sender = static_cast<std::uint32_t>(ElementOf(self, offsetof(CGameLaunchDialog, race_button1)));
    }
    CGameLaunchDialog_OnRaceButton(reinterpret_cast<CGameLaunchDialog*>(self), edx, sender);
    return 0;
}

}  // namespace

S3RE_TEST(GameLaunchRaceButton_MatchOriginal) {
    Compare(ctx, test::AnyFunction(&CGameLaunchDialog_OnRaceButton), 4000);
}

S3RE_TEST(GameLaunchRaceButton_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, reinterpret_cast<OnRaceButtonFn>(&WrongOnRaceButton), 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
