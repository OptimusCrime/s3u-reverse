// LobbyClient::CGroup::GetAddressText (0x005db390, was Lobby_sub_5db390;
// Dirk\lobbyclient.cpp; layout lobby::Group in lobby_client_layout.h).
// thiscall (std::string* result) ret 4; the name is ours:
//   a local string from the entry's address (+0x30, a Lobby::CSocketAddress)
//   as text without the port (0x5ecee0 (&local, 0), ret 8); the result made
//   empty (allocator byte: the low byte of `result`, from its stack slot)
//   and assigned (0x401d60 (local, 0, -1)); the local destroyed inline
//   (erase(0, npos) with _Split, _Tidy(true)). EAX = result. Unwinding
//   (0x64b8a7): the local's _Tidy_free 0x401d20 when the copy throws.
// Its only caller is CMenuSharedData::RequestJoinLobbyGame (0x467e00).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game::lobby {

using msvc6::String;

String* __fastcall LobbyClient_CGroup_GetAddressText(Group* self, void* edx, String* result);
using GroupAddressTextFn = decltype(&LobbyClient_CGroup_GetAddressText);
S3RE_HOOK(0x005db390, LobbyClient_CGroup_GetAddressText, GroupAddressTextFn, Original_LobbyClient_CGroup_GetAddressText,
          LobbyClient_CGroup_GetAddressText);

namespace {

constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;  // the copy passes a literal -1

void CopyText(String* result, String* local) {
    S3RE_TRY {
        result->allocator = msvc6::AllocatorByteFrom(result);
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        msvc6::String_AssignSubstr(result, nullptr, local, 0, kLiteralNpos);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            local->TidyFree();
        }
    } S3RE_END;
}

}  // namespace

// Purpose: the lobby group's host address as text (dotted IP, no port),
// probably for joining its game.
String* __fastcall LobbyClient_CGroup_GetAddressText(Group* self, void* /*edx*/, String* result) {
    String local;
    self->entry.address->GetText(&local, 0);
    CopyText(result, &local);
    msvc6::detail::Erase(&local, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&local);
    return result;
}

}  // namespace s3re::game::lobby
