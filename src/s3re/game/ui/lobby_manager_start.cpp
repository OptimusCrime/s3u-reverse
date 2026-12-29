// The lobby manager's start (Menus::priv::CLobbyManager, Dirk\LobbyManager.cpp;
// r18-part2). Thiscall; field map in lobby_manager_members.cpp and
// re/ui_classes.md.
//
//   0x00450e60 CLobbyManager::Start  (const string* playerName, value, offline)
//              ret 0xc. Called by CMenuSharedData's constructor 0x466dd0 and
//              ConnectToLobby 0x4676e0 with the player name (+0x13c of the
//              shared data) and a game-config value (0x4120a0 on 0x7a7af0):
//              - the name string +0x10 = *playerName (inlined
//                assign(x, 0, npos): the self-assignment's two erases, the
//                shared-buffer path or _Grow + copy + _Eos; behaves exactly
//                as the out-of-line assign 0x401d60 with pos 0);
//              - +0xde0 = value;
//              - offline != 0: the state +0xc = 1 and nothing else;
//              - otherwise ChangeState(1, &group, &text) 0x4520e0 with a
//                default CGroup (0x5da750; its constructor's EAX is what is
//                passed) and an empty string built from "" (0x7a7868)
//                through two empty temporaries (no allocations); then the
//                group destroyed (0x5dac50), the text erased (inlined
//                erase(0, npos): _Split 0x4020a0, memmove, _Grow(n, 0)) and
//                freed. Unwind states 0..5 (0x6379c2). EAX: no caller uses it.
//
// The local text's allocator byte comes from an uninitialized byte of the
// original's frame ([esp+13h]); the string is freed before the function
// returns and the byte is never read, so ours uses 0
// (docs/reimplementation_notes.md, allocator bytes (b)).

#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace start {
constexpr std::int32_t kPlayerName = 0x10;   // std::string
constexpr std::uint32_t kStateLobby = 1;     // state 1: the lobby (its group +0x20)

S3RE_CODE_CONSTANT std::uintptr_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);  // LobbyClient::CGroup::CGroup()
S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);    // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uintptr_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);     // CLobbyManager::ChangeState
}  // namespace start

}  // namespace

// Purpose: Starts the lobby screen for a player: remembers the player's name
// and a config value, then enters the lobby state (or, offline, only marks
// the state).
s3re::game::CLobbyManager* __fastcall CLobbyManager_Start(CLobbyManager* self, void*, const msvc6::String* playerName,
                                             std::uint32_t value, std::uint32_t offline) {
    // 0x450e7d..0x450f39: the name, an inlined assign(*playerName, 0, npos).
    msvc6::String_AssignSubstr(&self->player_name, nullptr, playerName, 0,
                               g_stringNpos.get());
    self->language = value;
    if (static_cast<std::uint8_t>(offline) != 0) {
        self->state = start::kStateLobby;  // 0x4510d9
        return self;
    }
    // 0x450f59..0x451022: an empty text (from "" through two empty temporaries).
    msvc6::String text;
    text.allocator = 0;  // the original's is an uninitialized frame byte (see the header)
    msvc6::String_Tidy(&text, nullptr, 0);
    // 0x451027..0x45105e: ChangeState(1, group, &text) with a default group.
    msvc6::ObjectBytes<lobby::Group> group;
    const game::lobby::Group* const made = group->ConstructDefault();
    self->ChangeState(start::kStateLobby, made, &text);
    group->Destroy();
    // 0x451063..0x4510d2: an inlined text.erase(0, npos), then the text freed.
    msvc6::String_Split(&text, nullptr);
    std::uint32_t count = g_stringNpos.get();
    if (text.len < count) {
        count = text.len;
    }
    if (count != 0) {
        S3RE_CALL(0x0061e860, msvc6::Crt_memmove)(text.ptr, text.ptr + count, text.len - count);
        const std::uint32_t rest = text.len - count;
        if (msvc6::String_Grow(&text, nullptr, rest, 0)) {
            text.len = rest;
            text.ptr[rest] = 0;
        }
    }
    msvc6::String_Tidy(&text, nullptr, 1);
    return self;
}

using StartFn = std::uint32_t(__fastcall*)(CLobbyManager* self, void* edx, const msvc6::String* playerName,
                                           std::uint32_t value, std::uint32_t offline);

S3RE_HOOK(0x00450e60, CLobbyManager_Start, decltype(&CLobbyManager_Start), Original_CLobbyManager_Start, CLobbyManager_Start);

}  // namespace s3re::game::ui
