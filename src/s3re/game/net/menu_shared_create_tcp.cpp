// The menus ask for a new game over TCP/IP (Dirk\MenuShared.cpp).

#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

S3RE_METHOD(0x00467c80, MenuSharedData::RequestCreateSessionTCP);

// Hosts a new multiplayer game over TCP/IP: no address (this machine), then the session's request.
std::uint32_t MenuSharedData::RequestCreateSessionTCP(const std::string* gameName, const std::string* playerName) {
    Lock();
    address = std::string();
    RequestCreateSession(gameName, playerName);
    return Unlock();
}

}  // namespace s3re::game
