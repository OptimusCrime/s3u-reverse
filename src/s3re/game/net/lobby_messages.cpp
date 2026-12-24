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
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall GamePlayerStatusIndex(::s3re::watcom::VectorBase* self, void*,
                                               std::int32_t index);  // watcom/vector_insert.cpp
std::uint32_t __fastcall GamePlayerStatusResize(::s3re::watcom::VectorBase* self, void*, std::uint32_t n);      // watcom/vector_insert.cpp
std::uint32_t __fastcall GamePlayerStatusBareResize(::s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t id);
void __fastcall Lobby_CLMGeneric_Destroy(s3re::game::framework::CLMGeneric* self, void* edx);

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

constexpr std::uintptr_t kPlayerStatusIndex = 0x005f4610;       // GamePlayerStatusIndex (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerStatusResize = S3RE_CODE(0x005f4740, GamePlayerStatusResize);      // GamePlayerStatusResize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerStatusBareResize = S3RE_CODE(0x005f4830, GamePlayerStatusBareResize);  // GamePlayerStatusBareResize (ours)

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
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMLogon_Construct(s3re::game::framework::CLMGeneric* self, void*, const String* user, const String* password,
                                          std::uint32_t version, const String* serial) {
    return ::new (self) lobby::CLMLogon(user, password, version, serial);
}

lobby::CLMLogon::CLMLogon(const String* user, const String* password, std::uint32_t version,
                          const String* serial)
    : CLMGeneric(kIdLogon) {
    S3RE_ORIGINAL_VTABLE(this, kCLMLogon);
    AppendDword(this, kLogonFormat);
    AppendString(this, user);
    AppendString(this, password);
    AppendDword(this, version);
    AppendString(this, serial);
}

// Purpose: Builds the lobby's "result" message (two values).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMResult_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b) {
    return ::new (self) lobby::CLMResult(a, b);
}

lobby::CLMResult::CLMResult(std::uint32_t a, std::uint32_t b) : CLMGeneric(kIdResult) {
    S3RE_ORIGINAL_VTABLE(this, kCLMResult);
    AppendDword(this, a);
    AppendDword(this, b);
}

// Purpose: Builds the lobby logout request (no fields).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMLogout_Construct(s3re::game::framework::CLMGeneric* self, void*) {
    return ::new (self) lobby::CLMLogout();
}

lobby::CLMLogout::CLMLogout() : CLMGeneric(kIdLogout) {
    S3RE_ORIGINAL_VTABLE(this, kCLMLogout);
}

// Purpose: Builds a lobby chat message (three values and the text).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMChatMessage2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const String* text, std::uint32_t d) {
    return ::new (self) lobby::CLMChatMessage2(a, b, text, d);
}

lobby::CLMChatMessage2::CLMChatMessage2(std::uint32_t a, std::uint32_t b, const String* text, std::uint32_t d)
    : CLMGeneric(kIdChatMessage2) {
    S3RE_ORIGINAL_VTABLE(this, kCLMChatMessage2);
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, d);
    AppendString(this, text);
}

// Purpose: Builds a lobby chat command (two values and the command text).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMChatCommand_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const String* text,
                                                std::uint32_t c) {
    return ::new (self) lobby::CLMChatCommand(a, text, c);
}

lobby::CLMChatCommand::CLMChatCommand(std::uint32_t a, const String* text, std::uint32_t c)
    : CLMGeneric(kIdChatCommand) {
    S3RE_ORIGINAL_VTABLE(this, kCLMChatCommand);
    AppendDword(this, a);
    AppendDword(this, c);
    AppendString(this, text);
}

// Purpose: Builds the request that removes a lobby group from another
// group (the two ids).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b) {
    return ::new (self) lobby::CLMRemoveGroupFromGroup(a, b);
}

lobby::CLMRemoveGroupFromGroup::CLMRemoveGroupFromGroup(std::uint32_t a, std::uint32_t b)
    : CLMGeneric(kIdRemoveGroupFromGroup) {
    S3RE_ORIGINAL_VTABLE(this, kCLMRemoveGroupFromGroup);
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
}

// Purpose: Builds the request that removes a player from a lobby group
// (the two ids).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMRemovePlayerFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b) {
    return ::new (self) lobby::CLMRemovePlayerFromGroup(a, b);
}

lobby::CLMRemovePlayerFromGroup::CLMRemovePlayerFromGroup(std::uint32_t a, std::uint32_t b)
    : CLMGeneric(kIdRemovePlayerFromGroup) {
    S3RE_ORIGINAL_VTABLE(this, kCLMRemovePlayerFromGroup);
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
}

// Purpose: Builds the request that checks a file's version with the lobby
// server (three values).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMCheckFileVersion_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c) {
    return ::new (self) lobby::CLMCheckFileVersion(a, b, c);
}

lobby::CLMCheckFileVersion::CLMCheckFileVersion(std::uint32_t a, std::uint32_t b, std::uint32_t c)
    : CLMGeneric(kIdCheckFileVersion) {
    S3RE_ORIGINAL_VTABLE(this, kCLMCheckFileVersion);
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c);
}

// Purpose: Builds the request for a text message of the lobby server (its id).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetTextMessage_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t id) {
    return ::new (self) lobby::CLMGetTextMessage(id);
}

lobby::CLMGetTextMessage::CLMGetTextMessage(std::uint32_t id) : CLMGeneric(kIdGetTextMessage) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGetTextMessage);
    AppendDword(this, id);
}

// Purpose: Builds the request for the lobby server's image list (one value).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetImageList_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value) {
    return ::new (self) lobby::CLMGetImageList(value);
}

lobby::CLMGetImageList::CLMGetImageList(std::uint32_t value) : CLMGeneric(kIdGetImageList) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGetImageList);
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
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAddGroupToGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                    const String* text1, const String* text2, const String* text3,
                                                    std::uint32_t flags, std::uint32_t d, const GroupRecord* group) {
    return ::new (self) lobby::CLMAddGroupToGroup(a, b, text1, text2, text3, flags, d, group);
}

lobby::CLMAddGroupToGroup::CLMAddGroupToGroup(std::uint32_t a, std::uint32_t b, const String* text1,
                                              const String* text2, const String* text3, std::uint32_t flags,
                                              std::uint32_t d, const GroupRecord* group)
    : CLMGeneric(kIdAddGroupToGroup) {
    S3RE_ORIGINAL_VTABLE(this, kCLMAddGroupToGroup);
    AppendGroupRequest(this, false, a, b, text1, text2, text3, flags, d, group);
}

// Purpose: The same request with the larger group record (CGroupEntry).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAddGroupToGroup2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     const String* text1, const String* text2, const String* text3,
                                                     std::uint32_t flags, std::uint32_t d, const GroupRecord* group) {
    return ::new (self) lobby::CLMAddGroupToGroup2(a, b, text1, text2, text3, flags, d, group);
}

lobby::CLMAddGroupToGroup2::CLMAddGroupToGroup2(std::uint32_t a, std::uint32_t b, const String* text1,
                                                const String* text2, const String* text3,
                                                std::uint32_t flags, std::uint32_t d,
                                                const GroupRecord* group)
    : CLMGeneric(kIdAddGroupToGroup2) {
    S3RE_ORIGINAL_VTABLE(this, kCLMAddGroupToGroup2);
    AppendGroupRequest(this, true, a, b, text1, text2, text3, flags, d, group);
}

// Purpose: Builds the request that adds a player (two values, a text, the
// network address of the player and a second text) to a lobby group.
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAddPlayerToGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     const String* text1, const s3re::game::lobby::SocketAddress* address,
                                                     const String* text2) {
    return ::new (self) lobby::CLMAddPlayerToGroup(a, b, text1, address, text2);
}

lobby::CLMAddPlayerToGroup::CLMAddPlayerToGroup(std::uint32_t a, std::uint32_t b, const String* text1,
                                                const lobby::SocketAddress* address, const String* text2)
    : CLMGeneric(kIdAddPlayerToGroup) {
    S3RE_ORIGINAL_VTABLE(this, kCLMAddPlayerToGroup);
    AppendField(this, &a, sizeof(a));
    AppendField(this, &b, sizeof(b));
    AppendSockAddr(this, address);
    AppendString(this, text2);
    AppendString(this, text1);
}

// Purpose: Builds the request that updates a lobby group (values, texts,
// its address record and a block of data).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMUpdateGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                const String* text1, const String* text2, const String* text3,
                                                std::uint32_t c, std::uint32_t d, const GroupRecord* group,
                                                const void* data, std::uint32_t size) {
    return ::new (self) lobby::CLMUpdateGroup(a, b, text1, text2, text3, c, d, group, data, size);
}

lobby::CLMUpdateGroup::CLMUpdateGroup(std::uint32_t a, std::uint32_t b, const String* text1,
                                      const String* text2, const String* text3, std::uint32_t c,
                                      std::uint32_t d, const GroupRecord* group, const void* data,
                                      std::uint32_t size)
    : CLMGeneric(kIdUpdateGroup) {
    S3RE_ORIGINAL_VTABLE(this, kCLMUpdateGroup);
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
    return S3RE_CALL(kPlayerStatusIndex, watcom::GamePlayerStatusIndex)(players, nullptr, i);
}

// (the original's two inlined copies call different resizes)
using ResizeFn = decltype(&watcom::GamePlayerStatusResize);
std::uint32_t InlinedIndex(VectorBase* players, std::uint32_t i, ResizeFn resize) {
    return watcom::CheckedIndex(players, static_cast<std::int32_t>(i),
                                [&] { return resize(players, nullptr, 1); });
}

}  // namespace

// Purpose: Builds the lobby's game status message: three values, the
// game's text and, per player, six values of its status (probably sent by
// the host of a lobby game).
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGameStatus_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const String* text,
                                               VectorBase* players, std::uint32_t b, std::uint32_t c,
                                               std::uint32_t d) {
    return ::new (self) lobby::CLMGameStatus(a, text, players, b, c, d);
}

lobby::CLMGameStatus::CLMGameStatus(std::uint32_t a, const String* text, VectorBase* players,
                                    std::uint32_t b, std::uint32_t c, std::uint32_t d)
    : CLMGeneric(kIdGameStatus) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGameStatus);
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
        at = InlinedIndex(players, i, S3RE_CALL(kPlayerStatusResize, watcom::GamePlayerStatusResize));
        AppendDword(this, PlayerAt(players, at).race);
        at = InlinedIndex(players, i, S3RE_CALL(kPlayerStatusResize, watcom::GamePlayerStatusResize));
        AppendDword(this, PlayerAt(players, at).unk10);
        at = InlinedIndex(players, i, S3RE_CALL(kPlayerStatusBareResize, watcom::GamePlayerStatusBareResize));
        AppendDword(this, PlayerAt(players, at).player);
        at = InlinedIndex(players, i, S3RE_CALL(kPlayerStatusBareResize, watcom::GamePlayerStatusBareResize));
        AppendDword(this, PlayerAt(players, at).team);
    }
}

using GameStatusFn = decltype(&Lobby_CLMGameStatus_Construct);
S3RE_HOOK(0x005ec280, Lobby_CLMGameStatus_Construct, decltype(&Lobby_CLMGameStatus_Construct), Original_Lobby_CLMGameStatus_Construct,
          Lobby_CLMGameStatus_Construct);





S3RE_HOOK(0x005e1d50, Lobby_CLMLogon_Construct, decltype(&Lobby_CLMLogon_Construct), Original_Lobby_CLMLogon_Construct, Lobby_CLMLogon_Construct);
S3RE_HOOK(0x005e1dd0, Lobby_CLMResult_Construct, decltype(&Lobby_CLMResult_Construct), Original_Lobby_CLMResult_Construct,
          Lobby_CLMResult_Construct);
S3RE_HOOK(0x005e22d0, Lobby_CLMLogout_Construct, decltype(&Lobby_CLMLogout_Construct), Original_Lobby_CLMLogout_Construct,
          Lobby_CLMLogout_Construct);
S3RE_HOOK(0x005e2ad0, Lobby_CLMChatMessage2_Construct, decltype(&Lobby_CLMChatMessage2_Construct), Original_Lobby_CLMChatMessage2_Construct,
          Lobby_CLMChatMessage2_Construct);
S3RE_HOOK(0x005e2c80, Lobby_CLMChatCommand_Construct, decltype(&Lobby_CLMChatCommand_Construct), Original_Lobby_CLMChatCommand_Construct,
          Lobby_CLMChatCommand_Construct);
S3RE_HOOK(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct, decltype(&Lobby_CLMRemoveGroupFromGroup_Construct),
          Original_Lobby_CLMRemoveGroupFromGroup_Construct, Lobby_CLMRemoveGroupFromGroup_Construct);
S3RE_HOOK(0x005e7af0, Lobby_CLMRemovePlayerFromGroup_Construct, decltype(&Lobby_CLMRemovePlayerFromGroup_Construct),
          Original_Lobby_CLMRemovePlayerFromGroup_Construct, Lobby_CLMRemovePlayerFromGroup_Construct);
S3RE_HOOK(0x005e8380, Lobby_CLMCheckFileVersion_Construct, decltype(&Lobby_CLMCheckFileVersion_Construct), Original_Lobby_CLMCheckFileVersion_Construct,
          Lobby_CLMCheckFileVersion_Construct);
S3RE_HOOK(0x005ea2c0, Lobby_CLMGetTextMessage_Construct, decltype(&Lobby_CLMGetTextMessage_Construct), Original_Lobby_CLMGetTextMessage_Construct,
          Lobby_CLMGetTextMessage_Construct);
S3RE_HOOK(0x005ebf50, Lobby_CLMGetImageList_Construct, decltype(&Lobby_CLMGetImageList_Construct), Original_Lobby_CLMGetImageList_Construct,
          Lobby_CLMGetImageList_Construct);
S3RE_HOOK(0x005e2d60, Lobby_CLMAddGroupToGroup_Construct, decltype(&Lobby_CLMAddGroupToGroup_Construct), Original_Lobby_CLMAddGroupToGroup_Construct,
          Lobby_CLMAddGroupToGroup_Construct);
S3RE_HOOK(0x005e3b40, Lobby_CLMAddGroupToGroup2_Construct, decltype(&Lobby_CLMAddGroupToGroup2_Construct), Original_Lobby_CLMAddGroupToGroup2_Construct,
          Lobby_CLMAddGroupToGroup2_Construct);
S3RE_HOOK(0x005e4e10, Lobby_CLMAddPlayerToGroup_Construct, decltype(&Lobby_CLMAddPlayerToGroup_Construct), Original_Lobby_CLMAddPlayerToGroup_Construct,
          Lobby_CLMAddPlayerToGroup_Construct);
S3RE_HOOK(0x005ea320, Lobby_CLMUpdateGroup_Construct, decltype(&Lobby_CLMUpdateGroup_Construct), Original_Lobby_CLMUpdateGroup_Construct,
          Lobby_CLMUpdateGroup_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each constructor run by the original and ours on objects with the
// same random bytes, with the same random dword arguments and strings
// (random texts, some empty without a buffer). Compared: EAX (the object),
// the object's vtable, reserved and used sizes and the message bytes; the
// message blocks are freed with ~CLMGeneric afterwards.
// ---------------------------------------------------------------------------

namespace {


struct Inputs {
    std::uint32_t d[4];
    String s[3];
    GroupRecord group;  // its host name empty (nothing to resolve)
    std::uint8_t data[24];
    GamePlayerStatus statuses[5];
    VectorBase players;
};

String MakeText(test::Context& ctx, char* storage) {
    String text{};
    if (ctx.rng().Chance(1, 6)) {
        return text;  // no buffer: the static empty string is appended
    }
    const std::uint32_t length = ctx.rng().Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        storage[k] = static_cast<char>(1 + ctx.rng().Below(255));
    }
    storage[length] = 0;
    text.ptr = storage;
    text.len = length;
    text.res = length;
    return text;
}

using Runner = void* (*)(bool original, s3re::game::framework::CLMGeneric* self, const Inputs& in);

template <typename Fn>
Fn* Pick(bool original, Fn* originalFn, Fn* ours) {
    return original ? originalFn : ours;
}

void* RunLogon(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMLogon_Construct, &Lobby_CLMLogon_Construct)(self, nullptr, &in.s[0],
                                                                                          &in.s[1], in.d[0], &in.s[2]);
}
void* RunResult(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMResult_Construct, &Lobby_CLMResult_Construct)(self, nullptr, in.d[0],
                                                                                         in.d[1]);
}
void* RunLogout(bool o, s3re::game::framework::CLMGeneric* self, const Inputs&) {
    return Pick(o, Original_Lobby_CLMLogout_Construct, &Lobby_CLMLogout_Construct)(self, nullptr);
}
void* RunChatMessage(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMChatMessage2_Construct, &Lobby_CLMChatMessage2_Construct)(
        self, nullptr, in.d[0], in.d[1], &in.s[0], in.d[2]);
}
void* RunChatCommand(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMChatCommand_Construct, &Lobby_CLMChatCommand_Construct)(
        self, nullptr, in.d[0], &in.s[0], in.d[1]);
}
void* RunRemoveGroup(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMRemoveGroupFromGroup_Construct,
                       &Lobby_CLMRemoveGroupFromGroup_Construct)(self, nullptr, in.d[0], in.d[1]);
}
void* RunRemovePlayer(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMRemovePlayerFromGroup_Construct,
                       &Lobby_CLMRemovePlayerFromGroup_Construct)(self, nullptr, in.d[0], in.d[1]);
}
void* RunCheckFileVersion(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMCheckFileVersion_Construct, &Lobby_CLMCheckFileVersion_Construct)(
        self, nullptr, in.d[0], in.d[1], in.d[2]);
}
void* RunGetTextMessage(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMGetTextMessage_Construct, &Lobby_CLMGetTextMessage_Construct)(
        self, nullptr, in.d[0]);
}
void* RunGetImageList(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMGetImageList_Construct, &Lobby_CLMGetImageList_Construct)(self, nullptr,
                                                                                                       in.d[0]);
}

void* RunAddGroup(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMAddGroupToGroup_Construct, &Lobby_CLMAddGroupToGroup_Construct)(
        self, nullptr, in.d[0], in.d[1], &in.s[0], &in.s[1], &in.s[2], in.d[2], in.d[3], &in.group);
}
void* RunAddGroup2(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMAddGroupToGroup2_Construct, &Lobby_CLMAddGroupToGroup2_Construct)(
        self, nullptr, in.d[0], in.d[1], &in.s[0], &in.s[1], &in.s[2], in.d[2], in.d[3], &in.group);
}
void* RunAddPlayer(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMAddPlayerToGroup_Construct, &Lobby_CLMAddPlayerToGroup_Construct)(
        self, nullptr, in.d[0], in.d[1], &in.s[0], in.group.address.get(), &in.s[1]);
}
void* RunUpdateGroup(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMUpdateGroup_Construct, &Lobby_CLMUpdateGroup_Construct)(
        self, nullptr, in.d[0], in.d[1], &in.s[0], &in.s[1], &in.s[2], in.d[2], in.d[3], &in.group, in.data,
        in.d[3] % (sizeof(in.data) + 1));
}

void* RunGameStatus(bool o, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    return Pick(o, Original_Lobby_CLMGameStatus_Construct, &Lobby_CLMGameStatus_Construct)(
        self, nullptr, in.d[0], &in.s[0], const_cast<VectorBase*>(&in.players), in.d[1], in.d[2], in.d[3]);
}

const Runner kRunners[] = {&RunLogon,       &RunResult,       &RunLogout,           &RunChatMessage,
                           &RunChatCommand, &RunRemoveGroup,  &RunRemovePlayer,     &RunCheckFileVersion,
                           &RunGetTextMessage, &RunGetImageList, &RunAddGroup,         &RunAddGroup2,
                           &RunAddPlayer,      &RunUpdateGroup,      &RunGameStatus};

int CompareMessages(test::Context& ctx, const Runner* runners, int count, int cases) {
    int failures = 0;
    char texts[3][48];
    for (int i = 0; i < cases && failures < 3; ++i) {
        const int which = static_cast<int>(ctx.rng().Below(static_cast<std::uint32_t>(count)));
        Inputs in{};
        for (std::uint32_t& d : in.d) {
            d = ctx.rng().Next32();
        }
        for (int k = 0; k < 3; ++k) {
            in.s[k] = MakeText(ctx, texts[k]);
        }
        if (ctx.rng().Chance(1, 2)) {
            in.d[2] ^= kGroupHasAddress;  // the group record with or without its address
        }
        ctx.rng().Fill(&in.group, sizeof(in.group));
        std::memset(&in.group.address->host, 0, sizeof(String));  // the host name: no buffer, empty
        ctx.rng().Fill(in.data, sizeof(in.data));
        ctx.rng().Fill(in.statuses, sizeof(in.statuses));
        ctx.rng().Fill(&in.players, sizeof(in.players));
        in.players.data = in.statuses;
        in.players.length = ctx.rng().Below(6);
        in.players.capacity = 5;
        in.players.filled = static_cast<std::int32_t>(in.players.length);
        msvc6::ObjectBytes<framework::CLMGeneric> a{}, b{};
        ctx.rng().Fill(&a, sizeof(a));
        b = a;
        void* ra = kRunners[which](true, a.get(), in);
        void* rb = runners[which](false, b.get(), in);
        bool same = S3RE_EXPECT(ra == &a && rb == &b);
        same &= S3RE_EXPECT_EQ(msvc6::VtableWord(&a), msvc6::VtableWord(&b));
        same &= S3RE_EXPECT_EQ(msvc6::VtableWord(a->block.get()), msvc6::VtableWord(b->block.get()));
        same &= S3RE_EXPECT_EQ(a->block->reserved, b->block->reserved);
        same &= S3RE_EXPECT_EQ(a->block->used, b->block->used);
        if (same && a->block->used != 0) {
            same &= S3RE_EXPECT_MEM_EQ(a->block->data, b->block->data, a->block->used);
        }
        Lobby_CLMGeneric_Destroy(a.get(), nullptr);
        Lobby_CLMGeneric_Destroy(b.get(), nullptr);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, constructor %d", i, which);
            ++failures;
        }
    }
    return failures;
}

// Wrong: CLMChatCommand appends the text before the second value.
void* RunWrongChatCommand(bool, s3re::game::framework::CLMGeneric* self, const Inputs& in) {
    Lobby_CLMGeneric_Construct(self, nullptr, kIdChatCommand);
    msvc6::StoreVtableWord(self, vtables::kCLMChatCommand);
    AppendDword(self, in.d[0]);
    AppendString(self, &in.s[0]);
    AppendDword(self, in.d[1]);
    return self;
}

}  // namespace

S3RE_TEST(LobbyMessages_MatchOriginal) {
    CompareMessages(ctx, kRunners, static_cast<int>(std::size(kRunners)), 6000);
}

S3RE_TEST(LobbyMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Runner runners[std::size(kRunners)];
    std::copy(std::begin(kRunners), std::end(kRunners), runners);
    runners[4] = &RunWrongChatCommand;
    S3RE_EXPECT(CompareMessages(probe, runners, static_cast<int>(std::size(runners)), 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
