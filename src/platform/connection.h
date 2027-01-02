#pragma once

// A TCP connection, encrypted (TLS 1.3, by Mbed TLS) or not. Who the other side is follows from its key alone: a server
// of ours makes the key itself, and its fingerprint goes to the players with the address (docs/network_layer.md,
// "Encryption").

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "platform/sockets.h"

namespace s3re::platform {

// The SHA-256 of a server's public key. As text 52 letters and digits (a to z, 2 to 7), with hyphens between groups of
// four: tools/lobby_server/secure.
using KeyFingerprint = std::array<std::uint8_t, 32>;
std::string TextOf(const KeyFingerprint& fingerprint);
// Capital letters do too, and the hyphens may be missing. Nothing: that is no fingerprint.
std::optional<KeyFingerprint> FingerprintOf(std::string_view text);

// Not for two threads at once. (Two connections in two threads are fine.)
class Connection {
public:
    Connection();
    explicit Connection(Socket socket);  // without encryption
    Connection(Connection&& other) noexcept;
    Connection& operator=(Connection&& other) noexcept;
    ~Connection();

    void Close();
    bool valid() const { return socket_.valid(); }
    std::intptr_t get() const { return socket_.get(); }

    // As a Socket's: how many bytes, 0 for none at the moment, -1 when the connection ended.
    // After a 0 from Send the same bytes have to come again (more may follow them). What has arrived may wait inside,
    // where WaitForSockets doesn't see it: so Receive until it gives 0.
    int Send(const void* bytes, std::size_t size);
    int Receive(void* bytes, std::size_t size);
    // Tells the other side that this one ends. (Without it the other side sees a connection that was cut off.)
    void EndSending();
    // Whether the other side told so, once Receive has given -1. Only an encrypted connection knows.
    bool EndedProperly() const;

private:
    friend struct SecureResult;
    friend SecureResult ConnectSecurely(const NetAddress& address, int milliseconds,
                                        const std::optional<KeyFingerprint>& wanted, const std::atomic<bool>* stop);
    struct Tls;
    Socket socket_;
    std::unique_ptr<Tls> tls_;  // null: not encrypted
};

struct SecureResult {
    Connection connection;  // not valid: `problem` says why
    std::string problem;
    KeyFingerprint server{};  // the key it has shown, and proven to hold
};

// An encrypted connection to a server whose key has the fingerprint `wanted`; any other server gets not one byte of
// ours. Without `wanted` every key is taken: that protects from listeners only, and the caller has to say so.
// `stop`: gives up soon after it has become true.
SecureResult ConnectSecurely(const NetAddress& address, int milliseconds, const std::optional<KeyFingerprint>& wanted,
                             const std::atomic<bool>* stop = nullptr);

}  // namespace s3re::platform
