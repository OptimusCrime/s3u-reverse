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
#include "hooks.h"
#include "msvc6/string.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareChars(const String* self, void* edx, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uint32_t kLessLowByte = 0xFFFFFF01;   // EAX after "less" in the host-name branch

using lobby::ServerData;
using lobby::SocketAddress;

// The inlined std::string::compare(other): <0, 0 or >0 (as -1, 0, 1).
int CompareStrings(const String& self, const String& other) {
    const char* const otherText = other.ptr != nullptr ? other.ptr : g_stringNullBuffer.get();
    const std::uint32_t common = std::min(self.len, other.len);
    if (common != 0) {
        const int bytes = std::memcmp(self.ptr, otherText, common);
        if (bytes != 0) {
            return bytes < 0 ? -1 : 1;
        }
    }
    if (self.len < other.len) {
        return -1;
    }
    return self.len != other.len ? 1 : 0;
}

bool SameString(const String& self, const String& other) {
    return CompareStrings(self, other) == 0;
}

bool HasHostName(const SocketAddress& address) {
    const char* const empty = texts::kEmpty.c_str();
    return msvc6::String_CompareChars(&address.host, nullptr, 0, address.host.len, empty,
                                      static_cast<std::uint32_t>(std::strlen(empty))) != 0;
}

// The host-name branch's EAX: "this < other" in the low byte, the
// comparison's upper bytes above it.
std::uint32_t HostNameLess(const SocketAddress& self, const SocketAddress& other) {
    return CompareStrings(self.host, other.host) < 0 ? kLessLowByte : 0;
}

}  // namespace

std::uint32_t __fastcall Lobby_CServerData_Equal(const lobby::ServerData* self, void* edx, const lobby::ServerData* other);
std::uint32_t __fastcall Lobby_CSocketAddress_Equal(lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* other);
std::uint32_t __fastcall Lobby_CSocketAddress_Less(lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* other);

S3RE_HOOK(0x005e1cb0, Lobby_CServerData_Equal, decltype(&Lobby_CServerData_Equal), Original_Lobby_CServerData_Equal, Lobby_CServerData_Equal);
S3RE_HOOK(0x005ed220, Lobby_CSocketAddress_Equal, decltype(&Lobby_CSocketAddress_Equal), Original_Lobby_CSocketAddress_Equal,
          Lobby_CSocketAddress_Equal);
S3RE_HOOK(0x005ed3e0, Lobby_CSocketAddress_Less, decltype(&Lobby_CSocketAddress_Less), Original_Lobby_CSocketAddress_Less,
          Lobby_CSocketAddress_Less);

// Purpose: Tells whether two entries of the lobby's server list are the
// same (both strings, probably name and address, equal).
std::uint32_t __fastcall Lobby_CServerData_Equal(const lobby::ServerData* self, void* /*edx*/, const lobby::ServerData* other) {
    return SameString(self->name, other->name) && SameString(self->address, other->address) ? 1 : 0;
}

// Purpose: Tells whether two lobby network addresses are the same (used to
// find a player's or server's address in the lobby's lists). Unresolved
// addresses (with a host name) are compared by name, with the original's
// "less than" instead of "equal".
std::uint32_t __fastcall Lobby_CSocketAddress_Equal(lobby::SocketAddress* self, void* /*edx*/, const s3re::game::lobby::SocketAddress* other) {
    const auto& a = *self;
    const auto& b = *other;
    if (HasHostName(a) || HasHostName(b)) {
        return HostNameLess(a, b);
    }
    return a.family == b.family && a.port == b.port && a.address == b.address ? 1 : 0;
}

// Purpose: The order of lobby network addresses in the lobby's sorted
// address lists: by host name when unresolved, else by IP address, then
// port.
std::uint32_t __fastcall Lobby_CSocketAddress_Less(lobby::SocketAddress* self, void* /*edx*/, const s3re::game::lobby::SocketAddress* other) {
    const auto& a = *self;
    const auto& b = *other;
    if (HasHostName(a) || HasHostName(b)) {
        return HostNameLess(a, b);
    }
    if (a.address != b.address) {
        return a.address < b.address ? 1 : 0;
    }
    return a.port < b.port ? 1 : 0;
}

}  // namespace s3re::game
