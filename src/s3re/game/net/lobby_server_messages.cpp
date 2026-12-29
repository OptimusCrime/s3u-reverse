// CLobbySession's handlers of the lobby server's messages about groups,
// texts and the logon (Dirk\lobbyclient.cpp), and the two CGroup members
// that show and hide a group inside another (0x005db880, 0x005dbb60).

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"
#include "watcom/value_vector.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

// The lines of the ASSERTs.
constexpr std::int32_t kPatchInfosLine = 1474;  // and the three after it
constexpr std::int32_t kServerListLine = 1502;  // and the two after it
constexpr std::int32_t kChatResponseLine = 1760;
constexpr std::int32_t kGroupImagesLine = 1909;
constexpr std::int32_t kGroupImagesFoundLine = 1912;
constexpr std::int32_t kRemoveGroupLine = 1921;
constexpr std::int32_t kRemoveGroupFoundLine = 1924;
constexpr std::int32_t kGroupTextIdsLine = 2040;
constexpr std::int32_t kGroupTextIdsFoundLine = 2043;
constexpr std::int32_t kTextLine = 2050;
constexpr std::int32_t kPlayerCountsLine = 2065;
constexpr std::int32_t kUpdateGroupLine = 2080;
constexpr std::int32_t kUpdateGroup2Line = 2102;
constexpr std::int32_t kServerNumbersLine = 2123;
constexpr std::int32_t kNotVisibleLine = 2470;
constexpr std::int32_t kVisibleLine = 2477;

constexpr std::uint32_t kShowsServerNumbers = 0x80;   // a group's flag
constexpr std::uint32_t kPatchInfosAnswered = 102;    // LobbySession::answerCode: success

// The group inside another one that has an id, or null.
lobby::Group* FindInside(lobby::Group& parent, std::uint32_t id) {
    lobby::Group key;
    key.id = id;
    return FindSame(parent.groups, key);
}

void HideGroup(lobby::Group* parent, std::uint32_t id) {
    const lobby::Group* const group = FindInside(*parent, id);
    if (group == nullptr) {
        FailWithSyncError(texts::kVisibleGroupsContains, kVisibleLine);
    }
    parent->groups.RemoveAt(static_cast<std::int32_t>(group - parent->groups.data));
}

// How the two "update group" messages differ.
struct UpdateHandler {
    ReadMessageGroupFn readEntry;
    ReadMessageTextFn readName;
    ReadMessageTextFn readDescription;
    ReadMessageDwordFn readDataSize;
    const void* (*readData)(framework::CLMGeneric* message);
    std::int32_t line;
};
constexpr UpdateHandler kUpdateGroup{&Lobby_CLMUpdateGroup_GetGroup,
                                     &Lobby_CLMUpdateGroup_GetText1,
                                     &Lobby_CLMUpdateGroup_GetText2,
                                     &Lobby_CLMUpdateGroup_GetCount,
                                     &Lobby_CLMUpdateGroup_GetUserDescriptionData,
                                     kUpdateGroupLine};
constexpr UpdateHandler kUpdateGroup2{&Lobby_CLMMessage33_GetGroup,
                                      &Lobby_CLMMessage33_GetText1,
                                      &Lobby_CLMMessage33_GetText2,
                                      &Lobby_CLMMessage33_GetCount,
                                      &Lobby_CLMMessage33_GetUserDescriptionData,
                                      kUpdateGroup2Line};

// Which fields of a group an update sets (the message's DwordAt4).
constexpr std::uint32_t kSetsName = 0x01;
constexpr std::uint32_t kSetsDescription = 0x02;
constexpr std::uint32_t kSetsFlags = 0x08;
constexpr std::uint32_t kSetsMaxPlayers = 0x10;
constexpr std::uint32_t kSetsEntry = 0x20;
constexpr std::uint32_t kSetsUserData = 0x40;

void UpdateGroup(lobby::Group& group, framework::CLMGeneric* message, const UpdateHandler& h) {
    lobby::GroupRecord entry;  // (its flags and league stay 0 when the message has none)
    h.readEntry(message, &entry);
    String description;
    String name;
    h.readDescription(message, &description);
    h.readName(message, &name);
    const std::uint32_t dataSize = h.readDataSize(message);
    const void* const data = h.readData(message);

    const std::uint32_t sets = message->DwordAt4();
    if ((sets & kSetsName) != 0) {
        group.name = name;
    }
    if ((sets & kSetsDescription) != 0) {
        group.description = description;
    }
    if ((sets & kSetsFlags) != 0) {
        group.flags = message->DwordAt8();
    }
    if ((sets & kSetsMaxPlayers) != 0) {
        group.max_players = message->DwordAt12();
    }
    if ((sets & kSetsEntry) != 0) {
        group.entry = entry;
    }
    if ((sets & kSetsUserData) != 0) {
        group.user_data = framework::CMemoryBlock();
        group.user_data.AppendBytes(data, dataSize);
    }
}

void HandleUpdateGroup(LobbySession* session, const lobby::SocketAddress* sender, framework::CLMGeneric* message,
                       const UpdateHandler& h) {
    AssertFromServer(session, sender, h.line);
    for (lobby::Group& parent : session->groups) {
        if (lobby::Group* const group = FindInside(parent, message->FirstDword()); group != nullptr) {
            UpdateGroup(*group, message, h);
        }
    }
}

// An index server's or server list's answer is what the session waits for.
void AssertAnswerAwaited(const LobbySession* session, std::int32_t line) {
    if (session->protocolPending == 0) {
        FailWithDataError(texts::kProtocolPending, line);
    }
    if (session->answerReceived != 0) {
        FailWithDataError(texts::kNotAnswerReceived, line + 1);
    }
}

}  // namespace

S3RE_METHOD(0x005db880, lobby::Group::AddVisibleGroup);

// Purpose: adds a group to this group's sorted list of visible groups
// (asserting that it isn't there yet).
void lobby::Group::AddVisibleGroup(lobby::Group* group) {
    if (groups.Contains(*group)) {
        FailWithSyncError(texts::kNotVisibleGroup, kNotVisibleLine);
    }
    groups.Insert(*group);
}

// Purpose: receives the lobby server's answer to a text-message request
// (GetTextMessage): when it is the text asked for, keeps its text and
// arguments for GetTextMessage to hand out.
void LobbyClient_CLobbySession_OnText(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                      framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kTextLine);
    if (message->FirstDword() != session->textId) {
        return;
    }
    String text;
    Lobby_CLMMessage21_GetText(message, &text);
    session->text = text;
    session->textArguments = Lobby_CLMTextList_GetTextList(message);
}

// Purpose: probably the lobby server's numbers (players, games, ...) for the
// groups that show them (flag bit 7).
void LobbyClient_CLobbySession_OnServerNumbers(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                               framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kServerNumbersLine);
    for (lobby::Group& group : session->groups) {
        if ((group.flags & kShowsServerNumbers) != 0) {
            std::uint32_t numbers[6];
            Lobby_ReadGamePlayerStatus(message, numbers);
            group.SetBlock84(numbers);
        }
    }
}

// Purpose: the ids of a group's texts: stored in the session's copy of that
// group.
void LobbyClient_CLobbySession_OnGroupTextIds(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kGroupTextIdsLine);
    lobby::Group* const group = FindGroup(session, message->FirstDword(), kGroupTextIdsFoundLine);
    group->text_ids = Lobby_CLMIdList_GetIds(message);
}

// Purpose: probably the lobby server's image list of a group: stored in
// the session's copy of that group.
void LobbyClient_CLobbySession_OnGroupImages(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kGroupImagesLine);
    lobby::Group* const group = FindGroup(session, message->FirstDword(), kGroupImagesFoundLine);
    group->images = Lobby_CLMImageList_GetImageList(message);
}

// Purpose: probably the lobby server's update of a group: every group that
// shows it among its visible groups gets the new data.
void LobbyClient_CLobbySession_OnUpdateGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message) {
    HandleUpdateGroup(SessionOf(self), sender, message, kUpdateGroup);
}

// Purpose: the same for the message's second form (message 33), whose group
// entry has flags and a league.
void LobbyClient_CLobbySession_OnUpdateGroup2(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message) {
    HandleUpdateGroup(SessionOf(self), sender, message, kUpdateGroup2);
}

// Purpose: the lobby server's new player counts of a group: applied in
// every group that shows it among its visible groups.
void LobbyClient_CLobbySession_OnPlayerCounts(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kPlayerCountsLine);
    for (lobby::Group& parent : session->groups) {
        if (lobby::Group* const group = FindInside(parent, message->FirstDword()); group != nullptr) {
            group->SetPlayerCounts(message->DwordAt4(), message->DwordAt8(), message->DwordAt12());
        }
    }
}

// Purpose: the lobby server removed a group from another group: the parent
// group (in the session's list) forgets it.
void LobbyClient_CLobbySession_OnRemoveGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                             framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kRemoveGroupLine);
    const std::uint32_t parent = Lobby_CLMRemoveGroupFromGroup_GetDword4(message);
    lobby::Group* const group = FindGroup(session, parent, kRemoveGroupFoundLine);
    const std::uint32_t child = Lobby_CLMRemoveGroupFromGroup_GetDword8(message);
    HideGroup(group, child);
    DebugLog(texts::kLogRemoveGroupFromGroup, parent, child);
}

// Purpose: the list of lobby servers GetLobbyServer asked for: stores them
// and updates the protocol's players.
void LobbyClient_CLobbySession_OnServerList(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                            framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kServerListLine);
    AssertAnswerAwaited(session, kServerListLine + 1);
    auto* const connection = session->connection;
    connection->Update_608ec0(sender);
    session->answerReceived = 1;
    session->serverData = Lobby_CLMLobbyServerList_GetServers(message);
    for (std::uint32_t i = 0; i < connection->GetPlayerCount(); ++i) {
        connection->Update_608ea0(connection->GetPlayerKeyAt(i));
    }
    session->server = nullptr;
}

// Purpose: the index server's answer to GetPatchInfos: stores its lists,
// makes the sender the session's server and updates the protocol's players.
void LobbyClient_CLobbySession_OnPatchInfos(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                            framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    if (session->indexServer == 0) {
        FailWithDataError(texts::kIndexServer, kPatchInfosLine);
    }
    if (session->server != nullptr) {
        FailWithDataError(texts::kNoServer, kPatchInfosLine + 1);
    }
    AssertAnswerAwaited(session, kPatchInfosLine + 2);
    auto* const connection = session->connection;
    connection->Update_608ec0(sender);
    session->answerReceived = 1;
    session->answerCode = kPatchInfosAnswered;
    session->patch.offered = Lobby_CLMMessage18_GetDword4(message);
    session->patch.servers = Lobby_CLMMessage18_GetSortedTexts(message);
    session->patch.files = Lobby_CLMMessage18_GetEntryTexts(message);
    session->patch.versions = Lobby_CLMMessage18_GetEntryIds(message);
    session->server = sender;
    for (std::uint32_t i = 0; i < connection->GetPlayerCount(); ++i) {
        lobby::SocketAddress* const key = connection->GetPlayerKeyAt(i);
        if (session->patch.offered != 0 || key != sender) {
            connection->Update_608ea0(key);
        }
    }
}

// Purpose: the lobby server's chat response: each of its texts becomes a
// chat message for the session (and is logged).
void LobbyClient_CLobbySession_OnChatResponse(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                              framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kChatResponseLine);
    for (const String& text : Lobby_CLMMessage35_GetTexts(message)) {
        lobby::ChatMessage line(message->FirstDword(), 0, &text, 0);
        session->AddChatMessage(&line);
        DebugLog(texts::kLogChatResponse, msvc6::detail::CStr(&text));
    }
}

S3RE_FUNCTION(0x005ccc50, LobbyClient_CLobbySession_OnPatchInfos);
S3RE_FUNCTION(0x005cd310, LobbyClient_CLobbySession_OnServerList);
S3RE_FUNCTION(0x005d2420, LobbyClient_CLobbySession_OnChatResponse);
S3RE_FUNCTION(0x005d4e50, LobbyClient_CLobbySession_OnGroupImages);
S3RE_FUNCTION(0x005d5360, LobbyClient_CLobbySession_OnRemoveGroup);
S3RE_FUNCTION(0x005d7d60, LobbyClient_CLobbySession_OnGroupTextIds);
S3RE_FUNCTION(0x005d8270, LobbyClient_CLobbySession_OnText);
S3RE_FUNCTION(0x005d8580, LobbyClient_CLobbySession_OnPlayerCounts);
S3RE_FUNCTION(0x005d8a50, LobbyClient_CLobbySession_OnUpdateGroup);
S3RE_FUNCTION(0x005d9090, LobbyClient_CLobbySession_OnUpdateGroup2);
S3RE_FUNCTION(0x005d96b0, LobbyClient_CLobbySession_OnServerNumbers);

}  // namespace s3re::game
