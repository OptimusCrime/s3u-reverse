// The addresses the lobby's UDP socket has received from (Dirk\Lobby.cpp).

#include "game/call.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x005ee8a0, lobby::CUDPSession::AddSender);

// The session's entry for a sender address, added when it is not there yet.
lobby::SocketAddress* lobby::CUDPSession::AddSender(const lobby::SocketAddress* address) {
    const std::int32_t index = senders.IndexOf(const_cast<lobby::SocketAddress*>(address));
    if (index >= 0) {
        return senders[static_cast<std::uint32_t>(index)];
    }
    auto* const added = new lobby::SocketAddress(*address);
    senders.Insert(added);
    return added;
}

}  // namespace s3re::game
