#include "host/play_session.h"

#include <utility>

#include "system/threads.h"

namespace s3re::host {

bool Joinable(const CRunningSession& session) {
    return (session.flags & (kSessionJoinDisabled | kSessionNewPlayersDisabled)) == 0 &&
           (session.max_players == 0 || session.current_players < session.max_players);
}

CRunningSession WithPasswordFlag(CRunningSession session, const std::string& password) {
    if (password.empty()) {
        session.flags &= ~kSessionPasswordRequired;
    } else {
        session.flags |= kSessionPasswordRequired;
    }
    return session;
}

Found* PlaySession::FindFound(const Guid& instance) {
    for (Found& one : found) {
        if (one.session.instance == instance) {
            return &one;
        }
    }
    return nullptr;
}

LocalPlayer* PlaySession::FindLocal(std::uint32_t id) {
    for (LocalPlayer& local : locals) {
        if (local.id == id) {
            return &local;
        }
    }
    return nullptr;
}

void PlaySession::Queue(LocalPlayer* local, const Message& message) {
    local->queue.push_back(message);
    if (local->event != nullptr) {
        RaiseSignal(local->event);
    }
}

void PlaySession::Notify(const Message& message, std::uint32_t except) {
    for (LocalPlayer& local : locals) {
        if (local.id != except) {
            Queue(&local, message);
        }
    }
}

void PlaySession::AddPlayer(const Player& player, bool announce) {
    if (announce) {
        Notify({.kind = Message::Kind::kPlayerCreated, .player = player});
    }
    players[player.id] = player;
}

void PlaySession::RemovePlayer(std::uint32_t id) {
    const auto player = players.find(id);
    if (player == players.end()) {
        return;
    }
    const Message message{.kind = Message::Kind::kPlayerLeft, .player = std::move(player->second)};
    players.erase(player);
    std::erase_if(locals, [id](const LocalPlayer& local) { return local.id == id; });
    Notify(message);
}

void PlaySession::LoseLocalPlayer(LocalPlayer* local) {
    const auto player = players.find(local->id);
    if (player == players.end()) {
        return;
    }
    const Message message{.kind = Message::Kind::kPlayerLeft, .player = std::move(player->second)};
    players.erase(player);
    Queue(local, message);
}

void PlaySession::SetPlayerData(std::uint32_t id, std::vector<std::uint8_t> data) {
    const auto player = players.find(id);
    if (player == players.end()) {
        return;
    }
    player->second.data = std::move(data);
    Notify({.kind = Message::Kind::kPlayerDataChanged, .player = player->second});
}

void PlaySession::ChangeSession(const CRunningSession& changedTo) {
    session = changedTo;
    Notify({.kind = Message::Kind::kSessionChanged});
}

void PlaySession::Reset() {
    open = false;
    players.clear();
    locals.clear();
    session = {};
    password.clear();
}

}  // namespace s3re::host
