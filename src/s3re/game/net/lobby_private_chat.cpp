// A chat between two players (Dirk\lobbyclient.cpp).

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

// A private chat from its group, the partner and two values.
lobby::PrivateChat::PrivateChat(const Group* group_, const Player* partner_, SocketAddress* address_,
                                std::uint8_t flag175_)
    : group(*group_), partner(*partner_), flag175(flag175_), address(address_) {}

// A private chat with the partner's id only (to look for one).
lobby::PrivateChat::PrivateChat(std::uint32_t id) : partner(id) {}

}  // namespace s3re::game
