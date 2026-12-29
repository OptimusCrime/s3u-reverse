// LobbyClient::CPlayer (layout lobby::Player in lobby_client_layout.h; its
// copies, constructor 0x5da0a0 and assignment 0x5da500, and its destructor
// 0x5da200 are the compiler's) and LobbyClient::CLobbyClientError (Dirk\
// lobbyclient.cpp).
//
// CLobbyClientError(text, code, mostDerived) (0x005d9a30) ret 0xc: with
//   mostDerived the vbtable 0x65d224 at +4; Win32::CRunTimeError::
//   CRunTimeError (0x614c60) (text, 0); code at +0x18; the vtable 0x65d21c;
//   then Describe (0x5d9cc0) into a local string that is destroyed at once
//   (inlined erase and release; probably a debug log compiled out).
//   Unwinding: the local's _Tidy(true), ~CRunTimeError (0x5b93c0). EAX =
//   this.
// ~CLobbyClientError (0x005d9bc0): the string at +8 by inlined erase and
//   release, then Win32::CObject::~CObject (0x610330). EAX: its. Unwinding:
//   the string's _Tidy(true), then ~CObject.
// Describe (0x005d9cc0, was vf01) (string* result) ret 4: sprintf (0x61f27e)
//   "Lobby Client error #%i occurred at %s" (0x7a2104) with the code (+0x18)
//   and the string at +8's text (its null buffer: 0x6553a0) into a 1 KB
//   buffer; result _Tidy(false) (0x402170 (0)), then string(buffer) (a
//   local: assign 0x4021c0 (buffer, strlen)), a copy of it (another local:
//   _Tidy(false), 0x401d60) and result assigned from the copy (0x401d60);
//   both locals released inline. EAX = result.

#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/format.h"

#include <cstdint>

namespace s3re::game {

using lobby::Player;
using msvc6::String;

String* LobbyClient_CLobbyClientError_Describe(lobby::CLobbyClientError* self, String* result);

namespace {

constexpr std::uint32_t kDescribeBytes = 0x400;

// The original describes the error into a local that nobody reads (probably
// a log compiled out).
void DescribeAndDrop(lobby::CLobbyClientError* self) {
    String local;
    LobbyClient_CLobbyClientError_Describe(self, &local);
}

}  // namespace

S3RE_METHOD(0x005d9e20, lobby::Player::Player);
S3RE_METHOD(0x005d9ec0, lobby::Player::Player);
S3RE_METHOD(0x005d9f40, lobby::Player::Player);
S3RE_METHOD(0x005da0a0, lobby::Player::Player);
S3RE_METHOD(0x005da200, lobby::Player::~Player);
S3RE_METHOD(0x005da3b0, lobby::Player::GetName);
S3RE_METHOD(0x005da500, lobby::Player::operator=);

// Purpose: an empty player of the lobby.
lobby::Player::Player() = default;

// Purpose: a player with only an id (to look for one).
lobby::Player::Player(std::uint32_t id_) : id(id_) {}

// Purpose: a player from the server's data.
lobby::Player::Player(std::uint32_t id_, std::uint32_t clan_, const String* name_, const String* text,
                      const SocketAddress& address_, std::uint32_t unk50_)
    : id(id_), clan(clan_), name(*name_), text1c(*text), address(address_), unk50(unk50_) {}

// Purpose: a copy of the player's name.
String* lobby::Player::GetName(String* result) { return ::new (result) String(name); }

S3RE_METHOD(0x005d9a30, lobby::CLobbyClientError::CLobbyClientError);

// Purpose: constructor of the lobby client's exception (a runtime error
// with a code).
lobby::CLobbyClientError::CLobbyClientError(const String* text, std::uint32_t code_)
    : CRunTimeError(text), code(code_) {
    DescribeAndDrop(this);
}

S3RE_FUNCTION(0x005d9cc0, LobbyClient_CLobbyClientError_Describe);

// Purpose: the error's message, "Lobby Client error #<code> occurred at
// <text>".
String* LobbyClient_CLobbyClientError_Describe(lobby::CLobbyClientError* self, String* result) {
    return self->CLobbyClientError::Describe(result);
}

String* lobby::CLobbyClientError::Describe(String* result) {
    char buffer[kDescribeBytes];
    msvc6::Sprintf(buffer, texts::kLobbyClientErrorFormat.c_str(), code,
                                                          msvc6::detail::CStr(&message));
    return ::new (result) String(buffer);
}

}  // namespace s3re::game
