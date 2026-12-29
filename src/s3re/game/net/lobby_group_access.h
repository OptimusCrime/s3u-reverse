#pragma once

// The small members of the lobby client's records and vectors that the
// original shares between classes (functions with the same code folded into
// one): written by hand, the rest is generated (tools/class_methods.py).
// Included by game/net/lobby_client_layout.h.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"
#include "tooling/wrapped.h"

#include <cstdint>

namespace s3re::game {
// Getters whose code the linker shared with another class's (// net/lobby_client_records.cpp).
s3re::game::lobby::SocketAddress* Lobby_CLMMessageBlock_GetAddress(
    const s3re::game::framework::CLMMessageBlock* self);
const std::uint8_t* Lobby_CLMMessageBlock_GetBytes(const s3re::game::framework::CLMMessageBlock* self);
// framework/framework_small.cpp, framework/misc_helpers.cpp, framework/folded_getters.cpp,
// net/net_help_types.cpp, ui/game_settings_members.cpp, ui/lobby_manager_members.cpp
// The same function as the comparison of the records that compare by their
// id (net/lobby_client_records.cpp). Only AL is defined.
std::uint32_t LobbyClient_CPlayer_IsSame(const s3re::game::lobby::Player* self,
                                         const s3re::game::lobby::Player* other);
// net/lobby_socket_address.cpp
s3re::game::lobby::GroupRecord* Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self);
s3re::game::lobby::GroupRecord* Lobby_CGroupInfo_Construct(s3re::game::lobby::GroupRecord* self);
}  // namespace s3re::game

// A message block's address (its +0x14; a shared getter).
inline s3re::game::lobby::SocketAddress* s3re::game::framework::CLMMessageBlock::GetAddress() {
    return s3re::game::Lobby_CLMMessageBlock_GetAddress(this);
}

namespace s3re::game::lobby {

// The address of +0x4 (the same code as CConnectionShortcut's getter).
inline Group* PrivateChat::GetGroup() {
    return &group;
}

inline const GroupRecord* GroupRecord::ConstructEntry() {
    return static_cast<const GroupRecord*>(Lobby_CGroupEntry_Construct(this));
}
inline const GroupRecord* GroupRecord::ConstructInfo() {
    return static_cast<const GroupRecord*>(Lobby_CGroupInfo_Construct(this));
}

// --- CGroup

// Whether the record holds a group (id != 0). In EAX: only AL is defined.
inline const Group* Group::ConstructDefault() {
    return ::new (this) Group();
}
inline std::uint32_t Group::IsValidEax() const {
    return id != 0 ? 1 : 0;
}
inline bool Group::IsValid() const { return (IsValidEax() & 0xff) != 0; }

// Whether both records are the same group (equal ids). In EAX: only AL is defined.
inline std::uint32_t Group::IsSameEax(const Group* other) const {
    return id == other->id ? 1 : 0;
}
inline bool Group::IsSame(const Group* other) const { return (IsSameEax(other) & 0xff) != 0; }

inline std::uint32_t Group::GetId() const {
    return id;
}
inline std::uint32_t Group::GetFlags() const {
    return flags;
}

// --- CStatusMessage

inline std::uint32_t StatusMessage::GetKind() const {
    return kind;
}
inline std::uint32_t StatusMessage::GetValue() const {
    return value;
}
inline std::uint32_t StatusMessage::GetId() const {
    return id;
}

// --- CChatMessage

inline std::uint32_t ChatMessage::GetMember4() const {
    return unk04;
}
inline std::uint32_t ChatMessage::GetMember8() const {
    return unk08;
}

// --- the players and private chats


inline bool Group::IsJoined() const {
    return joined != 0;
}

// --- CPlayer and CLobbyClient with typed arguments

inline std::uint32_t Player::GetId() const {
    return id;
}
inline std::uint32_t Player::GetClan() const {
    return clan;
}
inline bool Player::IsSame(const Player* other) const {
    return id == other->id;
}


}  // namespace s3re::game::lobby
