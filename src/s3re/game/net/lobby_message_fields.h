#pragma once

// The field getters of the lobby server's messages that the session's
// handlers keep in their tables (lobby_add_group.cpp, lobby_chat_received.cpp,
// lobby_group_players.cpp); defined in lobby_message_fields.cpp, members of
// the message. The reader types
// name the four shapes: a dword, a text into a result string, an address
// into a result CSocketAddress, a group record into a result CGroupEntry,
// and the data pointer behind a group record.

#include <cstdint>

namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::game::lobby {
struct SocketAddress;
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::game {

using ReadMessageDwordFn = std::uint32_t (*)(framework::CLMGeneric* message);
using ReadMessageTextFn = msvc6::String* (*)(framework::CLMGeneric* message,
                                             msvc6::String* result);
using ReadMessageAddressFn = lobby::SocketAddress* (*)(framework::CLMGeneric* message,
                                                               lobby::SocketAddress* result);
using ReadMessageGroupFn = lobby::GroupRecord* (*)(framework::CLMGeneric* message,
                                                           lobby::GroupRecord* result);
using ReadMessageDataFn = const std::uint8_t* (*)(framework::CLMGeneric* message);

// Lobby::CLMAddGroupToGroup (0x5e2e90 ... 0x5e3880).
msvc6::String* Lobby_CLMAddGroupToGroup_GetText1(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMAddGroupToGroup_GetText2(framework::CLMGeneric* self, msvc6::String* result);
lobby::GroupRecord* Lobby_CLMAddGroupToGroup_GetGroup(framework::CLMGeneric* self,
                                                      lobby::GroupRecord* result);
std::uint32_t Lobby_CLMAddGroupToGroup_GetValue(framework::CLMGeneric* self);
const std::uint8_t* Lobby_CLMAddGroupToGroup_GetData(framework::CLMGeneric* self);
// Lobby::CLMAddGroupToGroup2 (0x5e3cb0 ... 0x5e46e0).
msvc6::String* Lobby_CLMAddGroupToGroup2_GetText1(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMAddGroupToGroup2_GetText2(framework::CLMGeneric* self, msvc6::String* result);
lobby::GroupRecord* Lobby_CLMAddGroupToGroup2_GetGroup(framework::CLMGeneric* self,
                                                       lobby::GroupRecord* result);
std::uint32_t Lobby_CLMAddGroupToGroup2_GetValue(framework::CLMGeneric* self);
const std::uint8_t* Lobby_CLMAddGroupToGroup2_GetData(framework::CLMGeneric* self);
// The chat messages (ids 11 and the second chat message class).
std::uint32_t Lobby_CLMMessage11_GetDword4(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMMessage11_GetDword8(framework::CLMGeneric* self);
msvc6::String* Lobby_CLMMessage11_GetTextC(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMChatMessage2_GetText(framework::CLMGeneric* self, msvc6::String* result);
// Lobby::CLMAddPlayerToGroup and the messages 37 and 38 (players in groups).
std::uint32_t Lobby_CLMAddPlayerToGroup_GetDword4(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMAddPlayerToGroup_GetDword8(framework::CLMGeneric* self);
lobby::SocketAddress* Lobby_CLMAddPlayerToGroup_GetAddress(framework::CLMGeneric* self,
                                                           lobby::SocketAddress* result);
msvc6::String* Lobby_CLMAddPlayerToGroup_GetText(framework::CLMGeneric* self, msvc6::String* result);
std::uint32_t Lobby_CLMMessage37_GetDword4(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMMessage37_GetDword8(framework::CLMGeneric* self);
lobby::SocketAddress* Lobby_CLMMessage37_GetAddress(framework::CLMGeneric* self,
                                                    lobby::SocketAddress* result);
msvc6::String* Lobby_CLMMessage37_GetText1(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMMessage37_GetText3(framework::CLMGeneric* self, msvc6::String* result);
std::uint32_t Lobby_CLMMessage37_GetCount(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMMessage38_GetDword4(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMMessage38_GetDword8(framework::CLMGeneric* self);
lobby::SocketAddress* Lobby_CLMMessage38_GetAddress(framework::CLMGeneric* self,
                                                    lobby::SocketAddress* result);
msvc6::String* Lobby_CLMMessage38_GetText1(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMMessage38_GetText3(framework::CLMGeneric* self, msvc6::String* result);
std::uint32_t Lobby_CLMMessage38_GetCount(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMMessage38_GetCount2(framework::CLMGeneric* self);

}  // namespace s3re::game
