// The address of a group's host (Dirk\lobbyclient.cpp).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game::lobby {

S3RE_METHOD(0x005db390, Group::GetAddressText);

// The lobby group's host address as text (dotted IP, no port), for joining its game.
std::string Group::GetAddressText() { return entry.address.GetText(0); }

}  // namespace s3re::game::lobby
