// The lobby's UDP socket, with the addresses it has received from in a sorted list (Dirk\Lobby.cpp).

#include "game/framework/win32_throwers.h"
#include "game/net/lobby_socket_error.h"
#include "game/net/lobby_winsock.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/net/socket_address.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using lobby::CUDPSession;

constexpr std::uintptr_t kInvalidSocket = ~std::uintptr_t{0};  // INVALID_SOCKET
constexpr std::int32_t kSocketError = -1;
constexpr std::uint32_t kWinsockVersion = 0x101;  // MAKEWORD(1, 1)
constexpr std::uint32_t kAfInet = 2;
constexpr std::uint32_t kSockDgram = 2;
constexpr std::uint32_t kShutdownBoth = 2;  // SD_BOTH
constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uint32_t kMillisecondsPerSecond = 1000;
constexpr std::uint32_t kMicrosecondsPerMillisecond = 1000;
constexpr std::uint32_t kInfinite = 0xFFFFFFFFu;
constexpr std::uint32_t kWSADataBytes = 0x198;  // sizeof(WSADATA)

// Source lines (Dirk\Lobby.cpp) of the checks.
constexpr std::int32_t kLineStartup = 2394;
constexpr std::int32_t kLineCleanup = 2405;
constexpr std::int32_t kLineSocket = 2421;
constexpr std::int32_t kLineBind = 2424;
constexpr std::int32_t kLineGetSockName = 2428;
constexpr std::int32_t kLineShutdown = 2461;
constexpr std::int32_t kLineCloseSocket = 2464;
constexpr std::int32_t kLineSendTo = 2474;
constexpr std::int32_t kLineIsReadable = 2533;
constexpr std::int32_t kLineWait = 2552;
constexpr std::int32_t kLineNoData = 2558;

using lobby::SocketAddress;

// fd_set (with room for one socket) and timeval as the system has them.
struct FdSet {
    std::uint32_t count;
    std::uintptr_t sockets[1];
};
static_assert(offsetof(FdSet, sockets) == sizeof(void*));

struct TimeVal {
    std::int32_t seconds;
    std::int32_t microseconds;
};

std::int32_t LastError() { return static_cast<std::int32_t>(Lobby_Winsock_WSAGetLastError()); }

void ThrowSocketError(const GameText& condition, std::int32_t line, std::int32_t code) {
    Lobby_ThrowSocketError(condition.c_str(), texts::kLobbyFile.c_str(), line, code);
}

void* SockAddrOf(SocketAddress* address) { return address->GetSockAddr(); }

// Starts the socket library.
void StartWinsock() {
    std::uint8_t data[kWSADataBytes];  // WSADATA, not kept
    const std::int32_t result = static_cast<std::int32_t>(Lobby_Winsock_WSAStartup(kWinsockVersion, data));
    if (result != 0) {
        ThrowSocketError(texts::kErrorCheck, kLineStartup, result);
    }
}

// select on the socket for reading.
std::int32_t SelectReadable(const CUDPSession* session, const TimeVal* timeout) {
    FdSet readable{1, {session->socket}};
    return static_cast<std::int32_t>(Lobby_Winsock_select(0, &readable, nullptr, nullptr, timeout));
}

}  // namespace

S3RE_METHOD(0x005edfd0, lobby::CUDPSession::CUDPSession);
S3RE_METHOD(0x005ee0e0, lobby::CUDPSession::~CUDPSession);
S3RE_METHOD(0x005ee280, lobby::CUDPSession::Open);
S3RE_METHOD(0x005ee520, lobby::CUDPSession::Close);
S3RE_METHOD(0x005ee580, lobby::CUDPSession::SendTo);
S3RE_METHOD(0x005ee8a0, lobby::CUDPSession::AddSender);
S3RE_METHOD(0x005eea60, lobby::CUDPSession::RemoveSender);
S3RE_METHOD(0x005eeaf0, lobby::CUDPSession::IsReadable);
S3RE_METHOD(0x005eeb60, lobby::CUDPSession::Wait);

// Constructor of the lobby's UDP socket object: no socket yet, an empty sender list, and WinSock started.
lobby::CUDPSession::CUDPSession() : socket(kInvalidSocket) { StartWinsock(); }

// Destructor of the lobby's UDP socket object: closes the socket and stops WinSock.
lobby::CUDPSession::~CUDPSession() noexcept(false) {
    if (socket != kInvalidSocket) {
        Close();
    }
    if (static_cast<std::int32_t>(Lobby_Winsock_WSACleanup()) != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineCleanup, LastError());
    }
}

// Opens the lobby's UDP socket on a port (0: any) and keeps the local address it got.
void lobby::CUDPSession::Open(std::uint32_t port) {
    CUDPSession* const session = this;
    lobby::SocketAddress requested(0, port);
    session->local = requested;
    session->socket = Lobby_Winsock_socket(kAfInet, kSockDgram, 0);
    if (session->socket == kInvalidSocket) {
        ThrowSocketError(texts::kSocketValid, kLineSocket, LastError());
    }
    void* const local = SockAddrOf(&session->local);
    if (static_cast<std::int32_t>(Lobby_Winsock_bind(session->socket, local, kSockAddrBytes)) != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineBind, LastError());
    }
    std::uint8_t bound[kSockAddrBytes];
    std::uint32_t length = kSockAddrBytes;
    if (static_cast<std::int32_t>(Lobby_Winsock_getsockname(session->socket, bound, &length)) != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineGetSockName, LastError());
    }
    lobby::SocketAddress actual(bound);
    session->local = actual;
}

// Shuts the lobby's UDP socket down and closes it.
void lobby::CUDPSession::Close() {
    CUDPSession* const session = this;
    if (static_cast<std::int32_t>(Lobby_Winsock_shutdown(session->socket, kShutdownBoth)) != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineShutdown, LastError());
    }
    const std::int32_t result = static_cast<std::int32_t>(Lobby_Winsock_closesocket(session->socket));
    if (result != 0) {
        ThrowSocketError(texts::kRetvalZero, kLineCloseSocket, LastError());
    }
    session->socket = kInvalidSocket;
}

// Sends a datagram to a lobby address over the UDP socket.
std::int32_t lobby::CUDPSession::SendTo(s3re::game::lobby::SocketAddress* to, const void* data, std::uint32_t size) {
    CUDPSession* const session = this;
    void* const target = SockAddrOf(to);
    const std::int32_t sent =
        static_cast<std::int32_t>(Lobby_Winsock_sendto(session->socket, data, size, 0, target, kSockAddrBytes));
    if (sent == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineSendTo, LastError());
    }
    return sent;
}

// The session's entry for a sender address, added when it is not there yet.
lobby::SocketAddress* lobby::CUDPSession::AddSender(const SocketAddress* address) {
    const auto known = std::ranges::find(senders, *address);
    return known != senders.end() ? &*known : &senders.emplace_back(*address);
}

// Forgets an address in the list of addresses the UDP socket has received from (when that player or server leaves,
// probably).
void lobby::CUDPSession::RemoveSender(const SocketAddress* address) {
    if (const auto known = std::ranges::find(senders, *address); known != senders.end()) {
        senders.erase(known);
    }
}

// Tells whether a datagram is waiting on the UDP socket (without waiting).
bool lobby::CUDPSession::IsReadable() {
    const TimeVal immediately{0, 0};
    const std::int32_t result = SelectReadable(this, &immediately);
    if (result == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineIsReadable, LastError());
    }
    return result == 1;
}

// Waits up to a time (milliseconds, or forever) for a datagram on the UDP socket; on time-out returns false or, if
// asked to, throws the time-out exception.
bool lobby::CUDPSession::Wait(std::uint32_t milliseconds, bool throwOnTimeout) {
    const TimeVal timeout{
        static_cast<std::int32_t>(milliseconds / kMillisecondsPerSecond),
        static_cast<std::int32_t>(milliseconds % kMillisecondsPerSecond * kMicrosecondsPerMillisecond)};
    const std::int32_t result = SelectReadable(this, milliseconds == kInfinite ? nullptr : &timeout);
    if (result == kSocketError) {
        ThrowSocketError(texts::kRetvalNotSocketError, kLineWait, LastError());
    }
    if (result != 0) {
        return true;
    }
    if (throwOnTimeout) {
        Win32_ThrowTimeout(texts::kNoDataReady.c_str(), texts::kLobbyFile.c_str(), kLineNoData);
    }
    return false;
}

}  // namespace s3re::game
