// Receiving on the lobby's UDP socket (Dirk\Lobby.cpp).

#include "game/net/lobby_socket_error.h"
#include "game/net/lobby_winsock.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uint32_t kSocketError = 0xffffffffu;
constexpr std::int32_t kLineSocketError = 2486;

}  // namespace

// Receives one datagram on the lobby's UDP socket and returns the sender's address object (added to the session's
// sender list the first time it is seen).
std::uint32_t lobby::CUDPSession::Receive(char* buffer, std::uint32_t length,
                                          s3re::game::lobby::SocketAddress** lplpFrom) {
    std::uint8_t from[kSockAddrBytes] = {};
    std::uint32_t fromLength = kSockAddrBytes;
    const std::uint32_t n = Lobby_Winsock_recvfrom(socket, buffer, length, 0, from, &fromLength);
    if (n == kSocketError) {
        const std::uint32_t error = Lobby_Winsock_WSAGetLastError();
        Lobby_ThrowSocketError(texts::kRetvalNotSocketError, texts::kLobbyFile, kLineSocketError, error);
    }
    const lobby::SocketAddress sender(from);
    *lplpFrom = AddSender(&sender);
    return n;
}

S3RE_METHOD(0x005ee5d0, lobby::CUDPSession::Receive);

}  // namespace s3re::game
