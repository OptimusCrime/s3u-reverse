// Lobby::CLobbyProtocol::OnOpenConnection (0x00609600; was Lobby_sub_609600;
// r19-part7; our name): (key, const CLMGeneric* message, bool accept) ret
// 0Ch, on a Lobby::CLobbyProtocol (its player index, a
// WCValOrderedVector<CPlayerIndex> of 12-byte entries {vtable, key,
// CPlayerProtocol*}, at +0x20, length +0x34; the three open arguments at
// +0x3c). Called by the receive code 0x6081b0 for a CLMOpenConnection.
//
// - The player is not in the index (HasPlayer 0x608ee0, AL 0) and accept:
//   a CPlayerIndex(key) 0x6065f0 is inserted at the end (insertAt(length,
//   &probe) 0x60a9d0), the probe destroyed (0x606950); the player is looked
//   up (a second probe, index 0, the vector's slot 3 (&probe, 1, &index)
//   unless empty; not found: -1; destroyed); the entry at the inlined
//   checked index (containers::Vector::At with bare_resize(1) 0x60a820):
//   Answer(+0x3c, +0x40, +0x44, 1, ReadMessageDword(message) 0x5e9b60)
//   0x606a10.
// - Otherwise: the player looked up the same way; the entry at the inlined
//   checked index, whose empty-vector resize is inlined here: with capacity
//   0, a block of one entry (operator new(12); null: index 0 at once), the
//   min(filled, 1) entries copied (0x606630), the old `filled` destroyed
//   (slot 0 with 0), the old block freed, filled = that count, capacity 1,
//   a length above 1 clamped to 1; then the vector's slot 1 (0), length 1,
//   index 0. Its protocol's ReceivedOpenConnection(ReadMessageDword(message),
//   accept) 0x605e90.
// The original's unwinding (FuncInfo 0x68d5a8) destroys a live probe
// (0x606950); ours does the same in __finally blocks. (Its state 3, a copy
// constructor of the inlined resize throwing, cannot happen: 0x606630 does
// not throw.) The library's empty error-hook calls (0x59f200) are left out.

#include "game/framework/virtuals.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
namespace s3re::game {
void Lobby_CPlayerIndex_Answer(s3re::game::lobby_protocol::PlayerIndex* self, lobby::CLMMessageHandler* a,
                               lobby::SocketAddress* b, std::uint32_t c, std::uint32_t accept,
                               std::uint32_t value);  // game/net/protocol_lifetime.cpp
}  // namespace s3re::game
namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndexVector;

using lobby_protocol::LobbyProtocol;
using lobby_protocol::PlayerIndex;

constexpr std::uint32_t kAnswerAccept = 1;

// The entry of the player `key` (none: the first one's).
PlayerIndex& EntryOf(PlayerIndexVector& players, lobby::SocketAddress* key) {
    return players.At(players.IndexOf(PlayerIndex(key)));
}

}  // namespace

// Purpose: Handles a lobby player's request to open a connection: a new
// player (when accepted) is added to the index and answered; a known one's
// protocol takes the request.
void lobby_protocol::LobbyProtocol::OnOpenConnection(s3re::game::lobby::SocketAddress* key,
                                                     framework::CLMGeneric* message, std::uint32_t accept) {
    auto* const p = this;
    const bool known = static_cast<std::uint8_t>(HasPlayer(key)) != 0;
    if (!known && static_cast<std::uint8_t>(accept) != 0) {
        players.Append(PlayerIndex(key));
        PlayerIndex* const entry = &EntryOf(players, key);
        const std::uint32_t value = message->FirstDword();
        Lobby_CPlayerIndex_Answer(entry, p->listener, p->localAddress, p->unk44, kAnswerAccept, value);
        return;
    }
    const PlayerIndex* const entry = &EntryOf(players, key);
    const std::uint32_t value = message->FirstDword();
    entry->protocol->ReceivedOpenConnection(value, accept);
}

S3RE_METHOD(0x00609600, lobby_protocol::LobbyProtocol::OnOpenConnection);

}  // namespace s3re::game
