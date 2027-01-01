#pragma once

// A network game's session: looking for the others' sessions, opening or joining one, its players, and the messages
// between them.
//
// An object is one computer's side. Its thread receives, answers and searches (play_transport.h); the game's threads
// call the functions here, which take the messages out of the players' queues. A call that fails throws the game's
// NetworkException.

#include "game/framework/network_error.h"
#include "game/framework/running_session.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace s3re::host {

using game::framework::CRunningSession;
using game::framework::Guid;
using game::framework::NetworkError;

struct NetworkOptions {
    bool loopback_only = false;  // listen and search on this computer only
    std::string relay = {};      // "HOST[:PORT]"; empty, or no such address: direct connections
    std::string relay_key = {};
};

// S3RE_NETWORK_LOOPBACK=1 (everything on this computer, 127.0.0.1, for the checks that run several games here),
// and the relay of the command line, the environment or the settings (relay_settings.h).
NetworkOptions NetworkOptionsOfLauncher();

// Whether this computer has a network at all.
bool HasNetwork();

struct Player {
    std::uint32_t id = 0;  // never 0 in a session
    std::string short_name;
    std::string long_name;
    std::vector<std::uint8_t> data;  // what the player wants the others to know (SetPlayerData)
};

// What a local player finds in its queue.
struct Message {
    enum class Kind {
        kFromPlayer,
        kPlayerCreated,
        kPlayerLeft,  // also the last message of a local player whom the host threw out
        kPlayerDataChanged,
        kSessionChanged,
        kSessionLost,  // the host is gone, and the session doesn't go on without it
        kHost,         // this computer is the host now
    };
    Kind kind = Kind::kFromPlayer;
    std::uint32_t from = 0;          // kFromPlayer
    std::vector<std::uint8_t> data;  // kFromPlayer
    Player player;                   // the messages about a player
};

struct PlaySession;
class Transport;

class NetworkSession {
public:
    static constexpr std::uint32_t kAllPlayers = 0;

    // `search_host`: the computer whose sessions are looked for; empty: all of the local network.
    explicit NetworkSession(const std::string& search_host, const NetworkOptions& options = NetworkOptionsOfLauncher());
    ~NetworkSession();
    NetworkSession(const NetworkSession&) = delete;
    NetworkSession& operator=(const NetworkSession&) = delete;

    // Starts looking for sessions of this application, unless that is going on, and returns those heard of so far.
    // (A search that goes on keeps the arguments it was started with until it is stopped.)
    std::vector<CRunningSession> FindSessions(const Guid& application, const std::string& password, bool only_joinable);
    void StopSearching();  // and forgets what was found
    // The players of a session that was found; looks for it a moment when it is not known.
    std::vector<Player> PlayersOf(const Guid& instance);

    // Opens a session, as its host; its `instance` is chosen here.
    void Host(const CRunningSession& session, const std::string& password);
    void Join(const Guid& application, const Guid& instance, const std::string& password);
    void Close();

    CRunningSession Description();
    void Change(const CRunningSession& session);  // the host only

    std::vector<Player> Players();
    // A player of this computer: its id. `message_event` is raised (RaiseSignal) with every message for it.
    std::uint32_t CreatePlayer(const std::string& short_name, const std::string& long_name,
                               std::span<const std::uint8_t> data, void* message_event);
    void DestroyPlayer(std::uint32_t id);  // the host can destroy the others' too
    std::vector<std::uint8_t> PlayerData(std::uint32_t id);
    void SetPlayerData(std::uint32_t id, std::span<const std::uint8_t> data);

    std::uint32_t MessageCount(std::uint32_t player);
    // The next message for a local player. One with more bytes than `room` stays in the queue: kBufferTooSmall.
    std::optional<Message> Receive(std::uint32_t player, std::size_t room);
    // To one player or to all of them but the sender. Everything arrives, and in order.
    void Send(std::uint32_t from, std::uint32_t to, std::span<const std::uint8_t> data);

private:
    // Waits for a search's answers; `instance`: until this session was found.
    void SearchAndWait(std::unique_lock<std::mutex>* lock, const Guid& instance);

    std::unique_ptr<PlaySession> play_;
    std::unique_ptr<Transport> transport_;
};

}  // namespace s3re::host
