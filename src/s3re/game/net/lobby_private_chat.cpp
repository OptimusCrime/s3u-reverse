// LobbyClient::CPrivateChat (Dirk\lobbyclient.cpp; layout
// lobby::PrivateChat in lobby_client_layout.h): a group and the partner, a
// chat between two players. The copies (constructor 0x5dc660, assignment
// 0x5dc7a0) and the destructor (0x5dc6f0) are the compiler's.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"

namespace s3re::game {

S3RE_METHOD(0x005dc4e0, lobby::PrivateChat::PrivateChat);
S3RE_METHOD(0x005dc570, lobby::PrivateChat::PrivateChat);
S3RE_METHOD(0x005dc5f0, lobby::PrivateChat::PrivateChat);
S3RE_METHOD(0x005dc660, lobby::PrivateChat::PrivateChat);
S3RE_METHOD(0x005dc6f0, lobby::PrivateChat::~PrivateChat);
S3RE_METHOD(0x005dc7a0, lobby::PrivateChat::operator=);

// Purpose: a private chat from its group, the partner and two values.
lobby::PrivateChat::PrivateChat(const Group* group_, const Player* partner_, SocketAddress* address_,
                                std::uint8_t flag175_)
    : group(*group_), partner(*partner_), flag175(flag175_), address(address_) {}

// Purpose: a private chat with the partner's id only (to look for one).
lobby::PrivateChat::PrivateChat(std::uint32_t id) : partner(id) {}

}  // namespace s3re::game
