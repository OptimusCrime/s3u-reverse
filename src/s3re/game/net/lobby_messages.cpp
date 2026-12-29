// Constructors of the lobby client's request messages (Lobby::CLM*,
// Dirk\Lobby.cpp): each builds a Lobby::CLMGeneric with its message id
// (0x601e80), stores its own vtable and appends its fields with the
// protocol's appenders (Dirk\protocol.cpp, called as the original's code):
//   AppendField 0x6027f0 (this, const void* p, n) ret 8: header size += n,
//     then the n bytes;
//   AppendDword 0x6038e0 (this, value) ret 4: AppendField(&value, 4);
//   AppendString 0x602830 (this, const string&) ret 4: the characters and
//     the terminating zero (the static empty string 0x6553a0 when the string
//     has no buffer).
// All thiscall, EAX = this. Fields in append order:
//   CLMLogon (0x005e1d50; id 7) (user, password, version, serial) ret 0x10:
//     dword 14, string user, string password, dword version, string serial.
//     (Argument names: probable; the logon request of the lobby client.)
//   CLMResult (0x005e1dd0; id 9) (a, b) ret 8: dword a, dword b.
//   CLMLogout (0x005e22d0; id 10) (): no fields, no exception frame.
//   CLMChatMessage2 (0x005e2ad0; id 30) (a, b, text, d) ret 0x10: dword a,
//     dword b, dword d, string text.
//   CLMChatCommand (0x005e2c80; id 34) (a, text, c) ret 0xc: dword a,
//     dword c, string text.
//   CLMRemoveGroupFromGroup (0x005e4900; id 16) and
//   CLMRemovePlayerFromGroup (0x005e7af0; id 13) (a, b) ret 8:
//     AppendField(&a, 4), AppendField(&b, 4) (the arguments' own bytes).
//   CLMCheckFileVersion (0x005e8380; id 17) (a, b, c) ret 0xc: three dwords.
//   CLMGetTextMessage (0x005ea2c0; id 22) and CLMGetImageList (0x005ebf50;
//     id 29) (a) ret 4: dword a.
//   CLMAddGroupToGroup (0x005e2d60; id 15) and CLMAddGroupToGroup2
//     (0x005e3b40; id 32) (a, b, text1, text2, text3, flags, d, group) ret
//     0x20: AppendField(&a, 4), AppendField(&b, 4), AppendField(&flags, 4),
//     dword d, the three texts; if flags & 0x400 the group record: its
//     sockaddr (CSocketAddress::CopySockAddr 0x5ed1d0, which resolves a host
//     name first; the 16 bytes copied once more), its GUID (+0x24, 16
//     bytes), dwords +0x34, +0x38, +0x3c (CGroupInfo), and +0x40, +0x44 for
//     CLMAddGroupToGroup2 (CGroupEntry).
//   CLMAddPlayerToGroup (0x005e4e10; id 12) (a, b, text1, address, text2)
//     ret 0x14: AppendField(&a, 4), AppendField(&b, 4), the address's
//     sockaddr, text2, text1.
//   CLMUpdateGroup (0x005ea320; id 25) (a, b, text1, text2, text3, c, d,
//     group, p, n) ret 0x28: dwords a, b, c, d, the texts, the group record
//     (CGroupInfo, always), dword n, AppendField(p, n).
//   (wip/lobby-r15.) The texts and the group record are those the field
//   getters of lobby_message_fields.cpp read back.
//   CLMGameStatus (0x005ec280; id 31) (a, text, players, b, c, d) ret 0x18
//     (lobby-r16): dwords a, b, c, d, the text, the players vector's length
//     (+0x14), then per player i (while i < length, re-read): the
//     Lobby::CGamePlayerStatus (0x18 bytes) fields +0x14 and +4 through the
//     vector's checked index 0x5f4610 (called), +0xc and +0x10 through the
//     same index check inlined with the resize 0x5f4740, +0 and +8 with the
//     bare resize 0x5f4830 (CheckedIndex, vector_base.h; data re-read after
//     each). For i < length the index is always i; the rest is the
//     template's code.
// An exception while appending (out of memory) destroys the CLMGeneric
// (~CLMGeneric 0x602190) on the way out (ours in a __finally, after the
// inner frames, as the original's unwind action).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/socket_address.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>

// Our replacements called here.
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t GamePlayerStatusIndex(::s3re::watcom::VectorBase* self,
                                    std::int32_t index);  // watcom/vector_insert.cpp
std::uint32_t GamePlayerStatusResize(::s3re::watcom::VectorBase* self, std::uint32_t n);      // watcom/vector_insert.cpp
std::uint32_t GamePlayerStatusBareResize(::s3re::watcom::VectorBase* self, std::uint32_t n);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::GroupRecord;

namespace {

using msvc6::String;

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

constexpr std::uint32_t kGroupHasAddress = 0x400;     // flags: the group record follows

void AppendField(framework::CLMGeneric* self, const void* bytes, std::uint32_t size) {
    (self)->Write(bytes, size);
}

void AppendDword(framework::CLMGeneric* self, std::uint32_t value) {
    (self)->WriteDword(value);
}

void AppendString(framework::CLMGeneric* self, const String* text) {
    (self)->WriteString(text);
}

// The sockaddr of a CSocketAddress (resolved first), copied once more.
void AppendSockAddr(framework::CLMGeneric* self, const lobby::SocketAddress* address) {
    std::uint8_t resolved[16];
    const auto* p = static_cast<const std::uint8_t*>(
        const_cast<lobby::SocketAddress*>(address)
            ->CopySockAddr(resolved));
    std::uint8_t copy[16];
    std::memcpy(copy, p, sizeof(copy));
    AppendField(self, copy, sizeof(copy));
}

void AppendGroup(framework::CLMGeneric* self, const GroupRecord* group, bool entry) {
    AppendSockAddr(self, group->address.get());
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

// Purpose: Builds the lobby logon request (user name, password, version and
// serial number, probably), sent when the player logs on to the lobby server.
lobby::CLMLogon::CLMLogon(const String* user, const String* password, std::uint32_t version,
                          const String* serial)
    : CLMGeneric(kIdLogon) {
    AppendDword(this, kLogonFormat);
    AppendString(this, user);
    AppendString(this, password);
    AppendDword(this, version);
    AppendString(this, serial);
}

// Purpose: Builds the lobby's "result" message (two values).
lobby::CLMResult::CLMResult(std::uint32_t a, std::uint32_t b) : CLMGeneric(kIdResult) {
    AppendDword(this, a);
    AppendDword(this, b);
}

// Purpose: Builds the lobby logout request (no fields).
lobby::CLMLogout::CLMLogout() : CLMGeneric(kIdLogout) {
}

// Purpose: Builds a lobby chat message (three values and the text).
lobby::CLMChatMessage2::CLMChatMessage2(std::uint32_t a, std::uint32_t b, const String* text, std::uint32_t d)
    : CLMGeneric(kIdChatMessage2) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, d);
    AppendString(this, text);
}

// Purpose: Builds a lobby chat command (two values and the command text).
lobby::CLMChatCommand::CLMChatCommand(std::uint32_t a, const String* text, std::uint32_t c)
    : CLMGeneric(kIdChatCommand) {
    AppendDword(this, a);
    AppendDword(this, c);
    AppendString(this, text);
}

// Purpose: Builds the request that removes a lobby group from another
// group (the two ids).
lobby::CLMRemoveGroupFromGroup::CLMRemoveGroupFromGroup(std::uint32_t a, std::uint32_t b)
    : CLMGeneric(kIdRemoveGroupFromGroup) {
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
}

// Purpose: Builds the request that removes a player from a lobby group
// (the two ids).
lobby::CLMRemovePlayerFromGroup::CLMRemovePlayerFromGroup(std::uint32_t a, std::uint32_t b)
    : CLMGeneric(kIdRemovePlayerFromGroup) {
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
}

// Purpose: Builds the request that checks a file's version with the lobby
// server (three values).
lobby::CLMCheckFileVersion::CLMCheckFileVersion(std::uint32_t a, std::uint32_t b, std::uint32_t c)
    : CLMGeneric(kIdCheckFileVersion) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c);
}

// Purpose: Builds the request for a text message of the lobby server (its id).
lobby::CLMGetTextMessage::CLMGetTextMessage(std::uint32_t id) : CLMGeneric(kIdGetTextMessage) {
    AppendDword(this, id);
}

// Purpose: Builds the request for the lobby server's image list (one value).
lobby::CLMGetImageList::CLMGetImageList(std::uint32_t value) : CLMGeneric(kIdGetImageList) {
    AppendDword(this, value);
}

namespace {

// The fields both "add group" requests write; `entry`: the larger record.
void AppendGroupRequest(framework::CLMGeneric* self, bool entry, std::uint32_t a, std::uint32_t b, const String* text1,
                        const String* text2, const String* text3, std::uint32_t flags, std::uint32_t d,
                        const GroupRecord* group) {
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

// Purpose: Builds the request that adds a group (its texts and, when the
// flags say so, its address record) to a lobby group, probably when a game
// is opened in the lobby.
lobby::CLMAddGroupToGroup::CLMAddGroupToGroup(std::uint32_t a, std::uint32_t b, const String* text1,
                                              const String* text2, const String* text3, std::uint32_t flags,
                                              std::uint32_t d, const GroupRecord* group)
    : CLMGeneric(kIdAddGroupToGroup) {
    AppendGroupRequest(this, false, a, b, text1, text2, text3, flags, d, group);
}

// Purpose: The same request with the larger group record (CGroupEntry).
lobby::CLMAddGroupToGroup2::CLMAddGroupToGroup2(std::uint32_t a, std::uint32_t b, const String* text1,
                                                const String* text2, const String* text3,
                                                std::uint32_t flags, std::uint32_t d,
                                                const GroupRecord* group)
    : CLMGeneric(kIdAddGroupToGroup2) {
    AppendGroupRequest(this, true, a, b, text1, text2, text3, flags, d, group);
}

// Purpose: Builds the request that adds a player (two values, a text, the
// network address of the player and a second text) to a lobby group.
lobby::CLMAddPlayerToGroup::CLMAddPlayerToGroup(std::uint32_t a, std::uint32_t b, const String* text1,
                                                const lobby::SocketAddress* address, const String* text2)
    : CLMGeneric(kIdAddPlayerToGroup) {
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
    AppendSockAddr(this, address);
    AppendString(this, text2);
    AppendString(this, text1);
}

// Purpose: Builds the request that updates a lobby group (values, texts,
// its address record and a block of data).
lobby::CLMUpdateGroup::CLMUpdateGroup(std::uint32_t a, std::uint32_t b, const String* text1,
                                      const String* text2, const String* text3, std::uint32_t c,
                                      std::uint32_t d, const GroupRecord* group, const void* data,
                                      std::uint32_t size)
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

namespace {

using watcom::VectorBase;

const GamePlayerStatus& PlayerAt(const VectorBase* players, std::uint32_t index) {
    return static_cast<const GamePlayerStatus*>(players->data)[index];
}

std::uint32_t CalledIndex(VectorBase* players, std::uint32_t i) {
    return watcom::GamePlayerStatusIndex(players, i);
}

// (the original's two inlined copies call different resizes)
using ResizeFn = decltype(&watcom::GamePlayerStatusResize);
std::uint32_t InlinedIndex(VectorBase* players, std::uint32_t i, ResizeFn resize) {
    return watcom::CheckedIndex(players, static_cast<std::int32_t>(i),
                                [&] { return resize(players, 1); });
}

}  // namespace

// Purpose: Builds the lobby's game status message: three values, the
// game's text and, per player, six values of its status (probably sent by
// the host of a lobby game).
lobby::CLMGameStatus::CLMGameStatus(std::uint32_t a, const String* text, VectorBase* players,
                                    std::uint32_t b, std::uint32_t c, std::uint32_t d)
    : CLMGeneric(kIdGameStatus) {
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c);
    AppendDword(this, d);
    AppendString(this, text);
    AppendDword(this, players->length);
    for (std::uint32_t i = 0; i < players->length; ++i) {
        std::uint32_t at = CalledIndex(players, i);
        AppendDword(this, PlayerAt(players, at).flags);
        at = CalledIndex(players, i);
        AppendDword(this, PlayerAt(players, at).lobbyId);
        at = InlinedIndex(players, i, &watcom::GamePlayerStatusResize);
        AppendDword(this, PlayerAt(players, at).race);
        at = InlinedIndex(players, i, &watcom::GamePlayerStatusResize);
        AppendDword(this, PlayerAt(players, at).unk10);
        at = InlinedIndex(players, i, &watcom::GamePlayerStatusBareResize);
        AppendDword(this, PlayerAt(players, at).player);
        at = InlinedIndex(players, i, &watcom::GamePlayerStatusBareResize);
        AppendDword(this, PlayerAt(players, at).team);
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
