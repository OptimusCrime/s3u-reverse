#pragma once

// The lobby protocol's message classes: each is a CLMGeneric whose
// constructor writes the message's fields. Real C++ virtual classes
// (docs/history/virtual_classes_plan.md); none has a destructor of its own (they
// share the original's slot 0, 0x49cb50). The hooked constructors are in
// lobby_messages.cpp, protocol_messages.cpp, lobby_client_objects.cpp,
// lobby_game_description.cpp and net_help_types.cpp.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::game::lobby {

// --- the connection's own messages (Dirk\protocol.cpp)

// Lobby::CLMMessageId: the number of the block it starts.
struct CLMMessageId : framework::CLMGeneric {
    explicit CLMMessageId(std::uint32_t id);  // 0x6032b0
};
// Lobby::CLMAcknowledgeMessages: acknowledges messages (the caller writes the numbers).
struct CLMAcknowledgeMessages : framework::CLMGeneric {
    CLMAcknowledgeMessages();  // 0x603560
};
// Lobby::CLMMinMissingAcknowledge: the lowest number still missing an acknowledgement (0: no payload).
struct CLMMinMissingAcknowledge : framework::CLMGeneric {
    explicit CLMMinMissingAcknowledge(std::uint32_t value);  // 0x603880
};
// Lobby::CLMCloseConnection: closes the connection.
struct CLMCloseConnection : framework::CLMGeneric {
    CLMCloseConnection();  // 0x603b40
};
// Lobby::CLMOpenConnection: opens the connection.
struct CLMOpenConnection : framework::CLMGeneric {
    explicit CLMOpenConnection(std::uint32_t value);  // 0x603b60
};
// Lobby::CLMAdjustConnectionTimeout: a new timeout.
struct CLMAdjustConnectionTimeout : framework::CLMGeneric {
    explicit CLMAdjustConnectionTimeout(std::uint32_t value);  // 0x603bc0
};

// --- the lobby client's requests

// Lobby::CLMGetLobbyServerList: asks for the list of lobby servers.
struct CLMGetLobbyServerList : framework::CLMGeneric {
    CLMGetLobbyServerList();  // 0x5e16f0
};
// Lobby::CLMLogon: the logon request.
struct CLMLogon : framework::CLMGeneric {
    CLMLogon(const msvc6::String* user, const msvc6::String* password, std::uint32_t version,
             const msvc6::String* serial);  // 0x5e1d50
};
// Lobby::CLMResult: a "result" (two values).
struct CLMResult : framework::CLMGeneric {
    CLMResult(std::uint32_t a, std::uint32_t b);  // 0x5e1dd0
};
// Lobby::CLMChatMessage2: a chat message.
struct CLMChatMessage2 : framework::CLMGeneric {
    CLMChatMessage2(std::uint32_t a, std::uint32_t b, const msvc6::String* text, std::uint32_t d);  // 0x5e2ad0
};
// Lobby::CLMChatCommand: a chat command.
struct CLMChatCommand : framework::CLMGeneric {
    CLMChatCommand(std::uint32_t a, const msvc6::String* text, std::uint32_t c);  // 0x5e2c80
};
// Lobby::CLMRemoveGroupFromGroup: removes a group from another.
struct CLMRemoveGroupFromGroup : framework::CLMGeneric {
    CLMRemoveGroupFromGroup(std::uint32_t a, std::uint32_t b);  // 0x5e4900
};
// Lobby::CLMRemovePlayerFromGroup: removes a player from a group.
struct CLMRemovePlayerFromGroup : framework::CLMGeneric {
    CLMRemovePlayerFromGroup(std::uint32_t a, std::uint32_t b);  // 0x5e7af0
};
// Lobby::CLMCheckFileVersion: checks a file's version.
struct CLMCheckFileVersion : framework::CLMGeneric {
    CLMCheckFileVersion(std::uint32_t a, std::uint32_t b, std::uint32_t c);  // 0x5e8380
};
// Lobby::CLMAddPlayerToGroup: adds a player to a group.
struct CLMAddPlayerToGroup : framework::CLMGeneric {
    CLMAddPlayerToGroup(std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const SocketAddress* address,
                        const msvc6::String* text2);  // 0x5e4e10
};
// Lobby::CLMUpdateGroup: updates a group.
struct CLMUpdateGroup : framework::CLMGeneric {
    CLMUpdateGroup(std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2,
                   const msvc6::String* text3, std::uint32_t c, std::uint32_t d, const GroupRecord* group,
                   const void* data, std::uint32_t size);  // 0x5ea320
};
// Lobby::CLMGameStatus: a game's status with its players.
struct CLMGameStatus : framework::CLMGeneric {
    CLMGameStatus(std::uint32_t a, const msvc6::String* text, watcom::VectorBase* players, std::uint32_t b,
                  std::uint32_t c, std::uint32_t d);  // 0x5ec280
};
// Lobby::CLMGetTextMessage: asks for a text message.
struct CLMGetTextMessage : framework::CLMGeneric {
    explicit CLMGetTextMessage(std::uint32_t id);  // 0x5ea2c0
};
// Lobby::CLMGetImageList: asks for the image list.
struct CLMGetImageList : framework::CLMGeneric {
    explicit CLMGetImageList(std::uint32_t value);  // 0x5ebf50
};
// Lobby::CLMLogout: the logout request.
struct CLMLogout : framework::CLMGeneric {
    CLMLogout();  // 0x5e22d0
};
// Lobby::CLMAddGroupToGroup: adds a group.
struct CLMAddGroupToGroup : framework::CLMGeneric {
    CLMAddGroupToGroup(std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2,
                       const msvc6::String* text3, std::uint32_t flags, std::uint32_t d,
                       const GroupRecord* group);  // 0x5e2d60
};
// Lobby::CLMAddGroupToGroup2: the same with the larger group record.
struct CLMAddGroupToGroup2 : framework::CLMGeneric {
    CLMAddGroupToGroup2(std::uint32_t a, std::uint32_t b, const msvc6::String* text1, const msvc6::String* text2,
                        const msvc6::String* text3, std::uint32_t flags, std::uint32_t d,
                        const GroupRecord* group);  // 0x5e3b40
};

// --- the game's own messages

// Menus::priv::CLMGameDescription: a game on offer (its name, three values).
struct CLMGameDescription : framework::CLMGeneric {
    CLMGameDescription(const msvc6::String* name, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // 0x4504e0
    CLMGameDescription(const void* data, std::uint32_t size);                                          // 0x450560
};
// Dirk::priv::CLMPlayerdata: a player's data (seven values and a text).
struct CLMPlayerdata : framework::CLMGeneric {
    CLMPlayerdata(std::uint32_t flag, std::uint32_t v1, std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                  std::uint32_t v5, std::uint32_t clanPack, const msvc6::String* text);  // 0x49ca80
    CLMPlayerdata(const void* data, std::uint32_t size);                                 // 0x49cb70
};

static_assert(sizeof(CLMLogon) == sizeof(framework::CLMGeneric));
static_assert(sizeof(CLMPlayerdata) == sizeof(framework::CLMGeneric));

}  // namespace s3re::game::lobby
