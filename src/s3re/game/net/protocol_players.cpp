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
#include "msvc6/game_heap.h"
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

lobby_protocol::TimeStamp* Lobby_CTimeStamp_Now(lobby_protocol::TimeStamp* self);
std::uint32_t Lobby_CTimeStamp_Since(const lobby_protocol::TimeStamp* self, std::uint32_t t);
std::uint32_t Lobby_CTimeStamp_Set(lobby_protocol::TimeStamp* self, std::uint32_t t);

// --- a time stamp -------------------------------------------------------------

// A time stamp with a given time.
lobby_protocol::TimeStamp* Lobby_CTimeStamp_Construct(lobby_protocol::TimeStamp* self, std::uint32_t t) {
    self->ms = t;
    return self;
}

S3RE_FUNCTION(0x00604410, Lobby_CTimeStamp_Now);

// Stamps an object with the current time (ms).
lobby_protocol::TimeStamp* Lobby_CTimeStamp_Now(lobby_protocol::TimeStamp* self) {
    self->ms = Milliseconds();
    return self;
}

S3RE_FUNCTION(0x00609910, Lobby_CTimeStamp_Since);

// The time between a stamp and an earlier time (ms).
std::uint32_t Lobby_CTimeStamp_Since(const lobby_protocol::TimeStamp* self, std::uint32_t t) { return self->ms - t; }

S3RE_FUNCTION(0x00609c30, Lobby_CTimeStamp_Set);

// Sets a time stamp.
std::uint32_t Lobby_CTimeStamp_Set(lobby_protocol::TimeStamp* self, std::uint32_t t) {
    self->ms = t;
    return t;
}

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
std::uint32_t lobby_protocol::PlayerProtocol::IsClosedOrIdle() {
    const auto state = static_cast<ConnectionState>(State(this));
    return state == ConnectionState::Idle || state == ConnectionState::ClosedByPeer || state == ConnectionState::Closed
               ? 1
               : 0;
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
std::uint32_t lobby_protocol::PlayerProtocol::Send(const s3re::game::framework::CLMGeneric* message) {
    const std::int32_t state = State(this);
    if (state < static_cast<std::int32_t>(ConnectionState::FirstSending) ||
        state > static_cast<std::int32_t>(ConnectionState::LastSending)) {
        return static_cast<std::uint32_t>(state);
    }
    sendQueue.Append(*message);
    return 1;
}

S3RE_METHOD(0x006062f0, lobby_protocol::PlayerProtocol::SetTimer_6062f0);

// Sets a timer of a player's protocol state and clears the one before it (meaning not known yet).
void lobby_protocol::PlayerProtocol::SetTimer_6062f0(std::uint32_t value) {
    unk24c = 0;
    timer = value;
}

S3RE_METHOD(0x00606550, lobby_protocol::PlayerProtocol::IsIdle_606550);

// Whether ids wait for an acknowledgement or a block waits; meaning not known yet.
std::uint32_t lobby_protocol::PlayerProtocol::IsIdle_606550() {
    return receivedAhead.empty() || pendingBlocks != 0 ? 1 : 0;
}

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

lobby_protocol::PlayerIndex::~PlayerIndex() noexcept(false) { delete protocol; }

// --- CLobbyProtocol -----------------------------------------------------------

namespace {

lobby_protocol::PlayerProtocol* PlayerAt(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    return self->GetPlayer(key);
}

}  // namespace

S3RE_METHOD(0x00608ea0, lobby_protocol::LobbyProtocol::Update_608ea0);

// Closes the connection to a player, found by its address.
void lobby_protocol::LobbyProtocol::Update_608ea0(s3re::game::lobby::SocketAddress* key) {
    PlayerAt(this, key)->Close();
}

S3RE_METHOD(0x00608ec0, lobby_protocol::LobbyProtocol::Update_608ec0);

// Checks that a player's connection is idle, found by its address.
void lobby_protocol::LobbyProtocol::Update_608ec0(s3re::game::lobby::SocketAddress* key) {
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
    const std::uint32_t found = HasPlayer(key);
    if ((found & 0xFF) == 0) {
        return;
    }
    const std::uint32_t value = message->GetDwordPayload();
    PlayerAt(this, key)->AcknowledgeUpTo(value);
}

S3RE_METHOD(0x00608f70, lobby_protocol::LobbyProtocol::GetPlayerCount);

// The number of players in the lobby protocol.
std::uint32_t lobby_protocol::LobbyProtocol::GetPlayerCount() { return players.size(); }

}  // namespace s3re::game
