// A lobby server the player can choose: two strings, the address and the name.

#include "game/framework/framework_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using framework::CLobbyServer;

S3RE_METHOD(0x005c4830, framework::CLobbyServer::operator<);

// The order of the servers: by the second string, then by the first.
bool framework::CLobbyServer::operator<(const CLobbyServer& other) const {
    return name != other.name ? name < other.name : address < other.address;
}

}  // namespace s3re::game
