// The settings of SETUPS3.EXE for systems without it: the same values where the game reads them
// (GameConfig::ReadSettings 0x40d700), with that function's limits.

#include "settings_command.h"

#include "host/relay_settings.h"
#include "system/registry.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>

namespace s3re::portable {

namespace {

// Windows' numbers for the kinds of values.
constexpr std::uint32_t kText = 1;
constexpr std::uint32_t kNumber = 4;

struct Setting {
    const char* name;
    std::uint32_t standard;  // what the game takes without it
    std::initializer_list<std::uint32_t> allowed;
    const char* meaning;
};

const Setting kSettings[] = {
    {"ScrollMode", 0, {0, 1}, "0: scroll with the right mouse button, 1: at the edges of the screen"},
    {"ScrollSpeed", 5, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, "1 (slow) to 10 (fast)"},
    {"Resolution", 0, {0, 1, 2}, "at the start: 0: 640x480, 1: 800x600, 2: 1024x768 (F1 to F3 in the game)"},
    {"CDAudio", 2, {0, 1, 2}, "music: 0: none, 1: of the own nation, 2: of all"},
    {"SoundFormat", 1, {1, 2, 4}, "sounds: 1 and 2: 22 kHz, 4: 11 kHz"},
    {"FogSpeed", 3, {1, 3, 7, 15}, "the fog fades: 1: smoothly, 3, 7, 15: in ever larger steps"},
    {"BuildHelp", 1, {0, 1}, "building sites: 0: dots only, 1: the best ones are marked too"},
    {"MessageLevel", 9, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, "9: all messages, 0: only the most important"},
    {"Intro", 1, {0, 1}, "0: no film at the start"},
    {"NoAlpha", 0, {0, 1}, "1: shadows as a pattern instead of transparent"},
};

bool Allowed(const Setting& setting, std::uint32_t value) {
    for (const std::uint32_t each : setting.allowed) {
        if (each == value) {
            return true;
        }
    }
    return false;
}

std::uint32_t Current(RegistryKeyHandle key, const Setting& setting) {
    std::uint32_t value = 0;
    std::uint32_t type = 0;
    std::uint32_t size = sizeof(value);
    const bool there = ReadSetting(key, setting.name, nullptr, &type, &value, &size) == 0 && type == kNumber;
    return there ? value : setting.standard;
}

// The relay for network games and the lobby server (host/relay_settings.h); nothing or "none" takes them away. False: no
// such address.
bool ChangeServer(RegistryKeyHandle key, const char* name, std::string value) {
    if (value == host::kNoRelay) {
        value.clear();
    }
    const bool address = std::strcmp(name, host::kRelayKeySetting) != 0;
    if (address && !value.empty() && !host::RelayAddressOf(value)) {
        std::fprintf(stderr, "s3re: %s can't be \"%s\". %s. Or none\n", name, value.c_str(), host::kServerAddressForm);
        return false;
    }
    return WriteSetting(key, name, 0, kText, value.c_str(), static_cast<std::uint32_t>(value.size() + 1)) == 0;
}

// "Name=value"; false: no such setting or value.
bool Change(RegistryKeyHandle key, const std::string& text) {
    const std::size_t equals = text.find('=');
    const std::string name = text.substr(0, equals);
    for (const char* const server : {host::kRelaySetting, host::kRelayKeySetting, host::kLobbyServerSetting}) {
        if (name == server && equals != std::string::npos) {
            return ChangeServer(key, server, text.substr(equals + 1));
        }
    }
    for (const Setting& setting : kSettings) {
        if (name != setting.name) {
            continue;
        }
        const std::string wanted = equals == std::string::npos ? "" : text.substr(equals + 1);
        char* end = nullptr;
        const auto value = static_cast<std::uint32_t>(std::strtoul(wanted.c_str(), &end, 10));
        if (wanted.empty() || *end != '\0' || !Allowed(setting, value)) {
            std::fprintf(stderr, "s3re: %s can't be \"%s\". %s\n", setting.name, wanted.c_str(), setting.meaning);
            return false;
        }
        return WriteSetting(key, setting.name, 0, kNumber, &value, sizeof(value)) == 0;
    }
    std::fprintf(stderr, "s3re: there is no setting \"%s\"\n", name.c_str());
    return false;
}

}  // namespace

bool SettingsCommand(int count, char** arguments, int* code) {
    if (count < 2 || std::strcmp(arguments[1], "--settings") != 0) {
        return false;
    }
    *code = 1;
    RegistryKeyHandle key{};
    std::uint32_t disposition = 0;
    if (MakeSettingsKey(LocalMachineKey(), host::kRelaySettingsKey, 0, nullptr, 0, kRegistryAllAccess, nullptr, &key,
                        &disposition) != 0) {
        std::fprintf(stderr, "s3re: the settings can't be opened\n");
        return true;
    }
    bool good = true;
    for (int k = 2; k < count; ++k) {
        good = Change(key, arguments[k]) && good;
    }
    for (const Setting& setting : kSettings) {
        std::printf("%s=%-6u %s\n", (std::string(14 - std::strlen(setting.name), ' ') + setting.name).c_str(),
                    Current(key, setting), setting.meaning);
    }
    CloseSettingsKey(key);
    const host::RelayChoice relay = host::StoredRelay();
    std::printf("%15s=%s  HOST[:PORT][#FINGERPRINT] of the relay for network games, or none\n", host::kRelaySetting,
                relay.address.empty() ? host::kNoRelay : relay.address.c_str());
    std::printf("%15s=%s  the word this relay asks for, if it does\n", host::kRelayKeySetting,
                relay.key.empty() ? host::kNoRelay : "(set)");
    const std::string lobby = host::StoredLobbyServer();
    std::printf("%15s=%s  HOST[:PORT][#FINGERPRINT] of the lobby server for internet games, or none\n",
                host::kLobbyServerSetting, lobby.empty() ? host::kNoRelay : lobby.c_str());
    *code = good ? 0 : 1;
    return true;
}

}  // namespace s3re::portable
