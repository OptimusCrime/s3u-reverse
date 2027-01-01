// The lobby client's request messages (Dirk\Lobby.cpp): each constructor appends the message's fields in the order the
// server reads them.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/socket_address.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>

namespace s3re::game {

using lobby::GroupRecord;

namespace {

constexpr std::uint32_t kLogonFormat = 14;  // CLMLogon's first field (probably the request's format version)

enum LobbyMessageId : std::uint32_t {
    kIdLogon = 7,
    kIdResult = 9,
    kIdLogout = 10,
    kIdRemovePlayerFromGroup = 13,
    kIdRemoveGroupFromGroup = 16,
    kIdCheckFileVersion = 17,
    kIdGetTextMessage = 22,
    kIdGetImageList = 29,
    kIdChatMessage2 = 30,
    kIdChatCommand = 34,
    kIdAddPlayerToGroup = 12,
    kIdAddGroupToGroup = 15,
    kIdUpdateGroup = 25,
    kIdAddGroupToGroup2 = 32,
    kIdGameStatus = 31,
};

using lobby::GamePlayerStatus;

constexpr std::uint32_t kGroupHasAddress = 0x400;  // flags: the group record follows

void AppendField(framework::CLMGeneric* self, const void* bytes, std::uint32_t size) { (self)->Write(bytes, size); }

void AppendDword(framework::CLMGeneric* self, std::uint32_t value) { (self)->WriteDword(value); }

void AppendString(framework::CLMGeneric* self, const std::string* text) { (self)->WriteString(text); }

// The sockaddr of an address (resolved first).
void AppendSockAddr(framework::CLMGeneric* self, const lobby::SocketAddress* address) {
    std::uint8_t resolved[16];
    const auto* p =
        static_cast<const std::uint8_t*>(const_cast<lobby::SocketAddress*>(address)->CopySockAddr(resolved));
    std::uint8_t copy[16];
    std::memcpy(copy, p, sizeof(copy));
    AppendField(self, copy, sizeof(copy));
}

void AppendGroup(framework::CLMGeneric* self, const GroupRecord* group, bool entry) {
    AppendSockAddr(self, &group->address);
    AppendField(self, group->guid, sizeof(group->guid));
    AppendDword(self, group->version);
    AppendDword(self, group->build[0]);
    AppendDword(self, group->build[1]);
    if (entry) {
        AppendDword(self, group->flags);
        AppendDword(self, group->league);
    }
}

}  // namespace

// Builds the lobby logon request (user name, password, version and serial number, probably), sent when the player logs
// on to the lobby server.
lobby::CLMLogon::CLMLogon(const std::string* user, const std::string* password, std::uint32_t version,
                          const std::string* serial)
    : CLMGeneric(kIdLogon) {
    AppendDword(this, kLogonFormat);
    AppendString(this, user);
    AppendString(this, password);
    AppendDword(this, version);
    AppendString(this, serial);
}

// Builds the lobby's "result" message (two values).
lobby::CLMResult::CLMResult(std::uint32_t a, std::uint32_t b) : CLMGeneric(kIdResult) {
    AppendDword(this, a);
    AppendDword(this, b);
}

// Builds the lobby logout request (no fields).
lobby::CLMLogout::CLMLogout() : CLMGeneric(kIdLogout) {}

// Builds a lobby chat message (three values and the text).
lobby::CLMChatMessage2::CLMChatMessage2(std::uint32_t a, std::uint32_t b, const std::string* text, std::uint32_t d)
    : CLMGeneric(kIdChatMessage2) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, d);
    AppendString(this, text);
}

// Builds a lobby chat command (two values and the command text).
lobby::CLMChatCommand::CLMChatCommand(std::uint32_t a, const std::string* text, std::uint32_t c)
    : CLMGeneric(kIdChatCommand) {
    AppendDword(this, a);
    AppendDword(this, c);
    AppendString(this, text);
}

// Builds the request that removes a lobby group from another group (the two ids).
lobby::CLMRemoveGroupFromGroup::CLMRemoveGroupFromGroup(std::uint32_t a, std::uint32_t b)
    : CLMGeneric(kIdRemoveGroupFromGroup) {
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
}

// Builds the request that removes a player from a lobby group (the two ids).
lobby::CLMRemovePlayerFromGroup::CLMRemovePlayerFromGroup(std::uint32_t a, std::uint32_t b)
    : CLMGeneric(kIdRemovePlayerFromGroup) {
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
}

// Builds the request that checks a file's version with the lobby server (three values).
lobby::CLMCheckFileVersion::CLMCheckFileVersion(std::uint32_t a, std::uint32_t b, std::uint32_t c)
    : CLMGeneric(kIdCheckFileVersion) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c);
}

// Builds the request for a text message of the lobby server (its id).
lobby::CLMGetTextMessage::CLMGetTextMessage(std::uint32_t id) : CLMGeneric(kIdGetTextMessage) { AppendDword(this, id); }

// Builds the request for the lobby server's image list (one value).
lobby::CLMGetImageList::CLMGetImageList(std::uint32_t value) : CLMGeneric(kIdGetImageList) { AppendDword(this, value); }

namespace {

// The fields both "add group" requests write; `entry`: the larger record.
void AppendGroupRequest(framework::CLMGeneric* self, bool entry, std::uint32_t a, std::uint32_t b,
                        const std::string* text1, const std::string* text2, const std::string* text3,
                        std::uint32_t flags, std::uint32_t d, const GroupRecord* group) {
    AppendField(self, &a, sizeof(a));
    AppendField(self, &b, sizeof(b));
    AppendField(self, &flags, sizeof(flags));
    AppendDword(self, d);
    AppendString(self, text1);
    AppendString(self, text2);
    AppendString(self, text3);
    if ((flags & kGroupHasAddress) != 0) {
        AppendGroup(self, group, entry);
    }
}

}  // namespace

// Builds the request that adds a group (its texts and, when the flags say so, its address record) to a lobby group,
// probably when a game is opened in the lobby.
lobby::CLMAddGroupToGroup::CLMAddGroupToGroup(std::uint32_t a, std::uint32_t b, const std::string* text1,
                                              const std::string* text2, const std::string* text3, std::uint32_t flags,
                                              std::uint32_t d, const GroupRecord* group)
    : CLMGeneric(kIdAddGroupToGroup) {
    AppendGroupRequest(this, false, a, b, text1, text2, text3, flags, d, group);
}

// The same request with the larger group record (CGroupEntry).
lobby::CLMAddGroupToGroup2::CLMAddGroupToGroup2(std::uint32_t a, std::uint32_t b, const std::string* text1,
                                                const std::string* text2, const std::string* text3, std::uint32_t flags,
                                                std::uint32_t d, const GroupRecord* group)
    : CLMGeneric(kIdAddGroupToGroup2) {
    AppendGroupRequest(this, true, a, b, text1, text2, text3, flags, d, group);
}

// Builds the request that adds a player (two values, a text, the network address of the player and a second text) to a
// lobby group.
lobby::CLMAddPlayerToGroup::CLMAddPlayerToGroup(std::uint32_t a, std::uint32_t b, const std::string* text1,
                                                const lobby::SocketAddress* address, const std::string* text2)
    : CLMGeneric(kIdAddPlayerToGroup) {
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
    AppendSockAddr(this, address);
    AppendString(this, text2);
    AppendString(this, text1);
}

// Builds the request that updates a lobby group (values, texts, its address record and a block of data).
lobby::CLMUpdateGroup::CLMUpdateGroup(std::uint32_t a, std::uint32_t b, const std::string* text1,
                                      const std::string* text2, const std::string* text3, std::uint32_t c,
                                      std::uint32_t d, const GroupRecord* group, const void* data, std::uint32_t size)
    : CLMGeneric(kIdUpdateGroup) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c);
    AppendDword(this, d);
    AppendString(this, text1);
    AppendString(this, text2);
    AppendString(this, text3);
    AppendGroup(this, group, false);
    AppendDword(this, size);
    AppendField(this, data, size);
}

// Builds the lobby's game status message: three values, the game's text and, per player, six values of its status
// (probably sent by the host of a lobby game).
lobby::CLMGameStatus::CLMGameStatus(std::uint32_t a, const std::string* text, const GameStatuses& players,
                                    std::uint32_t b, std::uint32_t c, std::uint32_t d)
    : CLMGeneric(kIdGameStatus) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c);
    AppendDword(this, d);
    AppendString(this, text);
    AppendDword(this, players.size());
    for (const GamePlayerStatus& player : players) {
        AppendDword(this, player.flags);
        AppendDword(this, player.lobbyId);
        AppendDword(this, player.race);
        AppendDword(this, player.unk10);
        AppendDword(this, player.player);
        AppendDword(this, player.team);
    }
}

S3RE_METHOD(0x005ec280, lobby::CLMGameStatus::CLMGameStatus);

S3RE_METHOD(0x005e1d50, lobby::CLMLogon::CLMLogon);
S3RE_METHOD(0x005e1dd0, lobby::CLMResult::CLMResult);
S3RE_METHOD(0x005e22d0, lobby::CLMLogout::CLMLogout);
S3RE_METHOD(0x005e2ad0, lobby::CLMChatMessage2::CLMChatMessage2);
S3RE_METHOD(0x005e2c80, lobby::CLMChatCommand::CLMChatCommand);
S3RE_METHOD(0x005e4900, lobby::CLMRemoveGroupFromGroup::CLMRemoveGroupFromGroup);
S3RE_METHOD(0x005e7af0, lobby::CLMRemovePlayerFromGroup::CLMRemovePlayerFromGroup);
S3RE_METHOD(0x005e8380, lobby::CLMCheckFileVersion::CLMCheckFileVersion);
S3RE_METHOD(0x005ea2c0, lobby::CLMGetTextMessage::CLMGetTextMessage);
S3RE_METHOD(0x005ebf50, lobby::CLMGetImageList::CLMGetImageList);
S3RE_METHOD(0x005e2d60, lobby::CLMAddGroupToGroup::CLMAddGroupToGroup);
S3RE_METHOD(0x005e3b40, lobby::CLMAddGroupToGroup2::CLMAddGroupToGroup2);
S3RE_METHOD(0x005e4e10, lobby::CLMAddPlayerToGroup::CLMAddPlayerToGroup);
S3RE_METHOD(0x005ea320, lobby::CLMUpdateGroup::CLMUpdateGroup);

}  // namespace s3re::game
