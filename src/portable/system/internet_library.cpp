// "wsock32.dll" for the lobby (game/net/lobby_winsock.cpp loads it by name): UDP over platform/sockets.h, with
// Windows' numbers and records, because the game compares and sends them.

#include "system/internet_library.h"

#include "platform/sockets.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace s3re::portable {

namespace {

using platform::NetAddress;
using platform::Socket;

constexpr std::uint32_t kInternetFamily = 2;  // AF_INET
constexpr std::uint32_t kDatagrams = 2;       // SOCK_DGRAM
constexpr std::uint32_t kFailed = 0xffffffff;  // SOCKET_ERROR; also inet_addr's "no address"
constexpr std::uintptr_t kNoSocket = ~std::uintptr_t{0};

constexpr std::uint32_t kBadArgument = 10022;      // WSAEINVAL
constexpr std::uint32_t kNoMoreSockets = 10024;    // WSAEMFILE
constexpr std::uint32_t kKindNotSupported = 10044;  // WSAESOCKTNOSUPPORT
constexpr std::uint32_t kPortInUse = 10048;        // WSAEADDRINUSE
constexpr std::uint32_t kNetworkUnreachable = 10051;  // WSAENETUNREACH
constexpr std::uint32_t kConnectionReset = 10054;  // WSAECONNRESET
constexpr std::uint32_t kHostNotFound = 11001;     // WSAHOST_NOT_FOUND

thread_local std::uint32_t t_lastError = 0;

std::uint32_t Fail(std::uint32_t error) {
    t_lastError = error;
    return kFailed;
}

// sockaddr_in
struct AddressRecord {
    std::uint16_t family;
    std::uint16_t port;  // the higher byte first
    std::uint32_t ip;
    std::uint8_t zero[8];
};
static_assert(sizeof(AddressRecord) == 16);

struct SocketSet {  // fd_set
    std::uint32_t count;
    std::uintptr_t sockets[64];
};
struct WaitTime {  // timeval
    std::int32_t seconds;
    std::int32_t microseconds;
};
struct Computer {  // hostent
    char* name;
    char** aliases;
    std::int16_t family;
    std::int16_t length;
    char** addresses;
};
struct StartedVersion {  // the start of WSADATA; the game reads none of it
    std::uint16_t version;
    std::uint16_t highest;
};

std::uint16_t Swapped(std::uint16_t value) { return static_cast<std::uint16_t>(value << 8 | value >> 8); }

NetAddress FromRecord(const void* record) {
    AddressRecord a;
    std::memcpy(&a, record, sizeof(a));
    return {a.ip, Swapped(a.port)};
}
void ToRecord(const NetAddress& address, void* record, std::uint32_t* length) {
    const AddressRecord a{kInternetFamily, Swapped(address.port), address.ip, {}};
    std::memcpy(record, &a, sizeof(a));
    *length = sizeof(a);
}

// The game holds its sockets as numbers and closes them itself.
class Borrowed {
public:
    explicit Borrowed(std::uintptr_t handle) : socket_(static_cast<std::intptr_t>(handle)) {}
    ~Borrowed() { socket_.Release(); }
    Borrowed(const Borrowed&) = delete;
    Borrowed& operator=(const Borrowed&) = delete;
    const Socket* operator->() const { return &socket_; }

private:
    Socket socket_;
};

std::uint32_t __stdcall Start(std::uint32_t version, void* data) {
    static platform::Network network;  // (until the program ends)
    const StartedVersion started{static_cast<std::uint16_t>(version), static_cast<std::uint16_t>(version)};
    std::memcpy(data, &started, sizeof(started));
    constexpr std::uint32_t kNotReady = 10091;  // WSASYSNOTREADY
    return network.started ? 0 : kNotReady;
}
std::uint32_t __stdcall Stop() { return 0; }
std::uint32_t __stdcall LastError() { return t_lastError; }

std::uintptr_t __stdcall Open(std::uint32_t family, std::uint32_t kind, std::uint32_t) {
    if (family != kInternetFamily || kind != kDatagrams) {
        Fail(kKindNotSupported);
        return kNoSocket;
    }
    Socket socket = Socket::Udp();
    if (!socket.valid()) {
        Fail(kNoMoreSockets);
        return kNoSocket;
    }
    return static_cast<std::uintptr_t>(socket.Release());
}

std::uint32_t __stdcall Bind(std::uintptr_t handle, const void* address, std::uint32_t) {
    return Borrowed(handle)->Bind(FromRecord(address)) ? 0 : Fail(kPortInUse);
}

std::uint32_t __stdcall OwnAddress(std::uintptr_t handle, void* address, std::uint32_t* length) {
    ToRecord(Borrowed(handle)->Address(), address, length);
    return 0;
}

std::uint32_t __stdcall Close(std::uintptr_t handle) {
    Socket(static_cast<std::intptr_t>(handle)).Close();
    return 0;
}

// (A datagram socket has no other side to tell.)
std::uint32_t __stdcall Shutdown(std::uintptr_t, std::uint32_t) { return 0; }

std::uint32_t __stdcall SendTo(std::uintptr_t handle, const void* bytes, std::uint32_t size, std::uint32_t,
                               const void* to, std::uint32_t) {
    return Borrowed(handle)->SendTo(FromRecord(to), bytes, size) ? size : Fail(kNetworkUnreachable);
}

// The game asks only when something has arrived. If it was no packet, an earlier one of ours found nobody.
std::uint32_t __stdcall ReceiveFrom(std::uintptr_t handle, void* bytes, std::uint32_t size, std::uint32_t, void* from,
                                    std::uint32_t* fromLength) {
    NetAddress sender;
    const int got = Borrowed(handle)->ReceiveFrom(&sender, bytes, size);
    if (got < 0) {
        return Fail(kConnectionReset);
    }
    ToRecord(sender, from, fromLength);
    return static_cast<std::uint32_t>(got);
}

// The game only waits for one socket to have something to read.
std::uint32_t __stdcall Select(std::uint32_t, void* readable, void* writable, void* failed, const void* time) {
    auto* const set = static_cast<SocketSet*>(readable);
    if (set == nullptr || set->count != 1 || writable != nullptr || failed != nullptr) {
        return Fail(kBadArgument);
    }
    int milliseconds = -1;  // for ever
    if (time != nullptr) {
        WaitTime wait;
        std::memcpy(&wait, time, sizeof(wait));
        milliseconds = wait.seconds * 1000 + (wait.microseconds + 999) / 1000;
    }
    set->count = Borrowed(set->sockets[0])->HasSomething(milliseconds) ? 1 : 0;
    return set->count;
}

std::uint32_t __stdcall SwapLong(std::uint32_t value) {
    return value << 24 | (value & 0xff00) << 8 | (value >> 8 & 0xff00) | value >> 24;
}
std::uint32_t __stdcall SwapShort(std::uint32_t value) { return Swapped(static_cast<std::uint16_t>(value)); }

std::uint32_t __stdcall AddressOfText(const char* text) {
    unsigned part[4];
    char more = 0;
    if (std::sscanf(text, "%3u.%3u.%3u.%3u%c", &part[0], &part[1], &part[2], &part[3], &more) != 4) {
        return kFailed;
    }
    std::uint32_t address = 0;
    for (int k = 0; k < 4; ++k) {
        if (part[k] > 255) {
            return kFailed;
        }
        address |= part[k] << (8 * k);
    }
    return address;
}

char* __stdcall TextOfAddress(std::uint32_t address) {
    thread_local char text[16];
    std::snprintf(text, sizeof(text), "%u.%u.%u.%u", address & 0xff, address >> 8 & 0xff, address >> 16 & 0xff,
                  address >> 24);
    return text;
}

const Computer* __stdcall ComputerOfName(const char* name) {
    struct Answer {
        std::string name;
        std::vector<std::uint32_t> ips;
        std::vector<char*> addresses;
        char* aliases[1] = {nullptr};
        Computer record{};
    };
    thread_local std::optional<Answer> answer;  // (until this thread asks again, as in Winsock)
    std::vector<std::uint32_t> ips = platform::AddressesOf(name);
    if (ips.empty()) {
        Fail(kHostNotFound);
        return nullptr;
    }
    Answer& a = answer.emplace();
    a.name = name;
    a.ips = std::move(ips);
    for (std::uint32_t& ip : a.ips) {
        a.addresses.push_back(reinterpret_cast<char*>(&ip));
    }
    a.addresses.push_back(nullptr);
    a.record = {a.name.data(), a.aliases, kInternetFamily, sizeof(std::uint32_t), a.addresses.data()};
    return &a.record;
}

struct Entry {
    const char* name;
    void* function;
};

}  // namespace

void* InternetFunction(const char* name) {
    static const Entry kEntries[] = {
        {"socket", reinterpret_cast<void*>(&Open)},
        {"bind", reinterpret_cast<void*>(&Bind)},
        {"getsockname", reinterpret_cast<void*>(&OwnAddress)},
        {"htonl", reinterpret_cast<void*>(&SwapLong)},
        {"htons", reinterpret_cast<void*>(&SwapShort)},
        {"inet_addr", reinterpret_cast<void*>(&AddressOfText)},
        {"ntohs", reinterpret_cast<void*>(&SwapShort)},
        {"inet_ntoa", reinterpret_cast<void*>(&TextOfAddress)},
        {"WSAGetLastError", reinterpret_cast<void*>(&LastError)},
        {"gethostbyname", reinterpret_cast<void*>(&ComputerOfName)},
        {"WSAStartup", reinterpret_cast<void*>(&Start)},
        {"WSACleanup", reinterpret_cast<void*>(&Stop)},
        {"closesocket", reinterpret_cast<void*>(&Close)},
        {"shutdown", reinterpret_cast<void*>(&Shutdown)},
        {"sendto", reinterpret_cast<void*>(&SendTo)},
        {"recvfrom", reinterpret_cast<void*>(&ReceiveFrom)},
        {"select", reinterpret_cast<void*>(&Select)},
    };
    for (const Entry& entry : kEntries) {
        if (std::strcmp(entry.name, name) == 0) {
            return entry.function;
        }
    }
    return nullptr;
}

}  // namespace s3re::portable
