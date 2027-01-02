#pragma once

// The lobby protocol's message classes: each is a CLMGeneric whose constructor writes the message's fields
// (lobby_messages.cpp, protocol_messages.cpp, lobby_client_objects.cpp, lobby_game_description.cpp,
// net_help_types.cpp).

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"

#include <cstdint>
#include <string>

namespace s3re::game::lobby {

// --- the connection's own messages (Dirk\protocol.cpp)

// The number of the block it starts.
struct CLMMessageId : framework::CLMGeneric {
    explicit CLMMessageId(std::uint32_t id);  // 0x6032b0
};
// Acknowledges messages (the caller writes the numbers).
struct CLMAcknowledgeMessages : framework::CLMGeneric {
    CLMAcknowledgeMessages();  // 0x603560
};
// The lowest number still missing an acknowledgement (0: no payload).
struct CLMMinMissingAcknowledge : framework::CLMGeneric {
    explicit CLMMinMissingAcknowledge(std::uint32_t value);  // 0x603880
};
// Closes the connection.
struct CLMCloseConnection : framework::CLMGeneric {
    CLMCloseConnection();  // 0x603b40
};
// Opens the connection.
struct CLMOpenConnection : framework::CLMGeneric {
    explicit CLMOpenConnection(std::uint32_t value);  // 0x603b60
};
// A new timeout.
struct CLMAdjustConnectionTimeout : framework::CLMGeneric {
    explicit CLMAdjustConnectionTimeout(std::uint32_t value);  // 0x603bc0
};

// --- the lobby client's requests

// Asks for the list of lobby servers.
struct CLMGetLobbyServerList : framework::CLMGeneric {
    CLMGetLobbyServerList();  // 0x5e16f0
};
// The logon request.
struct CLMLogon : framework::CLMGeneric {
    CLMLogon(std::uint32_t format, const std::string* user, const std::string* password, std::uint32_t version,
             const std::string* serial);  // 0x5e1d50
};
// A "result" (two values).
struct CLMResult : framework::CLMGeneric {
    CLMResult(std::uint32_t a, std::uint32_t b);  // 0x5e1dd0
};
// A chat message.
struct CLMChatMessage2 : framework::CLMGeneric {
    CLMChatMessage2(std::uint32_t a, std::uint32_t b, const std::string* text, std::uint32_t d);  // 0x5e2ad0
};
// A chat command.
struct CLMChatCommand : framework::CLMGeneric {
    CLMChatCommand(std::uint32_t a, const std::string* text, std::uint32_t c);  // 0x5e2c80
};
// Removes a group from another.
struct CLMRemoveGroupFromGroup : framework::CLMGeneric {
    CLMRemoveGroupFromGroup(std::uint32_t a, std::uint32_t b);  // 0x5e4900
};
// Removes a player from a group.
struct CLMRemovePlayerFromGroup : framework::CLMGeneric {
    CLMRemovePlayerFromGroup(std::uint32_t a, std::uint32_t b);  // 0x5e7af0
};
// Checks a file's version.
struct CLMCheckFileVersion : framework::CLMGeneric {
    CLMCheckFileVersion(std::uint32_t a, std::uint32_t b, std::uint32_t c);  // 0x5e8380
};
// Adds a player to a group.
struct CLMAddPlayerToGroup : framework::CLMGeneric {
    CLMAddPlayerToGroup(std::uint32_t a, std::uint32_t b, const std::string* text1, const SocketAddress* address,
                        const std::string* text2);  // 0x5e4e10
};
// Updates a group.
struct CLMUpdateGroup : framework::CLMGeneric {
    CLMUpdateGroup(std::uint32_t a, std::uint32_t b, const std::string* text1, const std::string* text2,
                   const std::string* text3, std::uint32_t c, std::uint32_t d, const GroupRecord* group,
                   const void* data, std::uint32_t size);  // 0x5ea320
};
// A game's status with its players.
struct CLMGameStatus : framework::CLMGeneric {
    CLMGameStatus(std::uint32_t a, const std::string* text, const GameStatuses& players, std::uint32_t b,
                  std::uint32_t c, std::uint32_t d);  // 0x5ec280
};
// Asks for a text message.
struct CLMGetTextMessage : framework::CLMGeneric {
    explicit CLMGetTextMessage(std::uint32_t id);  // 0x5ea2c0
};
// Asks for the image list.
struct CLMGetImageList : framework::CLMGeneric {
    explicit CLMGetImageList(std::uint32_t value);  // 0x5ebf50
};
// The logout request.
struct CLMLogout : framework::CLMGeneric {
    CLMLogout();  // 0x5e22d0
};
// Adds a group.
struct CLMAddGroupToGroup : framework::CLMGeneric {
    CLMAddGroupToGroup(std::uint32_t a, std::uint32_t b, const std::string* text1, const std::string* text2,
                       const std::string* text3, std::uint32_t flags, std::uint32_t d,
                       const GroupRecord* group);  // 0x5e2d60
};
// The same with the larger group record.
struct CLMAddGroupToGroup2 : framework::CLMGeneric {
    CLMAddGroupToGroup2(std::uint32_t a, std::uint32_t b, const std::string* text1, const std::string* text2,
                        const std::string* text3, std::uint32_t flags, std::uint32_t d,
                        const GroupRecord* group);  // 0x5e3b40
};

// --- the game's own messages

// A game on offer (its name, three values).
struct CLMGameDescription : framework::CLMGeneric {
    CLMGameDescription(const std::string* name, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // 0x4504e0
    CLMGameDescription(const void* data, std::uint32_t size);                                        // 0x450560
    std::string GetName();                                                                           // 0x450590
};
// A player's data (seven values and a text).
struct CLMPlayerdata : framework::CLMGeneric {
    CLMPlayerdata(std::uint32_t flag, std::uint32_t v1, std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                  std::uint32_t v5, std::uint32_t clanPack, const std::string* text);  // 0x49ca80
    CLMPlayerdata(const void* data, std::uint32_t size);                               // 0x49cb70

    bool IsReady();                // 0x49cba0: the flag
    std::uint32_t RequestStamp();  // 0x49cbc0: v4
    std::uint32_t Version();       // 0x49cbe0: v5
    std::uint32_t Clan();          // 0x49cc00
    std::string ClanText();        // 0x49cc20
};

static_assert(sizeof(CLMLogon) == sizeof(framework::CLMGeneric));
static_assert(sizeof(CLMPlayerdata) == sizeof(framework::CLMGeneric));

}  // namespace s3re::game::lobby
