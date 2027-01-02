// platform/sockets.h over Winsock, and over the sockets of POSIX systems
// (sockets_check.cpp compares the two).

#include "platform/sockets.h"

#ifdef _WIN32

#include <winsock2.h>

#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

#else

#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#endif

#include <algorithm>
#include <cstring>

namespace s3re::platform {

namespace {

#ifdef _WIN32

using Native = SOCKET;
using Size = int;
constexpr int kEndSending = SD_SEND;

void SetNonBlocking(Native handle) {
    u_long nonBlocking = 1;
    ioctlsocket(handle, FIONBIO, &nonBlocking);
}
void CloseNative(Native handle) { closesocket(handle); }
bool WouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
bool Connecting() { return WouldBlock(); }
bool Interrupted() { return false; }
// An earlier packet of ours found nobody.
bool NobodyThere() { return WSAGetLastError() == WSAECONNRESET; }
void OwnPort(Native handle) {
    const BOOL exclusive = TRUE;
    setsockopt(handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&exclusive), sizeof(exclusive));
}

timeval TimeOf(int milliseconds) { return {milliseconds / 1000, milliseconds % 1000 * 1000}; }

// Whether a socket that is connecting has come to an end with it.
bool Decided(Native handle, int milliseconds) {
    fd_set writable;
    fd_set failed;
    FD_ZERO(&writable);
    FD_ZERO(&failed);
    FD_SET(handle, &writable);
    FD_SET(handle, &failed);
    const timeval wait = TimeOf(milliseconds);
    return select(0, nullptr, &writable, &failed, &wait) > 0;
}

#else

using Native = int;
using Size = socklen_t;
constexpr int kEndSending = SHUT_WR;

void SetNonBlocking(Native handle) { fcntl(handle, F_SETFL, fcntl(handle, F_GETFL, 0) | O_NONBLOCK); }
void CloseNative(Native handle) { close(handle); }
bool WouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK; }
bool Connecting() { return errno == EINPROGRESS; }
bool Interrupted() { return errno == EINTR; }
bool NobodyThere() { return errno == ECONNREFUSED; }
void OwnPort(Native) {}  // (as it is by default)

// (poll: select only knows the first 1,024 files and sockets of a program)
bool Decided(Native handle, int milliseconds) {
    pollfd entry{handle, POLLOUT, 0};
    return poll(&entry, 1, milliseconds) > 0;
}

#endif

Native NativeOf(const Socket& socket) { return static_cast<Native>(socket.get()); }

sockaddr_in NativeOf(const NetAddress& address) {
    sockaddr_in native{};
    native.sin_family = AF_INET;
    native.sin_addr.s_addr = address.ip;
    native.sin_port = htons(address.port);
    return native;
}
NetAddress From(const sockaddr_in& native) { return {native.sin_addr.s_addr, ntohs(native.sin_port)}; }

Socket Make(int type, int protocol) {
    Socket socket(static_cast<std::intptr_t>(::socket(AF_INET, type, protocol)));
    if (socket.valid()) {
        SetNonBlocking(NativeOf(socket));
    }
    return socket;
}

// Small messages go out at once.
void SendAtOnce(const Socket& socket) {
    const int on = 1;
    setsockopt(NativeOf(socket), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&on), sizeof(on));
}

// send, recv: what Socket::Send and Socket::Receive give.
int Outcome(std::intptr_t done) {
    if (done > 0) {
        return static_cast<int>(done);
    }
    return done < 0 && (WouldBlock() || Interrupted()) ? 0 : -1;
}

}  // namespace

#ifdef _WIN32

Network::Network() {
    WSADATA data;
    started = WSAStartup(MAKEWORD(2, 2), &data) == 0;
}
Network::~Network() {
    if (started) {
        WSACleanup();
    }
}

#else

Network::Network() {
    std::signal(SIGPIPE, SIG_IGN);  // (a lost connection is an error of send, not the program's end)
    started = true;
}
Network::~Network() = default;

#endif

Socket Socket::Tcp() { return Make(SOCK_STREAM, IPPROTO_TCP); }
Socket Socket::Udp() { return Make(SOCK_DGRAM, IPPROTO_UDP); }

void Socket::Close() {
    if (valid()) {
        CloseNative(NativeOf(*this));
    }
    handle_ = kNone;
}

bool Socket::Bind(const NetAddress& address) const {
    OwnPort(NativeOf(*this));
    const sockaddr_in native = NativeOf(address);
    return bind(NativeOf(*this), reinterpret_cast<const sockaddr*>(&native), sizeof(native)) == 0;
}

NetAddress Socket::Address() const {
    sockaddr_in native{};
    Size size = sizeof(native);
    getsockname(NativeOf(*this), reinterpret_cast<sockaddr*>(&native), &size);
    return From(native);
}

bool Socket::Listen() const { return listen(NativeOf(*this), SOMAXCONN) == 0; }

Socket Socket::Accept(NetAddress* from) const {
    sockaddr_in native{};
    Size size = sizeof(native);
    Socket socket(static_cast<std::intptr_t>(accept(NativeOf(*this), reinterpret_cast<sockaddr*>(&native), &size)));
    if (socket.valid()) {
        SetNonBlocking(NativeOf(socket));
        SendAtOnce(socket);
        *from = From(native);
    }
    return socket;
}

int Socket::Send(const void* bytes, std::size_t size) const {
    const int part = static_cast<int>((std::min)(size, std::size_t{1} << 16));
    return Outcome(send(NativeOf(*this), static_cast<const char*>(bytes), part, 0));
}

int Socket::Receive(void* bytes, std::size_t size) const {
    return Outcome(recv(NativeOf(*this), static_cast<char*>(bytes), static_cast<int>(size), 0));
}

void Socket::EndSending() const { shutdown(NativeOf(*this), kEndSending); }

void Socket::AllowBroadcast() const {
    const int on = 1;
    setsockopt(NativeOf(*this), SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&on), sizeof(on));
}

bool Socket::SendTo(const NetAddress& to, const void* bytes, std::size_t size) const {
    const sockaddr_in native = NativeOf(to);
    return sendto(NativeOf(*this), static_cast<const char*>(bytes), static_cast<int>(size), 0,
                  reinterpret_cast<const sockaddr*>(&native), sizeof(native)) >= 0 ||
           WouldBlock() || Interrupted() || NobodyThere();  // (lost on its way, as datagrams may be)
}

int Socket::ReceiveFrom(NetAddress* from, void* bytes, std::size_t size) const {
    for (;;) {
        sockaddr_in native{};
        Size nativeSize = sizeof(native);
        const auto got = recvfrom(NativeOf(*this), static_cast<char*>(bytes), static_cast<int>(size), 0,
                                  reinterpret_cast<sockaddr*>(&native), &nativeSize);
        if (got >= 0) {
            *from = From(native);
            return static_cast<int>(got);
        }
        if (!NobodyThere() && !Interrupted()) {
            return -1;
        }
    }
}

Socket ConnectTo(const NetAddress& address, int milliseconds, const std::atomic<bool>* stop) {
    Socket socket = Socket::Tcp();
    if (!socket.valid()) {
        return {};
    }
    const Native handle = NativeOf(socket);
    const sockaddr_in native = NativeOf(address);
    if (connect(handle, reinterpret_cast<const sockaddr*>(&native), sizeof(native)) != 0) {
        if (!Connecting()) {
            return {};
        }
        constexpr int kSlice = 100;
        bool decided = false;
        for (int left = milliseconds; !decided; left -= kSlice) {
            if (left <= 0 || (stop != nullptr && *stop)) {
                return {};
            }
            decided = Decided(handle, (std::min)(left, kSlice));
        }
        // (A refused connection is "decided" too.)
        int error = 0;
        Size size = sizeof(error);
        getsockopt(handle, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &size);
        if (error != 0) {
            return {};
        }
    }
    SendAtOnce(socket);
    return socket;
}

#ifdef _WIN32

bool Socket::HasSomething(int milliseconds) const {
    fd_set readable;
    FD_ZERO(&readable);
    FD_SET(NativeOf(*this), &readable);
    const timeval wait = TimeOf(milliseconds);
    return select(0, &readable, nullptr, nullptr, milliseconds < 0 ? nullptr : &wait) > 0;
}

bool WaitForSockets(const std::vector<std::intptr_t>& readable, const std::vector<std::intptr_t>& writable,
                    int milliseconds) {
    if (readable.empty() && writable.empty()) {
        return false;
    }
    fd_set sets[2];
    const std::vector<std::intptr_t>* const wanted[2] = {&readable, &writable};
    for (int k = 0; k < 2; ++k) {
        FD_ZERO(&sets[k]);
        for (const std::intptr_t handle : *wanted[k]) {
            FD_SET(static_cast<Native>(handle), &sets[k]);
        }
    }
    const timeval wait = TimeOf(milliseconds);
    return select(0, &sets[0], &sets[1], nullptr, &wait) >= 0;
}

#else

bool Socket::HasSomething(int milliseconds) const {
    pollfd entry{NativeOf(*this), POLLIN, 0};
    return poll(&entry, 1, milliseconds) > 0 && (entry.revents & POLLNVAL) == 0;
}

bool WaitForSockets(const std::vector<std::intptr_t>& readable, const std::vector<std::intptr_t>& writable,
                    int milliseconds) {
    std::vector<pollfd> entries;
    for (const std::intptr_t handle : readable) {
        entries.push_back({static_cast<Native>(handle), POLLIN, 0});
    }
    for (const std::intptr_t handle : writable) {
        entries.push_back({static_cast<Native>(handle), POLLOUT, 0});
    }
    if (entries.empty() ||
        (poll(entries.data(), static_cast<nfds_t>(entries.size()), milliseconds) < 0 && !Interrupted())) {
        return false;
    }
    return std::none_of(entries.begin(), entries.end(),
                        [](const pollfd& entry) { return (entry.revents & POLLNVAL) != 0; });
}

#endif

#ifdef _WIN32

std::vector<std::uint32_t> BroadcastAddresses(const Socket& socket) {
    std::vector<std::uint32_t> result{INADDR_BROADCAST};
    INTERFACE_INFO cards[32];
    DWORD bytes = 0;
    if (WSAIoctl(NativeOf(socket), SIO_GET_INTERFACE_LIST, nullptr, 0, cards, sizeof(cards), &bytes, nullptr,
                 nullptr) != 0) {
        return result;
    }
    for (DWORD i = 0; i < bytes / sizeof(INTERFACE_INFO); ++i) {
        const u_long flags = cards[i].iiFlags;
        if ((flags & IFF_UP) == 0 || (flags & IFF_LOOPBACK) != 0 || (flags & IFF_BROADCAST) == 0) {
            continue;
        }
        const std::uint32_t ip = cards[i].iiAddress.AddressIn.sin_addr.s_addr;
        const std::uint32_t mask = cards[i].iiNetmask.AddressIn.sin_addr.s_addr;
        result.push_back(ip | ~mask);
    }
    return result;
}

#else

std::vector<std::uint32_t> BroadcastAddresses(const Socket&) {
    std::vector<std::uint32_t> result{INADDR_BROADCAST};
    ifaddrs* first = nullptr;
    if (getifaddrs(&first) != 0) {
        return result;
    }
    for (const ifaddrs* card = first; card != nullptr; card = card->ifa_next) {
        const unsigned flags = card->ifa_flags;
        if ((flags & IFF_UP) == 0 || (flags & IFF_LOOPBACK) != 0 || (flags & IFF_BROADCAST) == 0 ||
            card->ifa_addr == nullptr || card->ifa_addr->sa_family != AF_INET || card->ifa_netmask == nullptr) {
            continue;
        }
        sockaddr_in ip{};
        sockaddr_in mask{};
        std::memcpy(&ip, card->ifa_addr, sizeof(ip));
        std::memcpy(&mask, card->ifa_netmask, sizeof(mask));
        result.push_back(ip.sin_addr.s_addr | ~mask.sin_addr.s_addr);
    }
    freeifaddrs(first);
    return result;
}

#endif

std::vector<std::uint32_t> AddressesOf(const std::string& computer) {
    std::vector<std::uint32_t> result;
    addrinfo hints{};
    hints.ai_family = AF_INET;
    addrinfo* first = nullptr;
    if (getaddrinfo(computer.c_str(), nullptr, &hints, &first) == 0) {
        for (const addrinfo* i = first; i != nullptr; i = i->ai_next) {
            sockaddr_in native{};
            std::memcpy(&native, i->ai_addr, sizeof(native));
            result.push_back(native.sin_addr.s_addr);
        }
        freeaddrinfo(first);
    }
    return result;
}

}  // namespace s3re::platform
