// CLobbySession::OnMessage14 (0x005d7300) and OnClanLogon (0x005d7830)
// (Dirk\lobbyclient.cpp): the logon's answers that say who we are.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {
std::uint32_t Lobby_CLMMessage14_GetDword4(framework::CLMGeneric* self);                           // 0x5e8000
msvc6::String* Lobby_CLMMessage36_GetText(framework::CLMGeneric* self, msvc6::String* result);     // 0x5e8250
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // game/framework/win32_errors.cpp

namespace {

using namespace lobby_handlers;

struct Lines {
    std::int32_t fromServer;
    std::int32_t noPlayer;
    std::int32_t outOfMemory;
};
constexpr Lines kMessage14{2017, 2019, 2022};
constexpr Lines kClanLogon{2027, 2029, 2033};

void CheckNoPlayerYet(const LobbySession* session, const lobby::SocketAddress* sender, const Lines& lines) {
    AssertFromServer(session, sender, lines.fromServer);
    if (session->ownPlayer != nullptr) {
        FailWithDataError(texts::kLpPlayerIsNull, lines.noPlayer);
    }
}

void SetOwnPlayer(LobbySession* session, std::uint32_t id, std::uint32_t clan, const String& text, const Lines& lines) {
    const String noName;
    session->ownPlayer = new lobby::Player(id, clan, &noName, &text, session->local, 0);
    if (session->ownPlayer == nullptr) {
        Win32_ThrowOutOfMemory(texts::kLpPlayer.c_str(), texts::kLobbyClientSourceFile.c_str(), lines.outOfMemory);
    }
}

}  // namespace

// Purpose: probably the lobby server's logon answer with the own player's
// id: the session creates its own player record.
void LobbyClient_CLobbySession_OnMessage14(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                           framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    CheckNoPlayerYet(session, sender, kMessage14);
    SetOwnPlayer(session, Lobby_CLMMessage14_GetDword4(message), 0, String(), kMessage14);
}

// Purpose: the clan server's logon answer: logged, and the session creates
// its own player record with the id and name from the message.
void LobbyClient_CLobbySession_OnClanLogon(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                           framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    CheckNoPlayerYet(session, sender, kClanLogon);
    String text;
    Lobby_CLMMessage36_GetText(message, &text);
    const std::uint32_t clan = message->DwordAt4();
    DebugLog(texts::kLogClanLogon, clan, msvc6::detail::CStr(&text));
    SetOwnPlayer(session, message->FirstDword(), clan, text, kClanLogon);
}

S3RE_FUNCTION(0x005d7300, LobbyClient_CLobbySession_OnMessage14);
S3RE_FUNCTION(0x005d7830, LobbyClient_CLobbySession_OnClanLogon);

}  // namespace s3re::game
