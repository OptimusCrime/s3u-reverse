// The lobby's comparisons of addresses and server records (Dirk\Lobby.cpp),
// used by the Watcom containers that keep them sorted or look them up.
//
// The string comparisons are std::string::compare inlined: memcmp of the
// common length (unsigned bytes; the other string's buffer is the static
// empty text 0x6553a0 when it has none), then the shorter string is the
// smaller one. "Has a host name" is compare(0, len, "") != 0 (0x40a140
// with the empty text 0x7a7868; the compiler's inlined variant for a null
// text is dead code), i.e. a host name that is not empty.
//
// CServerData::operator== (0x005e1cb0) (const CServerData& other) ret 4:
//   the strings at +0 and +0x10 both equal (same text and length). EAX =
//   1 or 0.
// CSocketAddress::operator== (0x005ed220) (const CSocketAddress& other)
//   ret 4: when either address has a host name (+0x14): EAX's low byte =
//   this host name < the other's (the original's code; not an equality
//   test), the upper bytes left from the comparison (0xFFFFFF01 when less,
//   else 0); otherwise family (+4), port (+6) and address (+8) all equal:
//   EAX = 1 or 0.
// CSocketAddress::operator< (0x005ed3e0) (const CSocketAddress& other) ret
//   4: host names as in operator==; otherwise the address (+8, unsigned,
//   network byte order as stored), ties broken by the port (+6, unsigned):
//   EAX = 1 or 0.

#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/string.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uint32_t kLessLowByte = 0xFFFFFF01;  // EAX after "less" in the host-name branch

using lobby::ServerData;
using lobby::SocketAddress;

bool HasHostName(const SocketAddress& address) {
    const char* const empty = texts::kEmpty.c_str();
    return address.host.CompareChars(0, address.host.len, empty, static_cast<std::uint32_t>(std::strlen(empty))) != 0;
}

}  // namespace

S3RE_METHOD(0x005e1cb0, lobby::ServerData::operator==);
S3RE_METHOD(0x005ed220, lobby::SocketAddress::operator==);
S3RE_METHOD(0x005ed3e0, lobby::SocketAddress::operator<);

// Purpose: Tells whether two entries of the lobby's server list are the
// same (both strings, probably name and address, equal).
bool lobby::ServerData::operator==(const ServerData& other) const {
    return name == other.name && address == other.address;
}

// Purpose: Tells whether two lobby network addresses are the same (used to
// find a player's or server's address in the lobby's lists). Unresolved
// addresses (with a host name) are compared by name, with the original's
// "less than" instead of "equal".
bool lobby::SocketAddress::operator==(const SocketAddress& other) const {
    const auto& a = *this;
    const auto& b = other;
    if (HasHostName(a) || HasHostName(b)) {
        return a.host < b.host;
    }
    return a.family == b.family && a.port == b.port && a.address == b.address;
}

// Purpose: The order of lobby network addresses in the lobby's sorted
// address lists: by host name when unresolved, else by IP address, then
// port.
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
