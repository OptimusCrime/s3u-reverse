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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <intrin.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_GetSize(void* self, void*);  // game/net/protocol_messages.cpp
::s3re::game::framework::CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(
    void* self, void*);  // game/net/protocol_messages.cpp
std::uint8_t* __fastcall Lobby_MemoryBlock_CheckedAt(void* self, void*,
                                                     std::uint32_t index);  // game/net/protocol_messages.cpp
void* __fastcall Lobby_CSocketAddress_ConstructFromSockAddr(
    void* self, void*, const void* sockaddr);  // game/net/lobby_socket_address.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMGeneric_ReadString(
    void* self, void*, ::s3re::msvc6::String* result, std::int32_t* offset);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_ReadDword(void* self, void*,
                                                    std::int32_t* offset);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Read(void* self, void*, void* out, std::uint32_t n,
                                               std::int32_t* offset);          // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword8(void* self, void*);           // game/net/lobby_socket_address.cpp
void* __fastcall LobbyRecord_Assign_5ed590(void* self, void*, const void* x);  // game/framework/string_members.cpp
void* __fastcall Lobby_CSocketAddress_Copy(void* self, void*,
                                           const void* other);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Write(void* self, void*, const void* p,
                                                std::uint32_t n);  // game/net/protocol_messages.cpp
::s3re::watcom::VectorBase* __fastcall Lobby_CLMGeneric_ReadTextList(
    void* self, void*, ::s3re::watcom::VectorBase* result, std::uint32_t* cursor);  // game/net/lobby_read_text_list.cpp
}  // namespace s3re::game

namespace s3re::game {

[[noreturn]] void LobbyAssertFailed(const GameText& condition, std::int32_t line);  // lobby_message_handler.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Construct(void* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void* edx);

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetSize = 0x006021b0;          // CLMGeneric::GetSize (protocol.cpp)
constexpr std::uintptr_t kGetData = 0x00602580;          // CLMGeneric::GetData
constexpr std::uintptr_t kCheckedAt = 0x00600f10;        // CMemoryBlock::CheckedAt(index)
constexpr std::uintptr_t kReadString = 0x00602af0;       // CLMGeneric::ReadString(result, cursor*)
constexpr std::uintptr_t kAddressFromSockAddr = 0x005ecd00;  // CSocketAddress(const sockaddr*)
constexpr std::uint32_t kStringAll = 0xFFFFFFFF;          // the -1 the copies pass as length
constexpr std::uint32_t kAddressLocalBelowReturn = 0x1c;  // the original's sockaddr copy, below its return address

enum class Check { kEqual, kAbove };

struct SizeCheck {
    Check check;
    std::uint32_t size;
    GameText text;
    std::int32_t line;
};

std::uint32_t MessageSize(void* message) {
    return S3RE_CALL(kGetSize, Lobby_CLMGeneric_GetSize)(message, nullptr);
}

const std::uint8_t* FieldAt(void* message, std::uint32_t offset) {
    void* data = reinterpret_cast<void*>(S3RE_CALL(kGetData, Lobby_CLMGeneric_GetData)(message, nullptr));
    return S3RE_CALL(kCheckedAt, Lobby_MemoryBlock_CheckedAt)(data, nullptr, offset);
}

void AssertSize(void* message, const SizeCheck& check) {
    const std::uint32_t size = MessageSize(message);
    const bool ok = check.check == Check::kEqual ? size == check.size : size > check.size;
    if (!ok) {
        LobbyAssertFailed(check.text, check.line);
    }
}

std::uint8_t LowByte(const void* p) {
    return static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(p));
}

// *result = a copy of `text` (allocator byte: the low byte of result).
void CopyToResult(String* result, const String* text) {
    result->allocator = LowByte(result);
    msvc6::String_Tidy(result, nullptr, 0);
    msvc6::String_AssignSubstr(result, nullptr, text, 0, kStringAll);
}

std::uint32_t DwordField(void* self, const SizeCheck& check, std::uint32_t offset) {
    AssertSize(self, check);
    std::uint32_t value;
    std::memcpy(&value, FieldAt(self, offset), sizeof(value));
    return value;
}

String* TextField(void* self, String* result, const SizeCheck& check, std::uint32_t offset) {
    AssertSize(self, check);
    const char* chars = reinterpret_cast<const char*>(FieldAt(self, offset));
    String text{};
    text.allocator = LowByte(result);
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

#pragma pack(push, 1)
struct SocketAddress {
    std::uint32_t vtable;
    std::uint8_t sockaddr[16];
    String host;
};
#pragma pack(pop)
static_assert(sizeof(SocketAddress) == 0x24);

void* AddressField(void* self, void* result, const SizeCheck& check, std::uint32_t offset,
                   std::uintptr_t returnAddressSlot) {
    AssertSize(self, check);
    std::uint8_t sockaddr[16];
    std::memcpy(sockaddr, FieldAt(self, offset), sizeof(sockaddr));
    S3RE_CALL(kAddressFromSockAddr, Lobby_CSocketAddress_ConstructFromSockAddr)(result, nullptr, sockaddr);
    // The original passes its own local: the host name's allocator byte is
    // the low byte of that address.
    static_cast<SocketAddress*>(result)->host.allocator =
        static_cast<std::uint8_t>(returnAddressSlot - kAddressLocalBelowReturn);
    return result;
}

String* ReadText(void* self, String* result, std::int32_t cursor) {
    String text;
    S3RE_CALL(kReadString, Lobby_CLMGeneric_ReadString)(self, nullptr, &text, &cursor);
    CopyToResult(result, &text);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

using TextGetterFn = String*(__fastcall*)(void* self, void* edx, String* result);

// The length of a text through its getter at `getter` (S3.EXE address).
std::uint32_t TextLength(void* self, std::uintptr_t getter, String* text) {
    reinterpret_cast<TextGetterFn>(getter)(self, nullptr, text);
    return text->len;
}

String* ReadSecondText(void* self, String* result, std::uintptr_t firstGetter, std::uint32_t skip) {
    String first;
    const std::uint32_t cursor = TextLength(self, firstGetter, &first) + skip;
    msvc6::String_Destroy(&first, nullptr);
    return ReadText(self, result, static_cast<std::int32_t>(cursor));
}

String* ReadThirdText(void* self, String* result, std::uintptr_t firstGetter, std::uintptr_t secondGetter,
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

using DwordGetterFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using AddressGetterFn = void*(__fastcall*)(void* self, void* edx, void* result);

// Purpose (each): Reads a numeric field of a message received from the
// lobby server (checking the message's size first).
#define S3RE_LOBBY_DWORD(name, check, offset)                       \
    std::uint32_t __fastcall name(void* self, void* /*edx*/) {      \
        return DwordField(self, check, offset);                     \
    }
// Purpose (each): Reads a text field of a message received from the lobby
// server (checking the message's size first).
#define S3RE_LOBBY_TEXT(name, check, offset)                                 \
    String* __fastcall name(void* self, void* /*edx*/, String* result) {     \
        return TextField(self, result, check, offset);                       \
    }
// Purpose (each): Reads the network address (a sockaddr) in a message
// received from the lobby server (checking the message's size first).
#define S3RE_LOBBY_ADDRESS(name, check, offset)                                                         \
    void* __fastcall name(void* self, void* /*edx*/, void* result) {                                    \
        return AddressField(self, result, check, offset,                                                \
                            reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()));               \
    }
// Purpose (each): Reads a zero-terminated text of a message received from
// the lobby server (the first one at a fixed place, the next ones after
// the texts before them).
#define S3RE_LOBBY_READ_TEXT(name, cursor)                               \
    String* __fastcall name(void* self, void* /*edx*/, String* result) { \
        return ReadText(self, result, cursor);                           \
    }
#define S3RE_LOBBY_SECOND_TEXT(name, first, skip)                        \
    String* __fastcall name(void* self, void* /*edx*/, String* result) { \
        return ReadSecondText(self, result, first, skip);                \
    }
#define S3RE_LOBBY_THIRD_TEXT(name, first, second, skip)                 \
    String* __fastcall name(void* self, void* /*edx*/, String* result) { \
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
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMAddGroupToGroup_GetText2, S3RE_CODE(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMAddGroupToGroup_GetText3, S3RE_CODE(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1), S3RE_CODE(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2), kThirdTextSkip)
S3RE_LOBBY_READ_TEXT(Lobby_CLMAddGroupToGroup2_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMAddGroupToGroup2_GetText2, S3RE_CODE(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMAddGroupToGroup2_GetText3, S3RE_CODE(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1), S3RE_CODE(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2), kThirdTextSkip)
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
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage37_GetText2, S3RE_CODE(0x005e6060, Lobby_CLMMessage37_GetText1), kSecondTextSkipPlayer)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage37_GetText3, S3RE_CODE(0x005e6060, Lobby_CLMMessage37_GetText1), S3RE_CODE(0x005e63b0, Lobby_CLMMessage37_GetText2), kThirdTextSkipPlayer)
S3RE_LOBBY_DWORD(Lobby_CLMMessage38_GetDword4, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3b4), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMMessage38_GetDword8, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3bc), kField8)
S3RE_LOBBY_ADDRESS(Lobby_CLMMessage38_GetAddress, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3c4), kFieldC)
S3RE_LOBBY_TEXT(Lobby_CLMMessage38_GetText1, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3cb), kField1C)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage38_GetText2, S3RE_CODE(0x005e7040, Lobby_CLMMessage38_GetText1), kSecondTextSkipPlayer)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage38_GetText3, S3RE_CODE(0x005e7040, Lobby_CLMMessage38_GetText1), S3RE_CODE(0x005e7390, Lobby_CLMMessage38_GetText2), kThirdTextSkipPlayer)
S3RE_LOBBY_DWORD(Lobby_CLMRemovePlayerFromGroup_GetDword4, Equal(kTwoFields, texts::kSizeIsHeaderUintDpid, 0x429), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMRemovePlayerFromGroup_GetDword8, Equal(kTwoFields, texts::kSizeIsHeaderTwoUints, 0x431), kField8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage14_GetDword4, Equal(kOneField, texts::kDwordPayloadSize, 0x447), kField4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage36_GetText, 8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage18_GetDword4, Above(kThreeFields, texts::kSizeAboveHeaderThreeUints, 0x4b2), kField4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage21_GetText, 4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMUpdateGroup_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMUpdateGroup_GetText2, S3RE_CODE(0x005ea450, Lobby_CLMUpdateGroup_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMUpdateGroup_GetText3, S3RE_CODE(0x005ea450, Lobby_CLMUpdateGroup_GetText1), S3RE_CODE(0x005ea580, Lobby_CLMUpdateGroup_GetText2), kThirdTextSkip)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage33_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage33_GetText2, S3RE_CODE(0x005eb1c0, Lobby_CLMMessage33_GetText1), kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage33_GetText3, S3RE_CODE(0x005eb1c0, Lobby_CLMMessage33_GetText1), S3RE_CODE(0x005eb2f0, Lobby_CLMMessage33_GetText2), kThirdTextSkip)

S3RE_HOOK(0x005e1e30, Lobby_CLMResult_GetDword4, DwordGetterFn, Original_Lobby_CLMResult_GetDword4, Lobby_CLMResult_GetDword4);
S3RE_HOOK(0x005e2080, Lobby_CLMResult_GetDword8, DwordGetterFn, Original_Lobby_CLMResult_GetDword8, Lobby_CLMResult_GetDword8);
S3RE_HOOK(0x005e22f0, Lobby_CLMMessage11_GetDword4, DwordGetterFn, Original_Lobby_CLMMessage11_GetDword4, Lobby_CLMMessage11_GetDword4);
S3RE_HOOK(0x005e2540, Lobby_CLMMessage11_GetDword8, DwordGetterFn, Original_Lobby_CLMMessage11_GetDword8, Lobby_CLMMessage11_GetDword8);
S3RE_HOOK(0x005e2790, Lobby_CLMMessage11_GetTextC, TextGetterFn, Original_Lobby_CLMMessage11_GetTextC, Lobby_CLMMessage11_GetTextC);
S3RE_HOOK(0x005e2b50, Lobby_CLMChatMessage2_GetText, TextGetterFn, Original_Lobby_CLMChatMessage2_GetText, Lobby_CLMChatMessage2_GetText);
S3RE_HOOK(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1, TextGetterFn, Original_Lobby_CLMAddGroupToGroup_GetText1, Lobby_CLMAddGroupToGroup_GetText1);
S3RE_HOOK(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2, TextGetterFn, Original_Lobby_CLMAddGroupToGroup_GetText2, Lobby_CLMAddGroupToGroup_GetText2);
S3RE_HOOK(0x005e3160, Lobby_CLMAddGroupToGroup_GetText3, TextGetterFn, Original_Lobby_CLMAddGroupToGroup_GetText3, Lobby_CLMAddGroupToGroup_GetText3);
S3RE_HOOK(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1, TextGetterFn, Original_Lobby_CLMAddGroupToGroup2_GetText1, Lobby_CLMAddGroupToGroup2_GetText1);
S3RE_HOOK(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2, TextGetterFn, Original_Lobby_CLMAddGroupToGroup2_GetText2, Lobby_CLMAddGroupToGroup2_GetText2);
S3RE_HOOK(0x005e3f80, Lobby_CLMAddGroupToGroup2_GetText3, TextGetterFn, Original_Lobby_CLMAddGroupToGroup2_GetText3, Lobby_CLMAddGroupToGroup2_GetText3);
S3RE_HOOK(0x005e4970, Lobby_CLMRemoveGroupFromGroup_GetDword4, DwordGetterFn, Original_Lobby_CLMRemoveGroupFromGroup_GetDword4, Lobby_CLMRemoveGroupFromGroup_GetDword4);
S3RE_HOOK(0x005e4bc0, Lobby_CLMRemoveGroupFromGroup_GetDword8, DwordGetterFn, Original_Lobby_CLMRemoveGroupFromGroup_GetDword8, Lobby_CLMRemoveGroupFromGroup_GetDword8);
S3RE_HOOK(0x005e4ed0, Lobby_CLMAddPlayerToGroup_GetDword4, DwordGetterFn, Original_Lobby_CLMAddPlayerToGroup_GetDword4, Lobby_CLMAddPlayerToGroup_GetDword4);
S3RE_HOOK(0x005e5120, Lobby_CLMAddPlayerToGroup_GetDword8, DwordGetterFn, Original_Lobby_CLMAddPlayerToGroup_GetDword8, Lobby_CLMAddPlayerToGroup_GetDword8);
S3RE_HOOK(0x005e5370, Lobby_CLMAddPlayerToGroup_GetAddress, AddressGetterFn, Original_Lobby_CLMAddPlayerToGroup_GetAddress, Lobby_CLMAddPlayerToGroup_GetAddress);
S3RE_HOOK(0x005e55f0, Lobby_CLMAddPlayerToGroup_GetText, TextGetterFn, Original_Lobby_CLMAddPlayerToGroup_GetText, Lobby_CLMAddPlayerToGroup_GetText);
S3RE_HOOK(0x005e5940, Lobby_CLMMessage37_GetDword4, DwordGetterFn, Original_Lobby_CLMMessage37_GetDword4, Lobby_CLMMessage37_GetDword4);
S3RE_HOOK(0x005e5b90, Lobby_CLMMessage37_GetDword8, DwordGetterFn, Original_Lobby_CLMMessage37_GetDword8, Lobby_CLMMessage37_GetDword8);
S3RE_HOOK(0x005e5de0, Lobby_CLMMessage37_GetAddress, AddressGetterFn, Original_Lobby_CLMMessage37_GetAddress, Lobby_CLMMessage37_GetAddress);
S3RE_HOOK(0x005e6060, Lobby_CLMMessage37_GetText1, TextGetterFn, Original_Lobby_CLMMessage37_GetText1, Lobby_CLMMessage37_GetText1);
S3RE_HOOK(0x005e63b0, Lobby_CLMMessage37_GetText2, TextGetterFn, Original_Lobby_CLMMessage37_GetText2, Lobby_CLMMessage37_GetText2);
S3RE_HOOK(0x005e6740, Lobby_CLMMessage37_GetText3, TextGetterFn, Original_Lobby_CLMMessage37_GetText3, Lobby_CLMMessage37_GetText3);
S3RE_HOOK(0x005e6920, Lobby_CLMMessage38_GetDword4, DwordGetterFn, Original_Lobby_CLMMessage38_GetDword4, Lobby_CLMMessage38_GetDword4);
S3RE_HOOK(0x005e6b70, Lobby_CLMMessage38_GetDword8, DwordGetterFn, Original_Lobby_CLMMessage38_GetDword8, Lobby_CLMMessage38_GetDword8);
S3RE_HOOK(0x005e6dc0, Lobby_CLMMessage38_GetAddress, AddressGetterFn, Original_Lobby_CLMMessage38_GetAddress, Lobby_CLMMessage38_GetAddress);
S3RE_HOOK(0x005e7040, Lobby_CLMMessage38_GetText1, TextGetterFn, Original_Lobby_CLMMessage38_GetText1, Lobby_CLMMessage38_GetText1);
S3RE_HOOK(0x005e7390, Lobby_CLMMessage38_GetText2, TextGetterFn, Original_Lobby_CLMMessage38_GetText2, Lobby_CLMMessage38_GetText2);
S3RE_HOOK(0x005e7720, Lobby_CLMMessage38_GetText3, TextGetterFn, Original_Lobby_CLMMessage38_GetText3, Lobby_CLMMessage38_GetText3);
S3RE_HOOK(0x005e7b60, Lobby_CLMRemovePlayerFromGroup_GetDword4, DwordGetterFn, Original_Lobby_CLMRemovePlayerFromGroup_GetDword4, Lobby_CLMRemovePlayerFromGroup_GetDword4);
S3RE_HOOK(0x005e7db0, Lobby_CLMRemovePlayerFromGroup_GetDword8, DwordGetterFn, Original_Lobby_CLMRemovePlayerFromGroup_GetDword8, Lobby_CLMRemovePlayerFromGroup_GetDword8);
S3RE_HOOK(0x005e8000, Lobby_CLMMessage14_GetDword4, DwordGetterFn, Original_Lobby_CLMMessage14_GetDword4, Lobby_CLMMessage14_GetDword4);
S3RE_HOOK(0x005e8250, Lobby_CLMMessage36_GetText, TextGetterFn, Original_Lobby_CLMMessage36_GetText, Lobby_CLMMessage36_GetText);
S3RE_HOOK(0x005e83f0, Lobby_CLMMessage18_GetDword4, DwordGetterFn, Original_Lobby_CLMMessage18_GetDword4, Lobby_CLMMessage18_GetDword4);
S3RE_HOOK(0x005e9fc0, Lobby_CLMMessage21_GetText, TextGetterFn, Original_Lobby_CLMMessage21_GetText, Lobby_CLMMessage21_GetText);
S3RE_HOOK(0x005ea450, Lobby_CLMUpdateGroup_GetText1, TextGetterFn, Original_Lobby_CLMUpdateGroup_GetText1, Lobby_CLMUpdateGroup_GetText1);
S3RE_HOOK(0x005ea580, Lobby_CLMUpdateGroup_GetText2, TextGetterFn, Original_Lobby_CLMUpdateGroup_GetText2, Lobby_CLMUpdateGroup_GetText2);
S3RE_HOOK(0x005ea720, Lobby_CLMUpdateGroup_GetText3, TextGetterFn, Original_Lobby_CLMUpdateGroup_GetText3, Lobby_CLMUpdateGroup_GetText3);
S3RE_HOOK(0x005eb1c0, Lobby_CLMMessage33_GetText1, TextGetterFn, Original_Lobby_CLMMessage33_GetText1, Lobby_CLMMessage33_GetText1);
S3RE_HOOK(0x005eb2f0, Lobby_CLMMessage33_GetText2, TextGetterFn, Original_Lobby_CLMMessage33_GetText2, Lobby_CLMMessage33_GetText2);
S3RE_HOOK(0x005eb490, Lobby_CLMMessage33_GetText3, TextGetterFn, Original_Lobby_CLMMessage33_GetText3, Lobby_CLMMessage33_GetText3);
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

constexpr std::uintptr_t kRead = 0x00602850;               // CLMGeneric::Read(out, n, cursor*)
constexpr std::uintptr_t kReadDword = 0x00602e20;          // CLMGeneric::ReadDword(cursor*)
constexpr std::uintptr_t kReadFlags = 0x005eb180;          // ReadMessageDword8: the record's flags
constexpr std::uintptr_t kAddressAssign = 0x005ed590;      // CSocketAddress::operator=
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;        // CSocketAddress(const CSocketAddress&)
S3RE_CODE_CONSTANT std::uintptr_t kGroupInfoConstruct = S3RE_CODE(0x005e2d20, Lobby_CGroupInfo_Construct);   // CGroupInfo()
S3RE_CODE_CONSTANT std::uintptr_t kGroupEntryConstruct = S3RE_CODE(0x005e3aa0, Lobby_CGroupEntry_Construct);  // CGroupEntry()
constexpr std::uint32_t kHasAddress = 0x400;    // flags: the record holds an address
constexpr std::uint32_t kHasValue = 0x40000;    // flags: a value follows the record (a mask, raw-ok)
constexpr std::uint32_t kGroupSkip = 0x13;      // the cursor's constant before a group record
constexpr std::uint32_t kGroupValueSkip = 0x1b;  // the pointer getters' constant
constexpr std::uint32_t kGroupInfoReadBytes = 0x2c;   // sockaddr, GUID, three dwords
constexpr std::uint32_t kGroupEntryReadBytes = 0x34;  // and two more
constexpr std::uint32_t kInfoBelowReturn = 0x90;      // the original's local CGroupInfo
constexpr std::uint32_t kEntryBelowReturn = 0x98;     // the original's local CGroupEntry

#pragma pack(push, 1)
struct GroupRecord {
    SocketAddress address;  // +0x00
    std::uint8_t guid[16];  // +0x24
    std::uint32_t a;        // +0x34
    std::uint32_t b;        // +0x38
    std::uint32_t c;        // +0x3c
    std::uint32_t d;        // +0x40 (CGroupEntry only)
    std::uint32_t e;        // +0x44 (CGroupEntry only)
};
#pragma pack(pop)
static_assert(sizeof(GroupRecord) == 0x48);

std::uint32_t ReadDword(void* self, std::int32_t* cursor) {
    return S3RE_CALL(kReadDword, Lobby_CLMGeneric_ReadDword)(self, nullptr, cursor);
}

void ReadBytes(void* self, void* out, std::uint32_t n, std::int32_t* cursor) {
    S3RE_CALL(kRead, Lobby_CLMGeneric_Read)(self, nullptr, out, n, cursor);
}

std::uint32_t Flags(void* self) {
    return S3RE_CALL(kReadFlags, Lobby_ReadMessageDword8)(self, nullptr);
}

// The sum of the texts' lengths (getters at S3.EXE addresses, called in
// order, the texts destroyed in reverse order).
template <std::size_t N>
std::uint32_t TextsLength(void* self, const std::uintptr_t (&getters)[N]) {
    String texts[N];
    std::uint32_t sum = 0;
    for (std::size_t k = 0; k < N; ++k) {
        sum += TextLength(self, getters[k], &texts[k]);
    }
    for (std::size_t k = N; k-- > 0;) {
        msvc6::String_Destroy(&texts[k], nullptr);
    }
    return sum;
}

template <std::size_t N>
std::uint32_t DwordAfterTexts(void* self, const std::uintptr_t (&getters)[N], std::uint32_t skip) {
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + skip);
    return ReadDword(self, &cursor);
}

std::int32_t CursorAfterGroup(void* self, const std::uintptr_t (&getters)[3], std::uint32_t skip,
                              std::uint32_t recordBytes, std::uint32_t* flags) {
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + skip);
    *flags = Flags(self);
    if ((*flags & kHasAddress) != 0) {
        cursor += static_cast<std::int32_t>(recordBytes);
    }
    return cursor;
}

std::uint32_t ValueAfterGroup(void* self, const std::uintptr_t (&getters)[3], std::uint32_t recordBytes) {
    std::uint32_t flags;
    std::int32_t cursor = CursorAfterGroup(self, getters, kGroupSkip, recordBytes, &flags);
    return (flags & kHasValue) != 0 ? ReadDword(self, &cursor) : 0;
}

const std::uint8_t* PointerAfterGroup(void* self, const std::uintptr_t (&getters)[3], std::uint32_t recordBytes) {
    std::uint32_t flags;
    const std::int32_t cursor = CursorAfterGroup(self, getters, kGroupValueSkip, recordBytes, &flags);
    return (flags & kHasValue) != 0 ? FieldAt(self, static_cast<std::uint32_t>(cursor)) : nullptr;
}

enum class Record { kInfo, kEntry };
enum class AddressFlag { kChecked, kAlways };

void* GroupRecordField(void* self, void* result, const std::uintptr_t (&getters)[3], Record record,
                       AddressFlag addressFlag, std::uintptr_t returnAddressSlot) {
    GroupRecord local{};
    reinterpret_cast<void*(__fastcall*)(void*, void*)>(record == Record::kInfo ? kGroupInfoConstruct
                                                                              : kGroupEntryConstruct)(&local,
                                                                                                      nullptr);
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + kGroupSkip);
    if (addressFlag == AddressFlag::kAlways || (Flags(self) & kHasAddress) != 0) {
        std::uint8_t sockaddr[16];
        ReadBytes(self, sockaddr, sizeof(sockaddr), &cursor);
        SocketAddress address;
        S3RE_CALL(kAddressFromSockAddr, Lobby_CSocketAddress_ConstructFromSockAddr)(&address, nullptr, sockaddr);
        S3RE_CALL(kAddressAssign, LobbyRecord_Assign_5ed590)(&local.address, nullptr, &address);
        msvc6::String_Erase(&address.host, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&address.host, nullptr, 1);
        ReadBytes(self, local.guid, sizeof(local.guid), &cursor);
        local.a = ReadDword(self, &cursor);
        local.b = ReadDword(self, &cursor);
        local.c = ReadDword(self, &cursor);
        if (record == Record::kEntry) {
            local.d = ReadDword(self, &cursor);
            local.e = ReadDword(self, &cursor);
        }
    }
    auto* out = static_cast<GroupRecord*>(result);
    S3RE_CALL(kAddressCopy, Lobby_CSocketAddress_Copy)(out, nullptr, &local.address);
    out->address.host.allocator = static_cast<std::uint8_t>(
        returnAddressSlot - (record == Record::kInfo ? kInfoBelowReturn : kEntryBelowReturn));
    std::memcpy(out->guid, local.guid, sizeof(out->guid));
    out->a = local.a;
    out->b = local.b;
    out->c = local.c;
    if (record == Record::kEntry) {
        out->d = local.d;
        out->e = local.e;
    }
    msvc6::String_Destroy(&local.address.host, nullptr);
    return result;
}

S3RE_CODE_CONSTANT std::uintptr_t kAddGroupTexts[3] = {S3RE_CODE(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1), S3RE_CODE(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2), S3RE_CODE(0x005e3160, Lobby_CLMAddGroupToGroup_GetText3)};
S3RE_CODE_CONSTANT std::uintptr_t kAddGroup2Texts[3] = {S3RE_CODE(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1), S3RE_CODE(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2), S3RE_CODE(0x005e3f80, Lobby_CLMAddGroupToGroup2_GetText3)};
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGroupTexts[3] = {S3RE_CODE(0x005ea450, Lobby_CLMUpdateGroup_GetText1), S3RE_CODE(0x005ea580, Lobby_CLMUpdateGroup_GetText2), S3RE_CODE(0x005ea720, Lobby_CLMUpdateGroup_GetText3)};
S3RE_CODE_CONSTANT std::uintptr_t kMessage33Texts[3] = {S3RE_CODE(0x005eb1c0, Lobby_CLMMessage33_GetText1), S3RE_CODE(0x005eb2f0, Lobby_CLMMessage33_GetText2), S3RE_CODE(0x005eb490, Lobby_CLMMessage33_GetText3)};
S3RE_CODE_CONSTANT std::uintptr_t kMessage37Texts[2] = {S3RE_CODE(0x005e6060, Lobby_CLMMessage37_GetText1), S3RE_CODE(0x005e63b0, Lobby_CLMMessage37_GetText2)};
S3RE_CODE_CONSTANT std::uintptr_t kMessage38Texts2[2] = {S3RE_CODE(0x005e7040, Lobby_CLMMessage38_GetText1), S3RE_CODE(0x005e7390, Lobby_CLMMessage38_GetText2)};
S3RE_CODE_CONSTANT std::uintptr_t kMessage38Texts[3] = {S3RE_CODE(0x005e7040, Lobby_CLMMessage38_GetText1), S3RE_CODE(0x005e7390, Lobby_CLMMessage38_GetText2), S3RE_CODE(0x005e7720, Lobby_CLMMessage38_GetText3)};

}  // namespace

using PointerGetterFn = const std::uint8_t*(__fastcall*)(void* self, void* edx);

#define S3RE_LOBBY_GROUP(name, getters, record, flag)                                          \
    void* __fastcall name(void* self, void* /*edx*/, void* result) {                         \
        return GroupRecordField(self, result, getters, record, flag,                         \
                                reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress())); \
    }

// Purpose (each): Reads the group record (address, GUID, values) of a lobby
// server message about a group, behind the message's texts.
S3RE_LOBBY_GROUP(Lobby_CLMAddGroupToGroup_GetGroup, kAddGroupTexts, Record::kInfo, AddressFlag::kChecked)
S3RE_LOBBY_GROUP(Lobby_CLMAddGroupToGroup2_GetGroup, kAddGroup2Texts, Record::kEntry, AddressFlag::kChecked)
S3RE_LOBBY_GROUP(Lobby_CLMUpdateGroup_GetGroup, kUpdateGroupTexts, Record::kInfo, AddressFlag::kAlways)
S3RE_LOBBY_GROUP(Lobby_CLMMessage33_GetGroup, kMessage33Texts, Record::kEntry, AddressFlag::kAlways)

// Purpose: The optional value behind a group record of a lobby server
// message (0 when the flags say there is none).
std::uint32_t __fastcall Lobby_CLMAddGroupToGroup_GetValue(void* self, void* /*edx*/) {
    return ValueAfterGroup(self, kAddGroupTexts, kGroupInfoReadBytes);
}
// Purpose: As Lobby_CLMAddGroupToGroup_GetValue, for the larger records.
std::uint32_t __fastcall Lobby_CLMAddGroupToGroup2_GetValue(void* self, void* /*edx*/) {
    return ValueAfterGroup(self, kAddGroup2Texts, kGroupEntryReadBytes);
}
// Purpose: The optional data behind a group record of a lobby server
// message (null when the flags say there is none).
const std::uint8_t* __fastcall Lobby_CLMAddGroupToGroup_GetData(void* self, void* /*edx*/) {
    return PointerAfterGroup(self, kAddGroupTexts, kGroupInfoReadBytes);
}
// Purpose: As Lobby_CLMAddGroupToGroup_GetData, for the larger records.
const std::uint8_t* __fastcall Lobby_CLMAddGroupToGroup2_GetData(void* self, void* /*edx*/) {
    return PointerAfterGroup(self, kAddGroup2Texts, kGroupEntryReadBytes);
}

// Purpose (each): Reads a count (probably of the entries that follow) behind
// the texts of a lobby server message.
std::uint32_t __fastcall Lobby_CLMMessage37_GetCount(void* self, void* /*edx*/) {
    return DwordAfterTexts(self, kMessage37Texts, 0x1a);
}
std::uint32_t __fastcall Lobby_CLMMessage38_GetCount(void* self, void* /*edx*/) {
    return DwordAfterTexts(self, kMessage38Texts2, 0x1a);
}
std::uint32_t __fastcall Lobby_CLMMessage38_GetCount2(void* self, void* /*edx*/) {
    return DwordAfterTexts(self, kMessage38Texts, 0x1f);
}
std::uint32_t __fastcall Lobby_CLMUpdateGroup_GetCount(void* self, void* /*edx*/) {
    return DwordAfterTexts(self, kUpdateGroupTexts, 0x3f);
}
std::uint32_t __fastcall Lobby_CLMMessage33_GetCount(void* self, void* /*edx*/) {
    return DwordAfterTexts(self, kMessage33Texts, 0x47);
}

// clang-format off
S3RE_HOOK(0x005e3340, Lobby_CLMAddGroupToGroup_GetGroup, AddressGetterFn, Original_Lobby_CLMAddGroupToGroup_GetGroup, Lobby_CLMAddGroupToGroup_GetGroup);
S3RE_HOOK(0x005e4160, Lobby_CLMAddGroupToGroup2_GetGroup, AddressGetterFn, Original_Lobby_CLMAddGroupToGroup2_GetGroup, Lobby_CLMAddGroupToGroup2_GetGroup);
S3RE_HOOK(0x005ea900, Lobby_CLMUpdateGroup_GetGroup, AddressGetterFn, Original_Lobby_CLMUpdateGroup_GetGroup, Lobby_CLMUpdateGroup_GetGroup);
S3RE_HOOK(0x005eb670, Lobby_CLMMessage33_GetGroup, AddressGetterFn, Original_Lobby_CLMMessage33_GetGroup, Lobby_CLMMessage33_GetGroup);
S3RE_HOOK(0x005e3660, Lobby_CLMAddGroupToGroup_GetValue, DwordGetterFn, Original_Lobby_CLMAddGroupToGroup_GetValue, Lobby_CLMAddGroupToGroup_GetValue);
S3RE_HOOK(0x005e44c0, Lobby_CLMAddGroupToGroup2_GetValue, DwordGetterFn, Original_Lobby_CLMAddGroupToGroup2_GetValue, Lobby_CLMAddGroupToGroup2_GetValue);
S3RE_HOOK(0x005e3880, Lobby_CLMAddGroupToGroup_GetData, PointerGetterFn, Original_Lobby_CLMAddGroupToGroup_GetData, Lobby_CLMAddGroupToGroup_GetData);
S3RE_HOOK(0x005e46e0, Lobby_CLMAddGroupToGroup2_GetData, PointerGetterFn, Original_Lobby_CLMAddGroupToGroup2_GetData, Lobby_CLMAddGroupToGroup2_GetData);
S3RE_HOOK(0x005e6550, Lobby_CLMMessage37_GetCount, DwordGetterFn, Original_Lobby_CLMMessage37_GetCount, Lobby_CLMMessage37_GetCount);
S3RE_HOOK(0x005e7530, Lobby_CLMMessage38_GetCount, DwordGetterFn, Original_Lobby_CLMMessage38_GetCount, Lobby_CLMMessage38_GetCount);
S3RE_HOOK(0x005e7900, Lobby_CLMMessage38_GetCount2, DwordGetterFn, Original_Lobby_CLMMessage38_GetCount2, Lobby_CLMMessage38_GetCount2);
S3RE_HOOK(0x005eac10, Lobby_CLMUpdateGroup_GetCount, DwordGetterFn, Original_Lobby_CLMUpdateGroup_GetCount, Lobby_CLMUpdateGroup_GetCount);
S3RE_HOOK(0x005eb9c0, Lobby_CLMMessage33_GetCount, DwordGetterFn, Original_Lobby_CLMMessage33_GetCount, Lobby_CLMMessage33_GetCount);
// clang-format on

// ---------------------------------------------------------------------------
// Tests: real messages (CLMGeneric with a random id and a payload of random
// bytes, zero bytes now and then so that texts end; payload sizes around
// every size check), each getter run by the original and ours on the same
// message under SEH. Compared: that both throw or neither; for a throw the
// throw info and the thrown CDataError (vtable, virtual-base pointer,
// allocator, the message's length, capacity and text, copied in the
// filter); otherwise EAX, or the result string (allocator byte, length,
// capacity, text, the buffer's share count) or the result CSocketAddress
// (vtable, sockaddr, the host name's allocator byte, length and capacity).
// The results are freed afterwards.
// ---------------------------------------------------------------------------

namespace {

struct MessageObject {
    std::uint32_t vtable;
    std::uint8_t block[0x10];
};

enum class Kind { kDword, kText, kAddress, kGroupInfo, kGroupInfoChecked, kGroupEntry, kGroupEntryChecked };

struct Getter {
    Kind kind;
    void* original;
    void* ours;
};

struct Outcome {
    bool threw = false;
    std::uint32_t info = 0;
    std::uint8_t errorHead[12] = {};
    std::uint32_t errorLength = 0;
    std::uint32_t errorCapacity = 0;
    char errorText[256] = {};
    std::uint32_t eax = 0;
};

int CaptureThrow(EXCEPTION_POINTERS* info, Outcome* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    const auto* object = *reinterpret_cast<const std::uint8_t* const*>(record->ExceptionInformation[1]);
    if (object != nullptr) {
        std::memcpy(out->errorHead, object, 9);
        const auto* message = reinterpret_cast<const String*>(object + 8);
        out->errorLength = message->len;
        out->errorCapacity = message->res;
        if (message->ptr != nullptr) {
            std::memcpy(out->errorText, message->ptr, std::min<std::uint32_t>(message->len, 255));
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

// Not inlined: both calls must start from the same stack depth.
__declspec(noinline) Outcome Run(const Getter& getter, bool original, void* message, void* result) {
    Outcome out;
    void* fn = original ? getter.original : getter.ours;
    __try {
        switch (getter.kind) {
        case Kind::kDword:
            out.eax = reinterpret_cast<DwordGetterFn>(fn)(message, nullptr);
            break;
        case Kind::kText:
            out.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                reinterpret_cast<TextGetterFn>(fn)(message, nullptr, static_cast<String*>(result))));
            break;
        default:  // the address and group records
            out.eax = static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(reinterpret_cast<AddressGetterFn>(fn)(message, nullptr, result)));
            break;
        }
    } __except (CaptureThrow(GetExceptionInformation(), &out)) {
    }
    return out;
}

#define S3RE_FIELD_GETTER(kind, name) \
    Getter { kind, reinterpret_cast<void*>(Original_##name), reinterpret_cast<void*>(&name) }

std::vector<Getter> AllGetters() {
    const Kind d = Kind::kDword;
    const Kind t = Kind::kText;
    const Kind a = Kind::kAddress;
    return {
        S3RE_FIELD_GETTER(d, Lobby_CLMResult_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMResult_GetDword8),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage11_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage11_GetDword8),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage11_GetTextC),
        S3RE_FIELD_GETTER(t, Lobby_CLMChatMessage2_GetText),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddGroupToGroup_GetText1),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddGroupToGroup_GetText2),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddGroupToGroup_GetText3),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddGroupToGroup2_GetText1),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddGroupToGroup2_GetText2),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddGroupToGroup2_GetText3),
        S3RE_FIELD_GETTER(d, Lobby_CLMRemoveGroupFromGroup_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMRemoveGroupFromGroup_GetDword8),
        S3RE_FIELD_GETTER(d, Lobby_CLMAddPlayerToGroup_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMAddPlayerToGroup_GetDword8),
        S3RE_FIELD_GETTER(a, Lobby_CLMAddPlayerToGroup_GetAddress),
        S3RE_FIELD_GETTER(t, Lobby_CLMAddPlayerToGroup_GetText),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage37_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage37_GetDword8),
        S3RE_FIELD_GETTER(a, Lobby_CLMMessage37_GetAddress),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage37_GetText1),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage37_GetText2),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage37_GetText3),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage38_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage38_GetDword8),
        S3RE_FIELD_GETTER(a, Lobby_CLMMessage38_GetAddress),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage38_GetText1),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage38_GetText2),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage38_GetText3),
        S3RE_FIELD_GETTER(d, Lobby_CLMRemovePlayerFromGroup_GetDword4),
        S3RE_FIELD_GETTER(d, Lobby_CLMRemovePlayerFromGroup_GetDword8),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage14_GetDword4),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage36_GetText),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage18_GetDword4),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage21_GetText),
        S3RE_FIELD_GETTER(t, Lobby_CLMUpdateGroup_GetText1),
        S3RE_FIELD_GETTER(t, Lobby_CLMUpdateGroup_GetText2),
        S3RE_FIELD_GETTER(t, Lobby_CLMUpdateGroup_GetText3),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage33_GetText1),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage33_GetText2),
        S3RE_FIELD_GETTER(t, Lobby_CLMMessage33_GetText3),
        S3RE_FIELD_GETTER(Kind::kGroupInfoChecked, Lobby_CLMAddGroupToGroup_GetGroup),
        S3RE_FIELD_GETTER(Kind::kGroupEntryChecked, Lobby_CLMAddGroupToGroup2_GetGroup),
        S3RE_FIELD_GETTER(Kind::kGroupInfo, Lobby_CLMUpdateGroup_GetGroup),
        S3RE_FIELD_GETTER(Kind::kGroupEntry, Lobby_CLMMessage33_GetGroup),
        S3RE_FIELD_GETTER(d, Lobby_CLMAddGroupToGroup_GetValue),
        S3RE_FIELD_GETTER(d, Lobby_CLMAddGroupToGroup2_GetValue),
        S3RE_FIELD_GETTER(d, Lobby_CLMAddGroupToGroup_GetData),
        S3RE_FIELD_GETTER(d, Lobby_CLMAddGroupToGroup2_GetData),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage37_GetCount),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage38_GetCount),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage38_GetCount2),
        S3RE_FIELD_GETTER(d, Lobby_CLMUpdateGroup_GetCount),
        S3RE_FIELD_GETTER(d, Lobby_CLMMessage33_GetCount),
    };
}

constexpr std::uintptr_t kAppendField = 0x006027f0;  // CLMGeneric::Write(p, n)

void BuildMessage(test::Context& ctx, MessageObject* message) {
    Lobby_CLMGeneric_Construct(message, nullptr, ctx.rng().Below(256));
    static const std::uint32_t kSizes[] = {4, 8, 12, 16, 0x1c};
    std::uint32_t payload = ctx.rng().Chance(1, 2) ? kSizes[ctx.rng().Below(5)] - 4 + ctx.rng().Range(-1, 1)
                                                   : ctx.rng().Below(0x90);
    payload = std::min<std::uint32_t>(payload, 0x90);
    std::uint8_t bytes[0x90];
    const std::uint32_t zeroOdds = 3 + ctx.rng().Below(12);
    for (std::uint32_t k = 0; k < payload; ++k) {
        bytes[k] = ctx.rng().Chance(1, zeroOdds) ? 0 : static_cast<std::uint8_t>(1 + ctx.rng().Below(255));
    }
    if (payload != 0) {
        S3RE_CALL(kAppendField, Lobby_CLMGeneric_Write)(message, nullptr, bytes, payload);
    }
}

bool SameText(test::Context& ctx, const String& a, const String& b) {
    bool same = S3RE_EXPECT_EQ(a.allocator, b.allocator);
    same &= S3RE_EXPECT_EQ(a.len, b.len);
    same &= S3RE_EXPECT_EQ(a.res, b.res);
    same &= S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    if (same && a.ptr != nullptr) {
        same &= S3RE_EXPECT_MEM_EQ(a.ptr - 1, b.ptr - 1, a.len + 2);  // share count, text, terminating zero
    }
    return same;
}

int CompareGetters(test::Context& ctx, const std::vector<Getter>& getters, int rounds,
                   std::vector<int>* successes = nullptr) {
    int failures = 0;
    for (int round = 0; round < rounds && failures < 3; ++round) {
        MessageObject message{};
        BuildMessage(ctx, &message);
        for (std::size_t g = 0; g < getters.size() && failures < 3; ++g) {
            GroupRecord results[2] = {};
            // One call site for both: the address getters derive an
            // allocator byte from their stack depth, and a second call site
            // may run with the first call's arguments still on the stack.
            Outcome outcomes[2];
            for (int side = 0; side < 2; ++side) {
                outcomes[side] = Run(getters[g], side == 0, &message, &results[side]);
            }
            const Outcome& oa = outcomes[0];
            const Outcome& ob = outcomes[1];
            bool same = S3RE_EXPECT_EQ(oa.threw, ob.threw);
            if (successes != nullptr && !oa.threw) {
                ++(*successes)[g];
            }
            if (same && oa.threw) {
                same &= S3RE_EXPECT_EQ(oa.info, ob.info);
                same &= S3RE_EXPECT_MEM_EQ(oa.errorHead, ob.errorHead, 9);
                same &= S3RE_EXPECT_EQ(oa.errorLength, ob.errorLength);
                same &= S3RE_EXPECT_EQ(oa.errorCapacity, ob.errorCapacity);
                same &= S3RE_EXPECT_MEM_EQ(oa.errorText, ob.errorText, sizeof(oa.errorText));
            } else if (same) {
                switch (getters[g].kind) {
                case Kind::kDword:
                    same &= S3RE_EXPECT_EQ(oa.eax, ob.eax);
                    break;
                case Kind::kText: {
                    const auto* ra = reinterpret_cast<const String*>(&results[0]);
                    const auto* rb = reinterpret_cast<const String*>(&results[1]);
                    same &= S3RE_EXPECT(oa.eax == reinterpret_cast<std::uintptr_t>(ra) &&
                                        ob.eax == reinterpret_cast<std::uintptr_t>(rb));
                    // The allocator byte: the result's own address.
                    same &= S3RE_EXPECT_EQ(ra->allocator, static_cast<std::uint8_t>(oa.eax));
                    String copy = *rb;
                    copy.allocator = static_cast<std::uint8_t>(copy.allocator - LowByte(rb) + LowByte(ra));
                    same &= SameText(ctx, *ra, copy);
                    break;
                }
                default: {
                    same &= S3RE_EXPECT(oa.eax == reinterpret_cast<std::uintptr_t>(&results[0]) &&
                                        ob.eax == reinterpret_cast<std::uintptr_t>(&results[1]));
                    // The sockaddr's padding (+0xc..+0x13) and +0x38 / +0x3c
                    // are the original's stack leftovers when the flags say
                    // the record holds no address (the constructors leave
                    // them).
                    const Kind kind = getters[g].kind;
                    const bool checked = kind == Kind::kGroupInfoChecked || kind == Kind::kGroupEntryChecked;
                    const bool read =
                        !checked || (S3RE_CALL(kReadFlags, Lobby_ReadMessageDword8)(&message, nullptr) & kHasAddress);
                    same &= S3RE_EXPECT_MEM_EQ(&results[0], &results[1], read ? 0x14 : 0xc);
                    // The host name's allocator byte: below the caller's
                    // return address in both (Run's frame is the same).
                    same &= SameText(ctx, results[0].address.host, results[1].address.host);
                    if (kind != Kind::kAddress) {
                        same &= S3RE_EXPECT_MEM_EQ(results[0].guid, results[1].guid, 0x14);  // GUID, +0x34
                        if (read) {
                            same &= S3RE_EXPECT_EQ(results[0].b, results[1].b);
                            same &= S3RE_EXPECT_EQ(results[0].c, results[1].c);
                        }
                        if (kind == Kind::kGroupEntry || kind == Kind::kGroupEntryChecked) {
                            same &= S3RE_EXPECT_EQ(results[0].d, results[1].d);
                            same &= S3RE_EXPECT_EQ(results[0].e, results[1].e);
                        }
                    }
                    break;
                }
                }
            }
            if (!oa.threw && getters[g].kind != Kind::kDword) {
                String* ra = getters[g].kind == Kind::kText ? reinterpret_cast<String*>(&results[0])
                                                            : &results[0].address.host;
                String* rb = getters[g].kind == Kind::kText ? reinterpret_cast<String*>(&results[1])
                                                            : &results[1].address.host;
                msvc6::String_Tidy(ra, nullptr, 1);
                msvc6::String_Tidy(rb, nullptr, 1);
            }
            if (!same) {
                ctx.Fail(__FILE__, __LINE__, "  round %d, getter %u", round, static_cast<unsigned>(g));
                ++failures;
            }
        }
        Lobby_CLMGeneric_Destroy(&message, nullptr);
    }
    return failures;
}

// Wrong: CLMMessage37's second text skips as many bytes as the other
// messages' second texts.
String* __fastcall WrongSecondText(void* self, void*, String* result) {
    return ReadSecondText(self, result, S3RE_CODE(0x005e6060, Lobby_CLMMessage37_GetText1), kSecondTextSkip);
}

// Wrong: CLMMessage14's check line.
std::uint32_t __fastcall WrongDword(void* self, void*) {
    return DwordField(self, Equal(kOneField, texts::kDwordPayloadSize, 0x446), kField4);
}

// Wrong: CLMAddGroupToGroup's record read without looking at the flags.
void* __fastcall WrongGroup(void* self, void*, void* result) {
    return GroupRecordField(self, result, kAddGroupTexts, Record::kInfo, AddressFlag::kAlways,
                            reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()));
}

}  // namespace

S3RE_TEST(LobbyMessageFields_MatchOriginal) {
    const std::vector<Getter> getters = AllGetters();
    std::vector<int> successes(getters.size(), 0);
    CompareGetters(ctx, getters, 600, &successes);
    // Every getter returned (not only threw) in some rounds.
    for (std::size_t g = 0; g < getters.size(); ++g) {
        if (!S3RE_EXPECT(successes[g] > 0)) {
            ctx.Fail(__FILE__, __LINE__, "  getter %u never returned", static_cast<unsigned>(g));
        }
    }
}

S3RE_TEST(LobbyMessageFields_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        std::vector<Getter> getters = AllGetters();
        getters[22].ours = reinterpret_cast<void*>(&WrongSecondText);
        S3RE_EXPECT(CompareGetters(probe, getters, 600) > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        std::vector<Getter> getters = AllGetters();
        getters[32].ours = reinterpret_cast<void*>(&WrongDword);
        S3RE_EXPECT(CompareGetters(probe, getters, 600) > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        std::vector<Getter> getters = AllGetters();
        getters[42].ours = reinterpret_cast<void*>(&WrongGroup);
        S3RE_EXPECT(CompareGetters(probe, getters, 600) > 0);
    }
}

// ---------------------------------------------------------------------------
// CLMMessage35::GetTexts
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kReadTextList = 0x00602e40;  // CLMGeneric::ReadTextList (result, int* cursor)
constexpr std::int32_t kTextsCursor = 8;              // the list follows the header and one dword

using TextListFn = void*(__fastcall*)(const void* self, void* edx, void* result);

}  // namespace

void* __fastcall Lobby_CLMMessage35_GetTexts(const void* self, void* edx, void* result);

S3RE_HOOK(0x005e2cf0, Lobby_CLMMessage35_GetTexts, TextListFn, Original_Lobby_CLMMessage35_GetTexts,
          Lobby_CLMMessage35_GetTexts);

// Purpose: Reads the list of texts of a lobby message (id 35; the texts
// after its first dword), probably a list of names.
void* __fastcall Lobby_CLMMessage35_GetTexts(const void* self, void* /*edx*/, void* result) {
    std::uint32_t cursor = kTextsCursor;
    S3RE_CALL(kReadTextList, Lobby_CLMGeneric_ReadTextList)(const_cast<void*>(self), nullptr,
                                                           static_cast<watcom::VectorBase*>(result), &cursor);
    return result;
}

namespace {

// The reader replaced by a stub that records (ECX, result, the cursor's
// value) and returns a random value (the original's EAX is the result
// pointer, whatever the reader returns).
struct TextListCall {
    std::uint32_t self = 0;
    std::uint32_t result = 0;
    std::int32_t cursor = 0;
    int calls = 0;
};
TextListCall g_textListCall;

void* __fastcall WrongTexts(const void* self, void*, void* result) {
    std::uint32_t cursor = 4;
    S3RE_CALL(kReadTextList, Lobby_CLMGeneric_ReadTextList)(const_cast<void*>(self), nullptr,
                                                           static_cast<watcom::VectorBase*>(result), &cursor);
    return result;
}

int CompareTexts(test::Context& ctx, TextListFn ours, int cases) {
    test::CalleeStubs stubs;
    stubs.Install<2, kReadTextList>([](game::CGameData*, std::uint32_t self, const std::uint32_t* args) {
        g_textListCall.self = self;
        g_textListCall.result = args[0];
        g_textListCall.cursor = *reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(args[1]));
        ++g_textListCall.calls;
        return 0x5A5A5A5Au;
    });
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        const auto self = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(ctx.rng().Next32()));
        auto* result = reinterpret_cast<void*>(static_cast<std::uintptr_t>(ctx.rng().Next32()));
        g_textListCall = TextListCall{};
        void* ra = Original_Lobby_CLMMessage35_GetTexts(self, nullptr, result);
        const TextListCall ca = g_textListCall;
        g_textListCall = TextListCall{};
        void* rb = ours(self, nullptr, result);
        const TextListCall cb = g_textListCall;
        stubs.Take();
        bool same = S3RE_EXPECT(ra == rb);
        same &= S3RE_EXPECT_EQ(ca.calls, cb.calls);
        same &= S3RE_EXPECT_EQ(ca.self, cb.self);
        same &= S3RE_EXPECT_EQ(ca.result, cb.result);
        same &= S3RE_EXPECT_EQ(ca.cursor, cb.cursor);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

S3RE_TEST(LobbyMessageTexts_MatchOriginal) {
    CompareTexts(ctx, &Lobby_CLMMessage35_GetTexts, 200);
}

S3RE_TEST(LobbyMessageTexts_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareTexts(probe, &WrongTexts, 50) > 0);
}

}  // namespace s3re::game
