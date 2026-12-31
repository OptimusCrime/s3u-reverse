#include "host/play_session.h"

#include "system/threads.h"

namespace s3re::host {

Found* PlaySession::FindFound(const Guid& instance) {
    for (Found& one : found) {
        if (one.session.desc.instance == instance) {
            return &one;
        }
    }
    return nullptr;
}

void PlaySession::AddFound(Found heard) {
    heard.seen = Clock::now();
    if (Found* const known = FindFound(heard.session.desc.instance)) {
        *known = std::move(heard);
    } else {
        found.push_back(std::move(heard));
    }
    changed.notify_all();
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
        Message message;
        message.type = kSystemCreatePlayer;
        message.player_count = static_cast<std::uint32_t>(players.size()) + 1;
        message.player = player;
        Notify(message);
    }
    players[player.id] = player;
}

void PlaySession::RemovePlayer(std::uint32_t id) {
    const auto player = players.find(id);
    if (player == players.end()) {
        return;
    }
    Message message;
    message.type = kSystemDestroyPlayer;
    message.player = std::move(player->second);
    players.erase(player);
    std::erase_if(locals, [id](const LocalPlayer& local) { return local.id == id; });
    Notify(message);
}

void PlaySession::LoseLocalPlayer(LocalPlayer* local) {
    const auto player = players.find(local->id);
    if (player == players.end()) {
        return;
    }
    Message message;
    message.type = kSystemDestroyPlayer;
    message.player = std::move(player->second);
    message.player.flags |= kPlayerLocal;
    players.erase(player);
    Queue(local, message);
}

void PlaySession::SetPlayerData(std::uint32_t id, std::vector<std::uint8_t> data) {
    const auto player = players.find(id);
    if (player == players.end()) {
        return;
    }
    player->second.data = std::move(data);
    Message message;
    message.type = kSystemSetPlayerData;
    message.player = player->second;
    Notify(message);
}

void PlaySession::ChangeSession(Session changedTo) {
    session = std::move(changedTo);
    Message message;
    message.type = kSystemSetSession;
    message.session = session;
    Notify(message);
}

void PlaySession::Reset() {
    open = false;
    players.clear();
    locals.clear();
    session = {};
}

}  // namespace s3re::host
