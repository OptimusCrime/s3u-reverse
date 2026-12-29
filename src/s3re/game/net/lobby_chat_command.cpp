// CLobbySession::RunChatCommand (0x005c67a0, Dirk\lobbyclient.cpp): the
// lobby chat's commands "/IGNORE name", "/UNIGNORE name", "/CHATLOG",
// "/WHISPER name: text" (also "/W" and "/MSG"; a space may stand for the
// colon).

#include "game/debug_log.h"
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
#include <cstring>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kNowhere = 0xFFFFFFFFu;  // String::Find's result without a match

constexpr std::uint32_t kSendDirect = 1;   // SendProtocolMessage's last argument for the whisper
constexpr std::uint32_t kSendServer = 0;   // and for the command
constexpr std::uint32_t kWhisperFlag = 1;  // CLMChatMessage2's last argument

constexpr std::uint32_t kIgnoreLength = 8;       // "/IGNORE "
constexpr std::uint32_t kUnignoreLength = 10;    // "/UNIGNORE "
constexpr std::uint32_t kChatLogLength = 8;      // "/CHATLOG"
constexpr std::uint32_t kWhisperLength = 8;      // "/WHISPER"
constexpr std::uint32_t kWhisperNameAt = 9;      // (and a space)
constexpr std::uint32_t kWLength = 3;            // "/W "
constexpr std::uint32_t kMsgLength = 5;          // "/MSG "

struct Whisper {
    String name;
    String message;
};

struct Command {
    LobbySession* session;
    const lobby::Group* group;  // the caller's
    const String& text;

    bool Is(std::uint32_t length, const GameText& command) const {
        return UpperCase(Substring(text, 0, length)) == command.c_str();
    }

    // A line of the client's own in the chat.
    void AddLine(const String& line) const {
        lobby::ChatMessage chat(group->id, session->ownPlayer->id, &line, 0);
        session->AddChatMessage(&chat);
    }

    bool ParseWhisper(std::uint32_t nameAt, Whisper& whisper) const;
    void WhisperTo(const lobby::Group& known, lobby::Player& player, const Whisper& whisper) const;
    void RunWhisper(std::uint32_t nameAt) const;
    void Run() const;
};

std::uint32_t Find(const String& text, const GameText& what) {
    return text.Find(what.c_str(), 0, static_cast<std::uint32_t>(std::strlen(what.c_str())));
}

bool Command::ParseWhisper(std::uint32_t nameAt, Whisper& whisper) const {
    if (text.len <= nameAt) {
        return false;
    }
    whisper.name = Substring(text, nameAt);
    std::uint32_t end = Find(whisper.name, texts::kColon);
    if (end == kNowhere) {
        end = Find(whisper.name, texts::kSpace);
    }
    if (end == kNowhere || whisper.name.len <= end + 1) {
        return false;
    }
    whisper.message = Substring(whisper.name, end + 1);
    whisper.name = Substring(whisper.name, 0, end);
    TrimSpaces(whisper.name);
    return true;
}

void Command::WhisperTo(const lobby::Group& known, lobby::Player& player, const Whisper& whisper) const {
    lobby::CLMChatMessage2 message(known.id, session->ownPlayer->id, &whisper.message, kWhisperFlag);
    session->connection->SendProtocolMessage(&player.address, &message, kSendDirect);
    AddLine(texts::kWhisperingTo.c_str() + whisper.name + texts::kColonSpace.c_str() + whisper.message);
}

void Command::RunWhisper(std::uint32_t nameAt) const {
    Whisper whisper;
    if (!ParseWhisper(nameAt, whisper)) {
        AddLine(texts::kWhisperInvalidSyntax.c_str());
        AddLine(texts::kWhisperUsage.c_str());
        return;
    }
    DebugLog(texts::kLogWhispering, msvc6::detail::CStr(&whisper.name), msvc6::detail::CStr(&whisper.message));
    const lobby::Group* const found = FindSame(session->groups, *group);
    lobby::Group known = found != nullptr ? *found : lobby::Group();
    const String wanted = UpperCase(whisper.name);
    bool sent = false;
    for (lobby::Player& player : known.players) {
        if (UpperCase(player.name) == wanted) {
            WhisperTo(known, player, whisper);
            sent = true;
        }
    }
    if (!sent) {
        AddLine(texts::kWhisperPlayer.c_str() + whisper.name + texts::kNotFound.c_str());
    }
}

void Command::Run() const {
    if (Is(kIgnoreLength, texts::kIgnoreCommand)) {
        const String name = Substring(text, kIgnoreLength);
        session->IgnorePlayer(&name, group, true);
    } else if (Is(kUnignoreLength, texts::kUnignoreCommand)) {
        const String name = Substring(text, kUnignoreLength);
        session->IgnorePlayer(&name, group, false);
    } else if (Is(kChatLogLength, texts::kChatLogCommand)) {
        session->ToggleChatLog(group);
    } else if (Is(kWhisperLength, texts::kWhisperCommand)) {
        RunWhisper(kWhisperNameAt);
    } else if (Is(kWLength, texts::kWCommand)) {
        RunWhisper(kWLength);
    } else if (Is(kMsgLength, texts::kMsgCommand)) {
        RunWhisper(kMsgLength);
    } else {
        lobby::CLMChatCommand message(group->id, &text, 0);
        session->connection->SendProtocolMessage(session->server, &message, kSendServer);
    }
}

}  // namespace

S3RE_METHOD(0x005c67a0, lobby::LobbySession::RunChatCommand);

// Purpose: runs a "/" command typed into the lobby chat: ignoring or
// no longer ignoring a player, switching the chat log, whispering to a
// player of the group; any other command goes to the lobby server.
void lobby::LobbySession::RunChatCommand(const lobby::Group* group, const String* text) {
    const GameLock locked(lock);
    Command{this, group, *text}.Run();
}

}  // namespace s3re::game
