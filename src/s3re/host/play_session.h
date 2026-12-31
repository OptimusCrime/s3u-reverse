#pragma once

// What our DirectPlay knows of its session: the description, the players, the messages waiting for
// ours, and the sessions a search found. The game's calls (direct_play.cpp) and whatever carries them over the
// network (play_transport.h) both work on it, always with `mutex` held.

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "game/framework/direct_play.h"
#include "game/framework/running_session.h"
#include "host/network_bytes.h"
#include "platform/sockets.h"
#include "tooling/wrapped.h"

namespace s3re::host {

using game::framework::DirectPlayName;
using game::framework::SessionDescription;
using Address = platform::NetAddress;
using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

// DirectPlay's numbers (dplay.h).
constexpr std::int32_t DirectPlayError(std::uint32_t code) { return static_cast<std::int32_t>(0x88770000u | code); }

constexpr std::int32_t kOk = 0;                                                 // DP_OK
constexpr std::int32_t kAlreadyInitialized = DirectPlayError(5);                // DPERR_ALREADYINITIALIZED
constexpr std::int32_t kAccessDenied = DirectPlayError(10);                     // DPERR_ACCESSDENIED
constexpr std::int32_t kBufferTooSmall = DirectPlayError(30);                   // DPERR_BUFFERTOOSMALL
constexpr std::int32_t kCantCreatePlayer = DirectPlayError(60);                 // DPERR_CANTCREATEPLAYER
constexpr std::int32_t kInvalidPlayer = DirectPlayError(150);                   // DPERR_INVALIDPLAYER
constexpr std::int32_t kNoConnection = DirectPlayError(170);                    // DPERR_NOCONNECTION
constexpr std::int32_t kNoMessages = DirectPlayError(190);                      // DPERR_NOMESSAGES
constexpr std::int32_t kNoSessions = DirectPlayError(220);                      // DPERR_NOSESSIONS
constexpr std::int32_t kUnavailable = DirectPlayError(250);                     // DPERR_UNAVAILABLE
constexpr std::int32_t kUninitialized = DirectPlayError(320);                   // DPERR_UNINITIALIZED
constexpr std::int32_t kNoNewPlayers = DirectPlayError(330);                    // DPERR_NONEWPLAYERS
constexpr std::int32_t kInvalidPassword = DirectPlayError(340);                 // DPERR_INVALIDPASSWORD
constexpr std::int32_t kNotLobbied = DirectPlayError(1070);                     // DPERR_NOTLOBBIED
constexpr std::int32_t kGeneric = static_cast<std::int32_t>(0x80004005);        // DPERR_GENERIC
constexpr std::int32_t kInvalidParams = static_cast<std::int32_t>(0x80070057);  // DPERR_INVALIDPARAMS
constexpr std::int32_t kUnsupported = static_cast<std::int32_t>(0x80004001);    // DPERR_UNSUPPORTED
constexpr std::int32_t kNoInterface = static_cast<std::int32_t>(0x80004002);    // DPERR_NOINTERFACE

// DPSESSION_*.
constexpr std::uint32_t kSessionNewPlayersDisabled = 0x1;
constexpr std::uint32_t kSessionMigrateHost = 0x4;
constexpr std::uint32_t kSessionJoinDisabled = 0x20;
constexpr std::uint32_t kSessionPrivate = 0x200;
constexpr std::uint32_t kSessionPasswordRequired = 0x400;
// DPSYS_* and DPPLAYERTYPE_PLAYER; DPID_SYSMSG and DPID_ALLPLAYERS.
constexpr std::uint32_t kSystemCreatePlayer = 0x3;
constexpr std::uint32_t kSystemDestroyPlayer = 0x5;
constexpr std::uint32_t kSystemSessionLost = 0x31;
constexpr std::uint32_t kSystemHost = 0x101;
constexpr std::uint32_t kSystemSetPlayerData = 0x102;
constexpr std::uint32_t kSystemSetSession = 0x104;
constexpr std::uint32_t kPlayerTypePlayer = 1;
constexpr std::uint32_t kPlayerLocal = 0x8;  // DPPLAYER_LOCAL
constexpr std::uint32_t kSystemPlayer = 0;
constexpr std::uint32_t kAllPlayers = 0;

// A session's description with its own texts.
struct Session {
    SessionDescription desc{};
    std::string name;
    std::string password;
    bool password_given = false;  // the description has it (a computer that joined doesn't see it)

    static Session From(const SessionDescription& from) {
        Session session;
        session.desc = from;
        session.desc.size = sizeof(SessionDescription);
        session.name = from.name != nullptr ? from.name : "";
        session.password = from.password != nullptr ? from.password : "";
        session.password_given = from.password != nullptr;
        if (session.password.empty()) {
            session.desc.flags &= ~kSessionPasswordRequired;
        } else {
            session.desc.flags |= kSessionPasswordRequired;
        }
        return session;
    }

    bool Joinable() const {
        return (desc.flags & (kSessionJoinDisabled | kSessionNewPlayersDisabled)) == 0 &&
               (desc.max_players == 0 || desc.current_players < desc.max_players);
    }
};

struct Player {
    std::uint32_t id = 0;
    std::uint32_t flags = 0;
    std::string short_name;
    std::string long_name;
    std::vector<std::uint8_t> data;

    DirectPlayName Name() const { return {sizeof(DirectPlayName), 0, short_name.c_str(), long_name.c_str()}; }
};

// A message in a local player's queue: a player's (from != 0) or DirectPlay's.
struct Message {
    std::uint32_t from = kSystemPlayer;
    std::vector<std::uint8_t> data;  // a player's message
    std::uint32_t type = 0;          // DPSYS_*
    std::uint32_t player_count = 0;  // kSystemCreatePlayer: players, the new one included
    Player player;
    Session session;
};

struct LocalPlayer {
    std::uint32_t id = 0;
    void* event = nullptr;
    std::vector<std::uint8_t> local_data;
    std::deque<Message> queue;
};

// A session a search found.
struct Found {
    Session session;
    bool password_matches = false;
    Address host;  // its TCP port
    std::vector<Player> players;
    Clock::time_point seen;
};

struct PlaySession {
    std::mutex mutex;
    std::condition_variable changed;

    // Searching.
    std::string search_host;  // the address the player typed; empty: the whole local network
    bool searching = false;
    Guid search_application{};
    std::string search_password;
    std::uint32_t search_flags = 0;   // DPENUMSESSIONS_*
    std::uint32_t search_number = 0;  // answers to an older search do not count
    std::vector<Found> found;

    // The open session.
    bool open = false;
    Session session;
    std::map<std::uint32_t, Player> players;
    std::deque<LocalPlayer> locals;  // ours

    Found* FindFound(const Guid& instance);
    void AddFound(Found found);
    LocalPlayer* FindLocal(std::uint32_t id);
    static void Queue(LocalPlayer* local, const Message& message);
    void Notify(const Message& message, std::uint32_t except = 0);
    void AddPlayer(const Player& player, bool announce);
    void RemovePlayer(std::uint32_t id);
    // The host removed a player of ours: that is its last message.
    void LoseLocalPlayer(LocalPlayer* local);
    void SetPlayerData(std::uint32_t id, std::vector<std::uint8_t> data);
    void ChangeSession(Session changed);
    void Reset();
};

}  // namespace s3re::host
