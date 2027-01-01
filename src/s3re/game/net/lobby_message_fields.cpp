// The fields of the lobby server's messages (Dirk\Lobby.cpp); the session's handlers read a received message through
// them. A message is a four-byte header (id, 0, size word), then the payload. Classes without a name in the original
// are named after their id (CLMMessage11 ...). Every getter checks the message's size first and throws the lobby's data
// error when it is wrong.

#include "game/net/lobby_message_handler.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/message_bytes.h"
#include "game/net/lobby_group_access.h"
#include "game/net/lobby_message_fields.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/compiler.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

enum class Check { kEqual, kAbove };

struct SizeCheck {
    Check check;
    std::uint32_t size;
    GameText text;
    std::int32_t line;
};

std::uint32_t MessageSize(framework::CLMGeneric* message) { return (message)->GetSize(); }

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

std::uint32_t DwordField(framework::CLMGeneric* self, const SizeCheck& check, std::uint32_t offset) {
    AssertSize(self, check);
    std::uint32_t value;
    std::memcpy(&value, FieldAt(self, offset), sizeof(value));
    return value;
}

std::string TextField(framework::CLMGeneric* self, const SizeCheck& check, std::uint32_t offset) {
    AssertSize(self, check);
    return MessageAs<char>(FieldAt(self, offset));
}

using lobby::GroupRecord;

lobby::SocketAddress* AddressField(framework::CLMGeneric* self, lobby::SocketAddress* result, const SizeCheck& check,
                                   std::uint32_t offset) {
    AssertSize(self, check);
    std::uint8_t sockaddr[16];
    std::memcpy(sockaddr, FieldAt(self, offset), sizeof(sockaddr));
    *result = lobby::SocketAddress(sockaddr);
    return result;
}

std::string ReadText(framework::CLMGeneric* self, std::int32_t cursor) { return self->ReadString(&cursor); }

using TextGetterFn = std::string (*)(framework::CLMGeneric*);

// The length of a text through its getter.
std::uint32_t TextLength(framework::CLMGeneric* self, TextGetterFn getter) {
    return static_cast<std::uint32_t>(getter(self).size());
}

std::string ReadSecondText(framework::CLMGeneric* self, TextGetterFn firstGetter, std::uint32_t skip) {
    const std::uint32_t cursor = TextLength(self, firstGetter) + skip;
    return ReadText(self, static_cast<std::int32_t>(cursor));
}

std::string ReadThirdText(framework::CLMGeneric* self, TextGetterFn firstGetter, TextGetterFn secondGetter,
                          std::uint32_t skip) {
    const std::uint32_t firstLength = TextLength(self, firstGetter);
    const std::uint32_t cursor = TextLength(self, secondGetter) + firstLength + skip;
    return ReadText(self, static_cast<std::int32_t>(cursor));
}

// The size checks.
constexpr SizeCheck Equal(std::uint32_t size, const GameText& text, std::int32_t line) {
    return {Check::kEqual, size, text, line};
}
constexpr SizeCheck Above(std::uint32_t size, const GameText& text, std::int32_t line) {
    return {Check::kAbove, size, text, line};
}

constexpr std::uint32_t kTwoFields = 12;       // header + two dwords
constexpr std::uint32_t kOneField = 8;         // header + one dword
constexpr std::uint32_t kThreeFields = 16;     // header + three dwords
constexpr std::uint32_t kPlayerFields = 0x1c;  // header, two dwords, a sockaddr

// Offsets of the fields (from the header's start) and the read cursors.
constexpr std::uint32_t kField4 = 4;
constexpr std::uint32_t kField8 = 8;
constexpr std::uint32_t kFieldC = 0xc;
constexpr std::uint32_t kField1C = 0x1c;
constexpr std::uint32_t kSecondTextSkip = 0x11;  // after a read text at cursor 0x10
constexpr std::uint32_t kThirdTextSkip = 0x12;
constexpr std::uint32_t kSecondTextSkipPlayer = 0x19;  // messages 37 / 38
constexpr std::uint32_t kThirdTextSkipPlayer = 0x1e;

}  // namespace

// A numeric field.
#define S3RE_LOBBY_DWORD(name, check, offset) \
    std::uint32_t name(framework::CLMGeneric* self) { return DwordField(self, check, offset); }
// A text field.
#define S3RE_LOBBY_TEXT(name, check, offset) \
    std::string name(framework::CLMGeneric* self) { return TextField(self, check, offset); }
// A network address (a sockaddr).
#define S3RE_LOBBY_ADDRESS(name, check, offset)                                             \
    lobby::SocketAddress* name(framework::CLMGeneric* self, lobby::SocketAddress* result) { \
        return AddressField(self, result, check, offset);                                   \
    }
// A zero-terminated text (the first one at a fixed place, the next ones after the texts before them).
#define S3RE_LOBBY_READ_TEXT(name, cursor) \
    std::string name(framework::CLMGeneric* self) { return ReadText(self, cursor); }
#define S3RE_LOBBY_SECOND_TEXT(name, first, skip) \
    std::string name(framework::CLMGeneric* self) { return ReadSecondText(self, first, skip); }
#define S3RE_LOBBY_THIRD_TEXT(name, first, second, skip) \
    std::string name(framework::CLMGeneric* self) { return ReadThirdText(self, first, second, skip); }

// clang-format off
S3RE_LOBBY_DWORD(Lobby_CLMResult_GetDword4, Equal(kTwoFields, texts::kSizeIsHeaderIntUint, 0x10a), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMResult_GetDword8, Equal(kTwoFields, texts::kSizeIsHeaderIntUint, 0x112), kField8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage11_GetDword4, Above(kTwoFields, texts::kSizeAboveHeaderUintDpid, 0x139), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMMessage11_GetDword8, Above(kTwoFields, texts::kSizeAboveHeaderTwoUints, 0x141), kField8)
S3RE_LOBBY_TEXT(Lobby_CLMMessage11_GetTextC, Above(kTwoFields, texts::kSizeAboveHeaderUintDpid, 0x148), kFieldC)
S3RE_LOBBY_READ_TEXT(Lobby_CLMChatMessage2_GetText, 0xc)
S3RE_LOBBY_READ_TEXT(Lobby_CLMAddGroupToGroup_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMAddGroupToGroup_GetText2, &Lobby_CLMAddGroupToGroup_GetText1, kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMAddGroupToGroup_GetText3, &Lobby_CLMAddGroupToGroup_GetText1, &Lobby_CLMAddGroupToGroup_GetText2, kThirdTextSkip)
S3RE_LOBBY_READ_TEXT(Lobby_CLMAddGroupToGroup2_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMAddGroupToGroup2_GetText2, &Lobby_CLMAddGroupToGroup2_GetText1, kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMAddGroupToGroup2_GetText3, &Lobby_CLMAddGroupToGroup2_GetText1, &Lobby_CLMAddGroupToGroup2_GetText2, kThirdTextSkip)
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
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage37_GetText2, &Lobby_CLMMessage37_GetText1, kSecondTextSkipPlayer)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage37_GetText3, &Lobby_CLMMessage37_GetText1, &Lobby_CLMMessage37_GetText2, kThirdTextSkipPlayer)
S3RE_LOBBY_DWORD(Lobby_CLMMessage38_GetDword4, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3b4), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMMessage38_GetDword8, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3bc), kField8)
S3RE_LOBBY_ADDRESS(Lobby_CLMMessage38_GetAddress, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3c4), kFieldC)
S3RE_LOBBY_TEXT(Lobby_CLMMessage38_GetText1, Above(kPlayerFields, texts::kSizeAboveHeaderTwoUintsSpace, 0x3cb), kField1C)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage38_GetText2, &Lobby_CLMMessage38_GetText1, kSecondTextSkipPlayer)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage38_GetText3, &Lobby_CLMMessage38_GetText1, &Lobby_CLMMessage38_GetText2, kThirdTextSkipPlayer)
S3RE_LOBBY_DWORD(Lobby_CLMRemovePlayerFromGroup_GetDword4, Equal(kTwoFields, texts::kSizeIsHeaderUintDpid, 0x429), kField4)
S3RE_LOBBY_DWORD(Lobby_CLMRemovePlayerFromGroup_GetDword8, Equal(kTwoFields, texts::kSizeIsHeaderTwoUints, 0x431), kField8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage14_GetDword4, Equal(kOneField, texts::kDwordPayloadSize, 0x447), kField4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage36_GetText, 8)
S3RE_LOBBY_DWORD(Lobby_CLMMessage18_GetDword4, Above(kThreeFields, texts::kSizeAboveHeaderThreeUints, 0x4b2), kField4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage21_GetText, 4)
S3RE_LOBBY_READ_TEXT(Lobby_CLMUpdateGroup_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMUpdateGroup_GetText2, &Lobby_CLMUpdateGroup_GetText1, kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMUpdateGroup_GetText3, &Lobby_CLMUpdateGroup_GetText1, &Lobby_CLMUpdateGroup_GetText2, kThirdTextSkip)
S3RE_LOBBY_READ_TEXT(Lobby_CLMMessage33_GetText1, 0x10)
S3RE_LOBBY_SECOND_TEXT(Lobby_CLMMessage33_GetText2, &Lobby_CLMMessage33_GetText1, kSecondTextSkip)
S3RE_LOBBY_THIRD_TEXT(Lobby_CLMMessage33_GetText3, &Lobby_CLMMessage33_GetText1, &Lobby_CLMMessage33_GetText2, kThirdTextSkip)

S3RE_FUNCTION(0x005e1e30, Lobby_CLMResult_GetDword4);
S3RE_FUNCTION(0x005e2080, Lobby_CLMResult_GetDword8);
S3RE_FUNCTION(0x005e22f0, Lobby_CLMMessage11_GetDword4);
S3RE_FUNCTION(0x005e2540, Lobby_CLMMessage11_GetDword8);
S3RE_FUNCTION(0x005e2790, Lobby_CLMMessage11_GetTextC);
S3RE_FUNCTION(0x005e2b50, Lobby_CLMChatMessage2_GetText);
S3RE_FUNCTION(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1);
S3RE_FUNCTION(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2);
S3RE_FUNCTION(0x005e3160, Lobby_CLMAddGroupToGroup_GetText3);
S3RE_FUNCTION(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1);
S3RE_FUNCTION(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2);
S3RE_FUNCTION(0x005e3f80, Lobby_CLMAddGroupToGroup2_GetText3);
S3RE_FUNCTION(0x005e4970, Lobby_CLMRemoveGroupFromGroup_GetDword4);
S3RE_FUNCTION(0x005e4bc0, Lobby_CLMRemoveGroupFromGroup_GetDword8);
S3RE_FUNCTION(0x005e4ed0, Lobby_CLMAddPlayerToGroup_GetDword4);
S3RE_FUNCTION(0x005e5120, Lobby_CLMAddPlayerToGroup_GetDword8);
S3RE_FUNCTION(0x005e5370, Lobby_CLMAddPlayerToGroup_GetAddress);
S3RE_FUNCTION(0x005e55f0, Lobby_CLMAddPlayerToGroup_GetText);
S3RE_FUNCTION(0x005e5940, Lobby_CLMMessage37_GetDword4);
S3RE_FUNCTION(0x005e5b90, Lobby_CLMMessage37_GetDword8);
S3RE_FUNCTION(0x005e5de0, Lobby_CLMMessage37_GetAddress);
S3RE_FUNCTION(0x005e6060, Lobby_CLMMessage37_GetText1);
S3RE_FUNCTION(0x005e63b0, Lobby_CLMMessage37_GetText2);
S3RE_FUNCTION(0x005e6740, Lobby_CLMMessage37_GetText3);
S3RE_FUNCTION(0x005e6920, Lobby_CLMMessage38_GetDword4);
S3RE_FUNCTION(0x005e6b70, Lobby_CLMMessage38_GetDword8);
S3RE_FUNCTION(0x005e6dc0, Lobby_CLMMessage38_GetAddress);
S3RE_FUNCTION(0x005e7040, Lobby_CLMMessage38_GetText1);
S3RE_FUNCTION(0x005e7390, Lobby_CLMMessage38_GetText2);
S3RE_FUNCTION(0x005e7720, Lobby_CLMMessage38_GetText3);
S3RE_FUNCTION(0x005e7b60, Lobby_CLMRemovePlayerFromGroup_GetDword4);
S3RE_FUNCTION(0x005e7db0, Lobby_CLMRemovePlayerFromGroup_GetDword8);
S3RE_FUNCTION(0x005e8000, Lobby_CLMMessage14_GetDword4);
S3RE_FUNCTION(0x005e8250, Lobby_CLMMessage36_GetText);
S3RE_FUNCTION(0x005e83f0, Lobby_CLMMessage18_GetDword4);
S3RE_FUNCTION(0x005e9fc0, Lobby_CLMMessage21_GetText);
S3RE_FUNCTION(0x005ea450, Lobby_CLMUpdateGroup_GetText1);
S3RE_FUNCTION(0x005ea580, Lobby_CLMUpdateGroup_GetText2);
S3RE_FUNCTION(0x005ea720, Lobby_CLMUpdateGroup_GetText3);
S3RE_FUNCTION(0x005eb1c0, Lobby_CLMMessage33_GetText1);
S3RE_FUNCTION(0x005eb2f0, Lobby_CLMMessage33_GetText2);
S3RE_FUNCTION(0x005eb490, Lobby_CLMMessage33_GetText3);
// clang-format on

// --- Fields after the texts: they lie behind the sum of the texts' lengths. The address of a group record is there
// only when the flags say so.

namespace {

constexpr std::uint32_t kHasAddress = 0x400;          // flags: the record holds an address
constexpr std::uint32_t kHasValue = 0x40000;          // flags: a value follows the record (a mask, raw-ok)
constexpr std::uint32_t kGroupSkip = 0x13;            // the cursor's constant before a group record
constexpr std::uint32_t kGroupValueSkip = 0x1b;       // the pointer getters' constant
constexpr std::uint32_t kGroupInfoReadBytes = 0x2c;   // sockaddr, GUID, three dwords
constexpr std::uint32_t kGroupEntryReadBytes = 0x34;  // and two more

// The texts' getters of a message, in order.
template <std::size_t N>
struct TextGetters {
    TextGetterFn fn[N];
};

std::uint32_t ReadDword(framework::CLMGeneric* self, std::int32_t* cursor) { return self->ReadDword(cursor); }

void ReadBytes(framework::CLMGeneric* self, void* out, std::uint32_t n, std::int32_t* cursor) {
    self->Read(out, n, cursor);
}

std::uint32_t Flags(framework::CLMGeneric* self) { return self->DwordAt8(); }

// The sum of the texts' lengths.
template <std::size_t N>
std::uint32_t TextsLength(framework::CLMGeneric* self, const TextGetters<N>& getters) {
    std::uint32_t sum = 0;
    for (std::size_t k = 0; k < N; ++k) {
        sum += TextLength(self, getters.fn[k]);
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

const std::uint8_t* PointerAfterGroup(framework::CLMGeneric* self, const TextGetters<3>& getters,
                                      std::uint32_t recordBytes) {
    std::uint32_t flags;
    const std::int32_t cursor = CursorAfterGroup(self, getters, kGroupValueSkip, recordBytes, &flags);
    return (flags & kHasValue) != 0 ? FieldAt(self, static_cast<std::uint32_t>(cursor)) : nullptr;
}

enum class Record { kInfo, kEntry };
enum class AddressFlag { kChecked, kAlways };

GroupRecord* GroupRecordField(framework::CLMGeneric* self, GroupRecord* result, const TextGetters<3>& getters,
                              Record record, AddressFlag addressFlag) {
    GroupRecord local;
    std::int32_t cursor = static_cast<std::int32_t>(TextsLength(self, getters) + kGroupSkip);
    if (addressFlag == AddressFlag::kAlways || (Flags(self) & kHasAddress) != 0) {
        std::uint8_t sockaddr[16];
        ReadBytes(self, sockaddr, sizeof(sockaddr), &cursor);
        local.address = lobby::SocketAddress(sockaddr);
        ReadBytes(self, local.guid, sizeof(local.guid), &cursor);
        local.version = ReadDword(self, &cursor);
        local.build[0] = ReadDword(self, &cursor);
        local.build[1] = ReadDword(self, &cursor);
        if (record == Record::kEntry) {
            local.flags = ReadDword(self, &cursor);
            local.league = ReadDword(self, &cursor);
        }
    }
    result->address = local.address;
    std::memcpy(result->guid, local.guid, sizeof(result->guid));
    result->version = local.version;
    result->build[0] = local.build[0];
    result->build[1] = local.build[1];
    if (record == Record::kEntry) {
        result->flags = local.flags;
        result->league = local.league;
    }
    return result;
}

TextGetters<3> AddGroupTexts() {
    return {
        {&Lobby_CLMAddGroupToGroup_GetText1, &Lobby_CLMAddGroupToGroup_GetText2, &Lobby_CLMAddGroupToGroup_GetText3}};
}
TextGetters<3> AddGroup2Texts() {
    return {{&Lobby_CLMAddGroupToGroup2_GetText1, &Lobby_CLMAddGroupToGroup2_GetText2,
             &Lobby_CLMAddGroupToGroup2_GetText3}};
}
TextGetters<3> UpdateGroupTexts() {
    return {{&Lobby_CLMUpdateGroup_GetText1, &Lobby_CLMUpdateGroup_GetText2, &Lobby_CLMUpdateGroup_GetText3}};
}
TextGetters<3> Message33Texts() {
    return {{&Lobby_CLMMessage33_GetText1, &Lobby_CLMMessage33_GetText2, &Lobby_CLMMessage33_GetText3}};
}
TextGetters<2> Message37Texts() { return {{&Lobby_CLMMessage37_GetText1, &Lobby_CLMMessage37_GetText2}}; }
TextGetters<2> Message38Texts2() { return {{&Lobby_CLMMessage38_GetText1, &Lobby_CLMMessage38_GetText2}}; }
TextGetters<3> Message38Texts() {
    return {{&Lobby_CLMMessage38_GetText1, &Lobby_CLMMessage38_GetText2, &Lobby_CLMMessage38_GetText3}};
}

}  // namespace

#define S3RE_LOBBY_GROUP(name, getters, record, flag)                                   \
    lobby::GroupRecord* name(framework::CLMGeneric* self, lobby::GroupRecord* result) { \
        return GroupRecordField(self, result, getters, record, flag);                   \
    }

// The group record (address, GUID, values) of a message about a group, behind the message's texts.
S3RE_LOBBY_GROUP(Lobby_CLMAddGroupToGroup_GetGroup, AddGroupTexts(), Record::kInfo, AddressFlag::kChecked)
S3RE_LOBBY_GROUP(Lobby_CLMAddGroupToGroup2_GetGroup, AddGroup2Texts(), Record::kEntry, AddressFlag::kChecked)
S3RE_LOBBY_GROUP(Lobby_CLMUpdateGroup_GetGroup, UpdateGroupTexts(), Record::kInfo, AddressFlag::kAlways)
S3RE_LOBBY_GROUP(Lobby_CLMMessage33_GetGroup, Message33Texts(), Record::kEntry, AddressFlag::kAlways)

// The optional value behind a group record of a lobby server message (0 when the flags say there is none).
std::uint32_t Lobby_CLMAddGroupToGroup_GetValue(s3re::game::framework::CLMGeneric* self) {
    return ValueAfterGroup(self, AddGroupTexts(), kGroupInfoReadBytes);
}
// As Lobby_CLMAddGroupToGroup_GetValue, for the larger records.
std::uint32_t Lobby_CLMAddGroupToGroup2_GetValue(s3re::game::framework::CLMGeneric* self) {
    return ValueAfterGroup(self, AddGroup2Texts(), kGroupEntryReadBytes);
}
// The optional data behind a group record of a lobby server message (null when the flags say there is none).
const std::uint8_t* Lobby_CLMAddGroupToGroup_GetData(s3re::game::framework::CLMGeneric* self) {
    return PointerAfterGroup(self, AddGroupTexts(), kGroupInfoReadBytes);
}
// As Lobby_CLMAddGroupToGroup_GetData, for the larger records.
const std::uint8_t* Lobby_CLMAddGroupToGroup2_GetData(s3re::game::framework::CLMGeneric* self) {
    return PointerAfterGroup(self, AddGroup2Texts(), kGroupEntryReadBytes);
}

// A count (probably of the entries that follow) behind the texts.
std::uint32_t Lobby_CLMMessage37_GetCount(s3re::game::framework::CLMGeneric* self) {
    return DwordAfterTexts(self, Message37Texts(), 0x1a);
}
std::uint32_t Lobby_CLMMessage38_GetCount(s3re::game::framework::CLMGeneric* self) {
    return DwordAfterTexts(self, Message38Texts2(), 0x1a);
}
std::uint32_t Lobby_CLMMessage38_GetCount2(s3re::game::framework::CLMGeneric* self) {
    return DwordAfterTexts(self, Message38Texts(), 0x1f);
}
std::uint32_t Lobby_CLMUpdateGroup_GetCount(s3re::game::framework::CLMGeneric* self) {
    return DwordAfterTexts(self, UpdateGroupTexts(), 0x3f);
}
std::uint32_t Lobby_CLMMessage33_GetCount(s3re::game::framework::CLMGeneric* self) {
    return DwordAfterTexts(self, Message33Texts(), 0x47);
}

// clang-format off
S3RE_FUNCTION(0x005e3340, Lobby_CLMAddGroupToGroup_GetGroup);
S3RE_FUNCTION(0x005e4160, Lobby_CLMAddGroupToGroup2_GetGroup);
S3RE_FUNCTION(0x005ea900, Lobby_CLMUpdateGroup_GetGroup);
S3RE_FUNCTION(0x005eb670, Lobby_CLMMessage33_GetGroup);
S3RE_FUNCTION(0x005e3660, Lobby_CLMAddGroupToGroup_GetValue);
S3RE_FUNCTION(0x005e44c0, Lobby_CLMAddGroupToGroup2_GetValue);
S3RE_FUNCTION(0x005e3880, Lobby_CLMAddGroupToGroup_GetData);
S3RE_FUNCTION(0x005e46e0, Lobby_CLMAddGroupToGroup2_GetData);
S3RE_FUNCTION(0x005e6550, Lobby_CLMMessage37_GetCount);
S3RE_FUNCTION(0x005e7530, Lobby_CLMMessage38_GetCount);
S3RE_FUNCTION(0x005e7900, Lobby_CLMMessage38_GetCount2);
S3RE_FUNCTION(0x005eac10, Lobby_CLMUpdateGroup_GetCount);
S3RE_FUNCTION(0x005eb9c0, Lobby_CLMMessage33_GetCount);

}  // namespace s3re::game
