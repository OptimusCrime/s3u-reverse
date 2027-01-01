// Whether the system's network works (the original's Dirk\ConsoleInit.cpp).

#include "game/net/lobby_winsock.h"
#include "game/net/lobby_errors_layout.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

namespace s3re::game {

namespace {

using lobby::SocketAddress;

constexpr std::uint32_t kWinsockVersion = 0x101;  // WinSock 1.1
constexpr std::uint32_t kAfInet = 2;
constexpr std::uint32_t kSockDgram = 2;
constexpr std::uintptr_t kInvalidSocket = ~std::uintptr_t{0};  // INVALID_SOCKET
constexpr std::uint32_t kSockAddrSize = 16;                    // sizeof(sockaddr_in)
constexpr std::size_t kWsaDataBytes = 0x198;                   // sizeof(WSADATA)

// The socket is never closed (as in the original).
void OpenTestSocket(GameConfig* config, SocketAddress* local) {
    std::uintptr_t s = 0;
    if (config->winsock_works != 0) {
        *local = SocketAddress(0, 0);
        if (config->winsock_works != 0) {
            s = Lobby_Winsock_socket(kAfInet, kSockDgram, 0);
            if (s == kInvalidSocket) {
                config->winsock_works = 0;
            }
        }
    }
    if (config->winsock_works == 0) {
        return;
    }
    if (Lobby_Winsock_bind(s, local->GetSockAddr(), kSockAddrSize) != 0) {
        config->winsock_works = 0;
    }
    if (config->winsock_works == 0) {
        return;
    }
    std::uint8_t name[kSockAddrSize];
    std::uint32_t length = kSockAddrSize;
    if (Lobby_Winsock_getsockname(s, name, &length) != 0 || length != kSockAddrSize) {
        config->winsock_works = 0;
        return;
    }
    *local = SocketAddress(name);
}

void TryOpenTestSocket(GameConfig* config, SocketAddress* local) {
    try {
        OpenTestSocket(config, local);
    } catch (lobby::CSocketError* caught) {
        const std::unique_ptr<lobby::CSocketError> owned(caught);
        config->winsock_works = 0;
    }
}

}  // namespace

// At startup, checks whether the network works (it starts, and a UDP socket can be made and bound to a free port):
// without it there is no lobby.
void GameConfig::CheckWinsock() {
    SocketAddress local(0, 0);
    winsock_works = 1;
    std::uint8_t data[kWsaDataBytes];
    if (Lobby_Winsock_WSAStartup(kWinsockVersion, data) != 0) {
        winsock_works = 0;
    }
    TryOpenTestSocket(this, &local);
    Lobby_Winsock_WSACleanup();
}

S3RE_METHOD(0x004116c0, GameConfig::CheckWinsock);

}  // namespace s3re::game
