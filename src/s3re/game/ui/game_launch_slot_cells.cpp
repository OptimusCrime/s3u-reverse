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
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_game_update.cpp
// ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(s3re::game::DirkPlayer* self, void*);
// framework/framework_small.cpp
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/lobby_group.cpp
void __fastcall LobbyClient_CGroup_Destroy(s3re::game::lobby::Group* self, void*);
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_launch_player_row.cpp
// ui/game_settings_counts.cpp

namespace {

using msvc6::String;
using namespace ui::dialog;

S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);      // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);       // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kSetupDestroy = S3RE_CODE(0x0049ec80, DirkPlayer_Destruct);      // Dirk::CPlayer::~CPlayer

constexpr std::int32_t kNetStateLaunch = 4;
constexpr std::int32_t kNetStateLaunchReady = 5;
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

// The original's locals: the CGroup (+0x158), the lock (+0x28 / +0x18), the
// temporary group or the setup (+0x3c), the strings (+0x4, +0x14 / +0x1c,
// +0x2c).
struct Frame {
    msvc6::ObjectBytes<lobby::Group> group;
    framework::CLock lock{};
    union {
        msvc6::ObjectBytes<lobby::Group> current;  // the temporary group
        DirkPlayer setup;      // later the row's player
    };
    String text;
    String chars;
    String copy;
};

enum Slot : std::uint8_t { kGroup, kLock, kCurrent, kSetup, kText, kChars, kCopy };
struct FrameUnwind {
    int toState;
    Slot slot;
    StringUndo undo;  // for the strings
};

void UndoSlot(Frame& frame, const FrameUnwind& entry) {
    switch (entry.slot) {
        case kGroup: frame.group->Destroy(); break;
        case kLock: frame.lock.Unlock(); break;
        case kCurrent: frame.current->Destroy(); break;
        case kSetup: frame.setup.Destruct(); break;
        case kText: Undo(frame.text, entry.undo); break;
        case kChars: Undo(frame.chars, entry.undo); break;
        case kCopy: Undo(frame.copy, entry.undo); break;
    }
}

template <std::size_t N>
void UnwindFrame(Frame& frame, int state, const FrameUnwind (&map)[N]) {
    while (state >= 0) {
        UndoSlot(frame, map[state]);
        state = map[state].toState;
    }
}

// The common part of the two maps (states 0..18 / 0..23 differ only after 3).
constexpr StringUndo kDestroy = StringUndo::kDestroy;
constexpr StringUndo kTidyFree = StringUndo::kTidyFree;
constexpr FrameUnwind kRemoveUnwind[] = {
    {-1, kGroup}, {0, kLock}, {1, kCurrent}, {0, kSetup},
    {3, kText, kTidyFree}, {4, kChars, kTidyFree}, {5, kCopy, kTidyFree},          // 4..6
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 7, 8
    {3, kText, kTidyFree}, {9, kChars, kTidyFree}, {10, kCopy, kTidyFree},         // 9..11
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 12, 13
    {3, kText, kTidyFree}, {14, kChars, kTidyFree}, {15, kCopy, kTidyFree},        // 14..16
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 17, 18
    {3, kText, kTidyFree}, {19, kChars, kTidyFree}, {20, kCopy, kTidyFree},        // 19..21
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 22, 23
    {3, kLock}, {24, kChars, kDestroy}, {24, kChars, kTidyFree},           // 24..26
};
constexpr FrameUnwind kCloseUnwind[] = {
    {-1, kGroup}, {0, kLock}, {1, kCurrent}, {0, kSetup},
    {3, kText, kTidyFree}, {4, kChars, kTidyFree}, {5, kCopy, kTidyFree},          // 4..6
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 7, 8
    {3, kText, kTidyFree}, {9, kChars, kTidyFree}, {10, kCopy, kTidyFree},         // 9..11
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 12, 13
    {3, kText, kTidyFree}, {14, kChars, kTidyFree}, {15, kCopy, kTidyFree},        // 14..16
    {3, kText, kDestroy}, {3, kText, kTidyFree},                                         // 17, 18
    {3, kLock}, {19, kText, kDestroy}, {19, kText, kTidyFree},             // 19..21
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
std::uint32_t ShowTextMessage(CGameLaunchDialog* self, Frame& frame, volatile int& state, std::uint32_t textId,
                              std::uint32_t buttons, int first, const MessageStyle& style) {
    const char* const text =
        self->graphics->TextAddress(textId, kAnyVariant);
    frame.text.allocator = 0;
    msvc6::String_Tidy(&frame.text, nullptr, 0);
    state = first;
    if (text != nullptr) {
        frame.chars.allocator = 0;
        msvc6::String_Tidy(&frame.chars, nullptr, 0);
        msvc6::String_AssignChars(&frame.chars, nullptr, text, msvc6::detail::Length(text));
        if (style.copyByAssign) {
            frame.copy.allocator = 0;
            state = first + 1;
            msvc6::String_Tidy(&frame.copy, nullptr, 0);
            msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll);
        } else {
            state = first + 1;
            const std::uint8_t frameByte = 0;
            frame.copy.FromSubstr(&frame.chars, 0, kAll,
                     &frameByte);
        }
        state = first + 2;
        msvc6::String_AssignSubstr(&frame.text, nullptr, &frame.copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.copy, nullptr, 1);
        msvc6::String_Tidy(&frame.chars, nullptr, 1);
    }
    state = first + 3;
    const std::uint32_t answer = self->draw_thread->ShowMessageBox(
        &frame.text, buttons);
    state = first + 4;
    if (style.inlineErase) {
        msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
    } else {
        frame.text.Erase(0, msvc6::detail::Npos());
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

void SetPlayerType(CGameLaunchDialog* self, std::uint32_t row, std::uint32_t type) {
    g_gameSettings.get().SetPlayerType(self->PlayerIdForRow(row), type);
}

// The common start: the group, the lobby flag; false when the handler does
// nothing more (the group then destroyed). States 0..2.
bool Begin(CGameLaunchDialog* self, Frame& frame, volatile int& state, bool& inLobby) {
    frame.group->Construct();
    state = 0;
    if (static_cast<std::uint8_t>(
            g_gameSettings.get().FirstSetupHasParty()) == 0) {
        return false;
    }
    frame.lock.Lock(self->shared->GetLock());
    state = 1;
    inLobby = self->shared->online != 0;
    const std::int32_t netState = self->shared->net_state;
    if (inLobby) {
        const lobby::Group* const current = self->shared->lobby_manager->GetStateGroup(frame.current.get(), 0);
        state = 2;
        frame.group->Assign(current);
        state = 1;
        frame.current->Destroy();
    }
    state = 0;
    frame.lock.Unlock();
    if (netState != kNetStateLaunch && netState != kNetStateLaunchReady) {
        return false;
    }
    return !inLobby ||
           frame.group->IsValid();
}

// The setup of the row's player (state 3); true for the local player.
bool CopySetup(CGameLaunchDialog* self, Frame& frame, volatile int& state, std::uint32_t row) {
    frame.setup.CopyConstruct(g_gameSettings.get().PlayerSetup(self->PlayerIdForRow(row)));
    state = 3;
    const std::uint32_t local =
        g_gameSettings.get().LocalPlayerId();
    return frame.setup.PlayerId() == local;
}

// In the lobby: the lobby's description of the game updated (under the
// lock; states lockState .. lockState + 2).
void UpdateLobby(CGameLaunchDialog* self, Frame& frame, volatile int& state, bool inLobby, int lockState,
                 bool inlineErase) {
    frame.lock.Lock(self->shared->GetLock());
    state = lockState;
    if (inLobby) {
        String* name = inlineErase ? &frame.text : &frame.chars;
        const msvc6::String* const map = g_gameSettings.get().MapName(name);
        state = lockState + 1;
        // The whole register is passed on, as in the original; only its low byte is defined.
        const std::uint32_t ladder = g_gameSettings->Option2A();
        const std::uint32_t teams = g_gameSettings.get().TeamCount();
        const std::uint32_t computers =
            g_gameSettings.get().ComputerPlayerCount();
        const std::uint32_t humans =
            g_gameSettings.get().HumanPlayerCount();
        self->shared->lobby_manager->UpdateGameGroup(map, humans, computers, teams, ladder);
        state = lockState + 2;
        if (inlineErase) {
            msvc6::detail::Erase(name, 0, msvc6::detail::Npos());
        } else {
            name->Erase(0, msvc6::detail::Npos());
        }
        msvc6::String_Tidy(name, nullptr, 1);
    }
    state = 3;
    frame.lock.Unlock();
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_OnRemovePlayerCell(CGameLaunchDialog* self, void* edx, std::uintptr_t column,
                                                              std::uint32_t row, std::uint32_t unused);
std::uint32_t __fastcall CGameLaunchDialog_OnCloseSlotCell(CGameLaunchDialog* self, void* edx, std::uintptr_t column,
                                                           std::uint32_t row, std::uint32_t unused);
using CellFn = decltype(&CGameLaunchDialog_OnRemovePlayerCell);

S3RE_HOOK(0x0048c8b0, CGameLaunchDialog_OnRemovePlayerCell, CellFn, Original_CGameLaunchDialog_OnRemovePlayerCell,
          CGameLaunchDialog_OnRemovePlayerCell);
S3RE_HOOK(0x0048cfd0, CGameLaunchDialog_OnCloseSlotCell, decltype(&CGameLaunchDialog_OnCloseSlotCell), Original_CGameLaunchDialog_OnCloseSlotCell,
          CGameLaunchDialog_OnCloseSlotCell);

// Purpose: The host clicked the "remove player" cell of a player row:
// opens the slot of a computer player, or kicks a human player after a
// confirmation (not oneself; in a ladder game or an economic war an open
// slot cannot be given a computer player), then tells the lobby.
std::uint32_t __fastcall CGameLaunchDialog_OnRemovePlayerCell(CGameLaunchDialog* self, void*, std::uintptr_t,
                                                              std::uint32_t row, std::uint32_t) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    S3RE_TRY {
        bool inLobby = false;
        if (Begin(self, frame, state, inLobby)) {
            if (CopySetup(self, frame, state, row)) {
                ShowTextMessage(self, frame, state, kTextSelfKick, kButtonsOk, 4, {true, false, true, false});
            } else {
                const std::uint32_t type = frame.setup.Type();
                if (type == kTypeOpen) {
                    if (g_gameSettings.get().Option2A() != 0) {
                        ShowTextMessage(self, frame, state, kTextLadder, kButtonsOk, 9, {false, false, true, true});
                    } else if (g_gameSettings.get().GoodsObjective() != 0) {
                        ShowTextMessage(self, frame, state, kTextEconomicWar, kButtonsOk, 14,
                                        {false, false, false, true});
                    } else {
                        SetPlayerType(self, row, kTypeComputer);
                    }
                } else if (frame.setup.Type() == kTypeComputer) {
                    if (static_cast<std::uint8_t>(frame.setup.Byte60()) == 0) {
                        SetPlayerType(self, row, kTypeOpen);
                    }
                } else if (frame.setup.Type() == kTypeHuman) {
                    const bool yes = ShowTextMessage(self, frame, state, kTextConfirmKick, kButtonsYesNo, 19,
                                                     {false, false, false, true}) == kAnswerYes;
                    if (yes) {
                        SetPlayerType(self, row, kTypeOpen);
                    }
                }
                UpdateLobby(self, frame, state, inLobby, 24, false);
            }
            state = 0;
            frame.setup.Destruct();
        }
        state = -1;
        frame.group->Destroy();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(frame, state, kRemoveUnwind);
        }
    } S3RE_END;
    return 0;
}

// Purpose: The host clicked the "close slot" cell of a player row: closes
// the slot (a human player after a confirmation) or opens a closed one
// (not oneself, not in a ladder game), then tells the lobby.
std::uint32_t __fastcall CGameLaunchDialog_OnCloseSlotCell(CGameLaunchDialog* self, void*, std::uintptr_t,
                                                           std::uint32_t row, std::uint32_t) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    S3RE_TRY {
        bool inLobby = false;
        if (Begin(self, frame, state, inLobby)) {
            if (CopySetup(self, frame, state, row)) {
                ShowTextMessage(self, frame, state, kTextSelfKick, kButtonsOk, 4, {true, true, false, false});
            } else if (g_gameSettings.get().Option2A() != 0) {
                ShowTextMessage(self, frame, state, kTextLadder, kButtonsOk, 9, {false, false, true, false});
            } else {
                if (frame.setup.Type() == kTypeClosed) {
                    SetPlayerType(self, row, kTypeOpen);
                } else if (frame.setup.Type() == kTypeHuman) {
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
            frame.setup.Destruct();
        }
        state = -1;
        frame.group->Destroy();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(frame, state, kCloseUnwind);
        }
    } S3RE_END;
    return 0;
}

}  // namespace s3re::game
