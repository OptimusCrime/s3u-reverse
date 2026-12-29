// The field getters of the lobby server's messages (Lobby::CLM*, Dirk\Lobby.cpp):
// the lobby session's handlers (LobbyClient::priv::CLobbySession, one per
// message id) read a received message's fields through them. All thiscall;
// the messages are CLMGenerics (protocol_messages.cpp): a four-byte header
// (id, 0, size word), then the payload. Message classes without a
// constructor in S3.EXE (the server's messages) are named after their id
// here (CLMMessage11 ...): the handler slot that calls the getter gives it
// (Lobby::CLMMessageHandler::Dispatch's table, lobby_message_handler.cpp).
//
// Four shapes, table-driven:
// - Dword fields (ret 0): ASSERT(size check) (the check's text and line
//   below; GetSize 0x6021b0 == or > (unsigned) a size; a failed check
//   throws the lobby's data error, LobbyAssertFailed), then EAX = the dword
//   at CheckedAt(GetData(), offset) (0x600f10 / 0x602580; the offset counts
//   from the start of the header).
// - Text fields (hidden result string, ret 4): the same check, then p =
//   CheckedAt(GetData(), offset); a local string (allocator byte: the low
//   byte of the result pointer, as for every string here) gets the C text at
//   p (string(p) and string(that, 0, npos) inlined, destroyed in reverse
//   order) unless p is null; *result = a copy of the local (shared buffer);
//   the local is erased and freed. EAX = result.
// - Address fields (hidden result CSocketAddress, ret 4): the check, the 16
//   bytes of the sockaddr at CheckedAt(GetData(), 0xc) copied to a local,
//   then CSocketAddress(const sockaddr*) (0x5ecd00) on the result with the
//   local; its host name's allocator byte is therefore the low byte of the
//   local's address, which lies 0x1c below the original's return address.
//   EAX = result.
// - Read texts (hidden result string, ret 4, no size check): a local string
//   filled by CLMGeneric::ReadString (0x602af0) with a cursor at the field;
//   *result = a copy; the local destroyed (erase, free). The second text of a
//   message: the cursor is the first text's length + a constant (0x11, or
//   0x19 for messages 37 and 38, whose first text is a text field at 0x1c:
//   the original's constant, which does not point past the first text), the
//   first text fetched through its getter (called at its S3.EXE address) and
//   destroyed before the read. The third: both lengths + 0x12 (0x1e), the
//   second text destroyed before the first.
//
// Fields (address, class, getter, check, line, offset):
//   0x5e1e30 / 0x5e2080 CLMResult (id 9) dwords 4 / 8: == 12
//     ("... sizeof (int) + sizeof (unsigned int)"), lines 0x10a / 0x112.
//   0x5e22f0 / 0x5e2540 / 0x5e2790 CLMMessage11: dword 4 (> 12, "... + DPID",
//     0x139), dword 8 (> 12, "... + unsigned int", 0x141), text 0xc
//     (> 12, "... + DPID", 0x148).
//   0x5e2b50 CLMChatMessage2 (id 30): read text at cursor 0xc.
//   0x5e2e90 / 0x5e2fc0 / 0x5e3160 CLMAddGroupToGroup (15): read texts
//     (cursor 0x10, then +0x11, +0x12).
//   0x5e3cb0 / 0x5e3de0 / 0x5e3f80 CLMAddGroupToGroup2 (32): the same.
//   0x5e4970 / 0x5e4bc0 CLMRemoveGroupFromGroup (16): dwords 4 / 8, == 12
//     (two unsigned ints), 0x313 / 0x31c.
//   0x5e4ed0 / 0x5e5120 / 0x5e5370 / 0x5e55f0 CLMAddPlayerToGroup (12):
//     dwords 4 / 8, address 0xc, text 0x1c; all > 0x1c (two unsigned ints,
//     the text with a trailing space), 0x337 / 0x33f / 0x347 / 0x34e.
//   0x5e5940 / 0x5e5b90 / 0x5e5de0 / 0x5e6060 CLMMessage37: the same
//     shape, 0x36f / 0x377 / 0x37f / 0x386; 0x5e63b0 / 0x5e6740 its second
//     and third texts (+0x19, +0x1e).
//   0x5e6920 / 0x5e6b70 / 0x5e6dc0 / 0x5e7040 CLMMessage38: the same,
//     0x3b4 / 0x3bc / 0x3c4 / 0x3cb; 0x5e7390 / 0x5e7720 its texts.
//   0x5e7b60 / 0x5e7db0 CLMRemovePlayerFromGroup (13): dword 4 (== 12,
//     "... + DPID", 0x429), dword 8 (== 12, two unsigned ints, 0x431).
//   0x5e8000 CLMMessage14: dword 4, == 8, 0x447.
//   0x5e8250 CLMMessage36: read text at cursor 8.
//   0x5e83f0 CLMMessage18: dword 4, > 0x10 ("... + 3*sizeof (unsigned
//     int)"), 0x4b2.
//   0x5e9fc0 CLMMessage21: read text at cursor 4.
//   0x5ea450 / 0x5ea580 / 0x5ea720 CLMUpdateGroup (25): read texts as
//     CLMAddGroupToGroup's.
//   0x5eb1c0 / 0x5eb2f0 / 0x5eb490 CLMMessage33: the same.
//   0x5e2cf0 CLMMessage35::GetTexts (hidden result) ret 4: the protocol's
//     text-list reader 0x602e40 (result, &cursor) with the cursor at 8 (a
//     count, then that many texts; a Watcom vector of strings). EAX =
//     result.
// The code after the noreturn ThrowDataError (the check strings' cleanup)
// is dead.

#include "game/net/socket_address.h"
#include "msvc6/allocator_byte.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_group_access.h"
#include "game/net/lobby_message_fields.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/compiler.h"
#include "system/exceptions.h"
#include "watcom/vector_base.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_ReadMessageDword8(s3re::game::framework::CLMGeneric* self, void*);           // game/net/lobby_socket_address.cpp
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* x);  // game/framework/string_members.cpp
}  // namespace s3re::game

namespace s3re::game {

[[noreturn]] void LobbyAssertFailed(const GameText& condition, std::int32_t line);  // lobby_message_handler.cpp
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t id);
void __fastcall Lobby_CLMGeneric_Destroy(s3re::game::framework::CLMGeneric* self, void* edx);

namespace {

using msvc6::String;

constexpr std::uint32_t kStringAll = 0xFFFFFFFF;          // the -1 the copies pass as length
constexpr std::uint32_t kAddressLocalBelowReturn = 0x1c;  // the original's sockaddr copy, below its return address

enum class Check { kEqual, kAbove };

struct SizeCheck {
    Check check;
    std::uint32_t size;
    GameText text;
    std::int32_t line;
};

std::uint32_t MessageSize(framework::CLMGeneric* message) {
    return (message)->GetSize();
}

const std::uint8_t* FieldAt(framework::CLMGeneric* message, std::uint32_t offset) {
    return message->GetData()->CheckedAt(offset);
}

void AssertSize(framework::CLMGeneric* message, const SizeCheck& check) {
    const std::uint32_t size = MessageSize(message);
    const bool ok = check.check == Check::kEqual ? size == check.size : size > check.size;
    if (!ok) {
        LobbyAssertFailed(check.text, check.line);
    }
}

// *result = a copy of `text` (allocator byte: the low byte of result).
void CopyToResult(String* result, const String* text) {
    result->allocator = msvc6::AllocatorByteFrom(result);
    msvc6::String_Tidy(result, nullptr, 0);
    msvc6::String_AssignSubstr(result, nullptr, text, 0, kStringAll);
}

std::uint32_t DwordField(framework::CLMGeneric* self, const SizeCheck& check, std::uint32_t offset) {
    AssertSize(self, check);
    std::uint32_t value;
    std::memcpy(&value, FieldAt(self, offset), sizeof(value));
    return value;
}

String* TextField(framework::CLMGeneric* self, String* result, const SizeCheck& check, std::uint32_t offset) {
    AssertSize(self, check);
    const char* chars = lobby_frames::MessageText(self, offset);
    String text{};
    text.allocator = msvc6::AllocatorByteFrom(result);
    msvc6::String_Tidy(&text, nullptr, 0);
    if (chars != nullptr) {
        const std::uint8_t allocator = 0;
        String first{};
        msvc6::String_FromText(&first, nullptr, chars, &allocator);
        String second{};
        msvc6::String_FromSubstr(&second, nullptr, &first, 0, kStringAll, &allocator);
        msvc6::String_AssignSubstr(&text, nullptr, &second, 0, g_stringNpos.get());
        msvc6::String_Tidy(&second, nullptr, 1);
        msvc6::String_Tidy(&first, nullptr, 1);
    }
    CopyToResult(result, &text);
    msvc6::String_Erase(&text, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&text, nullptr, 1);
    return result;
}

using lobby::GroupRecord;
using lobby::SocketAddress;

lobby::SocketAddress* AddressField(framework::CLMGeneric* self, lobby::SocketAddress* result, const SizeCheck& check, std::uint32_t offset,
                   const char* returnAddressSlot) {
    AssertSize(self, check);
    std::uint8_t sockaddr[16];
    std::memcpy(sockaddr, FieldAt(self, offset), sizeof(sockaddr));
    result->ConstructFromSockAddr(sockaddr);
    // The original passes its own local: the host name's allocator byte is
    // the low byte of that address.
    result->host.allocator = msvc6::AllocatorByteFrom(returnAddressSlot - kAddressLocalBelowReturn);
    return result;
}

String* ReadText(framework::CLMGeneric* self, String* result, std::int32_t cursor) {
    String text;
    self->ReadString(&text, &cursor);
    CopyToResult(result, &text);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

using TextGetterFn = String*(__fastcall*)(framework::CLMGeneric* self, void* edx, String* result);

// The length of a text through its getter.
std::uint32_t TextLength(framework::CLMGeneric* self, TextGetterFn getter, String* text) {
    getter(self, nullptr, text);
    return text->len;
}

String* ReadSecondText(framework::CLMGeneric* self, String* result, TextGetterFn firstGetter, std::uint32_t skip) {
    String first;
    const std::uint32_t cursor = TextLength(self, firstGetter, &first) + skip;
    msvc6::String_Destroy(&first, nullptr);
    return ReadText(self, result, static_cast<std::int32_t>(cursor));
}

String* ReadThirdText(framework::CLMGeneric* self, String* result, TextGetterFn firstGetter, TextGetterFn secondGetter,
                      std::uint32_t skip) {
    String first;
    String second;
    const std::uint32_t firstLength = TextLength(self, firstGetter, &first);
    const std::uint32_t cursor = TextLength(self, secondGetter, &second) + firstLength + skip;
    msvc6::String_Destroy(&second, nullptr);
    msvc6::String_Destroy(&first, nullptr);
    return ReadText(self, result, static_cast<std::int32_t>(cursor));
}

// The size checks.
constexpr SizeCheck Equal(std::uint32_t size, const GameText& text, std::int32_t line) {
    return {Check::kEqual, size, text, line};
}
constexpr SizeCheck Above(std::uint32_t size, const GameText& text, std::int32_t line) {
    return {Check::kAbove, size, text, line};
}

constexpr std::uint32_t kTwoFields = 12;    // header + two dwords
constexpr std::uint32_t kOneField = 8;      // header + one dword
constexpr std::uint32_t kThreeFields = 16;  // header + three dwords
constexpr std::uint32_t kPlayerFields = 0x1c;  // header, two dwords, a sockaddr

// Offsets of the fields (from the header's start) and the read cursors.
constexpr std::uint32_t kField4 = 4;
constexpr std::uint32_t kField8 = 8;
constexpr std::uint32_t kFieldC = 0xc;
constexpr std::uint32_t kField1C = 0x1c;
constexpr std::uint32_t kSecondTextSkip = 0x11;        // after a read text at cursor 0x10
constexpr std::uint32_t kThirdTextSkip = 0x12;
constexpr std::uint32_t kSecondTextSkipPlayer = 0x19;  // messages 37 / 38 (the original's constants)
constexpr std::uint32_t kThirdTextSkipPlayer = 0x1e;

}  // namespace

using DwordGetterFn = std::uint32_t(__fastcall*)(framework::CLMGeneric* self, void* edx);
using AddressGetterFn = void*(__fastcall*)(framework::CLMGeneric* self, void* edx, void* result);

// Purpose (each): Reads a numeric field of a message received from the
// lobby server (checking the message's size first).
#define S3RE_LOBBY_DWORD(name, check, offset)                       \
    std::uint32_t __fastcall name(framework::CLMGeneric* self, void* /*edx*/) {      \
        return DwordField(self, check, offset);                     \
    }
// Purpose (each): Reads a text field of a message received from the lobby
// server (checking the message's size first).
#define S3RE_LOBBY_TEXT(name, check, offset)                                 \
    String* __fastcall name(framework::CLMGeneric* self, void* /*edx*/, String* result) {     \
        return TextField(self, result, check, offset);                       \
    }
// Purpose (each): Reads the network address (a sockaddr) in a message
// received from the lobby server (checking the message's size first).
#define S3RE_LOBBY_ADDRESS(name, check, offset)                                                         \
    lobby::SocketAddress* __fastcall name(framework::CLMGeneric* self, void* /*edx*/, lobby::SocketAddress* result) {  \
        return AddressField(self, result, check, offset,                                                \
                            static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()));               \
    }
// Purpose (each): Reads a zero-terminated text of a message received from
// the lobby server (the first one at a fixed place, the next ones after
// the texts before them).
#define S3RE_LOBBY_READ_TEXT(name, cursor)                               \
    String* __fastcall name(framework::CLMGeneric* self, void* /*edx*/, String* result) { \
        return ReadText(self, result, cursor);                           \
    }
#define S3RE_LOBBY_SECOND_TEXT(name, first, skip)                        \
    String* __fastcall name(framework::CLMGeneric* self, void* /*edx*/, String* result) { \
        return ReadSecondText(self, result, first, skip);                \
    }
#define S3RE_LOBBY_THIRD_TEXT(name, first, second, skip)                 \
    String* __fastcall name(framework::CLMGeneric* self, void* /*edx*/, String* result) { \
        return ReadThirdText(self, result, first, second, skip);         \
    }

// clang-format off
S3RE_LOBBY_DWORD(Lobby_CLMResult_GetDword4, Equal(kTwoFields, texts::kSizeIsHeaderIntUint, 0x10a), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMResult_GetDword8, Equal(kTwoFields, texts::kSizeIsHeaderIntUint, 0x112), kField8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage11_GetDword4, Above(kTwoFields, texts::kSizeAboveHeaderUintDpid, 0x139), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMMessage11_GetDword8, Above(kTwoFields, texts::kSizeAboveHeaderTwoUints, 0x141), kField8)
S3RE_LOBBY_TEXT(Lobby_CLMMessage11_GetTextC, Above(kTwoFields, texts::kSizeAboveHeaderUintDpid, 0x148), kFieldC)
S3RE_LOBBY_READ_TEXT(Lobby_CLMChatMessage2_GetText, 0xc)
S3RE_LOBBY_READ_TEXT(Lobby_CLMAddGroupToGroup_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMAddGroupToGroup_GetText2, S3RE_CALL(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMAddGroupToGroup_GetText3, S3RE_CALL(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1), S3RE_CALL(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2), kThirdTextSkip)
S3RE_LOBBY_READ_TEXT(Lobby_CLMAddGroupToGroup2_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMAddGroupToGroup2_GetText2, S3RE_CALL(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMAddGroupToGroup2_GetText3, S3RE_CALL(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1), S3RE_CALL(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2), kThirdTextSkip)
S3RE_LOBBY_DWORD(Lobby_CLMRemoveGroupFromGroup_GetDword4, Equal(kTwoFields, texts::kSizeIsHeaderTwoUints, 0x313), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMRemoveGroupFromGroup_GetDword8, Equal(kTwoFields, texts::kSizeIsHeaderTwoUints, 0x31c), kField8)
S3RE_LOBBY_DWORD(Lobby_CLMAddPlayerToGroup_GetDword4, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x337), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMAddPlayerToGroup_GetDword8, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x33f), kField8)
S3RE_LOBBY_ADDRESS(Lobby_CLMAddPlayerToGroup_GetAddress, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x347), kFieldC)
S3RE_LOBBY_TEXT(Lobby_CLMAddPlayerToGroup_GetText, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x34e), kField1C)
S3RE_LOBBY_DWORD(Lobby_CLMMessage37_GetDword4, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x36f), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMMessage37_GetDword8, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x377), kField8)
S3RE_LOBBY_ADDRESS(Lobby_CLMMessage37_GetAddress, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x37f), kFieldC)
S3RE_LOBBY_TEXT(Lobby_CLMMessage37_GetText1, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x386), kField1C)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage37_GetText2, S3RE_CALL(0x005e6060, Lobby_CLMMessage37_GetText1), kSecondTextSkipPlayer)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage37_GetText3, S3RE_CALL(0x005e6060, Lobby_CLMMessage37_GetText1), S3RE_CALL(0x005e63b0, Lobby_CLMMessage37_GetText2), kThirdTextSkipPlayer)
S3RE_LOBBY_DWORD(Lobby_CLMMessage38_GetDword4, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3b4), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMMessage38_GetDword8, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3bc), kField8)
S3RE_LOBBY_ADDRESS(Lobby_CLMMessage38_GetAddress, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3c4), kFieldC)
S3RE_LOBBY_TEXT(Lobby_CLMMessage38_GetText1, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3cb), kField1C)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage38_GetText2, S3RE_CALL(0x005e7040, Lobby_CLMMessage38_GetText1), kSecondTextSkipPlayer)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage38_GetText3, S3RE_CALL(0x005e7040, Lobby_CLMMessage38_GetText1), S3RE_CALL(0x005e7390, Lobby_CLMMessage38_GetText2), kThirdTextSkipPlayer)
S3RE_LOBBY_DWORD(Lobby_CLMRemovePlayerFromGroup_GetDword4, Equal(kTwoFields, texts::kSizeIsHeaderUintDpid, 0x429), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMRemovePlayerFromGroup_GetDword8, Equal(kTwoFields, texts::kSizeIsHeaderTwoUints, 0x431), kField8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage14_GetDword4, Equal(kOneField, texts::kDwordPayloadSize, 0x447), kField4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage36_GetText, 8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage18_GetDword4, Above(kThreeFields, texts::kSizeAboveHeaderThreeUints, 0x4b2), kField4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage21_GetText, 4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMUpdateGroup_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMUpdateGroup_GetText2, S3RE_CALL(0x005ea450, Lobby_CLMUpdateGroup_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMUpdateGroup_GetText3, S3RE_CALL(0x005ea450, Lobby_CLMUpdateGroup_GetText1), S3RE_CALL(0x005ea580, Lobby_CLMUpdateGroup_GetText2), kThirdTextSkip)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage33_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage33_GetText2, S3RE_CALL(0x005eb1c0, Lobby_CLMMessage33_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage33_GetText3, S3RE_CALL(0x005eb1c0, Lobby_CLMMessage33_GetText1), S3RE_CALL(0x005eb2f0, Lobby_CLMMessage33_GetText2), kThirdTextSkip)

S3RE_HOOK(0x005e1e30, Lobby_CLMResult_GetDword4, decltype(&Lobby_CLMResult_GetDword4), Original_Lobby_CLMResult_GetDword4, Lobby_CLMResult_GetDword4);
S3RE_HOOK(0x005e2080, Lobby_CLMResult_GetDword8, decltype(&Lobby_CLMResult_GetDword8), Original_Lobby_CLMResult_GetDword8, Lobby_CLMResult_GetDword8);
S3RE_HOOK(0x005e22f0, Lobby_CLMMessage11_GetDword4, decltype(&Lobby_CLMMessage11_GetDword4), Original_Lobby_CLMMessage11_GetDword4, Lobby_CLMMessage11_GetDword4);
S3RE_HOOK(0x005e2540, Lobby_CLMMessage11_GetDword8, decltype(&Lobby_CLMMessage11_GetDword8), Original_Lobby_CLMMessage11_GetDword8, Lobby_CLMMessage11_GetDword8);
S3RE_HOOK(0x005e2790, Lobby_CLMMessage11_GetTextC, decltype(&Lobby_CLMMessage11_GetTextC), Original_Lobby_CLMMessage11_GetTextC, Lobby_CLMMessage11_GetTextC);
S3RE_HOOK(0x005e2b50, Lobby_CLMChatMessage2_GetText, decltype(&Lobby_CLMChatMessage2_GetText), Original_Lobby_CLMChatMessage2_GetText, Lobby_CLMChatMessage2_GetText);
S3RE_HOOK(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1, decltype(&Lobby_CLMAddGroupToGroup_GetText1), Original_Lobby_CLMAddGroupToGroup_GetText1, Lobby_CLMAddGroupToGroup_GetText1);
S3RE_HOOK(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2, decltype(&Lobby_CLMAddGroupToGroup_GetText2), Original_Lobby_CLMAddGroupToGroup_GetText2, Lobby_CLMAddGroupToGroup_GetText2);
S3RE_HOOK(0x005e3160, Lobby_CLMAddGroupToGroup_GetText3, decltype(&Lobby_CLMAddGroupToGroup_GetText3), Original_Lobby_CLMAddGroupToGroup_GetText3, Lobby_CLMAddGroupToGroup_GetText3);
S3RE_HOOK(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1, decltype(&Lobby_CLMAddGroupToGroup2_GetText1), Original_Lobby_CLMAddGroupToGroup2_GetText1, Lobby_CLMAddGroupToGroup2_GetText1);
S3RE_HOOK(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2, decltype(&Lobby_CLMAddGroupToGroup2_GetText2), Original_Lobby_CLMAddGroupToGroup2_GetText2, Lobby_CLMAddGroupToGroup2_GetText2);
S3RE_HOOK(0x005e3f80, Lobby_CLMAddGroupToGroup2_GetText3, decltype(&Lobby_CLMAddGroupToGroup2_GetText3), Original_Lobby_CLMAddGroupToGroup2_GetText3, Lobby_CLMAddGroupToGroup2_GetText3);
S3RE_HOOK(0x005e4970, Lobby_CLMRemoveGroupFromGroup_GetDword4, decltype(&Lobby_CLMRemoveGroupFromGroup_GetDword4), Original_Lobby_CLMRemoveGroupFromGroup_GetDword4, Lobby_CLMRemoveGroupFromGroup_GetDword4);
S3RE_HOOK(0x005e4bc0, Lobby_CLMRemoveGroupFromGroup_GetDword8, decltype(&Lobby_CLMRemoveGroupFromGroup_GetDword8), Original_Lobby_CLMRemoveGroupFromGroup_GetDword8, Lobby_CLMRemoveGroupFromGroup_GetDword8);
S3RE_HOOK(0x005e4ed0, Lobby_CLMAddPlayerToGroup_GetDword4, decltype(&Lobby_CLMAddPlayerToGroup_GetDword4), Original_Lobby_CLMAddPlayerToGroup_GetDword4, Lobby_CLMAddPlayerToGroup_GetDword4);
S3RE_HOOK(0x005e5120, Lobby_CLMAddPlayerToGroup_GetDword8, decltype(&Lobby_CLMAddPlayerToGroup_GetDword8), Original_Lobby_CLMAddPlayerToGroup_GetDword8, Lobby_CLMAddPlayerToGroup_GetDword8);
S3RE_HOOK(0x005e5370, Lobby_CLMAddPlayerToGroup_GetAddress, decltype(&Lobby_CLMAddPlayerToGroup_GetAddress), Original_Lobby_CLMAddPlayerToGroup_GetAddress, Lobby_CLMAddPlayerToGroup_GetAddress);
S3RE_HOOK(0x005e55f0, Lobby_CLMAddPlayerToGroup_GetText, decltype(&Lobby_CLMAddPlayerToGroup_GetText), Original_Lobby_CLMAddPlayerToGroup_GetText, Lobby_CLMAddPlayerToGroup_GetText);
S3RE_HOOK(0x005e5940, Lobby_CLMMessage37_GetDword4, decltype(&Lobby_CLMMessage37_GetDword4), Original_Lobby_CLMMessage37_GetDword4, Lobby_CLMMessage37_GetDword4);
S3RE_HOOK(0x005e5b90, Lobby_CLMMessage37_GetDword8, decltype(&Lobby_CLMMessage37_GetDword8), Original_Lobby_CLMMessage37_GetDword8, Lobby_CLMMessage37_GetDword8);
S3RE_HOOK(0x005e5de0, Lobby_CLMMessage37_GetAddress, decltype(&Lobby_CLMMessage37_GetAddress), Original_Lobby_CLMMessage37_GetAddress, Lobby_CLMMessage37_GetAddress);
S3RE_HOOK(0x005e6060, Lobby_CLMMessage37_GetText1, decltype(&Lobby_CLMMessage37_GetText1), Original_Lobby_CLMMessage37_GetText1, Lobby_CLMMessage37_GetText1);
S3RE_HOOK(0x005e63b0, Lobby_CLMMessage37_GetText2, decltype(&Lobby_CLMMessage37_GetText2), Original_Lobby_CLMMessage37_GetText2, Lobby_CLMMessage37_GetText2);
S3RE_HOOK(0x005e6740, Lobby_CLMMessage37_GetText3, decltype(&Lobby_CLMMessage37_GetText3), Original_Lobby_CLMMessage37_GetText3, Lobby_CLMMessage37_GetText3);
S3RE_HOOK(0x005e6920, Lobby_CLMMessage38_GetDword4, decltype(&Lobby_CLMMessage38_GetDword4), Original_Lobby_CLMMessage38_GetDword4, Lobby_CLMMessage38_GetDword4);
S3RE_HOOK(0x005e6b70, Lobby_CLMMessage38_GetDword8, decltype(&Lobby_CLMMessage38_GetDword8), Original_Lobby_CLMMessage38_GetDword8, Lobby_CLMMessage38_GetDword8);
S3RE_HOOK(0x005e6dc0, Lobby_CLMMessage38_GetAddress, decltype(&Lobby_CLMMessage38_GetAddress), Original_Lobby_CLMMessage38_GetAddress, Lobby_CLMMessage38_GetAddress);
S3RE_HOOK(0x005e7040, Lobby_CLMMessage38_GetText1, decltype(&Lobby_CLMMessage38_GetText1), Original_Lobby_CLMMessage38_GetText1, Lobby_CLMMessage38_GetText1);
S3RE_HOOK(0x005e7390, Lobby_CLMMessage38_GetText2, decltype(&Lobby_CLMMessage38_GetText2), Original_Lobby_CLMMessage38_GetText2, Lobby_CLMMessage38_GetText2);
S3RE_HOOK(0x005e7720, Lobby_CLMMessage38_GetText3, decltype(&Lobby_CLMMessage38_GetText3), Original_Lobby_CLMMessage38_GetText3, Lobby_CLMMessage38_GetText3);
S3RE_HOOK(0x005e7b60, Lobby_CLMRemovePlayerFromGroup_GetDword4, decltype(&Lobby_CLMRemovePlayerFromGroup_GetDword4), Original_Lobby_CLMRemovePlayerFromGroup_GetDword4, Lobby_CLMRemovePlayerFromGroup_GetDword4);
S3RE_HOOK(0x005e7db0, Lobby_CLMRemovePlayerFromGroup_GetDword8, decltype(&Lobby_CLMRemovePlayerFromGroup_GetDword8), Original_Lobby_CLMRemovePlayerFromGroup_GetDword8, Lobby_CLMRemovePlayerFromGroup_GetDword8);
S3RE_HOOK(0x005e8000, Lobby_CLMMessage14_GetDword4, decltype(&Lobby_CLMMessage14_GetDword4), Original_Lobby_CLMMessage14_GetDword4, Lobby_CLMMessage14_GetDword4);
S3RE_HOOK(0x005e8250, Lobby_CLMMessage36_GetText, decltype(&Lobby_CLMMessage36_GetText), Original_Lobby_CLMMessage36_GetText, Lobby_CLMMessage36_GetText);
S3RE_HOOK(0x005e83f0, Lobby_CLMMessage18_GetDword4, decltype(&Lobby_CLMMessage18_GetDword4), Original_Lobby_CLMMessage18_GetDword4, Lobby_CLMMessage18_GetDword4);
S3RE_HOOK(0x005e9fc0, Lobby_CLMMessage21_GetText, decltype(&Lobby_CLMMessage21_GetText), Original_Lobby_CLMMessage21_GetText, Lobby_CLMMessage21_GetText);
S3RE_HOOK(0x005ea450, Lobby_CLMUpdateGroup_GetText1, decltype(&Lobby_CLMUpdateGroup_GetText1), Original_Lobby_CLMUpdateGroup_GetText1, Lobby_CLMUpdateGroup_GetText1);
S3RE_HOOK(0x005ea580, Lobby_CLMUpdateGroup_GetText2, decltype(&Lobby_CLMUpdateGroup_GetText2), Original_Lobby_CLMUpdateGroup_GetText2, Lobby_CLMUpdateGroup_GetText2);
S3RE_HOOK(0x005ea720, Lobby_CLMUpdateGroup_GetText3, decltype(&Lobby_CLMUpdateGroup_GetText3), Original_Lobby_CLMUpdateGroup_GetText3, Lobby_CLMUpdateGroup_GetText3);
S3RE_HOOK(0x005eb1c0, Lobby_CLMMessage33_GetText1, decltype(&Lobby_CLMMessage33_GetText1), Original_Lobby_CLMMessage33_GetText1, Lobby_CLMMessage33_GetText1);
S3RE_HOOK(0x005eb2f0, Lobby_CLMMessage33_GetText2, decltype(&Lobby_CLMMessage33_GetText2), Original_Lobby_CLMMessage33_GetText2, Lobby_CLMMessage33_GetText2);
S3RE_HOOK(0x005eb490, Lobby_CLMMessage33_GetText3, decltype(&Lobby_CLMMessage33_GetText3), Original_Lobby_CLMMessage33_GetText3, Lobby_CLMMessage33_GetText3);
// clang-format on

// ---------------------------------------------------------------------------
// Fields after the texts (CLMAddGroupToGroup, CLMAddGroupToGroup2,
// CLMUpdateGroup, CLMMessage33, CLMMessage37, CLMMessage38): the cursor is
// the sum of the texts' lengths (each fetched through its getter, at its
// S3.EXE address, in order; destroyed in reverse order) plus a constant.
//
// Group records (hidden result, ret 4): a local CGroupInfo (0x5e2d20; or
//   CGroupEntry 0x5e3aa0); cursor = the three lengths + 0x13; for the
//   AddGroupToGroup messages only if the flags (ReadMessageDword8 0x5eb180)
//   have bit 0x400: Read (0x602850) of a sockaddr (16 bytes), a temporary
//   CSocketAddress from it (0x5ecd00) assigned to the local's (0x5ed590) and
//   destroyed, Read of the GUID (16 bytes) into +0x24, then three dwords
//   (ReadDword 0x602e20: +0x34, +0x38, +0x3c; five with +0x40, +0x44 for a
//   CGroupEntry). Then the result: CSocketAddress copy (0x5ecd50) of the
//   local, whose allocator byte is the low byte of the local's address (0x90
//   below the original's return address, 0x98 for a CGroupEntry), and the
//   record's other fields copied (when the flag is clear, +0x38 / +0x3c are
//   whatever the original's frame held there: CGroupInfo's constructor
//   doesn't set them). The local's host name is destroyed. EAX = result.
// A dword after a group record (0x5e3660 / 0x5e44c0): cursor = lengths +
//   0x13, + the record's size (0x2c / 0x34) if flags & 0x400; if flags &
//   0x40000 EAX = ReadDword(&cursor), else 0. A pointer (0x5e3880 /
//   0x5e46e0): the same with + 0x1b, EAX = CheckedAt(GetData(), cursor) or 0.
// Counts (ret 0): ReadDword at the lengths + a constant: 0x5e6550 /
//   0x5e7530 (two texts, + 0x1a), 0x5e7900 (+ 0x1f), 0x5eac10 (+ 0x3f),
//   0x5eb9c0 (+ 0x47).
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kHasAddress = 0x400;    // flags: the record holds an address
constexpr std::uint32_t kHasValue = 0x40000;    // flags: a value follows the record (a mask, raw-ok)
constexpr std::uint32_t kGroupSkip = 0x13;      // the cursor's constant before a group record
constexpr std::uint32_t kGroupValueSkip = 0x1b;  // the pointer getters' constant
constexpr std::uint32_t kGroupInfoReadBytes = 0x2c;   // sockaddr, GUID, three dwords
constexpr std::uint32_t kGroupEntryReadBytes = 0x34;  // and two more
constexpr std::uint32_t kInfoBelowReturn = 0x90;      // the original's local CGroupInfo
constexpr std::uint32_t kEntryBelowReturn = 0x98;     // the original's local CGroupEntry

// The texts' getters of a message, in order.
template <std::size_t N>
struct TextGetters {
    TextGetterFn fn[N];
};

std::uint32_t ReadDword(framework::CLMGeneric* self, std::int32_t* cursor) {
    return self->ReadDword(cursor);
}

void ReadBytes(framework::CLMGeneric* self, void* out, std::uint32_t n, std::int32_t* cursor) {
    self->Read(out, n, cursor);
}

std::uint32_t Flags(framework::CLMGeneric* self) {
    return self->DwordAt8();
}

// The sum of the texts' lengths (the getters called in order, the texts
// destroyed in reverse order).
template <std::size_t N>
std::uint32_t TextsLength(framework::CLMGeneric* self, const TextGetters<N>& getters) {
    String texts[N];
    std::uint32_t sum = 0;
    for (std::size_t k = 0; k < N; ++k) {
        sum += TextLength(self, getters.fn[k], &texts[k]);
    }
    for (std::size_t k = N; k-- > 0;) {
        msvc6::String_Destroy(&texts[k], nullptr);
    }
    return sum;
}

template <std::size_t N>
std::uint32_t DwordAfterTexts(framework::CLMGeneric* self, const TextGetters<N>& getters, std::uint32_t skip) {
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + skip);
    return ReadDword(self, &cursor);
}

std::int32_t CursorAfterGroup(framework::CLMGeneric* self, const TextGetters<3>& getters, std::uint32_t skip,
                              std::uint32_t recordBytes, std::uint32_t* flags) {
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + skip);
    *flags = Flags(self);
    if ((*flags & kHasAddress) != 0) {
        cursor += static_cast<std::int32_t>(recordBytes);
    }
    return cursor;
}

std::uint32_t ValueAfterGroup(framework::CLMGeneric* self, const TextGetters<3>& getters, std::uint32_t recordBytes) {
    std::uint32_t flags;
    std::int32_t cursor = CursorAfterGroup(self, getters, kGroupSkip, recordBytes, &flags);
    return (flags & kHasValue) != 0 ? ReadDword(self, &cursor) : 0;
}

const std::uint8_t* PointerAfterGroup(framework::CLMGeneric* self, const TextGetters<3>& getters, std::uint32_t recordBytes) {
    std::uint32_t flags;
    const std::int32_t cursor = CursorAfterGroup(self, getters, kGroupValueSkip, recordBytes, &flags);
    return (flags & kHasValue) != 0 ? FieldAt(self, static_cast<std::uint32_t>(cursor)) : nullptr;
}

enum class Record { kInfo, kEntry };
enum class AddressFlag { kChecked, kAlways };

GroupRecord* GroupRecordField(framework::CLMGeneric* self, GroupRecord* result, const TextGetters<3>& getters, Record record,
                       AddressFlag addressFlag, const char* returnAddressSlot) {
    GroupRecord local{};
    if (record == Record::kInfo) {
        local.ConstructInfo();
    } else {
        local.ConstructEntry();
    }
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + kGroupSkip);
    if (addressFlag == AddressFlag::kAlways || (Flags(self) & kHasAddress) != 0) {
        std::uint8_t sockaddr[16];
        ReadBytes(self, sockaddr, sizeof(sockaddr), &cursor);
        msvc6::ObjectBytes<SocketAddress> address;
        address->ConstructFromSockAddr(sockaddr);
        local.address->Assign(address.get());
        msvc6::String_Erase(&address->host, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&address->host, nullptr, 1);
        ReadBytes(self, local.guid, sizeof(local.guid), &cursor);
        local.version = ReadDword(self, &cursor);
        local.build[0] = ReadDword(self, &cursor);
        local.build[1] = ReadDword(self, &cursor);
        if (record == Record::kEntry) {
            local.flags = ReadDword(self, &cursor);
            local.league = ReadDword(self, &cursor);
        }
    }
    result->address->Copy(local.address.get());
    result->address->host.allocator =
        msvc6::AllocatorByteFrom(returnAddressSlot - (record == Record::kInfo ? kInfoBelowReturn : kEntryBelowReturn));
    std::memcpy(result->guid, local.guid, sizeof(result->guid));
    result->version = local.version;
    result->build[0] = local.build[0];
    result->build[1] = local.build[1];
    if (record == Record::kEntry) {
        result->flags = local.flags;
        result->league = local.league;
    }
    msvc6::String_Destroy(&local.address->host, nullptr);
    return result;
}

TextGetters<3> AddGroupTexts() {
    return {{S3RE_CALL(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1),
             S3RE_CALL(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2),
             S3RE_CALL(0x005e3160, Lobby_CLMAddGroupToGroup_GetText3)}};
}
TextGetters<3> AddGroup2Texts() {
    return {{S3RE_CALL(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1),
             S3RE_CALL(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2),
             S3RE_CALL(0x005e3f80, Lobby_CLMAddGroupToGroup2_GetText3)}};
}
TextGetters<3> UpdateGroupTexts() {
    return {{S3RE_CALL(0x005ea450, Lobby_CLMUpdateGroup_GetText1),
             S3RE_CALL(0x005ea580, Lobby_CLMUpdateGroup_GetText2),
             S3RE_CALL(0x005ea720, Lobby_CLMUpdateGroup_GetText3)}};
}
TextGetters<3> Message33Texts() {
    return {{S3RE_CALL(0x005eb1c0, Lobby_CLMMessage33_GetText1),
             S3RE_CALL(0x005eb2f0, Lobby_CLMMessage33_GetText2),
             S3RE_CALL(0x005eb490, Lobby_CLMMessage33_GetText3)}};
}
TextGetters<2> Message37Texts() {
    return {{S3RE_CALL(0x005e6060, Lobby_CLMMessage37_GetText1),
             S3RE_CALL(0x005e63b0, Lobby_CLMMessage37_GetText2)}};
}
TextGetters<2> Message38Texts2() {
    return {{S3RE_CALL(0x005e7040, Lobby_CLMMessage38_GetText1),
             S3RE_CALL(0x005e7390, Lobby_CLMMessage38_GetText2)}};
}
TextGetters<3> Message38Texts() {
    return {{S3RE_CALL(0x005e7040, Lobby_CLMMessage38_GetText1),
             S3RE_CALL(0x005e7390, Lobby_CLMMessage38_GetText2),
             S3RE_CALL(0x005e7720, Lobby_CLMMessage38_GetText3)}};
}

}  // namespace

#define S3RE_LOBBY_GROUP(name, getters, record, flag)                                          \
    lobby::GroupRecord* __fastcall name(framework::CLMGeneric* self, void* /*edx*/, lobby::GroupRecord* result) { \
        return GroupRecordField(self, result, getters, record, flag,                         \
                                static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT())); \
    }

// Purpose (each): Reads the group record (address, GUID, values) of a lobby
// server message about a group, behind the message's texts.
S3RE_LOBBY_GROUP(Lobby_CLMAddGroupToGroup_GetGroup, AddGroupTexts(), Record::kInfo, AddressFlag::kChecked)
S3RE_LOBBY_GROUP(Lobby_CLMAddGroupToGroup2_GetGroup, AddGroup2Texts(), Record::kEntry, AddressFlag::kChecked)
S3RE_LOBBY_GROUP(Lobby_CLMUpdateGroup_GetGroup, UpdateGroupTexts(), Record::kInfo, AddressFlag::kAlways)
S3RE_LOBBY_GROUP(Lobby_CLMMessage33_GetGroup, Message33Texts(), Record::kEntry, AddressFlag::kAlways)

// Purpose: The optional value behind a group record of a lobby server
// message (0 when the flags say there is none).
std::uint32_t __fastcall Lobby_CLMAddGroupToGroup_GetValue(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return ValueAfterGroup(self, AddGroupTexts(), kGroupInfoReadBytes);
}
// Purpose: As Lobby_CLMAddGroupToGroup_GetValue, for the larger records.
std::uint32_t __fastcall Lobby_CLMAddGroupToGroup2_GetValue(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return ValueAfterGroup(self, AddGroup2Texts(), kGroupEntryReadBytes);
}
// Purpose: The optional data behind a group record of a lobby server
// message (null when the flags say there is none).
const std::uint8_t* __fastcall Lobby_CLMAddGroupToGroup_GetData(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return PointerAfterGroup(self, AddGroupTexts(), kGroupInfoReadBytes);
}
// Purpose: As Lobby_CLMAddGroupToGroup_GetData, for the larger records.
const std::uint8_t* __fastcall Lobby_CLMAddGroupToGroup2_GetData(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return PointerAfterGroup(self, AddGroup2Texts(), kGroupEntryReadBytes);
}

// Purpose (each): Reads a count (probably of the entries that follow) behind
// the texts of a lobby server message.
std::uint32_t __fastcall Lobby_CLMMessage37_GetCount(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return DwordAfterTexts(self, Message37Texts(), 0x1a);
}
std::uint32_t __fastcall Lobby_CLMMessage38_GetCount(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return DwordAfterTexts(self, Message38Texts2(), 0x1a);
}
std::uint32_t __fastcall Lobby_CLMMessage38_GetCount2(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return DwordAfterTexts(self, Message38Texts(), 0x1f);
}
std::uint32_t __fastcall Lobby_CLMUpdateGroup_GetCount(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return DwordAfterTexts(self, UpdateGroupTexts(), 0x3f);
}
std::uint32_t __fastcall Lobby_CLMMessage33_GetCount(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return DwordAfterTexts(self, Message33Texts(), 0x47);
}

// clang-format off
S3RE_HOOK(0x005e3340, Lobby_CLMAddGroupToGroup_GetGroup, decltype(&Lobby_CLMAddGroupToGroup_GetGroup), Original_Lobby_CLMAddGroupToGroup_GetGroup, Lobby_CLMAddGroupToGroup_GetGroup);
S3RE_HOOK(0x005e4160, Lobby_CLMAddGroupToGroup2_GetGroup, decltype(&Lobby_CLMAddGroupToGroup2_GetGroup), Original_Lobby_CLMAddGroupToGroup2_GetGroup, Lobby_CLMAddGroupToGroup2_GetGroup);
S3RE_HOOK(0x005ea900, Lobby_CLMUpdateGroup_GetGroup, decltype(&Lobby_CLMUpdateGroup_GetGroup), Original_Lobby_CLMUpdateGroup_GetGroup, Lobby_CLMUpdateGroup_GetGroup);
S3RE_HOOK(0x005eb670, Lobby_CLMMessage33_GetGroup, decltype(&Lobby_CLMMessage33_GetGroup), Original_Lobby_CLMMessage33_GetGroup, Lobby_CLMMessage33_GetGroup);
S3RE_HOOK(0x005e3660, Lobby_CLMAddGroupToGroup_GetValue, decltype(&Lobby_CLMAddGroupToGroup_GetValue), Original_Lobby_CLMAddGroupToGroup_GetValue, Lobby_CLMAddGroupToGroup_GetValue);
S3RE_HOOK(0x005e44c0, Lobby_CLMAddGroupToGroup2_GetValue, decltype(&Lobby_CLMAddGroupToGroup2_GetValue), Original_Lobby_CLMAddGroupToGroup2_GetValue, Lobby_CLMAddGroupToGroup2_GetValue);
S3RE_HOOK(0x005e3880, Lobby_CLMAddGroupToGroup_GetData, decltype(&Lobby_CLMAddGroupToGroup_GetData), Original_Lobby_CLMAddGroupToGroup_GetData, Lobby_CLMAddGroupToGroup_GetData);
S3RE_HOOK(0x005e46e0, Lobby_CLMAddGroupToGroup2_GetData, decltype(&Lobby_CLMAddGroupToGroup2_GetData), Original_Lobby_CLMAddGroupToGroup2_GetData, Lobby_CLMAddGroupToGroup2_GetData);
S3RE_HOOK(0x005e6550, Lobby_CLMMessage37_GetCount, decltype(&Lobby_CLMMessage37_GetCount), Original_Lobby_CLMMessage37_GetCount, Lobby_CLMMessage37_GetCount);
S3RE_HOOK(0x005e7530, Lobby_CLMMessage38_GetCount, decltype(&Lobby_CLMMessage38_GetCount), Original_Lobby_CLMMessage38_GetCount, Lobby_CLMMessage38_GetCount);
S3RE_HOOK(0x005e7900, Lobby_CLMMessage38_GetCount2, decltype(&Lobby_CLMMessage38_GetCount2), Original_Lobby_CLMMessage38_GetCount2, Lobby_CLMMessage38_GetCount2);
S3RE_HOOK(0x005eac10, Lobby_CLMUpdateGroup_GetCount, decltype(&Lobby_CLMUpdateGroup_GetCount), Original_Lobby_CLMUpdateGroup_GetCount, Lobby_CLMUpdateGroup_GetCount);
S3RE_HOOK(0x005eb9c0, Lobby_CLMMessage33_GetCount, decltype(&Lobby_CLMMessage33_GetCount), Original_Lobby_CLMMessage33_GetCount, Lobby_CLMMessage33_GetCount);

// ---------------------------------------------------------------------------
// CLMMessage35::GetTexts
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kReadTextList = 0x00602e40;  // CLMGeneric::ReadTextList (result, int* cursor)
constexpr std::int32_t kTextsCursor = 8;              // the list follows the header and one dword

using TextListFn = watcom::StringVector*(__fastcall*)(framework::CLMGeneric* self, void* edx, watcom::StringVector* result);

}  // namespace

s3re::watcom::StringVector* __fastcall Lobby_CLMMessage35_GetTexts(s3re::game::framework::CLMGeneric* self, void* edx, s3re::watcom::StringVector* result);

S3RE_HOOK(0x005e2cf0, Lobby_CLMMessage35_GetTexts, decltype(&Lobby_CLMMessage35_GetTexts), Original_Lobby_CLMMessage35_GetTexts,
          Lobby_CLMMessage35_GetTexts);

// Purpose: Reads the list of texts of a lobby message (id 35; the texts
// after its first dword), probably a list of names.
s3re::watcom::StringVector* __fastcall Lobby_CLMMessage35_GetTexts(s3re::game::framework::CLMGeneric* self, void* /*edx*/, s3re::watcom::StringVector* result) {
    std::int32_t cursor = kTextsCursor;
    self->ReadTextList(result, &cursor);
    return result;
}

}  // namespace s3re::game
