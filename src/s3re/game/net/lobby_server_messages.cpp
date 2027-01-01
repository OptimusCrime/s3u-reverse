// The lobby server's messages about groups, texts and the logon (Dirk\lobbyclient.cpp).

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_received.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;
using namespace lobby::received;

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

constexpr std::uint32_t kShowsServerNumbers = 0x80;  // a group's flag
constexpr std::uint32_t kPatchInfosAnswered = 102;   // LobbySession::answerCode: success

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
    parent->groups.RemoveAt(static_cast<std::int32_t>(group - parent->groups.data()));
}

// Which fields of a group an update sets (UpdatedGroup::Changes).
constexpr std::uint32_t kSetsName = 0x01;
constexpr std::uint32_t kSetsDescription = 0x02;
constexpr std::uint32_t kSetsFlags = 0x08;
constexpr std::uint32_t kSetsMaxPlayers = 0x10;
constexpr std::uint32_t kSetsEntry = 0x20;
constexpr std::uint32_t kSetsUserData = 0x40;

void UpdateGroup(lobby::Group& group, const UpdatedGroup& updated) {
    const lobby::GroupRecord record = updated.Record();
    const std::string description = updated.Description();
    const std::string name = updated.Name();
    const std::uint8_t* const data = updated.Data();

    const std::uint32_t sets = updated.Changes();
    if ((sets & kSetsName) != 0) {
        group.name = name;
    }
    if ((sets & kSetsDescription) != 0) {
        group.description = description;
    }
    if ((sets & kSetsFlags) != 0) {
        group.flags = updated.Flags();
    }
    if ((sets & kSetsMaxPlayers) != 0) {
        group.max_players = updated.MaxPlayers();
    }
    if ((sets & kSetsEntry) != 0) {
        group.entry = record;
    }
    if ((sets & kSetsUserData) != 0) {
        group.user_data = framework::CMemoryBlock();
        group.user_data.AppendBytes(data, updated.DataSize());
    }
}

// (`line`: of the ASSERT)
void HandleUpdateGroup(LobbySession* session, const lobby::SocketAddress* sender, const UpdatedGroup& updated,
                       std::int32_t line) {
    AssertFromServer(session, sender, line);
    for (lobby::Group& parent : session->groups) {
        if (lobby::Group* const group = FindInside(parent, updated.GroupId()); group != nullptr) {
            UpdateGroup(*group, updated);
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

// Adds a group to this group's sorted list of visible groups (asserting that it isn't there yet).
void lobby::Group::AddVisibleGroup(lobby::Group* group) {
    if (groups.Contains(*group)) {
        FailWithSyncError(texts::kNotVisibleGroup, kNotVisibleLine);
    }
    groups.Insert(*group);
}

// Receives the lobby server's answer to a text-message request (GetTextMessage): when it is the text asked for, keeps
// its text and arguments for GetTextMessage to hand out.
void lobby::LobbySession::OnText(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kTextLine);
    const TextMessage received(message);
    if (received.Id() != session->textId) {
        return;
    }
    session->text = received.Text();
    session->textArguments = received.Arguments();
}

// Probably the lobby server's numbers (players, games, ...) for the groups that show them (flag bit 7).
void lobby::LobbySession::OnServerNumbers(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kServerNumbersLine);
    for (lobby::Group& group : session->groups) {
        if ((group.flags & kShowsServerNumbers) != 0) {
            group.SetServerNumbers(ServerNumbers(message).Numbers());
        }
    }
}

// The ids of a group's texts: stored in the session's copy of that group.
void lobby::LobbySession::OnGroupTextIds(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kGroupTextIdsLine);
    const GroupTextIds received(message);
    lobby::Group* const group = FindGroup(session, received.GroupId(), kGroupTextIdsFoundLine);
    group->text_ids = received.Ids();
}

// Probably the lobby server's image list of a group: stored in the session's copy of that group.
void lobby::LobbySession::OnGroupImages(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kGroupImagesLine);
    const GroupImages received(message);
    lobby::Group* const group = FindGroup(session, received.GroupId(), kGroupImagesFoundLine);
    group->images = received.Images();
}

// Probably the lobby server's update of a group: every group that shows it among its visible groups gets the new data.
void lobby::LobbySession::OnUpdateGroup(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleUpdateGroup(SessionOf(this), sender, UpdatedGroup(message), kUpdateGroupLine);
}

// The same for the message's second form (message 33), whose group entry has flags and a league.
void lobby::LobbySession::OnUpdateGroup2(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleUpdateGroup(SessionOf(this), sender, UpdatedGroup2(message), kUpdateGroup2Line);
}

// The lobby server's new player counts of a group: applied in every group that shows it among its visible groups.
void lobby::LobbySession::OnPlayerCounts(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kPlayerCountsLine);
    for (lobby::Group& parent : session->groups) {
        if (lobby::Group* const group = FindInside(parent, message->FirstDword()); group != nullptr) {
            group->SetPlayerCounts(message->DwordAt4(), message->DwordAt8(), message->DwordAt12());
        }
    }
}

// The lobby server removed a group from another group: the parent group (in the session's list) forgets it.
void lobby::LobbySession::OnRemoveGroup(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kRemoveGroupLine);
    const RemovedGroup removed(message);
    const std::uint32_t parent = removed.ParentId();
    lobby::Group* const group = FindGroup(session, parent, kRemoveGroupFoundLine);
    const std::uint32_t child = removed.GroupId();
    HideGroup(group, child);
    DebugLog(texts::kLogRemoveGroupFromGroup, parent, child);
}

// The list of lobby servers GetLobbyServer asked for: stores them and updates the protocol's players.
void lobby::LobbySession::OnServerList(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kServerListLine);
    AssertAnswerAwaited(session, kServerListLine + 1);
    auto* const connection = session->connection.get();
    connection->CheckPlayerIdle(sender);
    session->answerReceived = 1;
    session->serverData = ServerList(message).Servers();
    for (std::uint32_t i = 0; i < connection->GetPlayerCount(); ++i) {
        connection->ClosePlayer(connection->GetPlayerKeyAt(i));
    }
    session->server = nullptr;
}

// The index server's answer to GetPatchInfos: stores its lists, makes the sender the session's server and updates the
// protocol's players.
void lobby::LobbySession::OnPatchInfos(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    if (session->indexServer == 0) {
        FailWithDataError(texts::kIndexServer, kPatchInfosLine);
    }
    if (session->server != nullptr) {
        FailWithDataError(texts::kNoServer, kPatchInfosLine + 1);
    }
    AssertAnswerAwaited(session, kPatchInfosLine + 2);
    auto* const connection = session->connection.get();
    connection->CheckPlayerIdle(sender);
    session->answerReceived = 1;
    session->answerCode = kPatchInfosAnswered;
    const received::PatchInfos received(message);
    session->patch.offered = received.Offered();
    session->patch.servers = received.Servers();
    session->patch.files = received.Files();
    session->patch.versions = received.Versions();
    session->server = sender;
    for (std::uint32_t i = 0; i < connection->GetPlayerCount(); ++i) {
        lobby::SocketAddress* const key = connection->GetPlayerKeyAt(i);
        if (session->patch.offered != 0 || key != sender) {
            connection->ClosePlayer(key);
        }
    }
}

// The lobby server's chat response: each of its texts becomes a chat message for the session (and is logged).
void lobby::LobbySession::OnChatResponse(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(this);
    AssertFromServer(session, sender, kChatResponseLine);
    const ChatResponse response(message);
    for (const std::string& text : response.Texts()) {
        lobby::ChatMessage line(response.GroupId(), 0, &text, 0);
        session->AddChatMessage(&line);
        DebugLog(texts::kLogChatResponse, text.c_str());
    }
}

S3RE_METHOD(0x005ccc50, lobby::LobbySession::OnPatchInfos);
S3RE_METHOD(0x005cd310, lobby::LobbySession::OnServerList);
S3RE_METHOD(0x005d2420, lobby::LobbySession::OnChatResponse);
S3RE_METHOD(0x005d4e50, lobby::LobbySession::OnGroupImages);
S3RE_METHOD(0x005d5360, lobby::LobbySession::OnRemoveGroup);
S3RE_METHOD(0x005d7d60, lobby::LobbySession::OnGroupTextIds);
S3RE_METHOD(0x005d8270, lobby::LobbySession::OnText);
S3RE_METHOD(0x005d8580, lobby::LobbySession::OnPlayerCounts);
S3RE_METHOD(0x005d8a50, lobby::LobbySession::OnUpdateGroup);
S3RE_METHOD(0x005d9090, lobby::LobbySession::OnUpdateGroup2);
S3RE_METHOD(0x005d96b0, lobby::LobbySession::OnServerNumbers);

}  // namespace s3re::game
