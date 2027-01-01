// The lobby's comparisons of addresses and server records (Dirk\Lobby.cpp).

#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "game/tables.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLessLowByte = 0xFFFFFF01;

using lobby::ServerData;
using lobby::SocketAddress;

bool HasHostName(const SocketAddress& address) { return !address.host.empty(); }

}  // namespace

S3RE_METHOD(0x005e1cb0, lobby::ServerData::operator==);
S3RE_METHOD(0x005ed220, lobby::SocketAddress::operator==);
S3RE_METHOD(0x005ed3e0, lobby::SocketAddress::operator<);

// Tells whether two entries of the lobby's server list are the same (both strings, probably name and address, equal).
bool lobby::ServerData::operator==(const ServerData& other) const {
    return name == other.name && address == other.address;
}

// Tells whether two lobby network addresses are the same (used to find a player's or server's address in the lobby's
// lists). Original bug kept: unresolved addresses (with a host name) are compared with "less than" instead of "equal".
bool lobby::SocketAddress::operator==(const SocketAddress& other) const {
    const auto& a = *this;
    const auto& b = other;
    if (HasHostName(a) || HasHostName(b)) {
        return a.host < b.host;
    }
    return a.family == b.family && a.port == b.port && a.address == b.address;
}

// The order of lobby network addresses in the lobby's sorted address lists: by host name when unresolved, else by IP
// address, then port.
bool lobby::SocketAddress::operator<(const SocketAddress& other) const {
    const auto& a = *this;
    const auto& b = other;
    if (HasHostName(a) || HasHostName(b)) {
        return a.host < b.host;
    }
    if (a.address != b.address) {
        return a.address < b.address;
    }
    return a.port < b.port;
}

}  // namespace s3re::game
