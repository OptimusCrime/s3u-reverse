#pragma once

// TCP and UDP over IPv4, for our network layer (s3re/host/direct_play.cpp): Winsock, or the
// sockets of every other system (sockets.cpp).

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace s3re::platform {

// Winsock for as long as an object lives.
struct Network {
    Network();
    ~Network();
    Network(const Network&) = delete;
    Network& operator=(const Network&) = delete;
    bool started = false;
};

struct NetAddress {
    std::uint32_t ip = 0;  // the four bytes in the order they are written
    std::uint16_t port = 0;

    bool IsThisComputer() const { return reinterpret_cast<const std::uint8_t*>(&ip)[0] == 127; }
};
constexpr std::uint32_t kAnyComputer = 0;
constexpr std::uint32_t kThisComputer = 0x0100007f;  // raw-ok: 127.0.0.1

// A socket that never waits, closed at the end.
class Socket {
public:
    static constexpr std::intptr_t kNone = -1;

    static Socket Tcp();
    static Socket Udp();

    Socket() = default;
    explicit Socket(std::intptr_t handle) : handle_(handle) {}
    Socket(Socket&& other) noexcept : handle_(std::exchange(other.handle_, kNone)) {}
    Socket& operator=(Socket&& other) noexcept {
        if (this != &other) {
            Close();
            handle_ = std::exchange(other.handle_, kNone);
        }
        return *this;
    }
    ~Socket() { Close(); }
    void Close();
    bool valid() const { return handle_ != kNone; }
    std::intptr_t get() const { return handle_; }
    // The handle, for somebody who closes it himself.
    std::intptr_t Release() { return std::exchange(handle_, kNone); }

    // To a port of its own (two programs never share one; 0: any free one).
    bool Bind(const NetAddress& address) const;
    std::uint16_t Port() const { return Address().port; }
    NetAddress Address() const;
    bool Listen() const;
    Socket Accept(NetAddress* from) const;  // not valid: nobody there

    // Both: how many bytes, 0 for none at the moment, -1 when the connection ended.
    int Send(const void* bytes, std::size_t size) const;
    int Receive(void* bytes, std::size_t size) const;
    void EndSending() const;

    // One packet; -1: none there.
    void AllowBroadcast() const;
    // false: it can't leave this computer
    bool SendTo(const NetAddress& to, const void* bytes, std::size_t size) const;
    int ReceiveFrom(NetAddress* from, void* bytes, std::size_t size) const;
    // Waits until there is something to receive (milliseconds < 0: for ever). False: nothing came.
    bool HasSomething(int milliseconds) const;

private:
    std::intptr_t handle_ = kNone;
};

// A TCP connection, or an invalid socket after `milliseconds` (or soon after `stop` has become true).
Socket ConnectTo(const NetAddress& address, int milliseconds, const std::atomic<bool>* stop = nullptr);
// Waits until something arrives or can be sent. False: these can't be waited for (none, or
// one was closed meanwhile).
bool WaitForSockets(const std::vector<std::intptr_t>& readable, const std::vector<std::intptr_t>& writable,
                    int milliseconds);
// The local network's broadcast addresses (one per network card).
std::vector<std::uint32_t> BroadcastAddresses(const Socket& socket);
std::vector<std::uint32_t> AddressesOf(const std::string& computer);

}  // namespace s3re::platform
