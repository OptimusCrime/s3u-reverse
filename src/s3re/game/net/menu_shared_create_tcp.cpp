// CMenuSharedData::RequestCreateSessionTCP (0x00467c80, Dirk\MenuShared.cpp;
// was Menu_sub_467c80; r18-part3). thiscall (gameName, playerName) ret 8;
// the other host path of CGameSetupDialog::OnOk 0x488300.

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

S3RE_METHOD(0x00467c80, MenuSharedData::RequestCreateSessionTCP);

// Purpose: Hosts a new multiplayer game over TCP/IP: no address (this machine),
// then the session's request.
std::uint32_t MenuSharedData::RequestCreateSessionTCP(const std::string* gameName, const std::string* playerName) {
    Lock();
    address = std::string();
    RequestCreateSession(gameName, playerName);
    return Unlock();
}

}  // namespace s3re::game
