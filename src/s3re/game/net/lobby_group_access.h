#pragma once

// The small members of the lobby client's records and vectors that the
// original shares between classes (functions with the same code folded into
// one): written by hand, the rest is generated (tools/class_methods.py).
// Included by game/net/lobby_client_layout.h.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"

#include <cstdint>

namespace s3re::game {
// Getters whose code the linker shared with another class's (S3RE_FOLDED;
// net/lobby_client_records.cpp).
s3re::game::lobby::SocketAddress* __fastcall Lobby_CLMMessageBlock_GetAddress(
    const s3re::game::framework::CLMMessageBlock* self, void* edx);
const std::uint8_t* __fastcall Lobby_CLMMessageBlock_GetBytes(const s3re::game::framework::CLMMessageBlock* self, void* edx);
s3re::game::lobby::Group* __fastcall LobbyClient_CPrivateChat_GetGroup(s3re::game::lobby::PrivateChat* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_IsValid(const s3re::game::lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPlayer_IsValid(const s3re::game::lobby::Player* self, void* edx);
std::uint8_t __fastcall LobbyClient_CGroup_IsJoined(const s3re::game::lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CStatusMessage_GetKind(const s3re::game::lobby::StatusMessage* self, void* edx);
msvc6::String* __fastcall LobbyClient_CChatMessage_GetText(const s3re::game::lobby::ChatMessage* self, void* edx,
                                                          msvc6::String* result);
// framework/framework_small.cpp, framework/misc_helpers.cpp, framework/folded_getters.cpp,
// net/net_help_types.cpp, ui/game_settings_members.cpp, ui/lobby_manager_members.cpp
std::uint32_t __fastcall Lobby_EqualField4(const s3re::game::framework::LobbyIdObject* self, void* edx, const s3re::game::framework::LobbyIdObject* other);
// The same function as the comparison of the records that compare by their
// id (S3RE_FOLDED; net/lobby_client_records.cpp). Only AL is defined.
std::uint32_t __fastcall LobbyClient_CGroup_IsSame(const s3re::game::lobby::Group* self, void* edx,
                                                   const s3re::game::lobby::Group* other);
std::uint32_t __fastcall LobbyClient_CPlayer_IsSame(const s3re::game::lobby::Player* self, void* edx,
                                                    const s3re::game::lobby::Player* other);
// The folded getters 0x618250, 0x49d8f0, 0x49f590 and 0x451100 under these
// classes' types (framework/folded_getters.cpp, net/net_help_types.cpp,
// ui/lobby_manager_members.cpp)
std::uint32_t __fastcall LobbyGroup_GetId(const s3re::game::lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyPlayer_GetId(const s3re::game::lobby::Player* self, void* edx);
std::uint32_t __fastcall StatusMessage_GetValue(const s3re::game::lobby::StatusMessage* self, void* edx);
std::uint32_t __fastcall ChatMessage_GetMember4(const s3re::game::lobby::ChatMessage* self, void* edx);
std::uint32_t __fastcall LobbyGroup_GetFlags(const s3re::game::lobby::Group* self, void* edx);
// net/lobby_socket_address.cpp
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self, void* edx);
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupInfo_Construct(s3re::game::lobby::GroupRecord* self, void* edx);
}  // namespace s3re::game

namespace s3re::game::ui {
std::uint32_t __fastcall Folded_GetMember8(const s3re::game::lobby::Player* self, void* edx);
std::uint32_t __fastcall StatusMessage_GetId(const s3re::game::lobby::StatusMessage* self, void* edx);
std::uint32_t __fastcall ChatMessage_GetMember8(const s3re::game::lobby::ChatMessage* self, void* edx);
}  // namespace s3re::game::ui

namespace s3re::watcom {
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyGroupVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
void* __fastcall LobbyGroupVector_Assign(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyGroupVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyGroupVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index, const s3re::game::lobby::Group* value);
std::uint32_t __fastcall LobbyGroupVector_RemoveAt(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyGroupVector_Find(VectorBase* self, void* edx, const s3re::game::lobby::Group* value, s3re::game::lobby::Group* result);
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyPlayerVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
void* __fastcall LobbyPlayerVector_Assign(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyPrivateChatVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
void* __fastcall LobbyPrivateChatVector_Assign(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyChatMessageVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyChatMessageVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
void* __fastcall LobbyChatMessageVector_Assign(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyChatMessageVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
}  // namespace s3re::watcom

// A message block's address (its +0x14; a shared getter).
__forceinline s3re::game::lobby::SocketAddress* s3re::game::framework::CLMMessageBlock::GetAddress() {
    return S3RE_CALL(0x0049f590, s3re::game::Lobby_CLMMessageBlock_GetAddress)(this, nullptr);
}

namespace s3re::game::lobby {

// The address of +0x4 (the same code as CConnectionShortcut's getter).
__forceinline Group* PrivateChat::GetGroup() {
    return S3RE_CALL(0x005bac80, LobbyClient_CPrivateChat_GetGroup)(this, nullptr);
}

__forceinline const GroupRecord* GroupRecord::ConstructEntry() {
    return static_cast<const GroupRecord*>(S3RE_CALL(0x005e3aa0, Lobby_CGroupEntry_Construct)(this, nullptr));
}
__forceinline const GroupRecord* GroupRecord::ConstructInfo() {
    return static_cast<const GroupRecord*>(S3RE_CALL(0x005e2d20, Lobby_CGroupInfo_Construct)(this, nullptr));
}

// --- CGroup


// Whether the record holds a group (id != 0). In EAX: only AL is defined.
__forceinline const Group* Group::ConstructDefault() {
    return Construct();
}
__forceinline std::uint32_t Group::IsValidEax() const {
    return S3RE_CALL(0x005da3a0, LobbyClient_CGroup_IsValid)(this, nullptr);
}
__forceinline bool Group::IsValid() const { return (IsValidEax() & 0xff) != 0; }

// Whether both records are the same group (equal ids). In EAX: only AL is defined.
__forceinline std::uint32_t Group::IsSameEax(const Group* other) const {
    return S3RE_CALL(0x00606ac0, LobbyClient_CGroup_IsSame)(this, nullptr, other);
}
__forceinline bool Group::IsSame(const Group* other) const { return (IsSameEax(other) & 0xff) != 0; }

__forceinline std::uint32_t Group::GetId() const {
    return S3RE_CALL(0x00618250, LobbyGroup_GetId)(this, nullptr);
}
__forceinline std::uint32_t Group::GetFlags() const {
    return S3RE_CALL(0x0049d8f0, LobbyGroup_GetFlags)(this, nullptr);
}

// --- CStatusMessage

__forceinline std::uint32_t StatusMessage::GetKind() const {
    return S3RE_CALL(0x0049fbb0, LobbyClient_CStatusMessage_GetKind)(this, nullptr);
}
__forceinline std::uint32_t StatusMessage::GetValue() const {
    return S3RE_CALL(0x00618250, StatusMessage_GetValue)(this, nullptr);
}
__forceinline std::uint32_t StatusMessage::GetId() const {
    return S3RE_CALL(0x00451100, ui::StatusMessage_GetId)(this, nullptr);
}

// --- CChatMessage

__forceinline std::uint32_t ChatMessage::GetMember4() const {
    return S3RE_CALL(0x00618250, ChatMessage_GetMember4)(this, nullptr);
}
__forceinline std::uint32_t ChatMessage::GetMember8() const {
    return S3RE_CALL(0x00451100, ui::ChatMessage_GetMember8)(this, nullptr);
}

// --- vectors

__forceinline std::uint32_t GroupVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044d600, watcom::LobbyGroupVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t GroupVector::BareResize(std::uint32_t n) {
    return S3RE_CALL(0x0044d4e0, watcom::LobbyGroupVector_BareResize)(this, nullptr, n);
}
__forceinline std::uint32_t GroupVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e400, watcom::LobbyGroupVector_Resize)(this, nullptr, n);
}
__forceinline void* GroupVector::Assign(const GroupVector* from) {
    return S3RE_CALL(0x0044e3c0, watcom::LobbyGroupVector_Assign)(this, nullptr, from);
}
__forceinline std::uint32_t GroupVector::InsertAt(std::uint32_t index, const Group* value) {
    return S3RE_CALL(0x004591f0, watcom::LobbyGroupVector_InsertAt)(this, nullptr, index, value);
}
__forceinline std::uint32_t GroupVector::RemoveAt(std::uint32_t index) {
    return S3RE_CALL(0x004588d0, watcom::LobbyGroupVector_RemoveAt)(this, nullptr, index);
}
__forceinline std::uint32_t GroupVector::CopyFound(const Group* value, Group* result) {
    return S3RE_CALL(0x00458810, watcom::LobbyGroupVector_Find)(this, nullptr, value,
                                                                result);
}

__forceinline std::uint32_t ChatMessageVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044ddb0, watcom::LobbyChatMessageVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t ChatMessageVector::BareResize(std::uint32_t n) {
    return S3RE_CALL(0x0044e980, watcom::LobbyChatMessageVector_BareResize)(this, nullptr, n);
}
__forceinline std::uint32_t ChatMessageVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e4c0, watcom::LobbyChatMessageVector_Resize)(this, nullptr, n);
}
__forceinline std::uint32_t ChatMessageVector::CopyPart(const ChatMessageVector* from) {
    return S3RE_CALL(0x0044e750, watcom::LobbyChatMessageVector_CopyPart)(this, nullptr, from);
}
__forceinline void* ChatMessageVector::Assign(const ChatMessageVector* from) {
    return S3RE_CALL(0x0044e480, watcom::LobbyChatMessageVector_Assign)(this, nullptr, from);
}

// --- the players and private chats

__forceinline std::uint32_t PlayerVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044d200, watcom::LobbyPlayerVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t PlayerVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e3a0, watcom::LobbyPlayerVector_Resize)(this, nullptr, n);
}
__forceinline void* PlayerVector::Assign(const PlayerVector* from) {
    return S3RE_CALL(0x0044e360, watcom::LobbyPlayerVector_Assign)(this, nullptr, from);
}

__forceinline bool Group::IsJoined() const {
    return S3RE_CALL(0x004373c0, LobbyClient_CGroup_IsJoined)(this, nullptr) != 0;
}

// --- CPlayer and CLobbyClient with typed arguments

__forceinline std::uint32_t Player::GetId() const {
    return S3RE_CALL(0x00618250, LobbyPlayer_GetId)(this, nullptr);
}
__forceinline std::uint32_t Player::GetClan() const {
    return S3RE_CALL(0x00451100, ui::Folded_GetMember8)(this, nullptr);
}
__forceinline bool Player::IsSame(const Player* other) const {
    return (S3RE_CALL(0x00606ac0, LobbyClient_CPlayer_IsSame)(this, nullptr, other) & 0xff) != 0;
}

__forceinline std::uint32_t PrivateChatVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044db00, watcom::LobbyPrivateChatVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t PrivateChatVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e460, watcom::LobbyPrivateChatVector_Resize)(this, nullptr, n);
}
__forceinline void* PrivateChatVector::Assign(const PrivateChatVector* from) {
    return S3RE_CALL(0x0044e420, watcom::LobbyPrivateChatVector_Assign)(this, nullptr, from);
}

}  // namespace s3re::game::lobby
