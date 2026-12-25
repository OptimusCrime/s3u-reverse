// Our own DirectPlay (host/direct_play.cpp): sessions over TCP/IP.
#pragma once

namespace s3re::game::framework {
struct DirectPlay4;
struct DirectPlayLobby3;
}  // namespace s3re::game::framework

namespace s3re::host {

// A new DirectPlay or lobby object in *object if that is what `classId` (16 bytes) names.
bool NewOwnNetwork(const void* classId, void** object);

// The same, with one reference each.
// `loopbackOnly`: listen and search on this computer only.
game::framework::DirectPlay4* CreateOwnDirectPlay(bool loopbackOnly);
game::framework::DirectPlayLobby3* CreateOwnDirectPlayLobby();

}  // namespace s3re::host
