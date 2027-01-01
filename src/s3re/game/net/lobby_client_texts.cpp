// The lobby client's login texts (Dirk\lobbyclient.cpp).

#include "game/net/lobby_client_layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x005dce50, lobby::LobbyClient::SetTexts);

// Stores three texts in the lobby client (probably the login name, password and a third login field).
void lobby::LobbyClient::SetTexts(const std::string* a, const std::string* b, const std::string* c) {
    logon6c = *a;
    logon80 = *b;
    logon90 = *c;
}

}  // namespace s3re::game
