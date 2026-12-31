// CLobbySession::IgnorePlayer (0x005c8630, Dirk\lobbyclient.cpp).

#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

// A line of the client's own in the chat.
void AddLine(LobbySession* session, const lobby::Group* group, const String& line) {
    lobby::ChatMessage chat(group->id, session->ownPlayer->id, &line, 0);
    session->AddChatMessage(&chat);
}

}  // namespace

S3RE_METHOD(0x005c8630, lobby::LobbySession::IgnorePlayer);

// Purpose: the lobby chat commands "/IGNORE name" and "/UNIGNORE name": puts
// the players of that name on the session's ignore list (or takes them off)
// and tells the user in the chat.
void lobby::LobbySession::IgnorePlayer(const String* name, const lobby::Group* group, bool ignore) {
    DebugLog(texts::kLogIgnoringPlayer, msvc6::detail::CStr(name));
    String trimmed = *name;
    TrimSpaces(trimmed);
    const char* const shown = msvc6::detail::CStr(&trimmed);
    DebugLog(texts::kLogIgnoringPlayerFlag, shown, ignore ? 1u : 0u);
    const String wanted = UpperCase(trimmed);
    bool found = false;
    for (const lobby::Group& known : groups) {
        for (const lobby::Player& player : known.players) {
            if (!(UpperCase(player.name) == wanted)) {
                continue;
            }
            found = true;
            DebugLog(texts::kLogIgnoringPlayerId, player.id, shown, ignore ? 1u : 0u);
            const std::uint32_t* const ignored = FindSame(ignoredPlayers, player.id);
            if (ignore && ignored == nullptr) {
                ignoredPlayers.Insert(player.id);
                AddLine(this, group, texts::kIgnoringAllFrom.c_str() + trimmed);
            } else if (!ignore && ignored != nullptr) {
                ignoredPlayers.RemoveAt(static_cast<std::int32_t>(ignored - ignoredPlayers.data()));
                AddLine(this, group, texts::kNoLongerIgnoring.c_str() + trimmed);
            }
        }
    }
    if (!found) {
        AddLine(this, group, texts::kIgnorePlayerPrefix.c_str() + trimmed + texts::kNotFound.c_str());
    }
}

}  // namespace s3re::game
