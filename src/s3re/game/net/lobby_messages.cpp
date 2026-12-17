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
}  // namespace s3re::watcom

namespace s3re::game {

std::uint32_t __fastcall Lobby_CLMGeneric_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t id);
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

// Lobby::CGamePlayerStatus (0x18 bytes; the six dwords the message sends).
#pragma pack(push, 1)
struct GamePlayerStatus {
    std::uint32_t f00;
    std::uint32_t f04;
    std::uint32_t f08;
    std::uint32_t f0c;
    std::uint32_t f10;
    std::uint32_t f14;
};
#pragma pack(pop)
static_assert(sizeof(GamePlayerStatus) == 0x18);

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
void AppendSockAddr(framework::CLMGeneric* self, const void* address) {
    std::uint8_t resolved[16];
    const auto* p = static_cast<const std::uint8_t*>(
        reinterpret_cast<lobby::SocketAddress*>(const_cast<void*>(address))
            ->CopySockAddr(resolved));
    std::uint8_t copy[16];
    std::memcpy(copy, p, sizeof(copy));
    AppendField(self, copy, sizeof(copy));
}

void AppendGroup(framework::CLMGeneric* self, const GroupRecord* group, bool entry) {
    AppendSockAddr(self, group);
    AppendField(self, group->guid, sizeof(group->guid));
    AppendDword(self, group->version);
    AppendDword(self, group->build[0]);
    AppendDword(self, group->build[1]);
    if (entry) {
        AppendDword(self, group->flags);
        AppendDword(self, group->league);
    }
}

int DestroyAndPass(void* self) {
    Lobby_CLMGeneric_Destroy(static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The shared shape: CLMGeneric(id), the vtable, then `fields` under the
// exception frame that destroys the CLMGeneric.
template <typename Fields>
void* Build(void* self, std::uint32_t id, std::uint32_t vtable, Fields fields) {
    Lobby_CLMGeneric_Construct(static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, id);
    *static_cast<std::uint32_t*>(self) = vtable;
    __try {
        fields();
    } __finally {
        if (AbnormalTermination()) {
            DestroyAndPass(self);
        }
    }
    return self;
}

}  // namespace

// Purpose: Builds the lobby logon request (user name, password, version and
// serial number, probably), sent when the player logs on to the lobby server.
void* __fastcall Lobby_CLMLogon_Construct(s3re::game::framework::CLMGeneric* self, void*, const String* user, const String* password,
                                          std::uint32_t version, const String* serial) {
    return Build(self, kIdLogon, vtables::kCLMLogon, [&] {
        AppendDword(self, kLogonFormat);
        AppendString(self, user);
        AppendString(self, password);
        AppendDword(self, version);
        AppendString(self, serial);
    });
}

// Purpose: Builds the lobby's "result" message (two values).
void* __fastcall Lobby_CLMResult_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b) {
    return Build(self, kIdResult, vtables::kCLMResult, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
    });
}

// Purpose: Builds the lobby logout request (no fields).
framework::CLMGeneric* __fastcall Lobby_CLMLogout_Construct(s3re::game::framework::CLMGeneric* self, void*) {
    Lobby_CLMGeneric_Construct(self, nullptr, kIdLogout);
    *reinterpret_cast<std::uint32_t*>(self) = vtables::kCLMLogout;
    return self;
}

// Purpose: Builds a lobby chat message (three values and the text).
void* __fastcall Lobby_CLMChatMessage2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const String* text, std::uint32_t d) {
    return Build(self, kIdChatMessage2, vtables::kCLMChatMessage2, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, d);
        AppendString(self, text);
    });
}

// Purpose: Builds a lobby chat command (two values and the command text).
void* __fastcall Lobby_CLMChatCommand_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const String* text,
                                                std::uint32_t c) {
    return Build(self, kIdChatCommand, vtables::kCLMChatCommand, [&] {
        AppendDword(self, a);
        AppendDword(self, c);
        AppendString(self, text);
    });
}

// Purpose: Builds the request that removes a lobby group from another
// group (the two ids).
void* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b) {
    return Build(self, kIdRemoveGroupFromGroup, vtables::kCLMRemoveGroupFromGroup, [&] {
        AppendField(self, &a, sizeof(a));
        AppendField(self, &b, sizeof(b));
    });
}

// Purpose: Builds the request that removes a player from a lobby group
// (the two ids).
void* __fastcall Lobby_CLMRemovePlayerFromGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b) {
    return Build(self, kIdRemovePlayerFromGroup, vtables::kCLMRemovePlayerFromGroup, [&] {
        AppendField(self, &a, sizeof(a));
        AppendField(self, &b, sizeof(b));
    });
}

// Purpose: Builds the request that checks a file's version with the lobby
// server (three values).
void* __fastcall Lobby_CLMCheckFileVersion_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c) {
    return Build(self, kIdCheckFileVersion, vtables::kCLMCheckFileVersion, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, c);
    });
}

// Purpose: Builds the request for a text message of the lobby server (its id).
void* __fastcall Lobby_CLMGetTextMessage_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t id) {
    return Build(self, kIdGetTextMessage, vtables::kCLMGetTextMessage, [&] { AppendDword(self, id); });
}

// Purpose: Builds the request for the lobby server's image list (one value).
void* __fastcall Lobby_CLMGetImageList_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value) {
    return Build(self, kIdGetImageList, vtables::kCLMGetImageList, [&] { AppendDword(self, value); });
}

namespace {

void* AddGroup(framework::CLMGeneric* self, std::uint32_t id, std::uint32_t vtable, bool entry, std::uint32_t a, std::uint32_t b,
               const String* text1, const String* text2, const String* text3, std::uint32_t flags, std::uint32_t d,
               const GroupRecord* group) {
    return Build(self, id, vtable, [&] {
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
    });
}

}  // namespace

// Purpose: Builds the request that adds a group (its texts and, when the
// flags say so, its address record) to a lobby group, probably when a game
// is opened in the lobby.
void* __fastcall Lobby_CLMAddGroupToGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                    const String* text1, const String* text2, const String* text3,
                                                    std::uint32_t flags, std::uint32_t d, const GroupRecord* group) {
    return AddGroup(self, kIdAddGroupToGroup, vtables::kCLMAddGroupToGroup, false, a, b, text1, text2, text3, flags,
                    d, group);
}

// Purpose: The same request with the larger group record (CGroupEntry).
void* __fastcall Lobby_CLMAddGroupToGroup2_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     const String* text1, const String* text2, const String* text3,
                                                     std::uint32_t flags, std::uint32_t d, const GroupRecord* group) {
    return AddGroup(self, kIdAddGroupToGroup2, vtables::kCLMAddGroupToGroup2, true, a, b, text1, text2, text3,
                    flags, d, group);
}

// Purpose: Builds the request that adds a player (two values, a text, the
// network address of the player and a second text) to a lobby group.
void* __fastcall Lobby_CLMAddPlayerToGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                     const String* text1, const void* address,
                                                     const String* text2) {
    return Build(self, kIdAddPlayerToGroup, vtables::kCLMAddPlayerToGroup, [&] {
        AppendField(self, &a, sizeof(a));
        AppendField(self, &b, sizeof(b));
        AppendSockAddr(self, address);
        AppendString(self, text2);
        AppendString(self, text1);
    });
}

// Purpose: Builds the request that updates a lobby group (values, texts,
// its address record and a block of data).
void* __fastcall Lobby_CLMUpdateGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b,
                                                const String* text1, const String* text2, const String* text3,
                                                std::uint32_t c, std::uint32_t d, const GroupRecord* group,
                                                const void* data, std::uint32_t size) {
    return Build(self, kIdUpdateGroup, vtables::kCLMUpdateGroup, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, c);
        AppendDword(self, d);
        AppendString(self, text1);
        AppendString(self, text2);
        AppendString(self, text3);
        AppendGroup(self, group, false);
        AppendDword(self, size);
        AppendField(self, data, size);
    });
}

namespace {

using watcom::VectorBase;

const GamePlayerStatus& PlayerAt(const VectorBase* players, std::uint32_t index) {
    return reinterpret_cast<const GamePlayerStatus*>(static_cast<std::uintptr_t>(players->data))[index];
}

std::uint32_t CalledIndex(VectorBase* players, std::uint32_t i) {
    using Fn = std::uint32_t(__fastcall*)(VectorBase*, void*, std::uint32_t);
    return S3RE_CALL(kPlayerStatusIndex, watcom::GamePlayerStatusIndex)(players, nullptr, i);
}

std::uint32_t InlinedIndex(VectorBase* players, std::uint32_t i, std::uintptr_t resize) {
    using Fn = std::uint32_t(__fastcall*)(VectorBase*, void*, std::uint32_t);
    return watcom::CheckedIndex(players, static_cast<std::int32_t>(i),
                                [&] { return reinterpret_cast<Fn>(resize)(players, nullptr, 1); });
}

}  // namespace

// Purpose: Builds the lobby's game status message: three values, the
// game's text and, per player, six values of its status (probably sent by
// the host of a lobby game).
void* __fastcall Lobby_CLMGameStatus_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, const String* text,
                                               VectorBase* players, std::uint32_t b, std::uint32_t c,
                                               std::uint32_t d) {
    return Build(self, kIdGameStatus, vtables::kCLMGameStatus, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, c);
        AppendDword(self, d);
        AppendString(self, text);
        AppendDword(self, players->length);
        for (std::uint32_t i = 0; i < players->length; ++i) {
            std::uint32_t at = CalledIndex(players, i);
            AppendDword(self, PlayerAt(players, at).f14);
            at = CalledIndex(players, i);
            AppendDword(self, PlayerAt(players, at).f04);
            at = InlinedIndex(players, i, kPlayerStatusResize);
            AppendDword(self, PlayerAt(players, at).f0c);
            at = InlinedIndex(players, i, kPlayerStatusResize);
            AppendDword(self, PlayerAt(players, at).f10);
            at = InlinedIndex(players, i, kPlayerStatusBareResize);
            AppendDword(self, PlayerAt(players, at).f00);
            at = InlinedIndex(players, i, kPlayerStatusBareResize);
            AppendDword(self, PlayerAt(players, at).f08);
        }
    });
}

using GameStatusFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, std::uint32_t, const String*, VectorBase*, std::uint32_t,
                                       std::uint32_t, std::uint32_t);
S3RE_HOOK(0x005ec280, Lobby_CLMGameStatus_Construct, decltype(&Lobby_CLMGameStatus_Construct), Original_Lobby_CLMGameStatus_Construct,
          Lobby_CLMGameStatus_Construct);

using LogonFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, const String*, const String*, std::uint32_t, const String*);
using TwoFn = void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t);
using NoneFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*);
using ChatMessageFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, std::uint32_t, std::uint32_t, const String*, std::uint32_t);
using ChatCommandFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, std::uint32_t, const String*, std::uint32_t);
using ThreeFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using OneFn = void*(__fastcall*)(void*, void*, std::uint32_t);
using AddGroupFn = void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, const String*, const String*,
                                     const String*, std::uint32_t, std::uint32_t, const GroupRecord*);
using AddPlayerFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, std::uint32_t, std::uint32_t, const String*, const void*,
                                      const String*);
using UpdateGroupFn = void*(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, std::uint32_t, std::uint32_t, const String*, const String*,
                                        const String*, std::uint32_t, std::uint32_t, const GroupRecord*, const void*,
                                        std::uint32_t);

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

struct Message {
    std::uint32_t vtable;
    std::uint8_t* data;
    std::uint32_t reserved;
    std::uint32_t used;
};
static_assert(sizeof(Message) == 0x10);
struct MessageObject {
    std::uint32_t vtable;
    Message block;
};
static_assert(sizeof(MessageObject) == 0x14);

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

using Runner = void* (*)(bool original, void* self, const Inputs& in);

template <typename Fn>
Fn Pick(bool original, Fn originalFn, Fn ours) {
    return original ? originalFn : ours;
}

void* RunLogon(bool o, void* self, const Inputs& in) {
    return Pick<LogonFn>(o, test::AnyFunction(Original_Lobby_CLMLogon_Construct), test::AnyFunction(&Lobby_CLMLogon_Construct))(static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, &in.s[0],
                                                                                          &in.s[1], in.d[0], &in.s[2]);
}
void* RunResult(bool o, void* self, const Inputs& in) {
    return Pick<TwoFn>(o, test::AnyFunction(Original_Lobby_CLMResult_Construct), test::AnyFunction(&Lobby_CLMResult_Construct))(self, nullptr, in.d[0],
                                                                                         in.d[1]);
}
void* RunLogout(bool o, void* self, const Inputs&) {
    return Pick<NoneFn>(o, test::AnyFunction(Original_Lobby_CLMLogout_Construct), test::AnyFunction(&Lobby_CLMLogout_Construct))(static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr);
}
void* RunChatMessage(bool o, void* self, const Inputs& in) {
    return Pick<ChatMessageFn>(o, Original_Lobby_CLMChatMessage2_Construct, &Lobby_CLMChatMessage2_Construct)(
        static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, in.d[0], in.d[1], &in.s[0], in.d[2]);
}
void* RunChatCommand(bool o, void* self, const Inputs& in) {
    return Pick<ChatCommandFn>(o, Original_Lobby_CLMChatCommand_Construct, &Lobby_CLMChatCommand_Construct)(
        static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, in.d[0], &in.s[0], in.d[1]);
}
void* RunRemoveGroup(bool o, void* self, const Inputs& in) {
    return Pick<TwoFn>(o, test::AnyFunction(Original_Lobby_CLMRemoveGroupFromGroup_Construct),
                       test::AnyFunction(&Lobby_CLMRemoveGroupFromGroup_Construct))(self, nullptr, in.d[0], in.d[1]);
}
void* RunRemovePlayer(bool o, void* self, const Inputs& in) {
    return Pick<TwoFn>(o, test::AnyFunction(Original_Lobby_CLMRemovePlayerFromGroup_Construct),
                       test::AnyFunction(&Lobby_CLMRemovePlayerFromGroup_Construct))(self, nullptr, in.d[0], in.d[1]);
}
void* RunCheckFileVersion(bool o, void* self, const Inputs& in) {
    return Pick<ThreeFn>(o, Original_Lobby_CLMCheckFileVersion_Construct, &Lobby_CLMCheckFileVersion_Construct)(
        static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, in.d[0], in.d[1], in.d[2]);
}
void* RunGetTextMessage(bool o, void* self, const Inputs& in) {
    return Pick<OneFn>(o, test::AnyFunction(Original_Lobby_CLMGetTextMessage_Construct), test::AnyFunction(&Lobby_CLMGetTextMessage_Construct))(
        self, nullptr, in.d[0]);
}
void* RunGetImageList(bool o, void* self, const Inputs& in) {
    return Pick<OneFn>(o, test::AnyFunction(Original_Lobby_CLMGetImageList_Construct), test::AnyFunction(&Lobby_CLMGetImageList_Construct))(self, nullptr,
                                                                                                       in.d[0]);
}

void* RunAddGroup(bool o, void* self, const Inputs& in) {
    return Pick<AddGroupFn>(o, test::AnyFunction(Original_Lobby_CLMAddGroupToGroup_Construct), test::AnyFunction(&Lobby_CLMAddGroupToGroup_Construct))(
        self, nullptr, in.d[0], in.d[1], &in.s[0], &in.s[1], &in.s[2], in.d[2], in.d[3], &in.group);
}
void* RunAddGroup2(bool o, void* self, const Inputs& in) {
    return Pick<AddGroupFn>(o, test::AnyFunction(Original_Lobby_CLMAddGroupToGroup2_Construct), test::AnyFunction(&Lobby_CLMAddGroupToGroup2_Construct))(
        self, nullptr, in.d[0], in.d[1], &in.s[0], &in.s[1], &in.s[2], in.d[2], in.d[3], &in.group);
}
void* RunAddPlayer(bool o, void* self, const Inputs& in) {
    return Pick<AddPlayerFn>(o, Original_Lobby_CLMAddPlayerToGroup_Construct, &Lobby_CLMAddPlayerToGroup_Construct)(
        static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, in.d[0], in.d[1], &in.s[0], &in.group, &in.s[1]);
}
void* RunUpdateGroup(bool o, void* self, const Inputs& in) {
    return Pick<UpdateGroupFn>(o, Original_Lobby_CLMUpdateGroup_Construct, &Lobby_CLMUpdateGroup_Construct)(
        static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, in.d[0], in.d[1], &in.s[0], &in.s[1], &in.s[2], in.d[2], in.d[3], &in.group, in.data,
        in.d[3] % (sizeof(in.data) + 1));
}

void* RunGameStatus(bool o, void* self, const Inputs& in) {
    return Pick<GameStatusFn>(o, Original_Lobby_CLMGameStatus_Construct, &Lobby_CLMGameStatus_Construct)(
        static_cast<s3re::game::framework::CLMGeneric*>(self), nullptr, in.d[0], &in.s[0], const_cast<VectorBase*>(&in.players), in.d[1], in.d[2], in.d[3]);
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
        std::memset(&in.group.address.host, 0, sizeof(String));  // the host name: no buffer, empty
        ctx.rng().Fill(in.data, sizeof(in.data));
        ctx.rng().Fill(in.statuses, sizeof(in.statuses));
        ctx.rng().Fill(&in.players, sizeof(in.players));
        in.players.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(in.statuses));
        in.players.length = ctx.rng().Below(6);
        in.players.capacity = 5;
        in.players.filled = static_cast<std::int32_t>(in.players.length);
        MessageObject a{}, b{};
        ctx.rng().Fill(&a, sizeof(a));
        b = a;
        void* ra = kRunners[which](true, &a, in);
        void* rb = runners[which](false, &b, in);
        bool same = S3RE_EXPECT(ra == &a && rb == &b);
        same &= S3RE_EXPECT_EQ(a.vtable, b.vtable);
        same &= S3RE_EXPECT_EQ(a.block.vtable, b.block.vtable);
        same &= S3RE_EXPECT_EQ(a.block.reserved, b.block.reserved);
        same &= S3RE_EXPECT_EQ(a.block.used, b.block.used);
        if (same && a.block.used != 0) {
            same &= S3RE_EXPECT_MEM_EQ(a.block.data, b.block.data, a.block.used);
        }
        Lobby_CLMGeneric_Destroy(reinterpret_cast<s3re::game::framework::CLMGeneric*>(&a), nullptr);
        Lobby_CLMGeneric_Destroy(reinterpret_cast<s3re::game::framework::CLMGeneric*>(&b), nullptr);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, constructor %d", i, which);
            ++failures;
        }
    }
    return failures;
}

// Wrong: CLMChatCommand appends the text before the second value.
void* RunWrongChatCommand(bool, void* self, const Inputs& in) {
    return Build(self, kIdChatCommand, vtables::kCLMChatCommand, [&] {
        AppendDword(reinterpret_cast<framework::CLMGeneric*>(self), in.d[0]);
        AppendString(reinterpret_cast<framework::CLMGeneric*>(self), &in.s[0]);
        AppendDword(reinterpret_cast<framework::CLMGeneric*>(self), in.d[1]);
    });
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
