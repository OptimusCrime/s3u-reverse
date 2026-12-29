// CLobbySession::CreateGroup (0x005cab50, Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "msvc6/string.h"
#include "registration.h"

namespace s3re::game {

S3RE_METHOD(0x005cab50, lobby::LobbySession::CreateGroup);

// Purpose: asks the lobby server to add a group (probably a new game or
// chat room) to a parent group.
void lobby::LobbySession::CreateGroup(const lobby::Group* group, const lobby::Group* parent) {
    const GameLock locked(lock);
    if (connectionLost != 0) {
        return;
    }
    const msvc6::String empty;
    lobby::GroupRecord info;
    lobby::CLMAddGroupToGroup message(group->id, parent->id, &empty, &empty, &empty, 0, 0, info.ConstructInfo());
    connection->SendProtocolMessage(server, &message, 0);
}

}  // namespace s3re::game
