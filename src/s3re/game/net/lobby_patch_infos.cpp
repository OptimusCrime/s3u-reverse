// CLobbySession::GetPatchInfos (0x005c50a0, Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using lobby::LobbySession;

constexpr std::uint32_t kWithPort = 1;          // GetText's argument
constexpr std::uint32_t kHostNotFound = 11001;  // WSAHOST_NOT_FOUND
constexpr std::uint32_t kTryAgain = 11002;      // WSATRY_AGAIN
constexpr std::uint32_t kAnswerOk = 102;        // the answer codes that count as success
constexpr std::uint32_t kAnswerOkToo = 9;

// CLobbyClientError's codes.
constexpr std::uint32_t kErrorLost = 7;
constexpr std::uint32_t kErrorUnresolved = 6;
constexpr std::uint32_t kErrorAnswer = 10;

[[noreturn]] void Fail(const GameText& where, std::uint32_t code) {
    const msvc6::String text(where.c_str());
    throw new lobby::CLobbyClientError(&text, code);
}

// Looks the servers' addresses up, so that a server that isn't found is an
// error before anything is sent.
void ResolveAddresses(LobbySession* session) {
    std::uint32_t code = 0;
    try {
        for (lobby::SocketAddress& address : session->indexServerAddresses) {
            msvc6::String text;
            address.GetText(&text, kWithPort);
        }
        return;
    } catch (lobby::CSocketError* exception) {
        code = exception->GetCode();
        delete exception;
    }
    Fail(texts::kLobbyClientGetPatchInfos,
         code == kHostNotFound || code == kTryAgain ? kErrorUnresolved : kErrorLost);
}

void AskServers(LobbySession* session, const lobby::GameVersion& version) {
    for (const lobby::SocketAddress& address : session->indexServerAddresses) {
        lobby::SocketAddress* const server = session->AddSender(&address);
        session->connection->OpenPlayer(server);
        lobby::CLMCheckFileVersion request(version.number, version.group, version.build);
        session->connection->SendProtocolMessage(server, &request, 0);
    }
}

}  // namespace

S3RE_METHOD(0x005c50a0, lobby::LobbySession::GetPatchInfos);

// Purpose: asks the lobby's index servers which patches exist for this
// version of the game (a CheckFileVersion request to every server address)
// and, on a later call, hands back their answer.
bool lobby::LobbySession::GetPatchInfos(const GameVersion& version, PatchInfos* infos) {
    if (connectionLost != 0) {
        Fail(texts::kLobbyGetPatchInfos, kErrorLost);
    }
    const GameLock locked(lock);
    if (protocolPending == 0) {
        indexServer = 1;
        patch = PatchInfos();
        protocolPending = 1;
        answerReceived = 0;
        ResolveAddresses(this);
        AskServers(this, version);
    }
    if (answerReceived == 0) {
        return false;
    }
    answerReceived = 0;
    protocolPending = 0;
    if (answerCode != kAnswerOk && answerCode != kAnswerOkToo) {
        Fail(texts::kLobbyGetPatchInfos, kErrorAnswer);
    }
    *infos = patch;
    return true;
}

}  // namespace s3re::game
