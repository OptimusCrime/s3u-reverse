// Our own DirectPlay (host/direct_play.cpp): sessions over TCP/IP.
#pragma once

namespace s3re::game::framework {
struct DirectPlay4;
struct DirectPlayLobby3;
}  // namespace s3re::game::framework

namespace s3re::host {

// Gives the game our DirectPlay instead of Windows': always in the 64-bit
// build (64-bit Windows has none), in the 32-bit direct build with
// S3RE_OWN_NETWORK=1.
void InstallOwnDirectPlay();

// New objects with one reference, as CoCreateInstance would return them.
// `loopbackOnly`: listen and search on this computer only.
game::framework::DirectPlay4* CreateOwnDirectPlay(bool loopbackOnly);
game::framework::DirectPlayLobby3* CreateOwnDirectPlayLobby();

}  // namespace s3re::host
