// The game's network session and its players (DirectX\netsession.cpp; class names from RTTI, member names ours, from
// the log texts): DirectX::CGameNetSession, with a sorted index of its players, DirectX::CGameLocalPlayer and
// DirectX::CGameRemotePlayer, whose members catch the exception of a failed call, log it, report it to the session and
// go on.

#include "containers/vector.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/local_player.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/network_error.h"
#include "game/framework/running_session.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "registration.h"
#include "system/clock.h"
#include "system/threads.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using framework::CGameNetSession;
using framework::CPlayer;
using framework::CRunningSession;
using framework::NetworkError;
using framework::NetworkException;
using PlayerIndex = framework::SessionPlayerIndex;

constexpr std::uint32_t kFindSessionMilliseconds = 20000;
constexpr std::uint32_t kFindSessionPollMilliseconds = 250;
constexpr std::uint32_t kLineSessionLost = 677;
constexpr std::uint32_t kLineHost = 684;
constexpr std::uint32_t kGuaranteed = 1;  // a message's flags in the log: every message arrives

std::uint32_t CodeOf(const NetworkException* exception) { return static_cast<std::uint32_t>(exception->error); }

// The end of every catch: the error reported to the player's session, the exception deleted.
void ReportAndDelete(const CPlayer* player, NetworkException* exception) {
    player->session->ReportError(exception->error);
    delete exception;
}

}  // namespace

// ---------------------------------------------------------------------------
// CGameNetSession
// ---------------------------------------------------------------------------

framework::CGameNetSession::CGameNetSession(const Guid& application_) : application(application_) {}

framework::CGameNetSession::~CGameNetSession() noexcept(false) { Close(); }

host::NetworkSession& framework::CGameNetSession::Network() {
    if (network == nullptr) {
        ThrowNetworkError(NetworkError::kNotConnected, texts::kDPConnect);
    }
    return *network;
}

// Purpose: closes the session if one is open and empties the player index.
void framework::CGameNetSession::Close() {
    if (open) {
        DPClose();
    }
    playerIndex.Clear();
}

// Purpose: gets ready for a new game.
void framework::CGameNetSession::Startup() {
    playerIndex.Clear();
    network.reset();
}

// Purpose: starts the network anew and remembers which computer's sessions it looks for.
void framework::CGameNetSession::Connect(const std::string& host) {
    network.reset();  // (first: it holds ports)
    network = std::make_unique<host::NetworkSession>(host);
    search_host = host;
}

// Purpose: the place of a player's entry in the index: false when the
// session has no such player.
bool framework::CGameNetSession::FindIndex(std::uint32_t id, std::int32_t* at) {
    const PlayerIndex key{id, nullptr};
    *at = std::max(playerIndex.IndexOf(key), 0);
    return playerIndex.Contains(key);
}

// The players already in the session that was opened (0x5bc5f0).
void framework::CGameNetSession::IndexPlayers() {
    open = true;
    for (const host::Player& player : Network().Players()) {
        framework::CGameNetSession::OnCreatePlayer(player);
    }
}

// Purpose: opens a session as its host (Open 0x5bb840).
void framework::CGameNetSession::Host(const CRunningSession& session, const std::string& password) {
    CRunningSession wanted = session;
    wanted.application = application;
    Network().Host(wanted, password);
    IndexPlayers();
}

// Purpose: joins a session (Open 0x5bb840).
void framework::CGameNetSession::Join(const Guid& instance, const std::string& password) {
    Network().Join(application, instance, password);
    IndexPlayers();
}

// Purpose: logs an error of the network that doesn't stop the game.
void framework::CGameNetSession::ReportError(NetworkError error) {
    DebugLog(texts::kDPlayErrorReported, static_cast<std::uint32_t>(error));
}

CPlayer* framework::CGameNetSession::CreateRemotePlayer(const host::Player& player) {
    return new CRemotePlayer(player);
}

// Purpose: a player joined: makes its record and adds it to the player index.
void framework::CGameNetSession::OnCreatePlayer(const host::Player& created) {
    CPlayer* const player = CreateRemotePlayer(created);
    player->SetSession(this);
    playerIndex.Insert(PlayerIndex{player->id, player});
}

// Purpose: a player left: its record deleted and its index entry removed.
void framework::CGameNetSession::OnDestroyPlayer(std::uint32_t id) {
    std::int32_t at = 0;
    if (FindIndex(id, &at)) {
        delete playerIndex[at].player;
        // (deleting the local player takes its entry out itself)
        if (FindIndex(id, &at)) {
            playerIndex.RemoveAt(at);
        }
    }
}

// (The game's session, net::NetSession, handles these.)
void framework::CGameNetSession::OnSetPlayerData(std::uint32_t) {}

void framework::CGameNetSession::OnSessionLost() {
    Win32_ThrowAssertmentFailed(texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineSessionLost);
}

void framework::CGameNetSession::OnHost() {
    Win32_ThrowAssertmentFailed(texts::kNotSupportedYet.c_str(), texts::kNetsessionFile.c_str(), kLineHost);
}

// Purpose: hands what the session told its local player to the handler for it.
void framework::CGameNetSession::OnSystemMessage(const host::Message& message) {
    using Kind = host::Message::Kind;
    std::int32_t at = 0;
    switch (message.kind) {
    case Kind::kSessionLost:
        DebugLog(texts::kDPSysSessionLost);
        OnSessionLost();
        return;
    case Kind::kPlayerLeft:
        DebugLog(texts::kDPSysDestroyPlayer);
        if (FindIndex(message.player.id, &at)) {
            OnDestroyPlayer(message.player.id);
        }
        return;
    case Kind::kPlayerCreated:
        DebugLog(texts::kDPSysCreatePlayer);
        if (!FindIndex(message.player.id, &at)) {
            OnCreatePlayer(message.player);
        }
        return;
    case Kind::kHost:
        DebugLog(texts::kDPSysHost);
        OnHost();
        return;
    case Kind::kPlayerDataChanged: OnSetPlayerData(message.player.id); return;
    case Kind::kSessionChanged: DebugLog(texts::kDPSysSetSessionDesc); return;  // (nobody needs to know)
    case Kind::kFromPlayer: return;                                             // (not the session's; ReceiveFrom)
    }
}

// Purpose: the player record of an id (of an unknown one: the
// first player's, as the original's checked index gives it).
CPlayer* framework::CGameNetSession::GetPlayer(std::uint32_t id) {
    std::int32_t at = 0;
    return playerIndex.ValueAt(FindIndex(id, &at) ? at : 0).player;
}

// Purpose: closes the session: deletes the player records, leaves, and starts the network anew with the same search
// address.
void framework::CGameNetSession::DPClose() {
    DebugLog(texts::kNetCloseBegin);
    for (PlayerIndex& entry : playerIndex) {
        delete entry.player;
        entry.player = nullptr;
    }
    playerIndex.Clear();
    try {
        Network().Close();
        Connect(std::string(search_host));
    } catch (...) {
        open = false;
        DebugLog(texts::kNetCloseEndException);
        throw;
    }
    open = false;
    DebugLog(texts::kNetCloseEnd);
}

// Purpose: the description of the open session.
CRunningSession framework::CGameNetSession::GetSessionDesc() { return Network().Description(); }

// Purpose: looks for a session for up to 20 seconds.
std::optional<CRunningSession> framework::CGameNetSession::FindSession(const Guid& instance,
                                                                       const std::string& password) {
    std::optional<CRunningSession> found;
    const std::uint32_t start = Milliseconds();
    DebugLog(texts::kNetStartFindSession);
    for (;;) {
        if (Milliseconds() - start >= kFindSessionMilliseconds) {
            Network().StopSearching();
            break;
        }
        for (const CRunningSession& session : Network().FindSessions(application, password, false)) {
            if (session.instance == instance) {
                found = session;
                DebugLog(texts::kNetFoundSession);
                break;
            }
        }
        if (found) {
            break;
        }
        PauseThread(kFindSessionPollMilliseconds);
    }
    DebugLog(texts::kNetStopFindSession, static_cast<std::uint32_t>(found ? 1 : 0));
    return found;
}

// Purpose: the running games that can be joined, as far as they were heard of.
containers::SortedVector<CRunningSession> framework::CGameNetSession::FindSessions(const std::string& password) {
    containers::SortedVector<CRunningSession> sessions;
    for (const CRunningSession& session : Network().FindSessions(application, password, true)) {
        sessions.Insert(session);
    }
    return sessions;
}

containers::SortedPointerVector<CPlayer> framework::CGameNetSession::Players() {
    containers::SortedPointerVector<CPlayer> players;
    for (const PlayerIndex& entry : playerIndex) {
        players.Insert(entry.player);
    }
    return players;
}

containers::SortedPointerVector<CPlayer> framework::CGameNetSession::PlayersOf(const CRunningSession& session) {
    containers::SortedPointerVector<CPlayer> players;
    for (const host::Player& one : Network().PlayersOf(session.instance)) {
        CPlayer* const player = new framework::CRemotePlayer(one);
        player->SetSession(this);
        players.Insert(player);
    }
    return players;
}

// ---------------------------------------------------------------------------
// CGameLocalPlayer
// ---------------------------------------------------------------------------

framework::CGameLocalPlayer::~CGameLocalPlayer() noexcept(false) {
    if (id != 0) {
        framework::CGameLocalPlayer::Clear();
    }
}

// Purpose: removes the local player from the session (and its index).
void framework::CGameLocalPlayer::Clear() {
    std::int32_t at = 0;
    if (session->FindIndex(id, &at)) {
        session->playerIndex.RemoveAt(at);
    }
    if (sessionLost) {
        id = 0;
    }
    try {
        framework::CLocalPlayer::Clear();
    } catch (NetworkException* exception) {
        DebugLog(texts::kDPlayDestroyPlayerError, CodeOf(exception), id);
        ReportAndDelete(this, exception);
    }
}

namespace {

// GetPlayerData with the catch (the local and remote players' slot 2): no data then.
std::vector<std::uint8_t> GetPlayerDataCatching(CPlayer* player) {
    try {
        return player->framework::CPlayer::GetPlayerData();
    } catch (NetworkException* exception) {
        DebugLog(texts::kDPlayGetPlayerDataError, CodeOf(exception), player->id, 0u);
        ReportAndDelete(player, exception);
        return {};
    }
}

}  // namespace

std::vector<std::uint8_t> framework::CGameLocalPlayer::GetPlayerData() { return GetPlayerDataCatching(this); }

void framework::CGameLocalPlayer::Send(const CPlayer* to, std::span<const std::uint8_t> data) {
    try {
        framework::CLocalPlayer::Send(to, data);
    } catch (NetworkException* exception) {
        if (to != nullptr) {
            DebugLog(texts::kDPlaySendError, CodeOf(exception), id, to->id, kGuaranteed);
        } else {
            DebugLog(texts::kDPlaySendToAllError, CodeOf(exception), id, kGuaranteed);
        }
        ReportAndDelete(this, exception);
    }
}

std::uint32_t framework::CGameLocalPlayer::GetMessageCount() {
    try {
        return framework::CLocalPlayer::GetMessageCount();
    } catch (NetworkException* exception) {
        DebugLog(texts::kDPlayGetMessageCountError, CodeOf(exception), id);
        session->OnSessionLost();
        delete exception;
        sessionLost = true;
        return 0;
    }
}

void framework::CGameLocalPlayer::Create(const std::string& shortName, const std::string& longName,
                                         std::span<const std::uint8_t> data) {
    framework::CLocalPlayer::Create(shortName, longName, data);
    session->playerIndex.Insert(PlayerIndex{id, this});
    sessionLost = false;
}

CPlayer* framework::CGameLocalPlayer::ReceiveFrom(std::span<std::uint8_t> room, std::uint32_t* size) {
    const std::optional<host::Message> message = Receive(room.size());
    if (!message) {
        return nullptr;
    }
    if (message->kind != host::Message::Kind::kFromPlayer) {
        session->OnSystemMessage(*message);
        return nullptr;
    }
    *size = static_cast<std::uint32_t>(message->data.size());
    std::memcpy(room.data(), message->data.data(), message->data.size());
    std::int32_t at = 0;
    if (!session->FindIndex(message->from, &at)) {
        DebugLog(texts::kNetUnknownSender, message->from);
        return nullptr;
    }
    return session->GetPlayer(message->from);
}

// ---------------------------------------------------------------------------
// CGameRemotePlayer
// ---------------------------------------------------------------------------

std::vector<std::uint8_t> framework::CGameRemotePlayer::GetPlayerData() { return GetPlayerDataCatching(this); }

void framework::CGameRemotePlayer::DestroyPlayer() {
    try {
        framework::CRemotePlayer::DestroyPlayer();
    } catch (NetworkException* exception) {
        DebugLog(texts::kDPlayKillError, CodeOf(exception), id);
        ReportAndDelete(this, exception);
    }
}

S3RE_METHOD(0x005bb410, framework::CGameNetSession::CGameNetSession);
S3RE_METHOD(0x005bb520, framework::CGameNetSession::~CGameNetSession);
S3RE_METHOD(0x005bb630, framework::CGameNetSession::Startup);
S3RE_METHOD(0x005bb790, framework::CGameNetSession::Close);
S3RE_METHOD(0x005bb810, framework::CGameNetSession::Connect);
S3RE_METHOD(0x005bb950, framework::CGameNetSession::DPClose);
S3RE_METHOD(0x005bbd10, framework::CGameNetSession::GetSessionDesc);
S3RE_METHOD(0x005bbd60, framework::CGameNetSession::FindSessions);
S3RE_METHOD(0x005bbed0, framework::CGameNetSession::FindSession);
S3RE_METHOD(0x005bbfe0, framework::CGameNetSession::PlayersOf);
S3RE_METHOD(0x005bc950, framework::CGameNetSession::OnCreatePlayer);
S3RE_METHOD(0x005bcad0, framework::CGameNetSession::OnDestroyPlayer);
S3RE_METHOD(0x005bcdc0, framework::CGameNetSession::OnSystemMessage);
S3RE_METHOD(0x005bd080, framework::CGameNetSession::GetPlayer);
S3RE_METHOD(0x005bd330, framework::CGameLocalPlayer::Clear);

}  // namespace s3re::game
