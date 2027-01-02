#pragma once

// How the lobby's blocks travel (docs/network_layer.md, "Encryption"). The game sends them as UDP packets. To our server
// (tools/lobby_server/service) they go through encrypted TCP connections instead, one for each of its addresses, every
// block behind its length. Only the checks against the test server, which keeps the original's protocol, still send
// packets that everybody can read: when S3RE_LOBBY_CLEARTEXT says so, and to this computer alone.

#include "containers/vector.h"
#include "platform/connection.h"
#include "platform/sockets.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace s3re::host {

constexpr std::uint16_t kLobbyPort = 3344;

struct LobbySecurity {
    bool cleartext = false;
    // The servers' keys, from their addresses. Empty: every key will do. (An index server names the lobby servers by
    // number only, so they need one of the same keys.)
    std::vector<platform::KeyFingerprint> keys;
    bool refuse_all = false;  // an address with a fingerprint that is none
};

// Takes the fingerprints out of the index servers' addresses: the game knows nothing of them.
LobbySecurity TakeLobbyKeys(containers::Vector<std::string>* servers, bool cleartext);
// For this run. From the start until then: encrypted, every key will do.
void UseLobbySecurity(const LobbySecurity& security);
const LobbySecurity& LobbySecurityInUse();

// What the logon says: the format's number, which tells our server from the test server, and whether the serial goes
// along. Our server doesn't want it.
constexpr std::uint32_t kLogonOfOriginal = 14;
constexpr std::uint32_t kLogonWithoutSerial = 15;

// What the game takes for its UDP socket. Any thread may call it.
class SecureLobby {
public:
    explicit SecureLobby(LobbySecurity security);
    ~SecureLobby();  // what was sent still goes out, if that takes no longer than a second
    SecureLobby(const SecureLobby&) = delete;
    SecureLobby& operator=(const SecureLobby&) = delete;

    // Connects first when there is no connection to this address yet. Like a packet's, a block's loss is not reported.
    void SendTo(const platform::NetAddress& to, const void* bytes, std::size_t size);
    // Whether ReceiveFrom has something to say (milliseconds < 0: waits for ever).
    bool HasSomething(int milliseconds);
    // A block's size (at most `size` bytes of it are kept); 0: none there; -1: no connection, or it was cut off.
    int ReceiveFrom(platform::NetAddress* from, void* bytes, std::size_t size);

private:
    class Line;
    struct Shared;
    std::unique_ptr<Shared> shared_;
};

}  // namespace s3re::host
