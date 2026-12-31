#pragma once

// What carries a DirectPlay session over the network, under the game's calls (direct_play.cpp): our
// own connections (own_transport.cpp) or the packets of Windows' DirectPlay (directplay_transport.cpp), for
// games with the original.
//
// A transport works on the PlaySession it is given. Its thread runs Round again and again. All
// functions but Round are called with the session's mutex held; those with `lock` may let go of it
// while they wait for the network.

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>

#include "host/direct_play.h"
#include "host/play_session.h"

namespace s3re::host {

class Transport {
public:
    explicit Transport(PlaySession* play) : play_(*play) {}
    virtual ~Transport() = default;
    Transport(const Transport&) = delete;
    Transport& operator=(const Transport&) = delete;

    void Start() {
        if (!thread_.joinable()) {
            thread_ = std::thread([this] { Run(); });
        }
    }
    // Ends the thread; before the object goes, without the mutex.
    void Stop() {
        stop_ = true;
        if (thread_.joinable()) {
            thread_.join();
        }
    }

    // Searching goes on while play_.searching: a search now, by the thread or before the return.
    virtual void SearchSoon() = 0;
    virtual void SearchNow(std::unique_lock<std::mutex>* lock) = 0;
    // The players of a session that was found, into Found::players.
    virtual void AskForPlayers(std::unique_lock<std::mutex>* /*lock*/, const Guid& /*instance*/) {}

    // Both open play_'s session, or return an error (DPERR_*).
    virtual std::int32_t Host(std::unique_lock<std::mutex>* lock, const Session& wanted) = 0;
    virtual std::int32_t Join(std::unique_lock<std::mutex>* lock, const Session& wanted, const Found& found) = 0;
    // Our players are gone from play_ and the others know it: this computer leaves, play_ is reset.
    virtual void Leave(std::unique_lock<std::mutex>* lock) = 0;
    virtual bool IsHost() const = 0;

    // Tell the other computers. (play_ is changed by the caller.)
    virtual std::int32_t NewPlayerId(std::unique_lock<std::mutex>* lock, std::uint32_t* id) = 0;
    virtual void PlayerCreated(const Player& player) = 0;
    virtual void PlayerDestroyed(std::uint32_t id) = 0;
    virtual void PlayerDataSet(const Player& player, bool guaranteed) = 0;
    virtual void SessionChanged() = 0;
    // `to`: a player of another computer, or 0 for all of them.
    virtual void Send(std::uint32_t from, std::uint32_t to, bool guaranteed, const void* data, std::uint32_t size) = 0;

protected:
    // One round of the thread: waits a moment for the network and handles what came.
    virtual void Round() = 0;

    PlaySession& play_;
    std::atomic<bool> stop_{false};

private:
    void Run() {
        while (!stop_) {
            Round();
        }
    }
    std::thread thread_;
};

std::unique_ptr<Transport> NewOwnTransport(PlaySession* play, const NetworkOptions& options);
std::unique_ptr<Transport> NewDirectPlayTransport(PlaySession* play, const NetworkOptions& options);

}  // namespace s3re::host
