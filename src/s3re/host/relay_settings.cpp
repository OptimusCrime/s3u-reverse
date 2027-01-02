#include "host/relay_settings.h"

#include "system/registry.h"

#include <algorithm>
#include <string>

namespace s3re::host {

namespace {

constexpr std::uint32_t kText = 1;  // the kind of a stored text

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

RelayChoice ChooseRelay(const RelayChoice& option, const RelayChoice& stored) {
    RelayChoice chosen = option;
    if (option.address.empty()) {
        chosen.address = stored.address;
        chosen.key = option.key.empty() ? stored.key : option.key;
    }
    return chosen.address == kNoRelay || chosen.address.empty() ? RelayChoice{} : chosen;
}

std::string StoredLobbyServer() {
    RegistryKeyHandle key{};
    if (OpenSettingsKey(LocalMachineKey(), kRelaySettingsKey, 0, kRegistryAllAccess, &key) != 0) {
        return {};
    }
    const std::string stored = StoredText(key, kLobbyServerSetting);
    CloseSettingsKey(key);
    return stored;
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
