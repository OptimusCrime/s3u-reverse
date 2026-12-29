// Menus::priv::CGameLaunchDialog::CheckLobbyConnection (0x00490f30;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall, no arguments, called by
// OnIdle; EAX unused by the caller (ours leaves 0).
//
//   setup = {0, 0, 0} (0x5dc810); CLock(shared->GetLock()) (0x4672d0,
//   0x60da00; EH state 0). Unless the shared data's lobby flag (+0x15c) is
//   clear, loops while the lobby (shared +0x164) hands out a player setup
//   (Lobby_sub_452510(&setup), false: done) until one has NetPlayer
//   (0x49fbb0) 6 and a non-zero member 4 (0x618250). Then: the lobby
//   connection is gone:
//   - message = string(string(string(TextAddress(0x900a7)))) (the inlined
//     null check, assign, copy constructor 0x4078a0 and assign 0x401d60),
//     CDrawThread::ShowMessageBox(+0xc0)(&message, 1) 0x496d50, then the
//     message's erase(0, npos) and _Tidy(true) (its inlined destructor);
//   - a second CLock on the same lock (state 6), DisconnectFromLobby
//     0x467890, RequestLeaveSession 0x4672e0;
//   - two strings built the same way from "" (0x7a7868),
//     GameConfig::SetLobbyLogin(0, &name, &password, 0) 0x412380 (probably
//     forgets the stored login), both destroyed;
//   - the element (vbptr +4) PostCommand(13, 0) 0x416140; ~CLock.
//   ~CLock.
// The strings' allocator bytes are an uninitialized byte of the original's
// frame; ours use 0 (docs/reimplementation_notes.md, "Uninitialized stack
// data in general"): the strings are locals, the byte is copied between
// them and never read, so nothing observable depends on it.
// Unwinding (funcinfo 0x67a040, 17 states): reproduced as a table (state ->
// parent, action): the locks' ~CLock 0x60da20, the strings' _Tidy_free
// 0x401d20 or ~string 0x401b60, in the original's order.

#include "game/net/lobby_group_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_status.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void*);
// framework/game_config_lobby.cpp
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kSetupClear = 0x005dc810;      // LobbyClient::CStatusMessage::CStatusMessage_empty (ours)

constexpr std::uint32_t kLobbyLostText = 0x900a7;  // raw-ok: a text id, not an offset
constexpr std::uint32_t kTextAnyLanguage = 0xffffffffu;
constexpr std::uint32_t kNetPlayerLost = 6;
constexpr std::uint32_t kCommandLobbyLost = 13;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copy constructor

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
lobby::StatusMessage* Addr(lobby::StatusMessage* p) { return p; }

// The locals (the original's frame slots).
struct Frame {
    framework::CLock lock2;       // ebp-0x70
    framework::CLock lock1;       // ebp-0x6c
    lobby::StatusMessage status;  // ebp-0x68
    String message;            // ebp-0x5c
    String password;           // ebp-0x4c (G)
    String name;               // ebp-0x3c (D)
    String text;               // ebp-0x2c (B, E)
    String copy;               // ebp-0x1c (C, F)
};

// The unwind map 0x67a040: parent and action per state.
enum class Undo { kLock1, kLock2, kTidyFree, kDestroy };
struct UnwindEntry {
    int parent;
    Undo action;
    String Frame::*string;
};
constexpr UnwindEntry kUnwind[17] = {
    {-1, Undo::kLock1, nullptr},              // 0
    {0, Undo::kTidyFree, &Frame::message},    // 1
    {1, Undo::kTidyFree, &Frame::text},       // 2
    {2, Undo::kTidyFree, &Frame::copy},       // 3
    {0, Undo::kDestroy, &Frame::message},     // 4
    {0, Undo::kTidyFree, &Frame::message},    // 5
    {0, Undo::kLock2, nullptr},               // 6
    {6, Undo::kTidyFree, &Frame::name},       // 7
    {7, Undo::kTidyFree, &Frame::text},       // 8
    {8, Undo::kTidyFree, &Frame::copy},       // 9
    {6, Undo::kDestroy, &Frame::name},        // 10
    {10, Undo::kTidyFree, &Frame::password},  // 11
    {11, Undo::kTidyFree, &Frame::text},      // 12
    {12, Undo::kTidyFree, &Frame::copy},      // 13
    {10, Undo::kDestroy, &Frame::password},   // 14
    {10, Undo::kTidyFree, &Frame::password},  // 15
    {6, Undo::kTidyFree, &Frame::name},       // 16
};

void Unwind(Frame& frame, int state) {
    for (int s = state; s >= 0; s = kUnwind[s].parent) {
        switch (kUnwind[s].action) {
        case Undo::kLock1:
            frame.lock1.Unlock();
            break;
        case Undo::kLock2:
            frame.lock2.Unlock();
            break;
        case Undo::kTidyFree:
            (frame.*kUnwind[s].string).TidyFree();
            break;
        case Undo::kDestroy:
            (frame.*kUnwind[s].string).Destroy();
            break;
        }
    }
}

// The inlined string(string(string(chars))) into `target` (already empty):
// with chars, `text` = chars, `copy` = text (state `copyState`), target =
// copy (state copyState + 1), both temporaries destroyed.
void BuildString(String* target, String* text, String* copy, const char* chars, const std::uint8_t* allocator,
                 volatile int& state, int copyState) {
    if (chars == nullptr) {
        return;
    }
    text->allocator = *allocator;
    msvc6::String_Tidy(text, nullptr, 0);
    msvc6::String_AssignChars(text, nullptr, chars, msvc6::detail::Length(chars));
    state = copyState;
    msvc6::String_FromSubstr(copy, nullptr, text, 0, kAll, allocator);
    state = copyState + 1;
    msvc6::String_AssignSubstr(target, nullptr, copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(copy, nullptr, 1);
    msvc6::String_Tidy(text, nullptr, 1);
}

void EmptyString(String* target, const std::uint8_t* allocator) {
    target->allocator = *allocator;
    msvc6::String_Tidy(target, nullptr, 0);
}

}  // namespace

void __fastcall CGameLaunchDialog_CheckLobbyConnection(CGameLaunchDialog* self, void* edx);
using CheckLobbyConnectionFn = decltype(&CGameLaunchDialog_CheckLobbyConnection);

S3RE_HOOK(0x00490f30, CGameLaunchDialog_CheckLobbyConnection, decltype(&CGameLaunchDialog_CheckLobbyConnection),
          Original_CGameLaunchDialog_CheckLobbyConnection, CGameLaunchDialog_CheckLobbyConnection);

// Purpose: While the game launch screen waits for a lobby game, notices
// that the lobby server connection was lost: tells the player, leaves the
// lobby and the session, forgets the stored lobby login and ends the
// screen.
void __fastcall CGameLaunchDialog_CheckLobbyConnection(CGameLaunchDialog* self, void*) {
    Frame frame;
    const std::uint8_t allocator = 0;  // the original's uninitialized byte (see the header)
    volatile int state = -1;
    S3RE_TRY {
        S3RE_CALL(kSetupClear, LobbyClient_CStatusMessage_ConstructEmpty)(&frame.status, nullptr);
        frame.lock1.Lock(self->shared->GetLock());
        state = 0;
        if (self->shared->online == 0) {
            S3RE_LEAVE;
        }
        for (;;) {  // 0x490f85
            if ((self->shared->lobby_manager->TakeStatusMessage(&frame.status) & 0xff) == 0) {
                S3RE_LEAVE;
            }
            if (frame.status.GetKind() == kNetPlayerLost &&
                frame.status.GetValue() != 0) {
                break;
            }
        }
        // 0x490fbe: the message.
        const auto* lost = self->graphics->TextAddress(kLobbyLostText, kTextAnyLanguage);
        EmptyString(&frame.message, &allocator);
        state = 1;
        BuildString(&frame.message, &frame.text, &frame.copy, lost, &allocator, state, 2);
        state = 4;
        self->draw_thread->ShowMessageBox(&frame.message, 1);
        state = 5;
        msvc6::String_Erase(&frame.message, nullptr, 0, msvc6::detail::Npos());
        state = 0;
        msvc6::String_Tidy(&frame.message, nullptr, 1);
        // 0x4910ad: leave the lobby.
        frame.lock2.Lock(self->shared->GetLock());
        state = 6;
        self->shared->DisconnectFromLobby();
        self->shared->RequestLeaveSession();
        EmptyString(&frame.name, &allocator);
        state = 7;
        BuildString(&frame.name, &frame.text, &frame.copy, texts::kEmpty.c_str(), &allocator, state, 8);
        EmptyString(&frame.password, &allocator);
        state = 11;
        BuildString(&frame.password, &frame.text, &frame.copy, texts::kEmpty.c_str(), &allocator, state, 12);
        state = 14;
        g_config.get().SetLobbyLogin(0, &frame.password, &frame.name, 0);
        state = 15;
        msvc6::String_Erase(&frame.password, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.password, nullptr, 1);
        state = 16;
        msvc6::String_Erase(&frame.name, nullptr, 0, msvc6::detail::Npos());
        state = 6;
        msvc6::String_Tidy(&frame.name, nullptr, 1);
        self->Element()->PostCommand(kCommandLobbyLost, 0);
        state = 0;
        frame.lock2.Unlock();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(frame, state);
        } else if (state == 0) {  // 0x4912ad
            state = -1;
            frame.lock1.Unlock();
        }
    } S3RE_END;
}

}  // namespace s3re::game
