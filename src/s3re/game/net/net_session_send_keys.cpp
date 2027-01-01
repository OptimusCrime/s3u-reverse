// The chat line of the game setup (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "containers/vector.h"
#include "game/framework/local_player.h"
#include "game/net/net_session_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageTypedKeys = 0x1b;
constexpr std::uint32_t kHeaderBytes = 4;
constexpr std::uint32_t kMaxKeys = 1022;  // the original's room for them

struct KeysMessage {
    containers::SortedVector<int> recipients;
    std::uint8_t type;
    std::uint8_t unk1d;  // never written (see the header)
    std::uint8_t size;   // the packet size's low byte
    std::uint8_t unk1f;  // never written
    std::uint16_t keys[kMaxKeys];
};
static_assert(offsetof(KeysMessage, keys) == offsetof(KeysMessage, type) + kHeaderBytes);  // the sent part

}  // namespace

S3RE_METHOD(0x00471ed0, net::NetSession::SendTypedKeys);

// Sends the keys the local player typed in the network game setup (its chat line) to the other players as a message of
// type 0x1b.
void net::NetSession::SendTypedKeys(const containers::Vector<unsigned short>& keys) {
    KeysMessage message{};
    message.type = kMessageTypedKeys;
    message.size = static_cast<std::uint8_t>((static_cast<std::uint8_t>(keys.size()) + 2) * 2);
    // the keys
    for (std::uint32_t i = 0; i < keys.size() && i < kMaxKeys; ++i) {
        message.keys[i] = keys[i];
    }
    const std::uint32_t count = keys.size();
    local_player->Send(nullptr, AsBytes(&message.type, count * 2 + kHeaderBytes));  // to everyone
}

}  // namespace s3re::game
