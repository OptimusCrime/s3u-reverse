// CLobbySession::OnResult (0x005cd820, Dirk\lobbyclient.cpp): a result code
// from the lobby or index server or from a chat partner.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {
std::uint32_t Lobby_CLMResult_GetDword4(framework::CLMGeneric* self);  // the result
std::uint32_t Lobby_CLMResult_GetDword8(framework::CLMGeneric* self);  // its value (a player, for a private chat)

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kLogonPending = 3;      // LogonRetval while the logon runs
constexpr std::uint32_t kResultUpdatesAll = 8;  // after it the index server's players are all updated

constexpr std::int32_t kFoundLine = 1540;

// The lobby server's answers to a logon.
struct LogonResult {
    std::uint32_t result;
    std::int32_t lobbyLine;   // ASSERT(bLobbyServer)
    std::int32_t retvalLine;  // ASSERT(LogonRetval == LogonPending); the lower line comes first
    std::uint32_t newRetval;
};
constexpr LogonResult kLogonResults[] = {
    {1, 1556, 1557, 1},    {2, 1562, 1563, 4},     {3, 1568, 1569, 5},     {5, 1574, 1575, 6},
    {6, 1580, 1581, 7},    {7, 1586, 1587, 8},     {103, 1592, 1593, 9},   {104, 1598, 1599, 10},
    {105, 1604, 1605, 11}, {109, 1610, 1611, 12},  {102, 1551, 1550, 0},
};

// The index server's answers.
struct IndexServerResult {
    std::uint32_t result;
    std::int32_t line;  // ASSERT(bIndexServer)
};
constexpr IndexServerResult kIndexServerResults[] = {{8, 1616}, {9, 1621}};

// A chat partner's answers.
constexpr std::uint32_t kAcceptPrivateChat = 100;
constexpr std::uint32_t kRefusePrivateChat = 101;
constexpr std::int32_t kAcceptLine = 1629;
constexpr std::int32_t kRefuseLine = 1637;
constexpr std::uint32_t kStatusPrivateChat = 4;
constexpr std::uint32_t kStatusChatAccepted = 0;
constexpr std::uint32_t kStatusChatRefused = 3;

// The results that only become a status message.
struct StatusResult {
    std::uint32_t result;
    std::uint32_t category;
    std::uint32_t code;
};
constexpr StatusResult kStatusResults[] = {
    {10, 1, 4}, {12, 1, 0}, {98, 2, 6}, {11, 2, 5}, {106, 7, 3}, {108, 7, 0}, {kRefusePrivateChat, 1, 4},
};

template <class Entry, std::size_t n>
const Entry* EntryOf(const Entry (&table)[n], std::uint32_t result) {
    for (const Entry& entry : table) {
        if (entry.result == result) {
            return &entry;
        }
    }
    return nullptr;
}

bool FromChatPartner(const LobbySession* session, const lobby::SocketAddress* sender) {
    for (const lobby::PrivateChat& chat : session->privateChats) {
        if (chat.address == sender) {
            return true;
        }
    }
    return false;
}

void UpdatePlayers(LobbySession* session, const lobby::SocketAddress* sender, bool keepSender) {
    auto* const protocol = session->connection;
    for (std::uint32_t i = 0; i < protocol->GetPlayerCount(); ++i) {
        lobby::SocketAddress* const key = protocol->GetPlayerKeyAt(i);
        if (!keepSender || key != sender) {
            protocol->Update_608ea0(key);
        }
    }
}

// The sender is our server from now on.
void TakeServer(LobbySession* session, lobby::SocketAddress* sender) {
    session->server = sender;
    if (session->lobbyServer != 0) {
        UpdatePlayers(session, sender, session->logonRetval == 0);
    }
    if (session->indexServer != 0) {
        UpdatePlayers(session, sender, session->answerCode != kResultUpdatesAll);
    }
}

void OnLogonResult(LobbySession* session, lobby::SocketAddress* sender, const LogonResult& r) {
    const auto checkRetval = [&] {
        if (session->logonRetval != kLogonPending) {
            FailWithDataError(texts::kLogonRetvalPending, r.retvalLine);
        }
    };
    if (r.retvalLine < r.lobbyLine) {
        checkRetval();
    }
    if (session->lobbyServer == 0) {
        FailWithDataError(texts::kLobbyServer, r.lobbyLine);
    }
    checkRetval();
    session->logonRetval = r.newRetval;
    TakeServer(session, sender);
}

// The private chat a partner answered.
lobby::PrivateChat* AnsweredChat(LobbySession* session, const lobby::SocketAddress* sender, std::uint32_t partner,
                                 std::int32_t firstLine) {
    lobby::PrivateChat* const chat = FindPrivateChat(session, partner);
    if (chat == nullptr) {
        FailWithSyncError(texts::kIndexFound, firstLine);
    }
    if (chat->address != sender) {
        FailWithDataError(texts::kChatIndexAddressIsSender, firstLine + 1);
    }
    if (chat->flag174 != 0) {
        FailWithDataError(texts::kChatIndexNotAccepted, firstLine + 2);
    }
    return chat;
}

}  // namespace

// Purpose: a result code from the lobby or index server or from a chat
// partner: logon answers set the logon state and make the sender our
// server; private chat answers accept or refuse the chat; others become
// status messages for the lobby screen (probably).
void LobbyClient_CLobbySession_OnResult(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                        framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    if (!FromChatPartner(session, sender) && session->server != nullptr && session->server != sender) {
        FailWithDataError(texts::kFoundOrNoServerOrServer, kFoundLine);
    }
    const std::uint32_t result = Lobby_CLMResult_GetDword4(message);
    session->answerCode = result;
    DebugLog(texts::kLogResult, result);

    if (const LogonResult* const logon = EntryOf(kLogonResults, result); logon != nullptr) {
        OnLogonResult(session, sender, *logon);
        return;
    }
    if (const IndexServerResult* const answer = EntryOf(kIndexServerResults, result); answer != nullptr) {
        if (session->indexServer == 0) {
            FailWithDataError(texts::kIndexServer, answer->line);
        }
        session->answerReceived = 1;
        TakeServer(session, sender);
        return;
    }
    if (result == kAcceptPrivateChat) {
        const std::uint32_t partner = Lobby_CLMResult_GetDword8(message);
        DebugLog(texts::kLogAcceptPrivateChat, partner);
        AnsweredChat(session, sender, partner, kAcceptLine)->flag174 = 1;
        AppendStatus(session, kStatusPrivateChat, kStatusChatAccepted, partner);
        return;
    }
    if (result == kRefusePrivateChat) {
        const std::uint32_t partner = Lobby_CLMResult_GetDword8(message);
        AnsweredChat(session, sender, partner, kRefuseLine);
        AppendStatus(session, kStatusPrivateChat, kStatusChatRefused, partner);
    }
    if (const StatusResult* const status = EntryOf(kStatusResults, result); status != nullptr) {
        AppendStatus(session, status->category, status->code, Lobby_CLMResult_GetDword8(message));
        return;
    }
    DebugLog(texts::kLogUnknownResult, result);
}

S3RE_FUNCTION(0x005cd820, LobbyClient_CLobbySession_OnResult);

}  // namespace s3re::game
