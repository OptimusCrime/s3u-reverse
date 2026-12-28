// Our own DirectPlay (host/direct_play.cpp): sessions over TCP/IP.
#pragma once

#include <string>

namespace s3re::game::framework {
struct DirectPlay4;
struct DirectPlayLobby3;
}  // namespace s3re::game::framework

namespace s3re::host {

// A new DirectPlay or lobby object in *object if that is what `classId` (16 bytes) names.
bool NewOwnNetwork(const void* classId, void** object);

struct NetworkOptions {
    bool loopback_only = false;  // listen and search on this computer only
    std::string relay = {};      // "HOST[:PORT]"; empty: direct connections
    std::string relay_key = {};
    bool directplay_packets = false;  // speak as Windows' DirectPlay does, for games with the original
    int lose_percent = 0;  // for checks: of its messages without guarantee, lose, double and delay so many each
};

// The same, with one reference each.
game::framework::DirectPlay4* CreateOwnDirectPlay(const NetworkOptions& options);
game::framework::DirectPlayLobby3* CreateOwnDirectPlayLobby();

}  // namespace s3re::host
