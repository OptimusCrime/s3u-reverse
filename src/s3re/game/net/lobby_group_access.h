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
s3re::game::lobby::Group* LobbyClient_CPrivateChat_GetGroup(s3re::game::lobby::PrivateChat* self);
std::uint32_t LobbyClient_CGroup_IsValid(const s3re::game::lobby::Group* self);
std::uint32_t LobbyClient_CPlayer_IsValid(const s3re::game::lobby::Player* self);
std::uint8_t LobbyClient_CGroup_IsJoined(const s3re::game::lobby::Group* self);
std::uint32_t LobbyClient_CStatusMessage_GetKind(const s3re::game::lobby::StatusMessage* self);
msvc6::String* LobbyClient_CChatMessage_GetText(const s3re::game::lobby::ChatMessage* self,
                                                          msvc6::String* result);
// framework/framework_small.cpp, framework/misc_helpers.cpp, framework/folded_getters.cpp,
// net/net_help_types.cpp, ui/game_settings_members.cpp, ui/lobby_manager_members.cpp
std::uint32_t Lobby_EqualField4(const s3re::game::framework::LobbyIdObject* self, const s3re::game::framework::LobbyIdObject* other);
// The same function as the comparison of the records that compare by their
// id (net/lobby_client_records.cpp). Only AL is defined.
std::uint32_t LobbyClient_CGroup_IsSame(const s3re::game::lobby::Group* self,
                                        const s3re::game::lobby::Group* other);
std::uint32_t LobbyClient_CPlayer_IsSame(const s3re::game::lobby::Player* self,
                                         const s3re::game::lobby::Player* other);
// The folded getters 0x618250, 0x49d8f0, 0x49f590 and 0x451100 under these
// classes' types (framework/folded_getters.cpp, net/net_help_types.cpp,
// ui/lobby_manager_members.cpp)
std::uint32_t LobbyGroup_GetId(const s3re::game::lobby::Group* self);
std::uint32_t LobbyPlayer_GetId(const s3re::game::lobby::Player* self);
std::uint32_t StatusMessage_GetValue(const s3re::game::lobby::StatusMessage* self);
std::uint32_t ChatMessage_GetMember4(const s3re::game::lobby::ChatMessage* self);
std::uint32_t LobbyGroup_GetFlags(const s3re::game::lobby::Group* self);
// net/lobby_socket_address.cpp
s3re::game::lobby::GroupRecord* Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self);
s3re::game::lobby::GroupRecord* Lobby_CGroupInfo_Construct(s3re::game::lobby::GroupRecord* self);
}  // namespace s3re::game

namespace s3re::game::ui {
std::uint32_t Folded_GetMember8(const s3re::game::lobby::Player* self);
std::uint32_t StatusMessage_GetId(const s3re::game::lobby::StatusMessage* self);
std::uint32_t ChatMessage_GetMember8(const s3re::game::lobby::ChatMessage* self);
}  // namespace s3re::game::ui

namespace s3re::watcom {
// watcom/lobby_record_vectors.cpp
std::uint32_t LobbyGroupVector_BareResize(VectorBase* self, std::uint32_t n);
std::uint32_t LobbyGroupVector_Resize(VectorBase* self, std::uint32_t n);
void* LobbyGroupVector_Assign(VectorBase* self, const s3re::watcom::VectorBase* from);
std::uint32_t LobbyGroupVector_FixIndex(VectorBase* self, std::uint32_t index);
std::uint32_t LobbyGroupVector_InsertAt(VectorBase* self, std::uint32_t index, const s3re::game::lobby::Group* value);
std::uint32_t LobbyGroupVector_RemoveAt(VectorBase* self, std::uint32_t index);
std::uint32_t LobbyGroupVector_Find(VectorBase* self, const s3re::game::lobby::Group* value, s3re::game::lobby::Group* result);
std::uint32_t LobbyPlayerVector_FixIndex(VectorBase* self, std::uint32_t index);
std::uint32_t LobbyPlayerVector_Resize(VectorBase* self, std::uint32_t n);
void* LobbyPlayerVector_Assign(VectorBase* self, const s3re::watcom::VectorBase* from);
std::uint32_t LobbyPrivateChatVector_FixIndex(VectorBase* self, std::uint32_t index);
std::uint32_t LobbyPrivateChatVector_Resize(VectorBase* self, std::uint32_t n);
void* LobbyPrivateChatVector_Assign(VectorBase* self, const s3re::watcom::VectorBase* from);
std::uint32_t LobbyChatMessageVector_BareResize(VectorBase* self, std::uint32_t n);
std::uint32_t LobbyChatMessageVector_Resize(VectorBase* self, std::uint32_t n);
std::uint32_t LobbyChatMessageVector_CopyPart(VectorBase* self, const s3re::watcom::VectorBase* from);
void* LobbyChatMessageVector_Assign(VectorBase* self, const s3re::watcom::VectorBase* from);
std::uint32_t LobbyChatMessageVector_FixIndex(VectorBase* self, std::uint32_t index);
}  // namespace s3re::watcom

// A message block's address (its +0x14; a shared getter).
__forceinline s3re::game::lobby::SocketAddress* s3re::game::framework::CLMMessageBlock::GetAddress() {
    return s3re::game::Lobby_CLMMessageBlock_GetAddress(this);
}

namespace s3re::game::lobby {

// The address of +0x4 (the same code as CConnectionShortcut's getter).
__forceinline Group* PrivateChat::GetGroup() {
    return LobbyClient_CPrivateChat_GetGroup(this);
}

__forceinline const GroupRecord* GroupRecord::ConstructEntry() {
    return static_cast<const GroupRecord*>(Lobby_CGroupEntry_Construct(this));
}
__forceinline const GroupRecord* GroupRecord::ConstructInfo() {
    return static_cast<const GroupRecord*>(Lobby_CGroupInfo_Construct(this));
}

// --- CGroup

// Whether the record holds a group (id != 0). In EAX: only AL is defined.
__forceinline const Group* Group::ConstructDefault() {
    return ::new (this) Group();
}
__forceinline std::uint32_t Group::IsValidEax() const {
    return LobbyClient_CGroup_IsValid(this);
}
__forceinline bool Group::IsValid() const { return (IsValidEax() & 0xff) != 0; }

// Whether both records are the same group (equal ids). In EAX: only AL is defined.
__forceinline std::uint32_t Group::IsSameEax(const Group* other) const {
    return LobbyClient_CGroup_IsSame(this, other);
}
__forceinline bool Group::IsSame(const Group* other) const { return (IsSameEax(other) & 0xff) != 0; }

__forceinline std::uint32_t Group::GetId() const {
    return LobbyGroup_GetId(this);
}
__forceinline std::uint32_t Group::GetFlags() const {
    return LobbyGroup_GetFlags(this);
}

// --- CStatusMessage

__forceinline std::uint32_t StatusMessage::GetKind() const {
    return LobbyClient_CStatusMessage_GetKind(this);
}
__forceinline std::uint32_t StatusMessage::GetValue() const {
    return StatusMessage_GetValue(this);
}
__forceinline std::uint32_t StatusMessage::GetId() const {
    return ui::StatusMessage_GetId(this);
}

// --- CChatMessage

__forceinline std::uint32_t ChatMessage::GetMember4() const {
    return ChatMessage_GetMember4(this);
}
__forceinline std::uint32_t ChatMessage::GetMember8() const {
    return ui::ChatMessage_GetMember8(this);
}

// --- vectors

__forceinline std::uint32_t GroupVector::FixIndex(std::uint32_t index) {
    return watcom::LobbyGroupVector_FixIndex(this, index);
}
__forceinline std::uint32_t GroupVector::BareResize(std::uint32_t n) {
    return watcom::LobbyGroupVector_BareResize(this, n);
}
__forceinline std::uint32_t GroupVector::Resize(std::uint32_t n) {
    return watcom::LobbyGroupVector_Resize(this, n);
}
__forceinline void* GroupVector::Assign(const GroupVector* from) {
    return watcom::LobbyGroupVector_Assign(this, from);
}
__forceinline std::uint32_t GroupVector::InsertAt(std::uint32_t index, const Group* value) {
    return watcom::LobbyGroupVector_InsertAt(this, index, value);
}
__forceinline std::uint32_t GroupVector::RemoveAt(std::uint32_t index) {
    return watcom::LobbyGroupVector_RemoveAt(this, index);
}
__forceinline std::uint32_t GroupVector::CopyFound(const Group* value, Group* result) {
    return watcom::LobbyGroupVector_Find(this, value,
                                         result);
}

__forceinline std::uint32_t ChatMessageVector::FixIndex(std::uint32_t index) {
    return watcom::LobbyChatMessageVector_FixIndex(this, index);
}
__forceinline std::uint32_t ChatMessageVector::BareResize(std::uint32_t n) {
    return watcom::LobbyChatMessageVector_BareResize(this, n);
}
__forceinline std::uint32_t ChatMessageVector::Resize(std::uint32_t n) {
    return watcom::LobbyChatMessageVector_Resize(this, n);
}
__forceinline std::uint32_t ChatMessageVector::CopyPart(const ChatMessageVector* from) {
    return watcom::LobbyChatMessageVector_CopyPart(this, from);
}
__forceinline void* ChatMessageVector::Assign(const ChatMessageVector* from) {
    return watcom::LobbyChatMessageVector_Assign(this, from);
}

// --- the players and private chats

__forceinline std::uint32_t PlayerVector::FixIndex(std::uint32_t index) {
    return watcom::LobbyPlayerVector_FixIndex(this, index);
}
__forceinline std::uint32_t PlayerVector::Resize(std::uint32_t n) {
    return watcom::LobbyPlayerVector_Resize(this, n);
}
__forceinline void* PlayerVector::Assign(const PlayerVector* from) {
    return watcom::LobbyPlayerVector_Assign(this, from);
}

__forceinline bool Group::IsJoined() const {
    return LobbyClient_CGroup_IsJoined(this) != 0;
}

// --- CPlayer and CLobbyClient with typed arguments

__forceinline std::uint32_t Player::GetId() const {
    return LobbyPlayer_GetId(this);
}
__forceinline std::uint32_t Player::GetClan() const {
    return ui::Folded_GetMember8(this);
}
__forceinline bool Player::IsSame(const Player* other) const {
    return (LobbyClient_CPlayer_IsSame(this, other) & 0xff) != 0;
}

__forceinline std::uint32_t PrivateChatVector::FixIndex(std::uint32_t index) {
    return watcom::LobbyPrivateChatVector_FixIndex(this, index);
}
__forceinline std::uint32_t PrivateChatVector::Resize(std::uint32_t n) {
    return watcom::LobbyPrivateChatVector_Resize(this, n);
}
__forceinline void* PrivateChatVector::Assign(const PrivateChatVector* from) {
    return watcom::LobbyPrivateChatVector_Assign(this, from);
}

}  // namespace s3re::game::lobby
