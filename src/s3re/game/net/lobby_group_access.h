#pragma once

// Small members of the lobby client's records, included by lobby_client_layout.h.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"
#include "tooling/wrapped.h"

#include <cstdint>

namespace s3re::game {
// The bytes of a message block.
const std::uint8_t* Lobby_CLMMessageBlock_GetBytes(const s3re::game::framework::CLMMessageBlock* self);
}  // namespace s3re::game

namespace s3re::game::lobby {

inline Group* PrivateChat::GetGroup() { return &group; }

// --- CGroup

// Whether the record holds a group.
inline std::uint32_t Group::IsValidEax() const { return id != 0 ? 1 : 0; }
inline bool Group::IsValid() const { return (IsValidEax() & 0xff) != 0; }

// Whether both records are the same group.
inline std::uint32_t Group::IsSameEax(const Group* other) const { return id == other->id ? 1 : 0; }
inline bool Group::IsSame(const Group* other) const { return (IsSameEax(other) & 0xff) != 0; }

inline std::uint32_t Group::GetId() const { return id; }
inline std::uint32_t Group::GetFlags() const { return flags; }

// --- CStatusMessage

inline std::uint32_t StatusMessage::GetKind() const { return kind; }
inline std::uint32_t StatusMessage::GetValue() const { return value; }
inline std::uint32_t StatusMessage::GetId() const { return id; }

// --- CChatMessage

inline std::uint32_t ChatMessage::GetMember4() const { return unk04; }
inline std::uint32_t ChatMessage::GetMember8() const { return unk08; }

// --- the players and private chats

inline bool Group::IsJoined() const { return joined != 0; }

// --- CPlayer and CLobbyClient

inline std::uint32_t Player::GetId() const { return id; }
inline std::uint32_t Player::GetClan() const { return clan; }
inline bool Player::IsSame(const Player* other) const { return id == other->id; }

}  // namespace s3re::game::lobby
