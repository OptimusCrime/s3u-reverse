// CLobbySession::AddChatMessage (0x005cbd00) and ToggleChatLog (0x005c8e50)
// (Dirk\lobbyclient.cpp): the lobby's chat lines and their log file
// "Chatlog.txt".

#include "game/framework/game_file.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "msvc6/format.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::msvc6 {
struct Msvc6Tm;
std::int32_t HostCrt_Time(std::int32_t* timer);         // msvc6/host_crt_time.cpp
Msvc6Tm* HostCrt_Localtime(const std::int32_t* timer);  // msvc6/host_crt_time.cpp
char* HostCrt_Asctime(const Msvc6Tm* time);             // msvc6/host_crt_time.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_handlers;
using framework::GameFile;

constexpr std::uint32_t kStampChars = 24;  // asctime's text without its line end
constexpr std::uint32_t kBacklogLines = 100;
constexpr std::uint32_t kWhispered = 1;  // ChatMessage::unk1c's bit of a whispered line

const char* CStr(const String& text) { return msvc6::detail::CStr(&text); }

void OpenIfClosed(GameFile& log) {
    if (log.IsOpen()) {
        return;
    }
    log.Open(texts::kChatLogFile.c_str(), GameFile::Mode::kAppend, true);
    log.EndLine().EndLine().EndLine();
    log << texts::kNewChatSession;
    log.EndLine().EndLine();
}

// Who said a line, and where; a group or player not known (any more) keeps
// the names of the line before.
struct LineNames {
    String group = texts::kChatNone.c_str();
    String sender = texts::kChatNone.c_str();

    void Resolve(LobbySession* session, const lobby::ChatMessage& line, bool showUnknownIds) {
        lobby::Group* const known = FindGroup(session, line.unk04);
        if (known == nullptr) {
            return;
        }
        group = known->name;
        if (line.unk08 == 0) {
            sender = texts::kServerName.c_str();
        } else if (const lobby::Player* const player = FindSame(known->players, lobby::Player(line.unk08));
                   player != nullptr) {
            sender = player->name;
        } else if (showUnknownIds) {
            char id[64];
            msvc6::Sprintf(id, texts::kPidName.c_str(), line.unk08);
            sender = id;
        }
    }
};

void WriteLine(GameFile& log, const lobby::ChatMessage& line, std::int32_t now, const LineNames& names) {
    const String stamp = msvc6::HostCrt_Asctime(msvc6::HostCrt_Localtime(&now));
    const bool whispered = (line.unk1c & kWhispered) != 0;
    log << CStr(Substring(stamp, 0, kStampChars)) << texts::kSpaceBracket << CStr(names.group)
        << texts::kBracketSpace << CStr(names.sender) << (whispered ? texts::kWhispered : texts::kColonSpace)
        << CStr(line.text);
    log.EndLine();
}

void FlushBacklog(LobbySession* session, LineNames& names) {
    GameFile& log = session->chatLog;
    std::int32_t now = 0;  // a time_t: all lines get the time of the switch
    msvc6::HostCrt_Time(&now);
    log << texts::kBacklogStart;
    log.EndLine();
    for (const lobby::ChatMessage& line : session->chatBacklog) {
        names.Resolve(session, line, true);
        WriteLine(log, line, now, names);
    }
    session->chatBacklog.Clear();
    log << texts::kBacklogEnd;
    log.EndLine();
}

void AddStatusLine(LobbySession* session, const lobby::Group* group, const GameText& text) {
    const String line = text.c_str();
    lobby::ChatMessage chat(group->id, session->ownPlayer->id, &line, 0);
    session->AddChatMessage(&chat);
}

}  // namespace

S3RE_METHOD(0x005cbd00, lobby::LobbySession::AddChatMessage);
S3RE_METHOD(0x005c8e50, lobby::LobbySession::ToggleChatLog);

// Purpose: keeps a chat line (sent, received or a status text) in the lobby
// session and writes it to the chat log file when the log is on (otherwise
// into the backlog of the last 100 lines).
void lobby::LobbySession::AddChatMessage(lobby::ChatMessage* message) {
    chatMessages.Append(*message);
    if (chatLogEnabled != 0) {
        LineNames names;
        names.Resolve(this, *message, false);
        OpenIfClosed(chatLog);
        std::int32_t now = 0;  // a time_t
        msvc6::HostCrt_Time(&now);
        WriteLine(chatLog, *message, now, names);
        return;
    }
    chatBacklog.Append(*message);
    while (chatBacklog.length > kBacklogLines) {
        chatBacklog.RemoveAt(0);
    }
}

// Purpose: the lobby chat command "/CHATLOG": switches the chat log file on
// (writing the backlog of lines kept while it was off) or off, and says so
// in the chat.
void lobby::LobbySession::ToggleChatLog(const lobby::Group* group) {
    if (chatLogEnabled != 0) {
        AddStatusLine(this, group, texts::kChatLogOff);
        chatLogEnabled = 0;
        return;
    }
    chatLogEnabled = 1;
    OpenIfClosed(chatLog);
    if (chatBacklog.length != 0) {
        LineNames names;
        FlushBacklog(this, names);
    }
    AddStatusLine(this, group, texts::kChatLogOn);
}

}  // namespace s3re::game
