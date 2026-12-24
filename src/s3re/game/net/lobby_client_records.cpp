// Small members of the lobby client's records (Dirk\lobbyclient.cpp;
// layouts in lobby_client_layout.h). All thiscall; names are ours, from
// what the code reads and writes.
//
// CPlayer (LobbyClient::CPlayer):
//   GetAddress (0x005da4e0): EAX = this + 0x2c (the address record).
//   GetUnk50 (0x005da4f0): EAX = dword +0x50.
// CGroup (LobbyClient::CGroup):
//   GetGuid (0x005db4c0) (result) ret 4: the 4 dwords at +0x54 copied to
//     result; EAX = result.
//   GetPlayerCount (0x005db4f0): EAX = dword +0xb0 (the count of the vector
//     at +0x9c), or dword +0x78 when that is 0.
//   GetServerNumbers (0x005db500) (result) ret 4: the 6 dwords at +0x84 copied
//     to result (rep movsd); EAX = result.
//   GetFlag80 (0x005db520): EAX = dword +0x80 & 1.
//   GetVector9c / B8 / D4 / 100 (0x005db530 / 540 / 550 / 560): EAX = the
//     address of the member.
//   Less (0x005db570) (other) ret 4: EAX = (id < other.id), unsigned (the
//     order of the sorted group vectors).
//   SetPlayerCounts (0x005dbf60) (a, b, c) ret 0xc: +0x78 = a, +0x7c = b,
//     +0x80 = c; EAX = c (the last value loaded; no caller uses it).
//   SetBlock84 (0x005dc1c0) (source) ret 4: 6 dwords copied to +0x84; EAX
//     is not set (the caller's).
// CChatMessage (LobbyClient::CChatMessage):
//   CChatMessage() (0x005dc1e0): +4 = +8 = 0, the text at +0xc empty (its
//     allocator byte is the top byte of ECX, read back from the pushed
//     ECX); vtable 0x657184; +0x1c untouched. EAX = this.
//   GetUnk1c (0x005dc4d0): EAX = dword +0x1c.
// CPrivateChat (LobbyClient::CPrivateChat):
//   IsFlag174 (0x005dc750): AL = byte +0x174 (upper EAX the caller's).
//   GetPartner (0x005dc760): EAX = this + 0x120.
//   GetAddress (0x005dc770): EAX = this + 0x178.
//   SetFlag174 (0x005dc800): byte +0x174 = 1; EAX not set.
//   operator== (0x005dc780) (other) ret 4: Lobby::EqualField4 (0x606ac0)
//     on the partners (this + 0x120, other + 0x120); EAX as returned.
// CStatusMessage (LobbyClient::CStatusMessage, three dwords):
//   CStatusMessage(a, b, c) (0x005dc820) ret 0xc: EAX = this.
//   operator== (0x005dc840) (other) ret 4: all three equal -> EAX 1, else 0.
// CLobbySession (LobbyClient::priv::CLobbySession):
//   GetMember11c (0x005c6150): EAX = this + 0x11c.
//   IsConnectionLost (0x005cb7d0): AL = byte +0x7c (upper EAX the caller's).
// A class with a virtual base (used by CLobbySession's 0x5c8e50):
//   ofstream::rdbuf (0x005c9e10): EAX = the dword at +4 (ios::bp) of the first
//     virtual base (vbtable at +0, its entry 1).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_EqualField4(const s3re::game::framework::LobbyIdObject* self, void*,
                                           const s3re::game::framework::LobbyIdObject* other);  // game/framework/misc_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::ChatMessage;
using lobby::Group;
using lobby::Player;
using lobby::PrivateChat;
using lobby::StatusMessage;

namespace {

constexpr std::uintptr_t kEqualField4 = 0x00606ac0;  // Lobby::EqualField4 (other) thiscall

#if S3RE_WITH_TESTS
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
#endif  // S3RE_WITH_TESTS

}  // namespace

// The replacements are declared here so that the tests below can name them.
lobby::SocketAddress* __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPlayer_GetUnk50(lobby::Player* self, void* edx);
const framework::Guid* __fastcall LobbyClient_CGroup_GetGuid(lobby::Group* self, void* edx, framework::Guid* result);
std::uint32_t __fastcall LobbyClient_CGroup_GetPlayerCount(lobby::Group* self, void* edx);
std::uint32_t* __fastcall LobbyClient_CGroup_GetServerNumbers(lobby::Group* self, void* edx, std::uint32_t* result);
std::uint32_t __fastcall LobbyClient_CGroup_GetFlag80(lobby::Group* self, void* edx);
lobby::PlayerVector* __fastcall LobbyClient_CGroup_GetPlayers(lobby::Group* self, void* edx);
lobby::GroupVector* __fastcall LobbyClient_CGroup_GetGroups(lobby::Group* self, void* edx);
watcom::VectorBase* __fastcall LobbyClient_CGroup_GetTextIds(lobby::Group* self, void* edx);
watcom::VectorBase* __fastcall LobbyClient_CGroup_GetImages(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_Less(lobby::Group* self, void* edx, lobby::Group* other);
void __fastcall LobbyClient_CGroup_SetPlayerCounts(lobby::Group* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                         std::uint32_t c);
void __fastcall LobbyClient_CGroup_SetBlock84(lobby::Group* self, void* edx, const std::uint32_t* source);
s3re::game::lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_Construct(s3re::game::lobby::ChatMessage* self, void* edx);
std::uint32_t __fastcall LobbyClient_CChatMessage_GetUnk1c(lobby::ChatMessage* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_IsFlag174(lobby::PrivateChat* self, void* edx);
lobby::Player* __fastcall LobbyClient_CPrivateChat_GetPartner(lobby::PrivateChat* self, void* edx);
s3re::game::lobby::SocketAddress** __fastcall LobbyClient_CPrivateChat_GetAddress(lobby::PrivateChat* self, void* edx);
void __fastcall LobbyClient_CPrivateChat_SetFlag174(lobby::PrivateChat* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Equal(lobby::PrivateChat* self, void* edx, const s3re::game::lobby::PrivateChat* other);
s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_Construct(s3re::game::lobby::StatusMessage* self, void* edx, std::uint32_t a,
                                                             std::uint32_t b, std::uint32_t c);
std::uint32_t __fastcall LobbyClient_CStatusMessage_Equal(s3re::game::lobby::StatusMessage* self, void* edx, const s3re::game::lobby::StatusMessage* other);
s3re::game::lobby::GroupVector* __fastcall LobbyClient_CLobbySession_GetMember11c(lobby::LobbySession* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self, void* edx);
msvc6::old_ios::Filebuf* __fastcall Ofstream_Rdbuf(msvc6::old_ios::Ofstream* self, void* edx);
// The shared functions of the getters below.
std::uint32_t __fastcall GetMemberDword14(void* self, void* edx);  // game/framework/folded_getters.cpp
void __cdecl Lobby_GetMemberOfPartAt4();  // game/framework/forwarding_thunks.cpp (naked)
framework::Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(framework::CConnectionShortcut* self, void* edx);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall Lobby_HasField4_5da3a0(framework::LobbyIdObject* self, void* edx);  // game/framework/framework_small.cpp
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void* edx);  // game/ui/game_settings_access.cpp
framework::CPlayer* __fastcall DirkPlayer_NetPlayer(DirkPlayer* self, void* edx);  // game/net/net_player_setup.cpp
msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void* edx, msvc6::String* result);  // game/net/lobby_player_records.cpp

// ---------------------------------------------------------------------------
// CPlayer
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005da4e0, LobbyClient_CPlayer_GetAddress, decltype(&LobbyClient_CPlayer_GetAddress), Original_LobbyClient_CPlayer_GetAddress,
          LobbyClient_CPlayer_GetAddress);

// Purpose: the player's lobby address record.
lobby::SocketAddress* __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void* /*edx*/) {
    return self->address.get();
}

S3RE_HOOK(0x005da4f0, LobbyClient_CPlayer_GetUnk50, decltype(&LobbyClient_CPlayer_GetUnk50), Original_LobbyClient_CPlayer_GetUnk50,
          LobbyClient_CPlayer_GetUnk50);

// Purpose: a player field of unknown meaning (+0x50).
std::uint32_t __fastcall LobbyClient_CPlayer_GetUnk50(lobby::Player* self, void* /*edx*/) { return self->unk50; }

// ---------------------------------------------------------------------------
// CGroup
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005db4c0, LobbyClient_CGroup_GetGuid, decltype(&LobbyClient_CGroup_GetGuid), Original_LobbyClient_CGroup_GetGuid,
          LobbyClient_CGroup_GetGuid);

// Purpose: a copy of the GUID of the group's game (DirectPlay session).
const framework::Guid* __fastcall LobbyClient_CGroup_GetGuid(lobby::Group* self, void* /*edx*/, framework::Guid* result) {
    const Group* const group = self;
    std::memcpy(result, group->entry.guid, sizeof(group->entry.guid));
    return result;
}

S3RE_HOOK(0x005db4f0, LobbyClient_CGroup_GetPlayerCount, decltype(&LobbyClient_CGroup_GetPlayerCount), Original_LobbyClient_CGroup_GetPlayerCount,
          LobbyClient_CGroup_GetPlayerCount);

// Purpose: the group's player count: the players in its list, or the count
// the server told while the list is empty.
std::uint32_t __fastcall LobbyClient_CGroup_GetPlayerCount(lobby::Group* self, void* /*edx*/) {
    const Group* const group = self;
    return group->players.length != 0 ? group->players.length : group->player_count;
}

S3RE_HOOK(0x005db500, LobbyClient_CGroup_GetServerNumbers, decltype(&LobbyClient_CGroup_GetServerNumbers), Original_LobbyClient_CGroup_GetServerNumbers,
          LobbyClient_CGroup_GetServerNumbers);

// Purpose: a copy of the server's six numbers shown on the lobby's first page.
std::uint32_t* __fastcall LobbyClient_CGroup_GetServerNumbers(lobby::Group* self, void* /*edx*/, std::uint32_t* result) {
    const Group* const group = self;
    for (int i = 0; i < 6; ++i) {
        result[i] = group->server_numbers[i];
    }
    return result;
}

S3RE_HOOK(0x005db520, LobbyClient_CGroup_GetFlag80, decltype(&LobbyClient_CGroup_GetFlag80), Original_LobbyClient_CGroup_GetFlag80,
          LobbyClient_CGroup_GetFlag80);

// Purpose: bit 0 of the group's third setting (+0x80).
std::uint32_t __fastcall LobbyClient_CGroup_GetFlag80(lobby::Group* self, void* /*edx*/) {
    return self->settings80 & 1;
}

S3RE_HOOK(0x005db530, LobbyClient_CGroup_GetPlayers, decltype(&LobbyClient_CGroup_GetPlayers), Original_LobbyClient_CGroup_GetPlayers,
          LobbyClient_CGroup_GetPlayers);

// Purpose: the group's players.
lobby::PlayerVector* __fastcall LobbyClient_CGroup_GetPlayers(lobby::Group* self, void* /*edx*/) {
    return &self->players;
}

S3RE_HOOK(0x005db540, LobbyClient_CGroup_GetGroups, decltype(&LobbyClient_CGroup_GetGroups), Original_LobbyClient_CGroup_GetGroups,
          LobbyClient_CGroup_GetGroups);

// Purpose: the groups inside this group (channels of a zone, games of a channel).
lobby::GroupVector* __fastcall LobbyClient_CGroup_GetGroups(lobby::Group* self, void* /*edx*/) {
    return &self->groups;
}

S3RE_HOOK(0x005db550, LobbyClient_CGroup_GetTextIds, decltype(&LobbyClient_CGroup_GetTextIds), Original_LobbyClient_CGroup_GetTextIds,
          LobbyClient_CGroup_GetTextIds);

// Purpose: the ids of the group's texts (server news, message themes).
watcom::VectorBase* __fastcall LobbyClient_CGroup_GetTextIds(lobby::Group* self, void* /*edx*/) {
    return &self->text_ids;
}

S3RE_HOOK(0x005db560, LobbyClient_CGroup_GetImages, decltype(&LobbyClient_CGroup_GetImages), Original_LobbyClient_CGroup_GetImages,
          LobbyClient_CGroup_GetImages);

// Purpose: the group's images (the server group's banner).
watcom::VectorBase* __fastcall LobbyClient_CGroup_GetImages(lobby::Group* self, void* /*edx*/) {
    return self->images->Plain();
}

S3RE_HOOK(0x005db570, LobbyClient_CGroup_Less, decltype(&LobbyClient_CGroup_Less), Original_LobbyClient_CGroup_Less, LobbyClient_CGroup_Less);

// Purpose: the order of the sorted group vectors: by group id.
std::uint32_t __fastcall LobbyClient_CGroup_Less(lobby::Group* self, void* /*edx*/, lobby::Group* other) {
    return self->id < other->id ? 1 : 0;
}

S3RE_HOOK(0x005dbf60, LobbyClient_CGroup_SetPlayerCounts,decltype(&LobbyClient_CGroup_SetPlayerCounts), Original_LobbyClient_CGroup_SetPlayerCounts,
          LobbyClient_CGroup_SetPlayerCounts);

// Purpose: sets the group's player count, its limit and +0x80.
void __fastcall LobbyClient_CGroup_SetPlayerCounts(lobby::Group* self, void* /*edx*/, std::uint32_t a,
                                                         std::uint32_t b, std::uint32_t c) {
    self->player_count = a;
    self->max_players = b;
    self->settings80 = c;
}

S3RE_HOOK(0x005dc1c0, LobbyClient_CGroup_SetBlock84, decltype(&LobbyClient_CGroup_SetBlock84), Original_LobbyClient_CGroup_SetBlock84,
          LobbyClient_CGroup_SetBlock84);

// Purpose: sets the group's 24-byte record at +0x84.
void __fastcall LobbyClient_CGroup_SetBlock84(lobby::Group* self, void* /*edx*/, const std::uint32_t* source) {
    for (int i = 0; i < 6; ++i) {
        self->server_numbers[i] = source[i];
    }
}

// ---------------------------------------------------------------------------
// CChatMessage
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005dc1e0, LobbyClient_CChatMessage_Construct, decltype(&LobbyClient_CChatMessage_Construct), Original_LobbyClient_CChatMessage_Construct,
          LobbyClient_CChatMessage_Construct);

// Purpose: constructor of an empty chat message.
s3re::game::lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_Construct(ChatMessage* message, void* /*edx*/) {
    // The allocator byte: the top byte of ECX (read back from the pushed ECX).
    return ::new (message) ChatMessage(msvc6::AllocatorByteFrom(message, msvc6::LeftoverByte::High));
}

S3RE_HOOK(0x005dc4d0, LobbyClient_CChatMessage_GetUnk1c, decltype(&LobbyClient_CChatMessage_GetUnk1c), Original_LobbyClient_CChatMessage_GetUnk1c,
          LobbyClient_CChatMessage_GetUnk1c);

// Purpose: a chat message field of unknown meaning (+0x1c).
std::uint32_t __fastcall LobbyClient_CChatMessage_GetUnk1c(lobby::ChatMessage* self, void* /*edx*/) {
    return self->unk1c;
}

// ---------------------------------------------------------------------------
// CPrivateChat
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005dc750, LobbyClient_CPrivateChat_IsFlag174, decltype(&LobbyClient_CPrivateChat_IsFlag174), Original_LobbyClient_CPrivateChat_IsFlag174,
          LobbyClient_CPrivateChat_IsFlag174);

// Purpose: the private chat's flag at +0x174 (set by SetFlag174; probably
// "answered" or "closed").
std::uint32_t __fastcall LobbyClient_CPrivateChat_IsFlag174(lobby::PrivateChat* self, void* /*edx*/) {
    return self->flag174;  // AL; callers test AL only
}

S3RE_HOOK(0x005dc760, LobbyClient_CPrivateChat_GetPartner, decltype(&LobbyClient_CPrivateChat_GetPartner), Original_LobbyClient_CPrivateChat_GetPartner,
          LobbyClient_CPrivateChat_GetPartner);

// Purpose: the other player of a private chat.
lobby::Player* __fastcall LobbyClient_CPrivateChat_GetPartner(lobby::PrivateChat* self, void* /*edx*/) {
    return self->partner.get();
}

S3RE_HOOK(0x005dc770, LobbyClient_CPrivateChat_GetAddress, decltype(&LobbyClient_CPrivateChat_GetAddress),
          Original_LobbyClient_CPrivateChat_GetAddress, LobbyClient_CPrivateChat_GetAddress);

// Purpose: the address of the private chat's field at +0x178.
s3re::game::lobby::SocketAddress** __fastcall LobbyClient_CPrivateChat_GetAddress(lobby::PrivateChat* self, void* /*edx*/) {
    return &self->address;
}

S3RE_HOOK(0x005dc800, LobbyClient_CPrivateChat_SetFlag174, decltype(&LobbyClient_CPrivateChat_SetFlag174), Original_LobbyClient_CPrivateChat_SetFlag174,
          LobbyClient_CPrivateChat_SetFlag174);

// Purpose: sets the private chat's flag at +0x174.
void __fastcall LobbyClient_CPrivateChat_SetFlag174(lobby::PrivateChat* self, void* /*edx*/) { self->flag174 = 1; }

S3RE_HOOK(0x005dc780, LobbyClient_CPrivateChat_Equal, decltype(&LobbyClient_CPrivateChat_Equal), Original_LobbyClient_CPrivateChat_Equal,
          LobbyClient_CPrivateChat_Equal);

// Purpose: two private chats are the same when they are with the same
// player.
std::uint32_t __fastcall LobbyClient_CPrivateChat_Equal(lobby::PrivateChat* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* other) {
    return S3RE_CALL(kEqualField4, LobbyClient_CPlayer_IsSame)(self->partner.get(), nullptr,
                                                               other->partner.get());
}

// Lobby::EqualField4 (0x606ac0) under the record classes that compare by
// their id at +4 (S3RE_FOLDED, game/call.h): AL = equal ids, the upper
// bytes of EAX those of this +4.
// Purpose: Whether two group records are the same group.
std::uint32_t __fastcall LobbyClient_CGroup_IsSame(const lobby::Group* self, void*, const lobby::Group* other) {
    return (self->id & 0xffffff00u) | (self->id == other->id ? 1u : 0u);
}
S3RE_FOLDED(0x00606ac0, Lobby_EqualField4, LobbyClient_CGroup_IsSame);

// Purpose: Whether two player records are the same player.
std::uint32_t __fastcall LobbyClient_CPlayer_IsSame(const lobby::Player* self, void*, const lobby::Player* other) {
    return (self->id & 0xffffff00u) | (self->id == other->id ? 1u : 0u);
}
S3RE_FOLDED(0x00606ac0, Lobby_EqualField4, LobbyClient_CPlayer_IsSame);

// Getters of the lobby's records under their own types: the linker kept one
// function for every class with the same code (the first name below).

// Purpose: The address a message block goes to or came from.
lobby::SocketAddress* __fastcall Lobby_CLMMessageBlock_GetAddress(const framework::CLMMessageBlock* self, void*) {
    return self->key;
}
S3RE_FOLDED(0x0049f590, GetMemberDword14, Lobby_CLMMessageBlock_GetAddress);

// Purpose: The bytes of a message block.
const std::uint8_t* __fastcall Lobby_CLMMessageBlock_GetBytes(const framework::CLMMessageBlock* self, void*) {
    return self->block->data;
}
S3RE_FOLDED(0x00601500, Lobby_GetMemberOfPartAt4, Lobby_CLMMessageBlock_GetBytes);

// Purpose: The group of a private chat.
lobby::Group* __fastcall LobbyClient_CPrivateChat_GetGroup(lobby::PrivateChat* self, void*) {
    return self->group.get();
}
S3RE_FOLDED(0x005bac80, DirectX_CConnectionShortcut_GetServiceProvider, LobbyClient_CPrivateChat_GetGroup);

// Purpose: Whether a group's or a player's record is a real one (id not 0).
std::uint32_t __fastcall LobbyClient_CGroup_IsValid(const lobby::Group* self, void*) { return self->id != 0 ? 1 : 0; }
std::uint32_t __fastcall LobbyClient_CPlayer_IsValid(const lobby::Player* self, void*) { return self->id != 0 ? 1 : 0; }
S3RE_FOLDED(0x005da3a0, Lobby_HasField4_5da3a0, LobbyClient_CGroup_IsValid);
S3RE_FOLDED(0x005da3a0, Lobby_HasField4_5da3a0, LobbyClient_CPlayer_IsValid);

// Purpose: Whether the client has joined a group (probably).
std::uint8_t __fastcall LobbyClient_CGroup_IsJoined(const lobby::Group* self, void*) { return self->joined; }
S3RE_FOLDED(0x004373c0, GameSettings_IsSavegame, LobbyClient_CGroup_IsJoined);

// Purpose: What a status message reports.
std::uint32_t __fastcall LobbyClient_CStatusMessage_GetKind(const lobby::StatusMessage* self, void*) {
    return self->kind;
}
S3RE_FOLDED(0x0049fbb0, DirkPlayer_NetPlayer, LobbyClient_CStatusMessage_GetKind);

// Purpose: A copy of a chat message's text.
msvc6::String* __fastcall LobbyClient_CChatMessage_GetText(const lobby::ChatMessage* self, void*, msvc6::String* result) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    msvc6::String_AssignSubstr(result, nullptr, &self->text, 0, msvc6::detail::Npos());
    return result;
}
S3RE_FOLDED(0x005da3b0, LobbyClient_CPlayer_GetName, LobbyClient_CChatMessage_GetText);

// ---------------------------------------------------------------------------
// CStatusMessage
// ---------------------------------------------------------------------------

using Get3Fn = decltype(&LobbyClient_CStatusMessage_Construct);
S3RE_HOOK(0x005dc820, LobbyClient_CStatusMessage_Construct, Get3Fn, Original_LobbyClient_CStatusMessage_Construct,
          LobbyClient_CStatusMessage_Construct);

// Purpose: constructor of a status message from its three values.
s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_Construct(StatusMessage* message, void* /*edx*/, std::uint32_t a,
                                                             std::uint32_t b, std::uint32_t c) {
    message->kind = a;
    message->value = b;
    message->id = c;
    return message;
}

S3RE_HOOK(0x005dc840, LobbyClient_CStatusMessage_Equal, decltype(&LobbyClient_CStatusMessage_Equal), Original_LobbyClient_CStatusMessage_Equal,
          LobbyClient_CStatusMessage_Equal);

// Purpose: two status messages are equal when all three values are.
std::uint32_t __fastcall LobbyClient_CStatusMessage_Equal(StatusMessage* mine, void* /*edx*/, const s3re::game::lobby::StatusMessage* theirs) {
    return mine->kind == theirs->kind && mine->value == theirs->value && mine->id == theirs->id ? 1 : 0;
}

// ---------------------------------------------------------------------------
// CLobbySession and the virtual-base getter
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005c6150, LobbyClient_CLobbySession_GetMember11c, decltype(&LobbyClient_CLobbySession_GetMember11c),
          Original_LobbyClient_CLobbySession_GetMember11c, LobbyClient_CLobbySession_GetMember11c);

// Purpose: the session's member at +0x11c (meaning unknown).
s3re::game::lobby::GroupVector* __fastcall LobbyClient_CLobbySession_GetMember11c(lobby::LobbySession* self, void* /*edx*/) {
    return &self->groups;
}

S3RE_HOOK(0x005cb7d0, LobbyClient_CLobbySession_IsConnectionLost, decltype(&LobbyClient_CLobbySession_IsConnectionLost),
          Original_LobbyClient_CLobbySession_IsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost);

// Purpose: whether the session lost its connection (checked first by most
// session requests).
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self, void* /*edx*/) {
    return self->connectionLost;  // AL; callers test AL only
}

S3RE_HOOK(0x005c9e10, Ofstream_Rdbuf, decltype(&Ofstream_Rdbuf), Original_Ofstream_Rdbuf, Ofstream_Rdbuf);

// Purpose: the file buffer of an output file stream (the lobby's chat log
// asks it whether the file is open): ofstream::rdbuf, MSVC 6's <fstream.h>.
msvc6::old_ios::Filebuf* __fastcall Ofstream_Rdbuf(msvc6::old_ios::Ofstream* self, void* /*edx*/) {
    return static_cast<msvc6::old_ios::Filebuf*>(self->bp);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyClientRecords: every function on a 0x200-byte object with random
// bytes (for 0x5c9e10 a vbtable inside it with a random offset), with
// arguments that are random values or pointers to a second random buffer
// (the other record, a source or result). Compared: EAX (masked where the
// original leaves the caller's bits; pointers into the buffers by offset),
// both buffers.

namespace {

using Get0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Get1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

enum class Arg : std::uint8_t { None, Value, Other };

struct Case {
    const char* name;
    void* const* original;  // the Original_ pointer (read when the test runs)
    void* ours;
    int args;
    Arg kind;               // of every argument
    std::uint32_t eaxMask;
    bool vbtable;           // 0x5c9e10: a vbtable at +0
};

constexpr std::uint32_t kBytes = 0x200;

struct Buffers {
    std::uint8_t object[kBytes];
    std::uint8_t other[kBytes];
};

// EAX made comparable: a pointer into a buffer becomes its offset (tagged).
std::uint32_t Normalize(std::uint32_t eax, const Buffers& b) {
    const std::uint32_t object = Word(b.object), other = Word(b.other);
    if (eax - object < kBytes) {
        return 0x10000000 + (eax - object);
    }
    if (eax - other < kBytes) {
        return 0x20000000 + (eax - other);
    }
    return eax;
}

std::uint32_t Call(void* fn, int args, void* self, const std::uint32_t* a) {
    switch (args) {
        case 0:
            return reinterpret_cast<Get0Fn>(fn)(self, nullptr);
        case 1:
            return reinterpret_cast<Get1Fn>(fn)(self, nullptr, a[0]);
        default:
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<Get3Fn>(fn)(reinterpret_cast<s3re::game::lobby::StatusMessage*>(self), nullptr, a[0], a[1], a[2])));
    }
}

void Prepare(Buffers& b, const Buffers& start, bool vbtable, std::int32_t vbase) {
    std::memcpy(&b, &start, sizeof(b));
    if (vbtable) {
        // vbtable at object + 0x100: entry 1 = vbase; the vbase inside the object.
        const std::uint32_t table = Word(b.object + 0x100);
        std::memcpy(b.object, &table, 4);
        std::memcpy(b.object + 0x104, &vbase, 4);
    }
}

bool CompareCase(test::Context& ctx, const Case& c, void* ours, int cases) {
    static Buffers start, a, b;
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(&start, sizeof(start));
        // Equal ids / triples now and then.
        if (rng.Chance(1, 3)) {
            std::memcpy(start.other, start.object, 16);
            if (rng.Chance(1, 2)) {
                start.other[rng.Below(12)] ^= static_cast<std::uint8_t>(1 + rng.Below(255));
            }
        }
        const auto vbase = static_cast<std::int32_t>(8 + rng.Below(0x40) * 4);
        std::uint32_t argsA[3], argsB[3];
        for (int i = 0; i < 3; ++i) {
            argsA[i] = argsB[i] = rng.Next32();
        }
        Prepare(a, start, c.vbtable, vbase);
        Prepare(b, start, c.vbtable, vbase);
        if (c.kind == Arg::Other) {
            argsA[0] = Word(a.other);
            argsB[0] = Word(b.other);
        }
        const std::uint32_t ra = Call(*c.original, c.args, a.object, argsA);
        const std::uint32_t rb = Call(ours, c.args, b.object, argsB);
        if (c.vbtable) {
            std::memset(a.object, 0, 4);  // the vbtable pointers (absolute)
            std::memset(b.object, 0, 4);
        }
        bool same = S3RE_EXPECT_EQ(Normalize(ra, a) & c.eaxMask, Normalize(rb, b) & c.eaxMask);
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", c.name, n);
            return false;
        }
    }
    return true;
}

#define S3RE_RECORD_CASE(fn, args, kind, mask, vb) \
    {#fn, reinterpret_cast<void* const*>(&Original_##fn), reinterpret_cast<void*>(&fn), args, kind, mask, vb}

const Case kCases[] = {
    S3RE_RECORD_CASE(LobbyClient_CPlayer_GetAddress, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPlayer_GetUnk50, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetGuid, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetPlayerCount, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetServerNumbers, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetFlag80, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetPlayers, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetGroups, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetTextIds, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetImages, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_Less, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_SetPlayerCounts, 3, Arg::Value, 0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_SetBlock84, 1, Arg::Other, 0u, false),
    S3RE_RECORD_CASE(LobbyClient_CChatMessage_Construct, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CChatMessage_GetUnk1c, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_IsFlag174, 0, Arg::None, 0xffu, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_GetPartner, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_GetAddress, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_SetFlag174, 0, Arg::None, 0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_Equal, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CStatusMessage_Construct, 3, Arg::Value, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CStatusMessage_Equal, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CLobbySession_GetMember11c, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CLobbySession_IsConnectionLost, 0, Arg::None, 0xffu, false),
    S3RE_RECORD_CASE(Ofstream_Rdbuf, 0, Arg::None, ~0u, true),
};

#undef S3RE_RECORD_CASE

// Wrong: compares the ids signed.
std::uint32_t __fastcall WrongLess(lobby::Group* self, void* /*edx*/, const lobby::Group* other) {
    return static_cast<std::int32_t>(self->id) < static_cast<std::int32_t>(other->id) ? 1 : 0;
}

// Wrong: ignores the third value.
std::uint32_t __fastcall WrongStatusEqual(StatusMessage* mine, void* /*edx*/, const StatusMessage* theirs) {
    return mine->kind == theirs->kind && mine->value == theirs->value ? 1 : 0;
}

}  // namespace

S3RE_TEST(LobbyClientRecords_MatchOriginal) {
    for (const Case& c : kCases) {
        if (!CompareCase(ctx, c, c.ours, 2000)) {
            return;
        }
    }
}

S3RE_TEST(LobbyClientRecords_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareCase(probe, kCases[10], reinterpret_cast<void*>(&WrongLess), 500);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareCase(probe, kCases[21], reinterpret_cast<void*>(&WrongStatusEqual), 500);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
