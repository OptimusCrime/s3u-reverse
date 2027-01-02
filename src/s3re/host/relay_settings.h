#pragma once

// Which relay the network layer uses (docs/network_layer.md, "The relay"): the command line's or the environment's
// (S3RE_NETWORK_RELAY, S3RE_NETWORK_RELAY_KEY; portable/launch_options.h makes the one from the other), else the one
// stored with the game's settings (`s3re --settings NetworkRelay=HOST[:PORT][#FINGERPRINT]`), else none.

#include "host/server_address.h"

#include <cstdint>
#include <optional>
#include <string>

namespace s3re::host {

constexpr std::uint16_t kRelayPort = 3346;
constexpr const char* kNoRelay = "none";  // in place of an address: no relay, whatever is stored

// The stored values, below the game's other settings (HKEY_LOCAL_MACHINE).
constexpr const char* kRelaySettingsKey = "SOFTWARE\\BlueByte\\Siedler3\\1.0\\General";
constexpr const char* kRelaySetting = "NetworkRelay";
constexpr const char* kRelayKeySetting = "NetworkRelayKey";
constexpr const char* kLobbyServerSetting = "LobbyServer";

inline std::optional<ServerAddress> RelayAddressOf(const std::string& text) {
    return ServerAddressOf(text, kRelayPort);
}

struct RelayChoice {
    std::string address;  // as it was written, right or wrong; empty: no relay
    std::string key;
    bool operator==(const RelayChoice&) const = default;
};

// `option`: of this run. A stored key goes only to the stored relay.
RelayChoice ChooseRelay(const RelayChoice& option, const RelayChoice& stored);

RelayChoice StoredRelay();
// The lobby server's address, stored next to it (host/secure_lobby.h), or nothing.
std::string StoredLobbyServer();

}  // namespace s3re::host
