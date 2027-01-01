// A lobby address as text (Dirk\Lobby.cpp).

#include "game/net/lobby_winsock.h"
#include "game/net/socket_address.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x005ecee0, lobby::SocketAddress::GetText);

namespace {

using lobby::SocketAddress;

// The address part of the text.
void SetAddressText(SocketAddress* a, std::string* text) {
    if (!a->host.empty()) {
        *text = a->host;
        return;
    }
    const auto dotted = Lobby_Winsock_inet_ntoa(a->address);
    if (dotted == nullptr) {
        text->clear();
        return;
    }
    *text = dotted;
}

// ":" and the port appended to the text.
void AppendPort(SocketAddress* a, std::string* text) {
    const std::string port = std::to_string(Lobby_Winsock_ntohs(a->port) & 0xFFFFu);
    *text += std::string(texts::kColon.c_str()) + port;
}

}  // namespace

// The lobby address as text ("a.b.c.d", or the unresolved host name), optionally with ":port".
std::string lobby::SocketAddress::GetText(std::uint32_t withPort) {
    std::string text;
    Resolve();
    SetAddressText(this, &text);
    if (static_cast<std::uint8_t>(withPort) != 0) {
        AppendPort(this, &text);
    }
    return text;
}

}  // namespace s3re::game
