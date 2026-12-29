// LobbyClient::CLobbyClient::~CLobbyClient (0x005dca40; Dirk\lobbyclient.cpp;
// the layout in lobby_client_construct.cpp). thiscall, no arguments.
//   The vtable 0x65d284; with a session (+4): Logout (0x5dd380), then, if
//   the session is still set, its deleting destructor (vtable slot 1, flag
//   1). The strings from +0xa0 down: +0xa0 and +0x90 erased (0x407b10 (0,
//   npos)) and freed by _Tidy(true) (0x402170); +0x80 and +0x6c erased and
//   freed inline. The vectors from +0x40 down, each after storing its bare
//   base's vtable: +0x40 (0x65d28c, ~ 0x5deb60), +0x24 (0x65d1d8, ~
//   0x5dff70), +8 (0x65d28c, ~ 0x5deb60). Then ~Win32::CObject (0x610330),
//   which leaves EAX alone: EAX is the last vector destructor's.
// Unwinding (0x64bb3e): the remaining members on a throw (none of these
// calls throws in practice); ours destroys the vectors.

#include "game/framework/virtuals.h"
#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using msvc6::String;

namespace {

constexpr std::uintptr_t kLogout = 0x005dd380;               // CLobbyClient::Logout
constexpr std::uint32_t kDeletingDestructorSlot = 1;

}  // namespace

using LobbyClientDestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::LobbyClient* self, void* edx);
void __fastcall LobbyClient_CLobbyClient_Destroy(s3re::game::lobby::LobbyClient* self, void* edx);
S3RE_HOOK(0x005dca40, LobbyClient_CLobbyClient_Destroy, decltype(&LobbyClient_CLobbyClient_Destroy), Original_LobbyClient_CLobbyClient_Destroy,
          LobbyClient_CLobbyClient_Destroy);

lobby::LobbyClient::~LobbyClient() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyClient);
    if (session != nullptr) {
        Logout();
        if (session != nullptr) {
            delete session;
        }
    }
    for (String* text : {&serverName, &logon90}) {
        msvc6::String_Erase(text, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(text, nullptr, 1);
    }
    for (String* text : {&logon80, &logon6c}) {
        msvc6::String_Erase(text, nullptr, 0, msvc6::detail::Npos());
        msvc6::detail::TidyFreeReturningEax(text);
    }
}

// Purpose: tears the lobby client down: logs out and deletes the session,
// then frees its texts and lists.
void __fastcall LobbyClient_CLobbyClient_Destroy(s3re::game::lobby::LobbyClient* self, void* /*edx*/) {
    self->LobbyClient::~LobbyClient();
}

}  // namespace s3re::game
