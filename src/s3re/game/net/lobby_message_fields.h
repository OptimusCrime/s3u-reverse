#pragma once

// The field getters of the lobby server's messages that the session's
// handlers keep in their tables (lobby_add_group.cpp, lobby_chat_received.cpp,
// lobby_group_players.cpp); defined in lobby_message_fields.cpp, members of
// the message. The reader types
// name the four shapes: a dword, a text into a result string, an address
// into a result CSocketAddress, a group record into a result CGroupEntry,
// and the data pointer behind a group record.

#include "game/net/lobby_client_layout.h"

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

// Groups removed from and updated in a group.
std::uint32_t Lobby_CLMRemoveGroupFromGroup_GetDword4(framework::CLMGeneric* self);
std::uint32_t Lobby_CLMRemoveGroupFromGroup_GetDword8(framework::CLMGeneric* self);
lobby::GroupRecord* Lobby_CLMUpdateGroup_GetGroup(framework::CLMGeneric* self, lobby::GroupRecord* result);
msvc6::String* Lobby_CLMUpdateGroup_GetText1(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMUpdateGroup_GetText2(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMUpdateGroup_GetText3(framework::CLMGeneric* self, msvc6::String* result);
std::uint32_t Lobby_CLMUpdateGroup_GetCount(framework::CLMGeneric* self);
const void* Lobby_CLMUpdateGroup_GetUserDescriptionData(framework::CLMGeneric* message);
lobby::GroupRecord* Lobby_CLMMessage33_GetGroup(framework::CLMGeneric* self, lobby::GroupRecord* result);
msvc6::String* Lobby_CLMMessage33_GetText1(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMMessage33_GetText2(framework::CLMGeneric* self, msvc6::String* result);
msvc6::String* Lobby_CLMMessage33_GetText3(framework::CLMGeneric* self, msvc6::String* result);
std::uint32_t Lobby_CLMMessage33_GetCount(framework::CLMGeneric* self);
const void* Lobby_CLMMessage33_GetUserDescriptionData(framework::CLMGeneric* message);
void* Lobby_ReadGamePlayerStatus(framework::CLMGeneric* self, void* result);  // lobby_socket_address.cpp
// Texts, images, ids and servers (the lists: lobby_message_readers.cpp).
msvc6::String* Lobby_CLMMessage21_GetText(framework::CLMGeneric* self, msvc6::String* result);
lobby::TextVector Lobby_CLMTextList_GetTextList(framework::CLMGeneric* message);
lobby::TextVector Lobby_CLMMessage35_GetTexts(framework::CLMGeneric* message);
lobby::ImageVector Lobby_CLMImageList_GetImageList(framework::CLMGeneric* message);
watcom::WCValSortedVector<std::uint32_t> Lobby_CLMIdList_GetIds(framework::CLMGeneric* message);
lobby::ServerDataVector Lobby_CLMLobbyServerList_GetServers(framework::CLMGeneric* message);
// The index server's patch infos (message 18).
std::uint32_t Lobby_CLMMessage18_GetDword4(framework::CLMGeneric* self);
watcom::WCValSortedVector<msvc6::String> Lobby_CLMMessage18_GetSortedTexts(framework::CLMGeneric* message);
lobby::TextVector Lobby_CLMMessage18_GetEntryTexts(framework::CLMGeneric* message);
watcom::WCValOrderedVector<std::uint32_t> Lobby_CLMMessage18_GetEntryIds(framework::CLMGeneric* message);

}  // namespace s3re::game
