// CLobbySession::SendChatMessage (0x005c62b0, Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kNowhere = 0xFFFFFFFFu;  // String::Find's result without a match
constexpr std::uint32_t kSendDirect = 1;         // SendProtocolMessage's last argument
constexpr std::uint32_t kSpaceRun = 5;           // the length of texts::kChatSpaceRun

// At most four spaces in a row.
void ShortenSpaceRuns(String& text) {
    for (;;) {
        const std::uint32_t at = text.Find(texts::kChatSpaceRun.c_str(), 0, kSpaceRun);
        if (at == kNowhere) {
            return;
        }
        text = Substring(text, 0, at) + Substring(text, at + 1);
    }
}

}  // namespace

S3RE_METHOD(0x005c62b0, lobby::LobbySession::SendChatMessage);

// Purpose: sends a chat line typed in the lobby to the other players of a
// group (and keeps it in the session's chat), or runs it as a command when
// it starts with "/".
void lobby::LobbySession::SendChatMessage(const lobby::Group* group, const String* text) {
    const GameLock locked(lock);
    if (connectionLost != 0) {
        return;
    }
    const lobby::Group* const found = FindSame(groups, *group);
    if (found == nullptr) {
        return;
    }
    String line = *text;
    if (Substring(line, 0, 1) == texts::kSlash.c_str()) {
        RunChatCommand(group, &line);
        return;
    }
    ShortenSpaceRuns(line);
    lobby::Group known = *found;
    for (lobby::Player& player : known.players) {
        if (!player.IsSame(ownPlayer)) {
            lobby::CLMChatMessage2 message(known.id, ownPlayer->id, &line, 0);
            connection->SendProtocolMessage(&player.address, &message, kSendDirect);
        }
    }
    lobby::ChatMessage chat(group->id, ownPlayer->id, &line, 0);
    AddChatMessage(&chat);
}

}  // namespace s3re::game
