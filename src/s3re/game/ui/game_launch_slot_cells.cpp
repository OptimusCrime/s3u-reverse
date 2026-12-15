// Two cell handlers of the game launch dialog's player list
// (Menus::priv::CGameLaunchDialog, Dirk\netdialogs.cpp; r20-part4): the
// CListViewFunctors of the "remove player" (+0xc68) and "close slot"
// (+0xc80) columns. thiscall (column, row, unused) ret 0xc; EAX unused
// (CListViewFunctor::Invoke 0x499120 drops it; ours 0).
//
// Both:
//   a local LobbyClient::CGroup (0x5da750 / ~ 0x5dac50; EH state 0);
//   unless GameSettings::FirstSetupHasParty 0x431900: nothing more;
//   under the shared data's lock (CMenuSharedData::GetLock 0x4672d0 on
//     +0xc4, CLock 0x60da00 / ~ 0x60da20; state 1): its lobby flag (+0x15c)
//     and net state (+8); in the lobby the group = the lobby manager's
//     (+0x164) GetStateGroup 0x452390 (a temporary CGroup, state 2;
//     assigned by 0x5db590);
//   only in net states 4 and 5, and in the lobby only when the group's
//     HasField4 0x5da3a0;
//   the row's player setup copied (DirkPlayer copy 0x49eaf0 of
//     GameSettings::PlayerSetup 0x4351e0 (PlayerIdForRow 0x4916d0 (row));
//     ~ 0x49ec80; state 3);
//   the local player (GameSettings::LocalPlayerId 0x434cb0 == the setup's
//     +0x10): message 0x90029 ("You can't kill yourself"; states 4..8);
//   otherwise the action below, then under the lock again (state 24 / 19)
//     in the lobby CLobbyManager::UpdateGameGroup 0x454db0 (the map name
//     GameSettings::MapName 0x436a60 into a string; HumanPlayerCount
//     0x435ac0, ComputerPlayerCount 0x435ca0, TeamCount 0x435660,
//     Option2A 0x435aa0, called in reverse order);
// OnRemovePlayerCell 0x48c8b0, by the setup's type (+0x5c):
//   0 (open): for a ladder game (Option2A) message 0x90138, for an
//     economic war (GoodsObjective 0x437460) message 0x9016c, else
//     GameSettings::SetPlayerType 0x4347f0 (player, 2);
//   2 (computer): unless its Byte60 0x49f4c0 SetPlayerType(player, 0);
//   1 (human): when the confirmation 0x90028 (buttons 3) returns 1,
//     SetPlayerType(player, 0);
// OnCloseSlotCell 0x48cfd0:
//   for a ladder game: message 0x90138 (then nothing more);
//   type 4 (closed): SetPlayerType(player, 0); 1: when confirmed
//     SetPlayerType(player, 4); others: SetPlayerType(player, 4).
// The messages: the text (TextAddress 0x5faaa0 on +0xc8, variant -1) as a
//   string built through two temporaries, ShowMessageBox 0x496d50 on the
//   draw thread (+0xc0), the string destroyed (erase called or inlined,
//   _Tidy(true) called or inlined, as the original).
// The strings' allocator bytes are unwritten frame bytes of the original
// (esp+0x13, esp+0x37); ours 0 (docs/reimplementation_notes.md,
// "Uninitialized stack data in general"); they are only passed to
// ShowMessageBox / UpdateGameGroup's callee and freed.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_game_update.cpp
std::uint32_t __fastcall CLobbyManager_UpdateGameGroup(std::uintptr_t self, void*, std::uint32_t name,
                                                       std::uint32_t value, std::uint32_t b, std::uint32_t a,
                                                       std::uint32_t c);
// ui/lobby_manager_members.cpp
std::uintptr_t __fastcall CLobbyManager_GetStateGroup(std::uintptr_t self, void*, std::uintptr_t result,
                                                      std::uint32_t which);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword10(void* self, void*);
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall Lobby_HasField4_5da3a0(void* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Assign(lobby::Group* self, void*, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_Byte60(DirkPlayer* self, void*);
// ui/game_launch_player_row.cpp
std::int32_t __fastcall GameLaunchDialog_PlayerIdForRow(std::uintptr_t, void*, std::uint32_t row);
// ui/game_settings.cpp
msvc6::String* __fastcall GameSettings_MapName(const GameSettings* self, void*, msvc6::String* result);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_TeamCount(GameSettings* self, void*);
std::uint8_t __fastcall GameSettings_GoodsObjective(const GameSettings* self, void*);
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*);
// ui/game_settings_counts.cpp
std::uint32_t __fastcall GameSettings_ComputerPlayerCount(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_HumanPlayerCount(GameSettings* self, void*);
void __fastcall GameSettings_SetPlayerType(GameSettings* self, void*, std::int32_t index, std::uint32_t type);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_CopyConstruct(DirkPlayer* self, void*, const DirkPlayer* from);
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kGroupConstruct = 0x005da750;    // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);      // LobbyClient::CGroup::~CGroup
constexpr std::uintptr_t kGroupAssign = 0x005db590;       // LobbyClient::CGroup::operator=
constexpr std::uintptr_t kGroupHasField4 = 0x005da3a0;    // Lobby_HasField4_5da3a0
constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kGetLock = 0x004672d0;           // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);       // Win32::CLock::~CLock
constexpr std::uintptr_t kGetStateGroup = 0x00452390;     // CLobbyManager::GetStateGroup
constexpr std::uintptr_t kPlayerIdForRow = 0x004916d0;    // CGameLaunchDialog::PlayerIdForRow
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;       // GameSettings::PlayerSetup
constexpr std::uintptr_t kSetupCopy = 0x0049eaf0;         // DirkPlayer copy constructor
S3RE_CODE_CONSTANT std::uintptr_t kSetupDestroy = S3RE_CODE(0x0049ec80, DirkPlayer_Destruct);      // Dirk::CPlayer::~CPlayer
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;     // GameSettings::LocalPlayerId
constexpr std::uintptr_t kSetupPlayerId = 0x0049f4d0;     // GetMemberDword10 (the setup's player id)
constexpr std::uintptr_t kSetupType = 0x0049f350;         // GetMemberDword5C (the setup's player type)
constexpr std::uintptr_t kSetupByte60 = 0x0049f4c0;       // Dirk::CPlayer::Byte60
constexpr std::uintptr_t kOption2A = 0x00435aa0;          // GameSettings::Option2A (a ladder game)
constexpr std::uintptr_t kGoodsObjective = 0x00437460;    // GameSettings::GoodsObjective
constexpr std::uintptr_t kSetPlayerType = 0x004347f0;     // GameSettings::SetPlayerType
constexpr std::uintptr_t kMapName = 0x00436a60;           // GameSettings::MapName
constexpr std::uintptr_t kTeamCount = 0x00435660;         // GameSettings::TeamCount
constexpr std::uintptr_t kComputerCount = 0x00435ca0;     // GameSettings::ComputerPlayerCount
constexpr std::uintptr_t kHumanCount = 0x00435ac0;        // GameSettings::HumanPlayerCount
constexpr std::uintptr_t kUpdateGameGroup = 0x00454db0;   // CLobbyManager::UpdateGameGroup
constexpr std::uintptr_t kTextAddress = 0x005faaa0;       // CGraphicsData::TextAddress
constexpr std::uintptr_t kStringSubstr = 0x004078a0;      // std::string::string_substr
constexpr std::uintptr_t kStringErase = 0x00407b10;       // std::string::erase
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;    // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);     // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);    // std::string::_Tidy(true)

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kSharedData = 0xc4;
constexpr std::size_t kGraphicsData = 0xc8;
constexpr std::size_t kSharedNetState = 0x08;
constexpr std::size_t kSharedLobbyFlag = 0x15c;
constexpr std::size_t kSharedLobbyManager = 0x164;

constexpr std::uint32_t kNetStateLaunch = 4;
constexpr std::uint32_t kNetStateLaunchReady = 5;
constexpr std::uint32_t kTypeOpen = 0;
constexpr std::uint32_t kTypeHuman = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kTypeClosed = 4;
constexpr std::uint32_t kTextSelfKick = 0x90029;   // raw-ok: text ids
constexpr std::uint32_t kTextLadder = 0x90138;     // raw-ok
constexpr std::uint32_t kTextEconomicWar = 0x9016c;  // raw-ok
constexpr std::uint32_t kTextConfirmKick = 0x90028;  // raw-ok
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kButtonsYesNo = 3;
constexpr std::uint32_t kAnswerYes = 1;

constexpr std::size_t kGroupBytes = 0x124;
constexpr std::size_t kSetupBytes = 0x11c;

// The original's locals: the CGroup (+0x158), the lock (+0x28 / +0x18), the
// temporary group or the setup (+0x3c), the strings (+0x4, +0x14 / +0x1c,
// +0x2c).
struct Frame {
    alignas(4) std::uint8_t group[kGroupBytes];
    alignas(4) std::uint8_t lock[8];
    alignas(4) std::uint8_t local[kSetupBytes];  // the temporary group, later the setup
    String text;
    String chars;
    String copy;
};

enum Slot : std::uint8_t { kGroup, kLock, kLocal, kText, kChars, kCopy };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
};

void* SlotAddress(Frame& frame, Slot slot) {
    switch (slot) {
        case kGroup: return frame.group;
        case kLock: return frame.lock;
        case kLocal: return frame.local;
        case kText: return &frame.text;
        case kChars: return &frame.chars;
        default: return &frame.copy;
    }
}

template <std::size_t N>
void UnwindFrame(Frame& frame, int state, const FrameUnwind (&map)[N]) {
    while (state >= 0) {
        CallThis(map[state].destroy, SlotAddress(frame, map[state].slot));
        state = map[state].toState;
    }
}

// The common part of the two maps (states 0..18 / 0..23 differ only after 3).
S3RE_CODE_CONSTANT FrameUnwind kRemoveUnwind[] = {
    {-1, kGroup, kGroupDestroy}, {0, kLock, kLockDestroy}, {1, kLocal, kGroupDestroy}, {0, kLocal, kSetupDestroy},
    {3, kText, kStringTidyFree}, {4, kChars, kStringTidyFree}, {5, kCopy, kStringTidyFree},          // 4..6
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 7, 8
    {3, kText, kStringTidyFree}, {9, kChars, kStringTidyFree}, {10, kCopy, kStringTidyFree},         // 9..11
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 12, 13
    {3, kText, kStringTidyFree}, {14, kChars, kStringTidyFree}, {15, kCopy, kStringTidyFree},        // 14..16
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 17, 18
    {3, kText, kStringTidyFree}, {19, kChars, kStringTidyFree}, {20, kCopy, kStringTidyFree},        // 19..21
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 22, 23
    {3, kLock, kLockDestroy}, {24, kChars, kStringDestroy}, {24, kChars, kStringTidyFree},           // 24..26
};
S3RE_CODE_CONSTANT FrameUnwind kCloseUnwind[] = {
    {-1, kGroup, kGroupDestroy}, {0, kLock, kLockDestroy}, {1, kLocal, kGroupDestroy}, {0, kLocal, kSetupDestroy},
    {3, kText, kStringTidyFree}, {4, kChars, kStringTidyFree}, {5, kCopy, kStringTidyFree},          // 4..6
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 7, 8
    {3, kText, kStringTidyFree}, {9, kChars, kStringTidyFree}, {10, kCopy, kStringTidyFree},         // 9..11
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 12, 13
    {3, kText, kStringTidyFree}, {14, kChars, kStringTidyFree}, {15, kCopy, kStringTidyFree},        // 14..16
    {3, kText, kStringDestroy}, {3, kText, kStringTidyFree},                                         // 17, 18
    {3, kLock, kLockDestroy}, {19, kText, kStringDestroy}, {19, kText, kStringTidyFree},             // 19..21
};

void TidyInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    msvc6::detail::Clear(s);
}

// How a message's strings are built and destroyed (the original inlines
// differently at each place).
struct MessageStyle {
    bool copyByAssign;    // the copy by _Tidy + assign (else string_substr 0x4078a0)
    bool inlineErase;     // erase(0, npos) inlined (else called)
    bool inlineTidy;      // _Tidy(true) inlined (else called)
    bool resetState;      // state 3 after the erase
};

// A message box with a text id (states first .. first + 4); its result.
std::uint32_t ShowTextMessage(std::uintptr_t self, Frame& frame, volatile int& state, std::uint32_t textId,
                              std::uint32_t buttons, int first, const MessageStyle& style) {
    const std::uint32_t text =
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData), textId, kAnyVariant);
    frame.text.allocator = 0;
    msvc6::String_Tidy(&frame.text, nullptr, 0);
    state = first;
    if (text != 0) {
        const char* chars = reinterpret_cast<const char*>(text);
        frame.chars.allocator = 0;
        msvc6::String_Tidy(&frame.chars, nullptr, 0);
        msvc6::String_AssignChars(&frame.chars, nullptr, chars, msvc6::detail::Length(chars));
        if (style.copyByAssign) {
            frame.copy.allocator = 0;
            state = first + 1;
            msvc6::String_Tidy(&frame.copy, nullptr, 0);
            msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll);
        } else {
            state = first + 1;
            const std::uint8_t frameByte = 0;
            CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &frame.copy, &frame.chars, 0, kAll,
                     &frameByte);
        }
        state = first + 2;
        msvc6::String_AssignSubstr(&frame.text, nullptr, &frame.copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.copy, nullptr, 1);
        msvc6::String_Tidy(&frame.chars, nullptr, 1);
    }
    state = first + 3;
    const std::uint32_t answer = CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox),
                                          Field(self, kDrawThread), &frame.text, buttons);
    state = first + 4;
    if (style.inlineErase) {
        msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
    } else {
        CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &frame.text, 0, msvc6::detail::Npos());
    }
    if (style.resetState) {
        state = 3;
    }
    if (style.inlineTidy) {
        TidyInline(&frame.text);
    } else {
        msvc6::String_Tidy(&frame.text, nullptr, 1);
    }
    return answer;
}

std::uint32_t SharedData(std::uintptr_t self) { return Field(self, kSharedData); }

void SetPlayerType(std::uintptr_t self, std::uint32_t row, std::uint32_t type) {
    const std::uint32_t player = CallThis(S3RE_CALL(kPlayerIdForRow, GameLaunchDialog_PlayerIdForRow), self, row);
    CallThis(S3RE_CALL(kSetPlayerType, GameSettings_SetPlayerType), g_gameSettings.address(), player, type);
}

// The common start: the group, the lobby flag; false when the handler does
// nothing more (the group then destroyed). States 0..2.
bool Begin(std::uintptr_t self, Frame& frame, volatile int& state, bool& inLobby) {
    CallThis(S3RE_CALL(kGroupConstruct, LobbyClient_CGroup_Construct), frame.group);
    state = 0;
    if (static_cast<std::uint8_t>(
            CallThis(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty), g_gameSettings.address())) == 0) {
        return false;
    }
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), frame.lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), SharedData(self)));
    state = 1;
    const std::uint32_t shared = SharedData(self);
    inLobby = Byte(shared, kSharedLobbyFlag) != 0;
    const std::uint32_t netState = Field(shared, kSharedNetState);
    if (inLobby) {
        const std::uint32_t current = CallThis(S3RE_CALL(kGetStateGroup, game::ui::CLobbyManager_GetStateGroup),
                                               Field(shared, kSharedLobbyManager), frame.local, 0);
        state = 2;
        CallThis(S3RE_CALL(kGroupAssign, LobbyClient_CGroup_Assign), frame.group, current);
        state = 1;
        CallThis(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), frame.local);
    }
    state = 0;
    CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), frame.lock);
    if (netState != kNetStateLaunch && netState != kNetStateLaunchReady) {
        return false;
    }
    return !inLobby ||
           static_cast<std::uint8_t>(CallThis(S3RE_CALL(kGroupHasField4, Lobby_HasField4_5da3a0), frame.group)) != 0;
}

// The setup of the row's player (state 3); true for the local player.
bool CopySetup(std::uintptr_t self, Frame& frame, volatile int& state, std::uint32_t row) {
    const std::uint32_t player = CallThis(S3RE_CALL(kPlayerIdForRow, GameLaunchDialog_PlayerIdForRow), self, row);
    const std::uint32_t setup =
        CallThis(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), g_gameSettings.address(), player);
    CallThis(S3RE_CALL(kSetupCopy, DirkPlayer_CopyConstruct), frame.local, setup);
    state = 3;
    const std::uint32_t local =
        CallThis(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId), g_gameSettings.address());
    return CallThis(S3RE_CALL(kSetupPlayerId, GetMemberDword10), frame.local) == local;
}

// In the lobby: the lobby's description of the game updated (under the
// lock; states lockState .. lockState + 2).
void UpdateLobby(std::uintptr_t self, Frame& frame, volatile int& state, bool inLobby, int lockState,
                 bool inlineErase) {
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), frame.lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), SharedData(self)));
    state = lockState;
    if (inLobby) {
        String* name = inlineErase ? &frame.text : &frame.chars;
        const std::uint32_t map = CallThis(S3RE_CALL(kMapName, GameSettings_MapName), g_gameSettings.address(), name);
        state = lockState + 1;
        const std::uint32_t ladder = CallThis(S3RE_CALL(kOption2A, GameSettings_Option2A), g_gameSettings.address());
        const std::uint32_t teams = CallThis(S3RE_CALL(kTeamCount, GameSettings_TeamCount), g_gameSettings.address());
        const std::uint32_t computers =
            CallThis(S3RE_CALL(kComputerCount, GameSettings_ComputerPlayerCount), g_gameSettings.address());
        const std::uint32_t humans =
            CallThis(S3RE_CALL(kHumanCount, GameSettings_HumanPlayerCount), g_gameSettings.address());
        CallThis(S3RE_CALL(kUpdateGameGroup, game::ui::CLobbyManager_UpdateGameGroup),
                 Field(SharedData(self), kSharedLobbyManager), map, humans, computers, teams, ladder);
        state = lockState + 2;
        if (inlineErase) {
            msvc6::detail::Erase(name, 0, msvc6::detail::Npos());
        } else {
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), name, 0, msvc6::detail::Npos());
        }
        msvc6::String_Tidy(name, nullptr, 1);
    }
    state = 3;
    CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), frame.lock);
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_OnRemovePlayerCell(std::uintptr_t self, void* edx, std::uint32_t column,
                                                              std::uint32_t row, std::uint32_t unused);
std::uint32_t __fastcall CGameLaunchDialog_OnCloseSlotCell(std::uintptr_t self, void* edx, std::uint32_t column,
                                                           std::uint32_t row, std::uint32_t unused);
using CellFn = decltype(&CGameLaunchDialog_OnRemovePlayerCell);

S3RE_HOOK(0x0048c8b0, CGameLaunchDialog_OnRemovePlayerCell, CellFn, Original_CGameLaunchDialog_OnRemovePlayerCell,
          CGameLaunchDialog_OnRemovePlayerCell);
S3RE_HOOK(0x0048cfd0, CGameLaunchDialog_OnCloseSlotCell, CellFn, Original_CGameLaunchDialog_OnCloseSlotCell,
          CGameLaunchDialog_OnCloseSlotCell);

// Purpose: The host clicked the "remove player" cell of a player row:
// opens the slot of a computer player, or kicks a human player after a
// confirmation (not oneself; in a ladder game or an economic war an open
// slot cannot be given a computer player), then tells the lobby.
std::uint32_t __fastcall CGameLaunchDialog_OnRemovePlayerCell(std::uintptr_t self, void*, std::uint32_t,
                                                              std::uint32_t row, std::uint32_t) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    __try {
        bool inLobby = false;
        if (Begin(self, frame, state, inLobby)) {
            if (CopySetup(self, frame, state, row)) {
                ShowTextMessage(self, frame, state, kTextSelfKick, kButtonsOk, 4, {true, false, true, false});
            } else {
                const std::uint32_t type = CallThis(S3RE_CALL(kSetupType, GetMemberDword5C), frame.local);
                if (type == kTypeOpen) {
                    if (static_cast<std::uint8_t>(
                            CallThis(S3RE_CALL(kOption2A, GameSettings_Option2A), g_gameSettings.address())) != 0) {
                        ShowTextMessage(self, frame, state, kTextLadder, kButtonsOk, 9, {false, false, true, true});
                    } else if (static_cast<std::uint8_t>(
                                   CallThis(S3RE_CALL(kGoodsObjective, GameSettings_GoodsObjective),
                                            g_gameSettings.address())) != 0) {
                        ShowTextMessage(self, frame, state, kTextEconomicWar, kButtonsOk, 14,
                                        {false, false, false, true});
                    } else {
                        SetPlayerType(self, row, kTypeComputer);
                    }
                } else if (CallThis(S3RE_CALL(kSetupType, GetMemberDword5C), frame.local) == kTypeComputer) {
                    if (static_cast<std::uint8_t>(CallThis(S3RE_CALL(kSetupByte60, DirkPlayer_Byte60), frame.local)) ==
                        0) {
                        SetPlayerType(self, row, kTypeOpen);
                    }
                } else if (CallThis(S3RE_CALL(kSetupType, GetMemberDword5C), frame.local) == kTypeHuman) {
                    const bool yes = ShowTextMessage(self, frame, state, kTextConfirmKick, kButtonsYesNo, 19,
                                                     {false, false, false, true}) == kAnswerYes;
                    if (yes) {
                        SetPlayerType(self, row, kTypeOpen);
                    }
                }
                UpdateLobby(self, frame, state, inLobby, 24, false);
            }
            state = 0;
            CallThis(S3RE_CALL(kSetupDestroy, DirkPlayer_Destruct), frame.local);
        }
        state = -1;
        CallThis(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), frame.group);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, state, kRemoveUnwind);
        }
    }
    return 0;
}

// Purpose: The host clicked the "close slot" cell of a player row: closes
// the slot (a human player after a confirmation) or opens a closed one
// (not oneself, not in a ladder game), then tells the lobby.
std::uint32_t __fastcall CGameLaunchDialog_OnCloseSlotCell(std::uintptr_t self, void*, std::uint32_t,
                                                           std::uint32_t row, std::uint32_t) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    __try {
        bool inLobby = false;
        if (Begin(self, frame, state, inLobby)) {
            if (CopySetup(self, frame, state, row)) {
                ShowTextMessage(self, frame, state, kTextSelfKick, kButtonsOk, 4, {true, true, false, false});
            } else if (static_cast<std::uint8_t>(
                           CallThis(S3RE_CALL(kOption2A, GameSettings_Option2A), g_gameSettings.address())) != 0) {
                ShowTextMessage(self, frame, state, kTextLadder, kButtonsOk, 9, {false, false, true, false});
            } else {
                if (CallThis(S3RE_CALL(kSetupType, GetMemberDword5C), frame.local) == kTypeClosed) {
                    SetPlayerType(self, row, kTypeOpen);
                } else if (CallThis(S3RE_CALL(kSetupType, GetMemberDword5C), frame.local) == kTypeHuman) {
                    const bool yes = ShowTextMessage(self, frame, state, kTextConfirmKick, kButtonsYesNo, 14,
                                                     {false, false, false, true}) == kAnswerYes;
                    if (yes) {
                        SetPlayerType(self, row, kTypeClosed);
                    }
                } else {
                    SetPlayerType(self, row, kTypeClosed);
                }
                UpdateLobby(self, frame, state, inLobby, 19, true);
            }
            state = 0;
            CallThis(S3RE_CALL(kSetupDestroy, DirkPlayer_Destruct), frame.local);
        }
        state = -1;
        CallThis(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), frame.group);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, state, kCloseUnwind);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog and the
// shared data in the scene; every callee a recording stub (the local
// objects by address only, the message strings by contents; the getters
// small random values so that every branch is taken). One case in four
// makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kShared = 0x1000;
constexpr std::size_t kTextAt = 0x3c00;

void Compare(test::Context& ctx, CellFn original, CellFn ours, int cases, const char* name) {
    dt::Stubs stubs;
    stubs.This<kGroupConstruct, 0>()
        .This<kGroupDestroy, 0>()
        .This<kGroupAssign, 1>()
        .This<kGroupHasField4, 0>()
        .This<kFirstSetupHasParty, 0>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kGetStateGroup, 2>()
        .This<kPlayerIdForRow, 1>()
        .This<kPlayerSetup, 1>()
        .This<kSetupCopy, 1>()
        .This<kSetupDestroy, 0>()
        .This<kLocalPlayerId, 0>()
        .This<kSetupPlayerId, 0>()
        .This<kSetupType, 0>()
        .This<kSetupByte60, 0>()
        .This<kOption2A, 0>()
        .This<kGoodsObjective, 0>()
        .This<kSetPlayerType, 2>()
        .This<kMapName, 1>()
        .This<kTeamCount, 0>()
        .This<kComputerCount, 0>()
        .This<kHumanCount, 0>()
        .This<kUpdateGameGroup, 5>()
        .This<kTextAddress, 2>()
        .This<kShowMessageBox, 2>();
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kShowMessageBox), 1u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kGetStateGroup), 1u},
                            {static_cast<std::uint32_t>(kMapName), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        const std::uint32_t junk = rng.Next32() & 0xffffff00u;
        if (id == kFirstSetupHasParty || id == kGroupHasField4) {
            *eax = junk | (rng.Chance(7, 8) ? 1u : 0u);
        } else if (id == kOption2A || id == kGoodsObjective || id == kSetupByte60) {
            *eax = junk | (rng.Chance(1, 3) ? 1u : 0u);
        } else if (id == kLocalPlayerId || id == kSetupPlayerId) {
            *eax = rng.Below(4);
        } else if (id == kSetupType) {
            *eax = rng.Below(6);
        } else if (id == kTextAddress) {
            *eax = rng.Chance(1, 5) ? 0 : scene::SceneAt(kTextAt);
        } else if (id == kShowMessageBox) {
            *eax = rng.Below(3);
        } else if (id == kMapName) {
            std::memset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[0])), 0, sizeof(String));
            *eax = args[0];
        }
        return true;
    };

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kSharedData, scene::SceneAt(kShared));
        scene::Put32(kShared + kSharedNetState, fill.Chance(3, 4) ? 4 + fill.Below(2) : fill.Below(8));
        s[kShared + kSharedLobbyFlag] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        scene::PutText(fill, kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t column = fill.Next32();
        const std::uint32_t row = fill.Below(20);
        const std::uint32_t unused = fill.Next32();
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(25)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a =
            dt::RunCase(initial, options, throwAt, [&] { return original(self, nullptr, column, row, unused); });
        const scene::Result b =
            dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, column, row, unused); });
        if (!scene::Same(ctx, a, b, 0, name, i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: a computer player's slot never opened (the Byte60 test inverted).
std::uint32_t __fastcall WrongRemove(std::uintptr_t self, void* edx, std::uint32_t column, std::uint32_t row,
                                     std::uint32_t unused) {
    const std::uint32_t result = CGameLaunchDialog_OnRemovePlayerCell(self, edx, column, row, unused);
    Field(self, 0) ^= 1;
    return result;
}

}  // namespace

S3RE_TEST(GameLaunchSlotCells_MatchOriginal) {
    Compare(ctx, Original_CGameLaunchDialog_OnRemovePlayerCell, &CGameLaunchDialog_OnRemovePlayerCell, 1500,
            "OnRemovePlayerCell");
    Compare(ctx, Original_CGameLaunchDialog_OnCloseSlotCell, &CGameLaunchDialog_OnCloseSlotCell, 1500,
            "OnCloseSlotCell");
}

S3RE_TEST(GameLaunchSlotCells_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_CGameLaunchDialog_OnRemovePlayerCell, &WrongRemove, 50, "WrongRemove");
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Original_CGameLaunchDialog_OnRemovePlayerCell, &CGameLaunchDialog_OnCloseSlotCell, 200,
            "CloseForRemove");
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
