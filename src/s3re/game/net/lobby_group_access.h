#pragma once

// The small members of the lobby client's records and vectors that the
// original shares between classes (functions with the same code folded into
// one): written by hand, the rest is generated (tools/class_methods.py).
// Included by game/net/lobby_client_layout.h.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"

#include <cstdint>

namespace s3re::game {
struct DirkPlayer;
struct GameSettings;
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void* edx);  // the same code as a byte +0x28 getter
// net/net_player_setup.cpp (the same code as DirkPlayer::NetPlayer)
std::uint32_t __fastcall DirkPlayer_NetPlayer(DirkPlayer* self, void* edx);
// framework/framework_small.cpp, framework/misc_helpers.cpp, framework/folded_getters.cpp,
// net/net_help_types.cpp, ui/game_settings_members.cpp, ui/lobby_manager_members.cpp
std::uint32_t __fastcall Lobby_HasField4_5da3a0(void* self, void* edx);
std::uint32_t __fastcall Lobby_EqualField4(const void* self, void* edx, const s3re::game::framework::LobbyIdObject* other);
std::uint32_t __fastcall Folded_GetMember4(void* self, void* edx);
std::uint32_t __fastcall GetMemberDword2C(std::uintptr_t self, void* edx);
// net/lobby_socket_address.cpp
void* __fastcall Lobby_CGroupEntry_Construct(void* self, void* edx);
void* __fastcall Lobby_CGroupInfo_Construct(void* self, void* edx);
}  // namespace s3re::game

namespace s3re::game::ui {
std::uint32_t __fastcall Folded_GetMember8(const void* self, void* edx);
}  // namespace s3re::game::ui

namespace s3re::watcom {
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyGroupVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyGroupVector_Assign(VectorBase* self, void* edx, s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyGroupVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyGroupVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index, const s3re::game::lobby::Group* value);
std::uint32_t __fastcall LobbyGroupVector_RemoveAt(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyGroupVector_Find(VectorBase* self, void* edx, const s3re::game::lobby::Group* value, s3re::game::lobby::Group* result);
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyPlayerVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPlayerVector_Assign(VectorBase* self, void* edx, s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyPrivateChatVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPrivateChatVector_Assign(VectorBase* self, void* edx, s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyChatMessageVector_Resize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyChatMessageVector_CopyPart(VectorBase* self, void* edx, s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyChatMessageVector_Assign(VectorBase* self, void* edx, s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyChatMessageVector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
}  // namespace s3re::watcom

namespace s3re::game::lobby {

namespace detail {
inline std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
}  // namespace detail

__forceinline const GroupRecord* GroupRecord::ConstructEntry() {
    return static_cast<const GroupRecord*>(S3RE_CALL(0x005e3aa0, Lobby_CGroupEntry_Construct)(this, nullptr));
}
__forceinline const GroupRecord* GroupRecord::ConstructInfo() {
    return static_cast<const GroupRecord*>(S3RE_CALL(0x005e2d20, Lobby_CGroupInfo_Construct)(this, nullptr));
}

// --- CGroup

__forceinline std::uint32_t Group::Assign(const Group* other) { return Assign(detail::Word(other)); }
__forceinline std::uint32_t Group::Copy(const Group* other) { return Copy(detail::Word(other)); }
__forceinline const Group* Group::ConstructFull(std::uint32_t newId, std::uint32_t flag28,
                                                const msvc6::String* newName, const msvc6::String* text,
                                                std::uint32_t flags, const GroupRecord* entry, std::uint32_t entryData,
                                                std::uint32_t size) {
    return reinterpret_cast<const Group*>(static_cast<std::uintptr_t>(
        ConstructFull(newId, flag28, detail::Word(newName), detail::Word(text), flags, detail::Word(entry),
                      entryData, size)));
}

// Whether the record holds a group (id != 0). In EAX: only AL is defined.
__forceinline const Group* Group::ConstructDefault() {
    return reinterpret_cast<const Group*>(static_cast<std::uintptr_t>(Construct()));
}
__forceinline std::uint32_t Group::IsValidEax() const {
    return S3RE_CALL(0x005da3a0, Lobby_HasField4_5da3a0)(const_cast<Group*>(this), nullptr);
}
__forceinline bool Group::IsValid() const { return (IsValidEax() & 0xff) != 0; }

// Whether both records are the same group (equal ids). In EAX: only AL is defined.
__forceinline std::uint32_t Group::IsSameEax(const Group* other) const {
    return S3RE_CALL(0x00606ac0, Lobby_EqualField4)(this, nullptr, reinterpret_cast<const s3re::game::framework::LobbyIdObject*>(other));
}
__forceinline bool Group::IsSame(const Group* other) const { return (IsSameEax(other) & 0xff) != 0; }

__forceinline std::uint32_t Group::GetId() const {
    return S3RE_CALL(0x00618250, Folded_GetMember4)(const_cast<Group*>(this), nullptr);
}
__forceinline std::uint32_t Group::GetFlags() const {
    return S3RE_CALL(0x0049d8f0, GetMemberDword2C)(reinterpret_cast<std::uintptr_t>(this), nullptr);
}

// --- CStatusMessage

__forceinline std::uint32_t StatusMessage::GetKind() const {
    return S3RE_CALL(0x0049fbb0, DirkPlayer_NetPlayer)(
        reinterpret_cast<DirkPlayer*>(const_cast<StatusMessage*>(this)), nullptr);
}
__forceinline std::uint32_t StatusMessage::GetValue() const {
    return S3RE_CALL(0x00618250, Folded_GetMember4)(const_cast<StatusMessage*>(this), nullptr);
}
__forceinline std::uint32_t StatusMessage::GetId() const {
    return S3RE_CALL(0x00451100, ui::Folded_GetMember8)(this, nullptr);
}

// --- CChatMessage

__forceinline std::uint32_t ChatMessage::GetMember4() const {
    return S3RE_CALL(0x00618250, Folded_GetMember4)(const_cast<ChatMessage*>(this), nullptr);
}
__forceinline std::uint32_t ChatMessage::GetMember8() const {
    return S3RE_CALL(0x00451100, ui::Folded_GetMember8)(this, nullptr);
}

// --- vectors

inline Group* GroupVector::Elements() const {
    return reinterpret_cast<Group*>(static_cast<std::uintptr_t>(data));
}
__forceinline std::uint32_t GroupVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044d600, watcom::LobbyGroupVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t GroupVector::BareResize(std::uint32_t n) {
    return S3RE_CALL(0x0044d4e0, watcom::LobbyGroupVector_BareResize)(this, nullptr, n);
}
__forceinline std::uint32_t GroupVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e400, watcom::LobbyGroupVector_Resize)(this, nullptr, n);
}
__forceinline std::uint32_t GroupVector::Assign(const GroupVector* from) {
    return S3RE_CALL(0x0044e3c0, watcom::LobbyGroupVector_Assign)(this, nullptr, reinterpret_cast<s3re::watcom::VectorBase*>(detail::Word(from)));
}
__forceinline std::uint32_t GroupVector::InsertAt(std::uint32_t index, const Group* value) {
    return S3RE_CALL(0x004591f0, watcom::LobbyGroupVector_InsertAt)(this, nullptr, index, reinterpret_cast<const s3re::game::lobby::Group*>(detail::Word(value)));
}
__forceinline std::uint32_t GroupVector::RemoveAt(std::uint32_t index) {
    return S3RE_CALL(0x004588d0, watcom::LobbyGroupVector_RemoveAt)(this, nullptr, index);
}
__forceinline std::uint32_t GroupVector::CopyFound(const Group* value, Group* result) {
    return S3RE_CALL(0x00458810, watcom::LobbyGroupVector_Find)(this, nullptr, reinterpret_cast<const s3re::game::lobby::Group*>(detail::Word(value)),
                                                                reinterpret_cast<s3re::game::lobby::Group*>(detail::Word(result)));
}

inline ChatMessage* ChatMessageVector::Elements() const {
    return reinterpret_cast<ChatMessage*>(static_cast<std::uintptr_t>(data));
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
    return S3RE_CALL(0x0044e750, watcom::LobbyChatMessageVector_CopyPart)(this, nullptr, reinterpret_cast<s3re::watcom::VectorBase*>(detail::Word(from)));
}
__forceinline std::uint32_t ChatMessageVector::Assign(const ChatMessageVector* from) {
    return S3RE_CALL(0x0044e480, watcom::LobbyChatMessageVector_Assign)(this, nullptr, reinterpret_cast<s3re::watcom::VectorBase*>(detail::Word(from)));
}

// --- the players and private chats

__forceinline Player* PlayerVector::Elements() const {
    return reinterpret_cast<Player*>(static_cast<std::uintptr_t>(data));
}
__forceinline std::uint32_t PlayerVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044d200, watcom::LobbyPlayerVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t PlayerVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e3a0, watcom::LobbyPlayerVector_Resize)(this, nullptr, n);
}
__forceinline std::uint32_t PlayerVector::Assign(const PlayerVector* from) {
    return S3RE_CALL(0x0044e360, watcom::LobbyPlayerVector_Assign)(this, nullptr, reinterpret_cast<s3re::watcom::VectorBase*>(detail::Word(from)));
}

__forceinline bool Group::IsJoined() const {
    return S3RE_CALL(0x004373c0, GameSettings_IsSavegame)(reinterpret_cast<const GameSettings*>(this), nullptr) != 0;
}

// --- CPlayer and CLobbyClient with typed arguments

__forceinline std::uint32_t Player::Assign(const Player* other) { return Assign(detail::Word(other)); }
__forceinline std::uint32_t Player::GetId() const {
    return S3RE_CALL(0x00618250, Folded_GetMember4)(const_cast<Player*>(this), nullptr);
}
__forceinline std::uint32_t Player::GetClan() const {
    return S3RE_CALL(0x00451100, ui::Folded_GetMember8)(this, nullptr);
}
__forceinline bool Player::IsSame(const Player* other) const {
    return (S3RE_CALL(0x00606ac0, Lobby_EqualField4)(this, nullptr, reinterpret_cast<const s3re::game::framework::LobbyIdObject*>(other)) & 0xff) != 0;
}
__forceinline std::uint32_t LobbyClient::OpenPrivateChat(const Group* group, const Player* partner,
                                                         std::uint32_t waiting) {
    return OpenPrivateChat(detail::Word(group), detail::Word(partner), waiting);
}
__forceinline std::uint32_t LobbyClient::SendPrivateChatMessage(const PrivateChat* chat, const msvc6::String* text) {
    return SendPrivateChatMessage(detail::Word(chat), detail::Word(text));
}

__forceinline PrivateChat* PrivateChatVector::Elements() const {
    return reinterpret_cast<PrivateChat*>(static_cast<std::uintptr_t>(data));
}
__forceinline std::uint32_t PrivateChatVector::FixIndex(std::uint32_t index) {
    return S3RE_CALL(0x0044db00, watcom::LobbyPrivateChatVector_FixIndex)(this, nullptr, index);
}
__forceinline std::uint32_t PrivateChatVector::Resize(std::uint32_t n) {
    return S3RE_CALL(0x0044e460, watcom::LobbyPrivateChatVector_Resize)(this, nullptr, n);
}
__forceinline std::uint32_t PrivateChatVector::Assign(const PrivateChatVector* from) {
    return S3RE_CALL(0x0044e420, watcom::LobbyPrivateChatVector_Assign)(this, nullptr, reinterpret_cast<s3re::watcom::VectorBase*>(detail::Word(from)));
}

}  // namespace s3re::game::lobby
