#include "host/server_address.h"

#include <algorithm>
#include <charconv>
#include <string_view>

namespace s3re::host {

namespace {

bool IsHostLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' ||
           c == '_';
}

}  // namespace

std::optional<ServerAddress> ServerAddressOf(const std::string& text, std::uint16_t standardPort) {
    const std::size_t hash = text.find('#');
    const std::string place = text.substr(0, hash);
    const std::size_t colon = place.find(':');
    ServerAddress address{.host = place.substr(0, colon), .port = standardPort, .key = std::nullopt};
    if (address.host.empty() || !std::ranges::all_of(address.host, IsHostLetter)) {
        return std::nullopt;
    }
    if (colon != std::string::npos) {
        const std::string_view port = std::string_view(place).substr(colon + 1);
        const auto [end, error] = std::from_chars(port.data(), port.data() + port.size(), address.port);
        if (error != std::errc() || end != port.data() + port.size() || address.port == 0) {
            return std::nullopt;
        }
    }
    if (hash != std::string::npos) {
        address.key = platform::FingerprintOf(std::string_view(text).substr(hash + 1));
        if (!address.key) {
            return std::nullopt;
        }
    }
    return address;
}

}  // namespace s3re::host
