// Small members of a lobby player's connection and of the lobby protocol (Dirk\protocol.cpp).

#include "game/net/protocol_players.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using framework::CLMGeneric;

using lobby_protocol::PlayerProtocol;

// The connection states the members here test (1..4 are the states in which messages are sent).
enum class ConnectionState : std::int32_t {
    Idle = 0,
    FirstSending = 1,
    LastSending = 4,
    ClosedByPeer = 7,
    Closed = 8,
};

PlayerProtocol* Player(lobby_protocol::PlayerProtocol* self) { return self; }

std::int32_t State(lobby_protocol::PlayerProtocol* self) { return Player(self)->state; }

}  // namespace

// --- CLMGeneric ---------------------------------------------------------------

S3RE_METHOD(0x006045a0, framework::CLMGeneric::CLMGeneric);

// Copy constructor of a protocol message.
framework::CLMGeneric::CLMGeneric(const CLMGeneric& other) : block(other.block) {}

// --- CPlayerProtocol ----------------------------------------------------------

S3RE_METHOD(0x00604780, lobby_protocol::PlayerProtocol::SetClosed);

// Marks a player's protocol connection as closed.
void lobby_protocol::PlayerProtocol::SetClosed() { state = static_cast<std::int32_t>(ConnectionState::Closed); }

S3RE_METHOD(0x00604980, lobby_protocol::PlayerProtocol::IsClosedOrIdle);

// Whether a player's protocol connection is not active (never opened, or closed by either side).
bool lobby_protocol::PlayerProtocol::IsClosedOrIdle() {
    const auto state = static_cast<ConnectionState>(State(this));
    return state == ConnectionState::Idle || state == ConnectionState::ClosedByPeer || state == ConnectionState::Closed;
}

S3RE_METHOD(0x006049a0, lobby_protocol::PlayerProtocol::CloseKind);

// How a player's protocol connection was closed (1 or 2), or 0 while it isn't.
std::uint32_t lobby_protocol::PlayerProtocol::CloseKind() {
    switch (static_cast<ConnectionState>(State(this))) {
    case ConnectionState::ClosedByPeer: return 1;
    case ConnectionState::Closed: return 2;
    default: return 0;
    }
}

S3RE_METHOD(0x006051a0, lobby_protocol::PlayerProtocol::Send);

// Sends a protocol message to a player while the connection is in a sending state.
void lobby_protocol::PlayerProtocol::Send(const s3re::game::framework::CLMGeneric* message) {
    const std::int32_t state = State(this);
    if (state < static_cast<std::int32_t>(ConnectionState::FirstSending) ||
        state > static_cast<std::int32_t>(ConnectionState::LastSending)) {
        return;
    }
    sendQueue.Append(*message);
}

S3RE_METHOD(0x006062f0, lobby_protocol::PlayerProtocol::NoteReceived);

// Something came from the player at `now`: the steps of its silence begin again.
void lobby_protocol::PlayerProtocol::NoteReceived(std::uint32_t now) {
    idleStep = 0;
    timer = now;
}

S3RE_METHOD(0x00606550, lobby_protocol::PlayerProtocol::NeedNotHoldBack);

// Whether a block may be handled at once: none came ahead of its turn, or blocks are held back already.
bool lobby_protocol::PlayerProtocol::NeedNotHoldBack() { return receivedAhead.empty() || pendingBlocks != 0; }

S3RE_METHOD(0x00606570, lobby_protocol::PlayerProtocol::GetState);

// The state of a player's protocol connection.
std::uint32_t lobby_protocol::PlayerProtocol::GetState() { return static_cast<std::uint32_t>(State(this)); }

S3RE_METHOD(0x00606580, lobby_protocol::PlayerProtocol::AdjustConnectionTimeout);

// Tells a player the new connection timeout (and remembers it).
void lobby_protocol::PlayerProtocol::AdjustConnectionTimeout(std::uint32_t value) {
    timeout = value;
    lobby::CLMAdjustConnectionTimeout message(value);
    Send(&message);
}

// --- CPlayerIndex -------------------------------------------------------------

lobby_protocol::PlayerIndex::~PlayerIndex() noexcept(false) = default;

// --- CLobbyProtocol -----------------------------------------------------------

namespace {

lobby_protocol::PlayerProtocol* PlayerAt(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return self->GetPlayer(key);
}

}  // namespace

S3RE_METHOD(0x00608ea0, lobby_protocol::LobbyProtocol::ClosePlayer);

// Closes the connection to a player, found by its address.
void lobby_protocol::LobbyProtocol::ClosePlayer(s3re::game::lobby::SocketAddress* key) { PlayerAt(this, key)->Close(); }

S3RE_METHOD(0x00608ec0, lobby_protocol::LobbyProtocol::CheckPlayerIdle);

// Checks that a player's connection is idle, found by its address.
void lobby_protocol::LobbyProtocol::CheckPlayerIdle(s3re::game::lobby::SocketAddress* key) {
    PlayerAt(this, key)->CheckIdle();
}

S3RE_METHOD(0x006095e0, lobby_protocol::LobbyProtocol::OnCloseConnection);

// The peer closed the connection (the second argument is not used).
void lobby_protocol::LobbyProtocol::OnCloseConnection(s3re::game::lobby::SocketAddress* key,
                                                      const s3re::game::framework::CLMGeneric* /*unused*/) {
    PlayerAt(this, key)->ReceivedCloseConnection();
}

S3RE_METHOD(0x006095b0, lobby_protocol::LobbyProtocol::OnMinMissingAcknowledge);

// The lowest block number a player still misses an acknowledgement for, passed on to its protocol if the player exists.
void lobby_protocol::LobbyProtocol::OnMinMissingAcknowledge(s3re::game::lobby::SocketAddress* key,
                                                            s3re::game::framework::CLMGeneric* message) {
    if (HasPlayer(key)) {
        PlayerAt(this, key)->AcknowledgeUpTo(message->GetDwordPayload());
    }
}

S3RE_METHOD(0x00608f70, lobby_protocol::LobbyProtocol::GetPlayerCount);

// The number of players in the lobby protocol.
std::uint32_t lobby_protocol::LobbyProtocol::GetPlayerCount() { return players.size(); }

}  // namespace s3re::game
