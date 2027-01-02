#pragma once

// Where a server of ours is, and what its key has to be: "HOST[:PORT][#FINGERPRINT]" (docs/network_layer.md,
// "Encryption"). For the relay and the lobby server.

#include "platform/connection.h"

#include <cstdint>
#include <optional>
#include <string>

namespace s3re::host {

struct ServerAddress {
    std::string host;
    std::uint16_t port = 0;
    std::optional<platform::KeyFingerprint> key;  // nothing: every key will do
    bool operator==(const ServerAddress&) const = default;
};

// A name or an IPv4 address, a port from 1 to 65535, the fingerprint the server prints. Nothing: that is no such address
// (also when only the fingerprint is wrong: it is never left out without a word).
std::optional<ServerAddress> ServerAddressOf(const std::string& text, std::uint16_t standardPort);

constexpr const char* kServerAddressForm =
    "HOST or HOST:PORT, the port from 1 to 65535, and behind it #FINGERPRINT, 52 letters and digits";

}  // namespace s3re::host
