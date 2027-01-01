// A lobby address from text (Dirk\Lobby.cpp).

#include "game/net/lobby_winsock.h"
#include "game/strings.h"
#include "msvc6/format.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "game/net/socket_address.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x005eca70, lobby::SocketAddress::SocketAddress);

namespace {

constexpr std::uint16_t kAfInet = 2;
constexpr std::uint32_t kInaddrNone = 0xFFFFFFFFu;
}  // namespace

// Makes a lobby socket address from "host:port" text (the host either a dotted IPv4 address or a name resolved later).
lobby::SocketAddress::SocketAddress(const std::string* text) {
    // Without a colon the whole text is the host, and also read as the port (as the original does).
    const std::size_t colon = text->find(':');
    std::string hostText = text->substr(0, colon);
    std::string portText = text->substr(colon + 1);
    family = kAfInet;
    port =
        static_cast<std::uint16_t>(Lobby_Winsock_htons(static_cast<std::uint32_t>(msvc6::NumberOf(portText.c_str()))));
    address = Lobby_Winsock_inet_addr(hostText.c_str());
    if (address == kInaddrNone) {
        host = hostText;  // (resolved when it is needed)
    }
}

}  // namespace s3re::game
