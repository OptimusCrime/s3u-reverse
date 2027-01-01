#include "host/relay_settings.h"

#include "system/registry.h"

#include <algorithm>
#include <charconv>
#include <string_view>

namespace s3re::host {

namespace {

constexpr std::uint32_t kText = 1;  // the kind of a stored text

bool IsHostLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' ||
           c == '_';
}

std::string StoredText(RegistryKeyHandle key, const char* name) {
    std::uint32_t type = 0;
    std::uint32_t size = 0;
    if (ReadSetting(key, name, nullptr, &type, nullptr, &size) != 0 || type != kText) {
        return {};
    }
    std::string text(size, '\0');
    if (ReadSetting(key, name, nullptr, &type, text.data(), &size) != 0) {
        return {};
    }
    text.resize(std::min(text.find('\0'), text.size()));  // (it is stored with its end)
    return text;
}

}  // namespace

std::optional<RelayAddress> RelayAddressOf(const std::string& text) {
    const std::size_t colon = text.find(':');
    RelayAddress address{.host = text.substr(0, colon)};
    if (address.host.empty() || !std::ranges::all_of(address.host, IsHostLetter)) {
        return std::nullopt;
    }
    if (colon != std::string::npos) {
        const std::string_view port = std::string_view(text).substr(colon + 1);
        const auto [end, error] = std::from_chars(port.data(), port.data() + port.size(), address.port);
        if (error != std::errc() || end != port.data() + port.size() || address.port == 0) {
            return std::nullopt;
        }
    }
    return address;
}

RelayChoice ChooseRelay(const RelayChoice& option, const RelayChoice& stored) {
    RelayChoice chosen = option;
    if (option.address.empty()) {
        chosen.address = stored.address;
        chosen.key = option.key.empty() ? stored.key : option.key;
    }
    return chosen.address == kNoRelay || chosen.address.empty() ? RelayChoice{} : chosen;
}

RelayChoice StoredRelay() {
    RegistryKeyHandle key{};
    if (OpenSettingsKey(LocalMachineKey(), kRelaySettingsKey, 0, kRegistryAllAccess, &key) != 0) {
        return {};
    }
    const RelayChoice stored{StoredText(key, kRelaySetting), StoredText(key, kRelayKeySetting)};
    CloseSettingsKey(key);
    return stored;
}

}  // namespace s3re::host
