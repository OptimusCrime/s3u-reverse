// The lobby's network addresses, and small readers and writers of lobby message fields (Dirk\Lobby.cpp).

#include "game/net/lobby_socket_address.h"
#include "game/net/lobby_winsock.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using lobby::SocketAddress;

constexpr std::uint16_t kAfInet = 2;
constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uint32_t kGamePlayerStatusBytes = 0x18;

}  // namespace

lobby::CAddress::CAddress() = default;

// An address from a sockaddr (e.g. the sender of a received packet), or from an IPv4 address and a port (host order).
lobby::SocketAddress::SocketAddress(std::uint32_t address_, std::uint32_t port_) {
    Lobby_CWinsockLoader_Construct(this);
    family = kAfInet;
    port = static_cast<std::uint16_t>(Lobby_Winsock_htons(port_));
    address = Lobby_Winsock_htonl(address_);
}

lobby::SocketAddress::SocketAddress(const void* sockaddr) {
    Lobby_CWinsockLoader_Construct(this);
    std::memcpy(&family, sockaddr, kSockAddrBytes);
}

lobby::SocketAddress::SocketAddress(const SocketAddress& other) : CAddress() {
    Lobby_CWinsockLoader_Construct(this);
    std::memcpy(&family, &other.family, kSockAddrBytes);
    host = other.host;
}

// The address as a WinSock sockaddr, after resolving a pending host name.
void* lobby::SocketAddress::GetSockAddr() {
    Resolve();
    return &family;
}

// A copy of the address as a WinSock sockaddr, after resolving a pending host name (the lobby messages that carry an
// address).
void* lobby::SocketAddress::CopySockAddr(void* result) {
    Resolve();
    std::memcpy(result, &family, 16);
    return result;
}

// Tells whether two addresses are the same.
std::uint32_t lobby::SocketAddress::IsEqual(const s3re::game::lobby::SocketAddress* a) { return *this == *a; }

namespace {

constexpr std::int32_t kFirstField = 4;  // after the message header
constexpr std::int32_t kSecondField = 8;
constexpr std::int32_t kThirdField = 12;

}  // namespace

// The first four dword fields of a received lobby message.
std::uint32_t framework::CLMGeneric::FirstDword() { return ReadDword(nullptr); }
std::uint32_t framework::CLMGeneric::DwordAt4() {
    std::int32_t cursor = kFirstField;
    return ReadDword(&cursor);
}
std::uint32_t framework::CLMGeneric::DwordAt8() {
    std::int32_t cursor = kSecondField;
    return ReadDword(&cursor);
}
std::uint32_t framework::CLMGeneric::DwordAt12() {
    std::int32_t cursor = kThirdField;
    return ReadDword(&cursor);
}

// Appends a block of bytes with its size in front to a lobby message.
void Lobby_AppendSizedBlock(framework::CLMGeneric* self, const void* bytes, std::uint32_t size) {
    self->WriteDword(size);
    self->Write(bytes, size);
}

// Reads a game player's status record (0x18 bytes) from a lobby message.
void* Lobby_ReadGamePlayerStatus(s3re::game::framework::CLMGeneric* self, void* result) {
    lobby::GamePlayerStatus status;
    self->Read(&status, kGamePlayerStatusBytes, nullptr);
    std::memcpy(result, &status, kGamePlayerStatusBytes);
    return result;
}

// Compares two lobby image descriptions (their two ids).
bool lobby::ImageDescription::operator==(const ImageDescription& other) const {
    return id == other.id && second == other.second;
}

// Orders lobby game-player status records (by the first value, then the second; the sorted vector of statuses).
bool lobby::GamePlayerStatus::operator<(const GamePlayerStatus& other) const {
    if (player != other.player) {
        return static_cast<std::int32_t>(player) < static_cast<std::int32_t>(other.player);
    }
    return static_cast<std::int32_t>(lobbyId) < static_cast<std::int32_t>(other.lobbyId);
}

S3RE_METHOD(0x005ec9f0, lobby::SocketAddress::SocketAddress);
S3RE_METHOD(0x005ecd00, lobby::SocketAddress::SocketAddress);
S3RE_METHOD(0x005ecd50, lobby::SocketAddress::SocketAddress);
S3RE_METHOD(0x005ed200, lobby::SocketAddress::GetSockAddr);
S3RE_METHOD(0x005ed1d0, lobby::SocketAddress::CopySockAddr);
S3RE_METHOD(0x005ed210, lobby::SocketAddress::IsEqual);
S3RE_METHOD(0x005e9b60, framework::CLMGeneric::FirstDword);
S3RE_METHOD(0x005eb160, framework::CLMGeneric::DwordAt4);
S3RE_METHOD(0x005eb180, framework::CLMGeneric::DwordAt8);
S3RE_METHOD(0x005eb1a0, framework::CLMGeneric::DwordAt12);
S3RE_FUNCTION(0x005e3c90, Lobby_AppendSizedBlock);
S3RE_FUNCTION(0x005ebf10, Lobby_ReadGamePlayerStatus);
S3RE_METHOD(0x005ebfd0, lobby::ImageDescription::operator==);
S3RE_METHOD(0x005ec250, lobby::GamePlayerStatus::operator<);

}  // namespace s3re::game
