// The members of the game's configuration that take the serial number and the lobby login (the original's
// Dirk\ConsoleInit.cpp).

#include "game/globals.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/game_config_registry.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

void AssignWhole(std::string* target, const std::string* source) { *target = *source; }

}  // namespace

// Takes a newly entered serial number and stores the settings (with the serial, encoded) in the registry.
void GameConfig::SetSerial(const std::string* serial) {
    AssignWhole(&this->serial, serial);
    serial_unencoded = 1;
    WriteSettings();
}

// Remembers the online lobby's login (probably the account name and password and two flags) for the next time.
void GameConfig::SetLobbyLogin(std::uint32_t flag, const std::string* a, const std::string* b, std::uint32_t c) {
    logged_on = static_cast<std::uint8_t>(flag);
    AssignWhole(&lobby_name, a);
    AssignWhole(&lobby_password, b);
    remember_password = static_cast<std::uint8_t>(c);
    if (static_cast<std::uint8_t>(flag) != 0) {
        first_logon = 0;
    }
}

// Gives the online lobby's stored login to the startup code.
std::uint32_t GameConfig::GetLobbyLogin(std::string* a, std::string* b, std::uint8_t* c) const {
    AssignWhole(a, &lobby_name);
    AssignWhole(b, &lobby_password);
    *c = remember_password;
    return logged_on;
}

S3RE_METHOD(0x00411bc0, GameConfig::SetSerial);
S3RE_METHOD(0x00412380, GameConfig::SetLobbyLogin);
S3RE_METHOD(0x004125c0, GameConfig::GetLobbyLogin);

}  // namespace s3re::game
