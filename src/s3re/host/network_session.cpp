// The session's calls (network_session.h): lists of sessions and players, the players' message queues. What goes over
// the network is a Transport's affair (play_transport.h): our own connections (own_transport.cpp), also through a relay.
//
// The results, the order of the messages and the limits are those of Windows' DirectPlay, with which our first version
// was compared call by call (docs/network_layer.md).

#include "host/network_session.h"

#include <utility>

#include "game/texts.h"
#include "host/play_session.h"
#include "host/play_transport.h"
#include "host/relay_settings.h"
#include "log.h"
#include "platform/sockets.h"
#include "system/environment_variables.h"

namespace s3re::host {

namespace {

using game::framework::ThrowNetworkError;
namespace texts = game::texts;

constexpr milliseconds kSessionLifetime{5000};  // a session not heard of for this long is gone
constexpr milliseconds kSearchTime{1500};       // for a session the caller waits for

void Check(NetworkError error, const game::GameText& where) {
    if (error != NetworkError::kNone) {
        ThrowNetworkError(error, where);
    }
}

bool IsSet(const char* variable) {
    char value[4] = {};
    return LauncherOption(variable, value, sizeof(value)) == 1 && value[0] == '1';
}

std::string Option(const char* variable) {
    std::string value(LauncherOption(variable, nullptr, 0), '\0');
    value.resize(LauncherOption(variable, value.data(), static_cast<std::uint32_t>(value.size())));
    return value;
}

}  // namespace

NetworkOptions NetworkOptionsOfLauncher() {
    const RelayChoice relay =
        ChooseRelay({Option("S3RE_NETWORK_RELAY"), Option("S3RE_NETWORK_RELAY_KEY")}, StoredRelay());
    return {.loopback_only = IsSet("S3RE_NETWORK_LOOPBACK"), .relay = relay.address, .relay_key = relay.key};
}

bool HasNetwork() { return platform::Network().started; }

NetworkSession::NetworkSession(const std::string& search_host, const NetworkOptions& options)
    : play_(std::make_unique<PlaySession>()), transport_(NewOwnTransport(play_.get(), options)) {
    if (!play_->network.started) {
        ThrowNetworkError(NetworkError::kUnavailable, texts::kDPInitializeConnection);
    }
    play_->search_host = search_host;
}

NetworkSession::~NetworkSession() {
    if (std::unique_lock lock(play_->mutex); play_->open) {
        lock.unlock();
        Close();
    }
    transport_->Stop();
}

// --- Searching for sessions ------------------------------------------------

void NetworkSession::SearchAndWait(std::unique_lock<std::mutex>* lock, const Guid& instance) {
    const bool wasSearching = std::exchange(play_->searching, true);
    transport_->Start();
    transport_->SearchNow(lock);
    play_->changed.wait_for(*lock, kSearchTime, [&] { return play_->FindFound(instance) != nullptr; });
    play_->searching = wasSearching;
}

std::vector<CRunningSession> NetworkSession::FindSessions(const Guid& application, const std::string& password,
                                                          bool only_joinable) {
    const std::lock_guard lock(play_->mutex);
    if (!play_->searching) {
        play_->search_application = application;
        play_->search_password = password;
        play_->only_joinable = only_joinable;
        ++play_->search_number;
        play_->found.clear();
        play_->searching = true;
        transport_->SearchSoon();
        transport_->Start();
    }
    const auto now = Clock::now();
    std::erase_if(play_->found, [now](const Found& found) { return now - found.seen > kSessionLifetime; });
    std::vector<CRunningSession> listed;
    for (const Found& found : play_->found) {
        const bool hidden = !found.password_matches && (found.session.flags & kSessionPasswordRequired) != 0;
        if (!hidden && (!play_->only_joinable || Joinable(found.session))) {
            listed.push_back(found.session);
        }
    }
    return listed;
}

void NetworkSession::StopSearching() {
    const std::lock_guard lock(play_->mutex);
    play_->searching = false;
    play_->found.clear();
}

std::vector<Player> NetworkSession::PlayersOf(const Guid& instance) {
    std::unique_lock lock(play_->mutex);
    if (play_->FindFound(instance) == nullptr) {
        SearchAndWait(&lock, instance);
    }
    const Found* const found = play_->FindFound(instance);
    if (found == nullptr) {
        ThrowNetworkError(NetworkError::kNoSessions, texts::kDPEnumPlayers);
    }
    return found->players;
}

// --- Opening and closing ---------------------------------------------------

void NetworkSession::Host(const CRunningSession& session, const std::string& password) {
    std::unique_lock lock(play_->mutex);
    if (play_->open) {
        ThrowNetworkError(NetworkError::kAlreadyOpen, texts::kDPOpen);
    }
    Check(transport_->Host(&lock, WithPasswordFlag(session, password), password), texts::kDPOpen);
}

void NetworkSession::Join(const Guid& application, const Guid& instance, const std::string& password) {
    std::unique_lock lock(play_->mutex);
    if (play_->open) {
        ThrowNetworkError(NetworkError::kAlreadyOpen, texts::kDPOpen);
    }
    if (play_->FindFound(instance) == nullptr) {
        play_->search_application = application;
        play_->search_password = password;
        ++play_->search_number;
        SearchAndWait(&lock, instance);
    }
    const Found* const known = play_->FindFound(instance);
    if (known == nullptr) {
        ThrowNetworkError(NetworkError::kNoSessions, texts::kDPOpen);
    }
    const Found found = *known;  // (the transport lets go of the mutex)
    const NetworkError error = transport_->Join(&lock, application, password, found);
    if (error != NetworkError::kClosedToNewPlayers) {
        play_->searching = false;  // (else it goes on)
    }
    if (error != NetworkError::kNone) {
        S3RE_LOG("network: joining failed (0x%08x)", static_cast<unsigned>(error));
        ThrowNetworkError(error, texts::kDPOpen);
    }
}

void NetworkSession::Close() {
    std::unique_lock lock(play_->mutex);
    play_->searching = false;
    if (!play_->open) {
        ThrowNetworkError(NetworkError::kNoSessions, texts::kDPClose);
    }
    while (!play_->locals.empty()) {
        const std::uint32_t id = play_->locals.front().id;
        if (play_->players.erase(id) != 0) {
            transport_->PlayerDestroyed(id);
        }
        play_->locals.pop_front();
    }
    transport_->Leave(&lock);
    S3RE_LOG("network: session closed");
}

// --- The session's description ---------------------------------------------

CRunningSession NetworkSession::Description() {
    const std::lock_guard lock(play_->mutex);
    if (!play_->open) {
        ThrowNetworkError(NetworkError::kNoSessions, texts::kDPGetSessionDesc);
    }
    play_->session.current_players = play_->PlayerCount();
    return play_->session;
}

void NetworkSession::Change(const CRunningSession& session) {
    const std::lock_guard lock(play_->mutex);
    if (!play_->open) {
        ThrowNetworkError(NetworkError::kNoSessions, texts::kDPSetSessionDesc);
    }
    if (!transport_->IsHost()) {
        ThrowNetworkError(NetworkError::kAccessDenied, texts::kDPSetSessionDesc);
    }
    if (session.max_players != 0 && session.max_players < play_->PlayerCount()) {
        ThrowNetworkError(NetworkError::kInvalidParameters, texts::kDPSetSessionDesc);
    }
    CRunningSession changed = WithPasswordFlag(session, play_->password);
    changed.instance = play_->session.instance;
    changed.application = play_->session.application;
    changed.current_players = play_->PlayerCount();
    play_->ChangeSession(changed);
    transport_->SessionChanged();
}

// --- Players ---------------------------------------------------------------

std::vector<Player> NetworkSession::Players() {
    const std::lock_guard lock(play_->mutex);
    if (!play_->open) {
        ThrowNetworkError(NetworkError::kNoSessions, texts::kDPEnumPlayers);
    }
    std::vector<Player> players;
    for (const auto& [id, player] : play_->players) {
        players.push_back(player);
    }
    return players;
}

std::uint32_t NetworkSession::CreatePlayer(const std::string& short_name, const std::string& long_name,
                                           std::span<const std::uint8_t> data, void* message_event) {
    const std::lock_guard lock(play_->mutex);
    if (!play_->open) {
        ThrowNetworkError(NetworkError::kInvalidParameters, texts::kDPCreatePlayer);
    }
    const CRunningSession& session = play_->session;
    if ((session.flags & kSessionNewPlayersDisabled) != 0 ||
        (session.max_players != 0 && play_->PlayerCount() >= session.max_players)) {
        ThrowNetworkError(NetworkError::kSessionFull, texts::kDPCreatePlayer);
    }
    const Player player{transport_->NewPlayerId(), short_name, long_name, {data.begin(), data.end()}};
    play_->AddPlayer(player, true);
    play_->locals.push_back({.id = player.id, .event = message_event});
    transport_->PlayerCreated(player);
    return player.id;
}

void NetworkSession::DestroyPlayer(std::uint32_t id) {
    const std::lock_guard lock(play_->mutex);
    if (!play_->open || play_->players.count(id) == 0) {
        ThrowNetworkError(NetworkError::kUnknownPlayer, texts::kDPDestroyPlayer);
    }
    if (play_->FindLocal(id) == nullptr && !transport_->IsHost()) {
        ThrowNetworkError(NetworkError::kAccessDenied, texts::kDPDestroyPlayer);
    }
    transport_->PlayerDestroyed(id);
    play_->RemovePlayer(id);
}

std::vector<std::uint8_t> NetworkSession::PlayerData(std::uint32_t id) {
    const std::lock_guard lock(play_->mutex);
    const auto known = play_->players.find(id);
    if (known == play_->players.end()) {
        ThrowNetworkError(NetworkError::kUnknownPlayer, texts::kDPGetPlayerData);
    }
    return known->second.data;
}

void NetworkSession::SetPlayerData(std::uint32_t id, std::span<const std::uint8_t> data) {
    const std::lock_guard lock(play_->mutex);
    const auto known = play_->players.find(id);
    if (known == play_->players.end()) {
        ThrowNetworkError(NetworkError::kUnknownPlayer, texts::kDPSetPlayerData);
    }
    if (play_->FindLocal(id) == nullptr) {
        ThrowNetworkError(NetworkError::kAccessDenied, texts::kDPSetPlayerData);
    }
    play_->SetPlayerData(id, {data.begin(), data.end()});  // (the player itself gets the message too)
    transport_->PlayerDataSet(known->second);
}

// --- Messages --------------------------------------------------------------

std::uint32_t NetworkSession::MessageCount(std::uint32_t player) {
    const std::lock_guard lock(play_->mutex);
    const LocalPlayer* const local = play_->FindLocal(player);
    if (player != 0 && local == nullptr && play_->players.count(player) == 0) {
        ThrowNetworkError(NetworkError::kUnknownPlayer, texts::kDPGetMessageCount);
    }
    return local != nullptr ? static_cast<std::uint32_t>(local->queue.size()) : 0;
}

std::optional<Message> NetworkSession::Receive(std::uint32_t player, std::size_t room) {
    const std::lock_guard lock(play_->mutex);
    LocalPlayer* const local = play_->FindLocal(player);
    if (local == nullptr || local->queue.empty()) {
        return std::nullopt;
    }
    if (local->queue.front().data.size() > room) {
        ThrowNetworkError(NetworkError::kBufferTooSmall, texts::kDPReceive);
    }
    Message message = std::move(local->queue.front());
    local->queue.pop_front();
    return message;
}

void NetworkSession::Send(std::uint32_t from, std::uint32_t to, std::span<const std::uint8_t> data) {
    const std::lock_guard lock(play_->mutex);
    NetworkError error = NetworkError::kNone;
    if (data.empty()) {
        error = NetworkError::kInvalidParameters;
    } else if (play_->players.count(from) == 0) {
        error = NetworkError::kUnknownPlayer;
    } else if (play_->FindLocal(from) == nullptr) {
        error = NetworkError::kAccessDenied;
    } else if (to != kAllPlayers && play_->players.count(to) == 0) {
        error = NetworkError::kInvalidParameters;
    }
    Check(error, texts::kDPSend);
    if (to == from) {
        return;  // (a player's message to itself is not delivered)
    }
    Message message;
    message.from = from;
    message.data.assign(data.begin(), data.end());
    if (to == kAllPlayers) {
        play_->Notify(message, from);
        transport_->Send(from, to, data);
    } else if (LocalPlayer* const local = play_->FindLocal(to)) {
        PlaySession::Queue(local, message);
    } else {
        transport_->Send(from, to, data);
    }
}

}  // namespace s3re::host
