// LobbyClient::CLobbyClient::SetTexts (0x005dce50, was Lobby_sub_5dce50;
// between Dirk\lobbyclient.cpp and Dirk\Lobby.cpp; the layout in
// lobby_client_construct.cpp). thiscall (const string& a, const string& b,
// const string& c) ret 0xC; the name is ours (its only caller is 0x43b488,
// probably the login texts).
//   +0x6c = a, +0x80 = b, +0x90 = c, each by an inlined operator= (assign(x,
//   0, npos): the self-assignment erases, a whole unshared text is shared,
//   otherwise _Grow(n, true) and a copy). EAX is what the last inlined
//   assign left (the caller ignores it); ours is void.

#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using msvc6::String;

namespace {

constexpr std::uint32_t kTextOffsets[3] = {0x6c, 0x80, 0x90};

}  // namespace

using LobbyClientSetTextsFn = void(__fastcall*)(lobby::LobbyClient* self, void* edx, const String* a, const String* b,
                                                const String* c);
void __fastcall LobbyClient_CLobbyClient_SetTexts(lobby::LobbyClient* self, void* edx, const String* a, const String* b,
                                                  const String* c);
S3RE_HOOK(0x005dce50, LobbyClient_CLobbyClient_SetTexts, decltype(&LobbyClient_CLobbyClient_SetTexts),
          Original_LobbyClient_CLobbyClient_SetTexts, LobbyClient_CLobbyClient_SetTexts);

// Purpose: stores three texts in the lobby client (probably the login
// name, password and a third login field).
void __fastcall LobbyClient_CLobbyClient_SetTexts(lobby::LobbyClient* self, void* /*edx*/, const String* a, const String* b,
                                                  const String* c) {
    msvc6::String_AssignSubstr(&self->logon6c, nullptr, a, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&self->logon80, nullptr, b, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&self->logon90, nullptr, c, 0, msvc6::detail::Npos());
}

}  // namespace s3re::game
