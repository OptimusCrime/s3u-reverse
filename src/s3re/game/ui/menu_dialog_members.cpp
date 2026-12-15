// Small members of the menu dialogs (Dirk\netdialogs.cpp; wip/netdialogs-r15):
// CCreditsDialog, CGameLaunchDialog, CGameSetupDialog. thiscall.
//
// CCreditsDialog::OnMessage20 (0x00492750, CScreenElement slot 20 through the
//   thunk 0x49a5b0; the message by value, ret 0x14): starts the credits
//   music on the CD player g_cdAudio: Play(12, 12), or Play(10, 10) when
//   GameConfig::GfxGroup61 (0x413be0) is set. AL = 1 (the rest of EAX is
//   Play's). `this` is not used.
// CCreditsDialog::Draw (0x00492790, slot 10 through the thunk 0x49a560;
//   (a, b, c) ret 0xc; ECX = the dialog's group part + 0xf0):
//   CScreenGroup::Draw(a, b, c) on this - 0xf0, Credits::CreditsView::Draw
//   on its view (this - 0xe8), then slot 7 (invalidate) of the dialog's
//   element (vbptr at this - 0x1a4) so the text keeps scrolling. EAX = slot
//   7's.
// CGameLaunchDialog::OnCancel (0x0048c550, the Cancel button's functor; (a)
//   ret 4): a lobby game (+0xcc set): GameSettings::Reset; otherwise
//   CMenuSharedData::RequestLeaveSession on +0xc4. Then
//   CScreenElement::PostCommand(1, 0) on the element (vbptr at +4): result 1.
//   EAX = PostCommand's.
// CGameLaunchDialog::OnWarp (0x0048c820, the "Warp" button's functor; (a)
//   ret 4): when GameSettings::FirstSetupHasParty (AL; this machine hosts):
//   under the shared data's lock (CMenuSharedData::GetLock, a local
//   Win32::CLock, released also when an exception passes), the lobby manager
//   (+0x164 of the shared data) gets GameSettings::TeamLayoutKind through
//   Lobby_sub_455340. EAX: FirstSetupHasParty's when it is clear, else
//   ~CLock's.
// CGameSetupDialog::OnParentChanged (0x00486e60, slot 26 through the thunk
//   0x49ac90; ECX = the dialog + 0x32e4; (bool) ret 4): when true,
//   OnChooseMap (0x4878b0) on the dialog with its element as the sender (0
//   for no dialog); EAX = its. When false, AL = 0 (the rest of EAX is the
//   caller's).
// CGameSetupDialog::OnTeamListChanged (0x004882b0, the team list view's
//   functor; (a, b, c) ret 0xc): unless updating (+0x3250): ReadControls,
//   UpdateGameTypeOptions, UpdateControls (EAX = its); while updating AL =
//   the flag (the rest of EAX is the caller's).
// CGameSetupDialog::TeamRow (0x00488ab0; (team) ret 4): returns its argument
//   (the team list's row of a team: the identity).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/credits_text.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_start_game.cpp
std::uint32_t __fastcall CLobbyManager_StartGame(std::uintptr_t self, void*, std::uint32_t mask);
}  // namespace s3re::game::ui

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_view.cpp
void __fastcall Credits_CreditsView_Draw(CreditsView* self, void*);
}  // namespace s3re::game::credits

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_GfxGroup61(const GameConfig* self, void*);
// framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_Play(void* self, void*, std::uint32_t from, std::uint32_t to);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void __fastcall CMenuSharedData_RequestLeaveSession(MenuSharedData* self, void*);
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
// ui/game_settings_counts.cpp
std::uint32_t __fastcall GameSettings_TeamLayoutKind(GameSettings* self, void*);
// ui/game_settings_lifetime.cpp
void __fastcall GameSettings_Reset(GameSettings* self, void*);
// ui/game_setup_choose_map.cpp
std::uint32_t __fastcall CGameSetupDialog_OnChooseMap(std::uintptr_t self, void*, std::uintptr_t sender);
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_type_options.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateGameTypeOptions(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenGroup_Draw(ui::CScreenGroup* self, void*, std::uint32_t surface, const RECT* rectA,
                                           const RECT* rectB);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);

namespace {

constexpr std::uintptr_t kGfxGroup61 = 0x00413be0;             // GameConfig::GfxGroup61 (ours)
constexpr std::uintptr_t kCDAudioPlay = 0x00615ea0;            // Win32::CCDAudio::Play (ours)
constexpr std::uintptr_t kScreenGroupDraw = 0x00417480;        // CScreenGroup::Draw (ours)
constexpr std::uintptr_t kCreditsViewDraw = 0x005a4160;        // Credits::CreditsView::Draw (ours)
constexpr std::uintptr_t kRequestLeaveSession = 0x004672e0;    // CMenuSharedData::RequestLeaveSession (ours)
constexpr std::uintptr_t kSettingsReset = 0x00433810;          // GameSettings::Reset (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;            // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;     // GameSettings::FirstSetupHasParty (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;                // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;          // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;            // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kTeamLayoutKind = 0x00436b90;         // GameSettings::TeamLayoutKind (ours)
constexpr std::uintptr_t kLobbySetGameType = 0x00455340;       // Lobby_sub_455340 (the lobby group's)
constexpr std::uintptr_t kOnChooseMap = 0x004878b0;            // CGameSetupDialog::OnChooseMap
constexpr std::uintptr_t kReadControls = 0x00488ac0;           // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kUpdateGameTypeOptions = 0x004887d0;  // CGameSetupDialog::UpdateGameTypeOptions
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;         // CGameSetupDialog::UpdateControls

// The credits music's CD tracks.
constexpr std::uint32_t kCreditsTrack = 12;
constexpr std::uint32_t kCreditsTrackGroup61 = 10;

// CCreditsDialog's parts, relative to the `this` of its slot 10 (its group
// part + 0xf0).
constexpr std::uintptr_t kCreditsGroupPart = 0xf0;   // its CScreenGroup
constexpr std::uintptr_t kCreditsViewPart = 0xe8;    // its Credits::CreditsView
constexpr std::uintptr_t kCreditsVbptrPart = 0x1a4;  // the vbptr leading to its element
constexpr int kInvalidateSlot = 7;

// CGameSetupDialog's `this` in its slot 26 (the dialog + 0x32e4).
constexpr std::uintptr_t kSetupSlot26Part = 0x32e4;

constexpr std::uint32_t kResultBack = 1;  // the result the Cancel button posts

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using MessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t m0, std::uint32_t m1,
                                             std::uint32_t m2, std::uint32_t m3, std::uint32_t m4);

#pragma pack(push, 1)
// The CGameLaunchDialog fields its button functors read.
struct GameLaunchDialogFields {
    std::uint8_t unk000[0xc4];
    std::uint32_t shared_data;  // +0xc4 CMenuSharedData*
    std::uint8_t unk0c8[4];
    std::uint8_t lobby_game;    // +0xcc set for a game of the online lobby
};
static_assert(offsetof(GameLaunchDialogFields, shared_data) == 0xc4);
static_assert(offsetof(GameLaunchDialogFields, lobby_game) == 0xcc);

// The CMenuSharedData field OnWarp reads.
struct MenuSharedDataFields {
    std::uint8_t unk000[0x164];
    std::uint32_t lobby_manager;  // +0x164
};
static_assert(offsetof(MenuSharedDataFields, lobby_manager) == 0x164);

// The CGameSetupDialog flag OnTeamListChanged reads.
struct GameSetupDialogFields {
    std::uint8_t unk000[0x3250];
    std::uint8_t updating;  // +0x3250 set while the controls are being filled
};
static_assert(offsetof(GameSetupDialogFields, updating) == 0x3250);
#pragma pack(pop)

template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}
template <typename F>
std::uint32_t Call3(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Member3>(function)(self, nullptr, a, b, c);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The virtual base reached through the vbptr at `vbptr` (its vbtable's
// entry [1] is the displacement).
std::uintptr_t VirtualBase(std::uintptr_t vbptr) {
    const auto* vbtable = *As<const std::int32_t* const>(vbptr);
    return vbptr + vbtable[1];
}

std::uint32_t CallSlot0(std::uintptr_t object, int slot) {
    const auto* vtable = *As<const std::uintptr_t* const>(object);
    return reinterpret_cast<Member0>(vtable[slot])(object, nullptr);
}

}  // namespace

// Purpose: Starts the credits music when the credits screen opens (CD track
// 12, or 10 with the configuration's graphics group 61 flag; probably the
// edition's own credits track).
std::uint32_t __fastcall CreditsDialog_OnMessage20(std::uintptr_t, void*, std::uint32_t, std::uint32_t,
                                                   std::uint32_t, std::uint32_t, std::uint32_t) {
    const std::uint32_t track =
        static_cast<std::uint8_t>(Call0(S3RE_CALL(kGfxGroup61, GameConfig_GfxGroup61), g_config.address())) == 0
            ? kCreditsTrack
            : kCreditsTrackGroup61;
    const std::uint32_t played = Call2(S3RE_CALL(kCDAudioPlay, Win32_CCDAudio_Play), g_cdAudio.address(), track, track);
    return (played & 0xffffff00u) | 1;
}

// Purpose: Draws the credits screen and its scrolling text, and asks to be
// drawn again.
std::uint32_t __fastcall CreditsDialog_Draw(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b,
                                            std::uint32_t c) {
    Call3(S3RE_CALL(kScreenGroupDraw, CScreenGroup_Draw), self - kCreditsGroupPart, a, b, c);
    Call0(S3RE_CALL(kCreditsViewDraw, game::credits::Credits_CreditsView_Draw), self - kCreditsViewPart);
    return CallSlot0(VirtualBase(self - kCreditsVbptrPart), kInvalidateSlot);
}

// Purpose: The launch screen's Cancel button: leaves the network session (or
// resets the lobby game's settings) and closes the screen.
std::uint32_t __fastcall GameLaunchDialog_OnCancel(std::uintptr_t self, void*, std::uint32_t) {
    const GameLaunchDialogFields* const dialog = As<GameLaunchDialogFields>(self);
    if (dialog->lobby_game == 0) {
        Call0(S3RE_CALL(kRequestLeaveSession, CMenuSharedData_RequestLeaveSession), dialog->shared_data);
    } else {
        Call0(S3RE_CALL(kSettingsReset, GameSettings_Reset), g_gameSettings.address());
    }
    return Call2(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), VirtualBase(self + 4), kResultBack, 0);
}

// Purpose: The launch screen's "Warp" button: the host tells the lobby
// manager the game's team layout (probably to advertise the game).
std::uint32_t __fastcall GameLaunchDialog_OnWarp(std::uintptr_t self, void*, std::uint32_t) {
    const std::uint32_t hosts =
        Call0(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty), g_gameSettings.address());
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return hosts;
    }
    const std::uint32_t sharedData = As<GameLaunchDialogFields>(self)->shared_data;
    std::uint32_t lock = 0;  // the local Win32::CLock (one pointer)
    Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), Address(&lock),
          Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), sharedData));
    std::uint32_t result = 0;
    __try {
        const std::uint32_t kind =
            Call0(S3RE_CALL(kTeamLayoutKind, GameSettings_TeamLayoutKind), g_gameSettings.address());
        Call1(S3RE_CALL(kLobbySetGameType, game::ui::CLobbyManager_StartGame),
              As<MenuSharedDataFields>(sharedData)->lobby_manager, kind);
    } __finally {
        result = Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Address(&lock));
    }
    return result;
}

// Purpose: When the game setup screen is shown, opens its map choice.
std::uint32_t __fastcall GameSetupDialog_OnParentChanged(std::uintptr_t self, void*, std::uint32_t shown) {
    if (static_cast<std::uint8_t>(shown) == 0) {
        return 0;  // AL = 0; the rest of EAX is the caller's in the original
    }
    const std::uintptr_t dialog = self - kSetupSlot26Part;
    const std::uintptr_t sender = dialog == 0 ? 0 : VirtualBase(dialog + 4);
    return Call1(S3RE_CALL(kOnChooseMap, CGameSetupDialog_OnChooseMap), dialog, static_cast<std::uint32_t>(sender));
}

// Purpose: The team list changed: reads the controls and refreshes the
// allowed game settings (not while the screen fills them itself).
std::uint32_t __fastcall GameSetupDialog_OnTeamListChanged(std::uintptr_t self, void*, std::uint32_t, std::uint32_t,
                                                           std::uint32_t) {
    const std::uint8_t updating = As<GameSetupDialogFields>(self)->updating;
    if (updating != 0) {
        return updating;  // AL; the rest of EAX is the caller's in the original
    }
    Call0(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
    Call0(S3RE_CALL(kUpdateGameTypeOptions, CGameSetupDialog_UpdateGameTypeOptions), self);
    return Call0(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
}

// Purpose: The team list's row of a team (the identity).
std::uint32_t __fastcall GameSetupDialog_TeamRow(std::uintptr_t, void*, std::uint32_t team) {
    return team;
}

S3RE_HOOK(0x00492750, CreditsDialog_OnMessage20, MessageFn, Original_CreditsDialog_OnMessage20,
          CreditsDialog_OnMessage20);
S3RE_HOOK(0x00492790, CreditsDialog_Draw, Member3, Original_CreditsDialog_Draw, CreditsDialog_Draw);
S3RE_HOOK(0x0048c550, GameLaunchDialog_OnCancel, Member1, Original_GameLaunchDialog_OnCancel,
          GameLaunchDialog_OnCancel);
S3RE_HOOK(0x0048c820, GameLaunchDialog_OnWarp, Member1, Original_GameLaunchDialog_OnWarp, GameLaunchDialog_OnWarp);
S3RE_HOOK(0x00486e60, GameSetupDialog_OnParentChanged, Member1, Original_GameSetupDialog_OnParentChanged,
          GameSetupDialog_OnParentChanged);
S3RE_HOOK(0x004882b0, GameSetupDialog_OnTeamListChanged, Member3, Original_GameSetupDialog_OnTeamListChanged,
          GameSetupDialog_OnTeamListChanged);
S3RE_HOOK(0x00488ab0, GameSetupDialog_TeamRow, Member1, Original_GameSetupDialog_TeamRow, GameSetupDialog_TeamRow);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the dialog in a random buffer, its
// vbptrs leading to fake objects in it, every callee a recording stub (the
// flags they return from a random byte of the buffer). Compared: EAX
// (masked where the original leaves the caller's bytes), the calls, the
// whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kShared = 0x2800;   // the CMenuSharedData (only +0x164 read)
constexpr std::size_t kFlags = 0x3b00;    // the stubs' choices
constexpr std::size_t kSetupThis = 0x3400;  // CGameSetupDialog's slot-26 `this` (the dialog at 0x11c)

std::uint32_t Flag(int bit) {
    return (*reinterpret_cast<const std::uint8_t*>(kit::Current().base + kFlags) >> bit) & 1;
}

std::uint32_t DialogEffect(const kit::Call& call, const std::uint32_t*) {
    const std::uint32_t hash = call.callee * 2654435761u + call.args[0] * 31 + call.self;
    switch (call.callee) {
    case kGfxGroup61:
        return (hash & 0xffffff00u) | Flag(0);
    case kFirstSetupHasParty:
        return (hash & 0xffffff00u) | (Flag(1) != 0 || Flag(2) != 0 ? 1u : 0u);
    default:
        return hash ^ (hash >> 13);
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::FakeObject(b, kThis);
    kit::VbPtr(b, kThis - kCreditsVbptrPart, 0x400, 0);  // the credits' element
    kit::VbPtr(b, kThis + 4, 0x200, 1);                  // the launch dialog's element
    kit::VbPtr(b, kSetupThis - kSetupSlot26Part + 4, 0x100, 2);
    kit::Link(b, kThis + 0xc4, kShared);
    b[kThis + 0xcc] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
    b[kFlags] = static_cast<std::uint8_t>(r.Next32());
}

struct Functions {
    MessageFn onMessage20 = &CreditsDialog_OnMessage20;
    Member3 draw = &CreditsDialog_Draw;
    Member1 onCancel = &GameLaunchDialog_OnCancel;
    Member1 onWarp = &GameLaunchDialog_OnWarp;
    Member1 onParentChanged = &GameSetupDialog_OnParentChanged;
    Member3 onTeamListChanged = &GameSetupDialog_OnTeamListChanged;
};

template <typename Fn, typename CallFn>
void Pair(test::Context& ctx, const char* name, int cases, Fn original, Fn ours, CallFn call,
          std::uint32_t mask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, &DialogEffect);
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kGfxGroup61, 0>()
        .This<kCDAudioPlay, 2>()
        .This<kScreenGroupDraw, 3>()
        .This<kCreditsViewDraw, 0>()
        .This<kRequestLeaveSession, 0>()
        .This<kSettingsReset, 0>()
        .This<kPostCommand, 2>()
        .This<kFirstSetupHasParty, 0>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kTeamLayoutKind, 0>()
        .This<kLobbySetGameType, 1>()
        .This<kOnChooseMap, 1>()
        .This<kReadControls, 0>()
        .This<kUpdateGameTypeOptions, 0>()
        .This<kUpdateControls, 0>();
    Pair(ctx, "CCreditsDialog::OnMessage20", cases, Original_CreditsDialog_OnMessage20, f.onMessage20,
         [](MessageFn fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t m0 = r.Next32(), m1 = r.Next32(), m2 = r.Next32(), m3 = r.Next32(), m4 = r.Next32();
             return fn(base + kThis, nullptr, m0, m1, m2, m3, m4);
         });
    Pair(ctx, "CCreditsDialog::Draw", cases, Original_CreditsDialog_Draw, f.draw,
         [](Member3 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t a = r.Next32(), b = r.Next32(), c = r.Next32();
             return fn(base + kThis, nullptr, a, b, c);
         });
    const auto m1 = [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); };
    Pair(ctx, "CGameLaunchDialog::OnCancel", cases, Original_GameLaunchDialog_OnCancel, f.onCancel, m1);
    Pair(ctx, "CGameLaunchDialog::OnWarp", cases, Original_GameLaunchDialog_OnWarp, f.onWarp, m1);
    Pair(ctx, "CGameSetupDialog::OnParentChanged", cases, Original_GameSetupDialog_OnParentChanged,
         f.onParentChanged,
         [](Member1 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t shown = r.Chance(1, 3) ? r.Next32() & 0xffffff00u : r.Next32();
             return fn(base + kSetupThis, nullptr, shown);
         },
         0xff);
    // The dialog at 0x100: its flag +0x3250 at 0x3350.
    Pair(ctx, "CGameSetupDialog::OnTeamListChanged", cases, Original_GameSetupDialog_OnTeamListChanged,
         f.onTeamListChanged,
         [](Member3 fn, std::uintptr_t base, test::Rng& r) {
             auto* flag = reinterpret_cast<std::uint8_t*>(base + 0x100 + 0x3250);
             *flag = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
             const std::uint32_t a = r.Next32(), b = r.Next32(), c = r.Next32();
             return fn(base + 0x100, nullptr, a, b, c);
         },
         0xff);
    Pair(ctx, "CGameSetupDialog::TeamRow", cases, Original_GameSetupDialog_TeamRow,
         Member1{&GameSetupDialog_TeamRow}, m1);
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongOnMessage20(std::uintptr_t self, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                          std::uint32_t, std::uint32_t) {
    Call2(kCDAudioPlay, g_cdAudio.address(), kCreditsTrack, kCreditsTrack);  // ignores the flag
    return (self & 0xffffff00u) | 1;
}
std::uint32_t __fastcall WrongDraw(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    Call3(kScreenGroupDraw, self - kCreditsGroupPart, a, c, b);
    Call0(kCreditsViewDraw, self - kCreditsViewPart);
    return CallSlot0(VirtualBase(self - kCreditsVbptrPart), kInvalidateSlot);
}
std::uint32_t __fastcall WrongOnCancel(std::uintptr_t self, void*, std::uint32_t) {
    Call0(kRequestLeaveSession, As<GameLaunchDialogFields>(self)->shared_data);
    return Call2(kPostCommand, VirtualBase(self + 4), kResultBack, 0);
}
std::uint32_t __fastcall WrongOnWarp(std::uintptr_t self, void*, std::uint32_t) {
    const std::uint32_t hosts = Call0(kFirstSetupHasParty, g_gameSettings.address());
    if (static_cast<std::uint8_t>(hosts) == 0) {
        return hosts;
    }
    const std::uint32_t sharedData = As<GameLaunchDialogFields>(self)->shared_data;
    const std::uint32_t kind = Call0(kTeamLayoutKind, g_gameSettings.address());  // outside the lock
    std::uint32_t lock = 0;
    Call1(kLockConstruct, Address(&lock), Call0(kGetLock, sharedData));
    Call1(kLobbySetGameType, As<MenuSharedDataFields>(sharedData)->lobby_manager, kind);
    return Call0(kLockDestroy, Address(&lock));
}
std::uint32_t __fastcall WrongOnParentChanged(std::uintptr_t self, void*, std::uint32_t shown) {
    if (shown == 0) {  // the whole dword
        return 0;
    }
    const std::uintptr_t dialog = self - kSetupSlot26Part;
    return Call1(kOnChooseMap, dialog, static_cast<std::uint32_t>(VirtualBase(dialog + 4)));
}
std::uint32_t __fastcall WrongOnTeamListChanged(std::uintptr_t self, void*, std::uint32_t, std::uint32_t,
                                                std::uint32_t) {
    Call0(kReadControls, self);
    Call0(kUpdateGameTypeOptions, self);
    return Call0(kUpdateControls, self);
}

}  // namespace

S3RE_TEST(MenuDialogMembers_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(MenuDialogMembers_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 6; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.onMessage20 = &WrongOnMessage20; break;
        case 1: wrong.draw = &WrongDraw; break;
        case 2: wrong.onCancel = &WrongOnCancel; break;
        case 3: wrong.onWarp = &WrongOnWarp; break;
        case 4: wrong.onParentChanged = &WrongOnParentChanged; break;
        default: wrong.onTeamListChanged = &WrongOnTeamListChanged; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
