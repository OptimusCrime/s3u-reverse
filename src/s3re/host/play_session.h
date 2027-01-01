#pragma once

// What a NetworkSession knows: the description, the players, the messages waiting for
// ours, and the sessions a search found. The game's calls (network_session.cpp) and whatever carries them over the
// network (play_transport.h) both work on it, always with `mutex` held.

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "game/framework/running_session.h"
#include "host/network_session.h"
#include "platform/sockets.h"

namespace s3re::host {

using namespace game::framework::session_flags;
using Address = platform::NetAddress;
using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

// Whether its host lets another player in.
bool Joinable(const CRunningSession& session);
// The session with kSessionPasswordRequired as this password wants it.
CRunningSession WithPasswordFlag(CRunningSession session, const std::string& password);

struct LocalPlayer {
    std::uint32_t id = 0;
    void* event = nullptr;
    std::deque<Message> queue = {};
};

// A session a search found.
struct Found {
    CRunningSession session;
    bool password_matches = false;
    Address host;          // its TCP port; through the relay: the relay's number for it
    bool relayed = false;  // found through the relay, and joined through it
    std::vector<Player> players;
    Clock::time_point seen;
};

struct PlaySession {
    platform::Network network;  // (goes last: the transport's sockets need it)
    std::mutex mutex;
    std::condition_variable changed;

    // Searching.
    std::string search_host;  // the address the player typed; empty: the whole local network
    bool searching = false;
    Guid search_application{};
    std::string search_password;
    bool only_joinable = false;
    std::uint32_t search_number = 0;  // answers to an older search do not count
    std::vector<Found> found;

    // The open session.
    bool open = false;
    CRunningSession session;
    std::string password;
    std::map<std::uint32_t, Player> players;
    std::deque<LocalPlayer> locals;  // ours

    std::uint32_t PlayerCount() const { return static_cast<std::uint32_t>(players.size()); }
    Found* FindFound(const Guid& instance);
    LocalPlayer* FindLocal(std::uint32_t id);
    static void Queue(LocalPlayer* local, const Message& message);
    void Notify(const Message& message, std::uint32_t except = 0);
    void AddPlayer(const Player& player, bool announce);
    void RemovePlayer(std::uint32_t id);
    // The host removed a player of ours: that is its last message.
    void LoseLocalPlayer(LocalPlayer* local);
    void SetPlayerData(std::uint32_t id, std::vector<std::uint8_t> data);
    void ChangeSession(const CRunningSession& changed);
    void Reset();
};

}  // namespace s3re::host
