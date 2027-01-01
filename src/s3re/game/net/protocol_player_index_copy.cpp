// Copies of the player index's entries (Dirk\protocol.cpp).

#include "game/framework/virtuals.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndex;
using lobby_protocol::PlayerProtocol;

}  // namespace

// The copy of a player's whole protocol state.
lobby_protocol::PlayerProtocol::PlayerProtocol(const PlayerProtocol& other)
    : sendQueue(other.sendQueue),
      sentBlocks(other.sentBlocks),
      sends(other.sends),
      acknowledgedAhead(other.acknowledgedAhead),
      receivedAhead(other.receivedAhead),
      pending(other.pending),
      nextReceived(other.nextReceived),
      acknowledgedInOrder(other.acknowledgedInOrder),
      acknowledged(other.acknowledged),
      closeRequested(other.closeRequested),
      blocks(other.blocks),
      record258(other.record258) {
    // The plain fields from pendingBlocks to sentBytes.
    constexpr std::size_t kPlainBytes = offsetof(PlayerProtocol, unk29c) - offsetof(PlayerProtocol, pendingBlocks);
    std::memcpy(&pendingBlocks, &other.pendingBlocks, kPlainBytes);
    unk29c = other.unk29c;
    randomId = other.randomId;
    unk2a4 = other.unk2a4;
    timeout = other.timeout;
}

// Copies an entry of the lobby protocol's player index, cloning the player's whole protocol state (used when the index
// vector grows or is copied).
lobby_protocol::PlayerIndex::PlayerIndex(const PlayerIndex& other) {
    key = other.key;
    protocol = nullptr;
    if (other.protocol == nullptr) {
        return;
    }
    protocol = new PlayerProtocol(*other.protocol);
}

// Assigns an entry of the lobby protocol's player index: frees the player's protocol state and clones the other
// entry's.
lobby_protocol::PlayerIndex& lobby_protocol::PlayerIndex::operator=(const PlayerIndex& other) {
    key = other.key;
    delete protocol;
    protocol = other.protocol != nullptr ? new PlayerProtocol(*other.protocol) : nullptr;
    return *this;
}

S3RE_METHOD(0x00606ae0, lobby_protocol::PlayerIndex::operator=);

S3RE_METHOD(0x00606630, lobby_protocol::PlayerIndex::PlayerIndex);

}  // namespace s3re::game
