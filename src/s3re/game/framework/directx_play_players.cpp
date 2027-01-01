// The network players of DirectX\Dplay.cpp: DirectX::CLocalPlayer, the player this computer creates in a session, with
// an event that is signalled when a message for it arrives, and DirectX::CRemotePlayer, the record of another
// computer's player. Layouts: local_player.h.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/local_player.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace s3re::game {

namespace {

void DestroyIfExists(const framework::CPlayer* player) {
    if (player->id != 0) {
        DebugLog(texts::kDPDestroyPlayerLog, player->id);  // (CDirectPlay::DPDestroyPlayer 0x5c0960)
        player->session->Network().DestroyPlayer(player->id);
    }
}

}  // namespace

// 0x5c1140.
framework::CLocalPlayer::CLocalPlayer() : CWin32Waitable(nullptr, 0), messageEvent(new CEvent()) {
    messageEvent->Create(nullptr, 0, 0, nullptr);
}

framework::CLocalPlayer::~CLocalPlayer() noexcept(false) {
    if (id != 0) {
        framework::CLocalPlayer::Clear();
    }
    delete messageEvent;
}

// Purpose: creates the player in the session; the object a thread waits for is its message event from now on.
void framework::CLocalPlayer::Create(const std::string& shortName, const std::string& longName,
                                     std::span<const std::uint8_t> data) {
    id = session->Network().CreatePlayer(shortName, longName, data, messageEvent->GetHandle());
    name0c = shortName;
    name1c = longName;
    Set(messageEvent->GetHandle(), 0);
}

// Purpose: takes the player out of the session and forgets it.
void framework::CLocalPlayer::Clear() {
    DestroyIfExists(this);
    framework::CPlayer::Clear();
    framework::CWin32Handle::Close();
}

// Purpose: the next message for the player, if there is one.
std::optional<host::Message> framework::CLocalPlayer::Receive(std::size_t room) {
    return session->Network().Receive(id, room);
}

// Purpose: sends a message to one player, or to all others (null).
void framework::CLocalPlayer::Send(const CPlayer* to, std::span<const std::uint8_t> data) {
    session->Network().Send(id, to != nullptr ? to->id : host::NetworkSession::kAllPlayers, data);
}

// Purpose: how many messages wait for the player.
std::uint32_t framework::CLocalPlayer::GetMessageCount() { return session->Network().MessageCount(id); }

// Purpose: waits until a message for the player has come.
std::uint32_t framework::CLocalPlayer::Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) {
    if (HasMessages()) {
        return 1;
    }
    return framework::CWin32Waitable::Wait(timeout, throwOnTimeout);
}

S3RE_METHOD(0x005c1220, framework::CLocalPlayer::~CLocalPlayer);
S3RE_METHOD(0x005c12d0, framework::CLocalPlayer::Create);
S3RE_METHOD(0x005c1350, framework::CLocalPlayer::Clear);
S3RE_METHOD(0x005c1380, framework::CLocalPlayer::Receive);
S3RE_METHOD(0x005c13f0, framework::CLocalPlayer::Send);
S3RE_METHOD(0x005c1440, framework::CLocalPlayer::HasMessages);
S3RE_METHOD(0x005c1450, framework::CLocalPlayer::GetMessageCount);
S3RE_METHOD(0x005c1480, framework::CLocalPlayer::Wait);

// Purpose: throws another computer's player out of the session (the host only), then forgets it.
void framework::CRemotePlayer::DestroyPlayer() {
    DestroyIfExists(this);
    Clear();
}

S3RE_METHOD(0x005c1560, framework::CRemotePlayer::DestroyPlayer);

}  // namespace s3re::game
